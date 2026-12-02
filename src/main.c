#define _XOPEN_SOURCE 700

#include "core.h"

#include <ctype.h>
#include <dirent.h>
#include <errno.h>
#include <fcntl.h>
#include <limits.h>
#include <signal.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/select.h>
#include <sys/stat.h>
#include <sys/types.h>
#include <sys/wait.h>
#include <time.h>
#include <unistd.h>

#define LINE_MAX_LEN 4096
#define MAX_WORKSPACES 256
#define MAX_ACTIVE_MONITORS 2
#define BT_SETTLE_SECONDS 5
#define PAPIRUS_SIZE_COUNT 7
#define PAPIRUS_RETRY_TICKS 30
#define PAPIRUS_STATE_FILE "dms-papirus-icons"

static const int papirus_sizes[PAPIRUS_SIZE_COUNT] = {16, 22, 24, 32, 48, 64, 96};

static volatile sig_atomic_t stopped = 0;
static pid_t active_monitors[MAX_ACTIVE_MONITORS] = {-1, -1};

static void usage(FILE *stream);
static void sync_flatpak_icons(bool force);

static void monitor_register(pid_t pid)
{
    for (size_t i = 0; i < MAX_ACTIVE_MONITORS; i++) {
        if (active_monitors[i] <= 0) {
            active_monitors[i] = pid;
            return;
        }
    }
}

static void monitor_unregister(pid_t pid)
{
    for (size_t i = 0; i < MAX_ACTIVE_MONITORS; i++) {
        if (active_monitors[i] == pid) {
            active_monitors[i] = -1;
            return;
        }
    }
}

static const char *ROOT_FIX_SCRIPT =
    "set -e\n"
    "systemctl mask systemd-rfkill.socket systemd-rfkill.service\n"
    "sed -i 's/^#AutoEnable=.*/AutoEnable=false/; s/^AutoEnable=.*/AutoEnable=false/' "
    "/etc/bluetooth/main.conf\n"
    "systemctl restart bluetooth\n"
    "rfkill unblock bluetooth\n"
    "for f in /var/lib/systemd/rfkill/*bluetooth*; do\n"
    "    [ -f \"$f\" ] && printf '0\\n' > \"$f\" || true\n"
    "done\n";

static const char *UNBLOCK_SCRIPT =
    "set -e\n"
    "if rfkill list bluetooth 2>/dev/null | grep -q 'Soft blocked: yes'; then\n"
    "    rfkill unblock bluetooth || exit 1\n"
    "fi\n"
    "for f in /var/lib/systemd/rfkill/*bluetooth*; do\n"
    "    [ -f \"$f\" ] && printf '0\\n' > \"$f\" || true\n"
    "done\n";

typedef struct {
    char *data;
    size_t len;
    size_t cap;
} Buffer;

static void *xmalloc(size_t size)
{
    void *ptr = malloc(size);
    if (!ptr) {
        fputs("dms-companion: out of memory\n", stderr);
        exit(1);
    }
    return ptr;
}

static void buffer_append(Buffer *buf, const char *src, size_t len)
{
    if (buf->len + len + 1 > buf->cap) {
        size_t cap = buf->cap ? buf->cap : 256;
        while (cap < buf->len + len + 1) {
            cap *= 2;
        }
        buf->data = realloc(buf->data, cap);
        if (!buf->data) {
            fputs("dms-companion: out of memory\n", stderr);
            exit(1);
        }
        buf->cap = cap;
    }
    memcpy(buf->data + buf->len, src, len);
    buf->len += len;
    buf->data[buf->len] = '\0';
}

static void buffer_puts(Buffer *buf, const char *text)
{
    buffer_append(buf, text, strlen(text));
}

static void buffer_free(Buffer *buf)
{
    free(buf->data);
    buf->data = NULL;
    buf->len = buf->cap = 0;
}

static char *buffer_take(Buffer *buf)
{
    char *data = buf->data;
    buf->data = NULL;
    buf->len = buf->cap = 0;
    return data;
}

static void on_sigterm(int sig)
{
    (void)sig;
    stopped = 1;
    for (size_t i = 0; i < MAX_ACTIVE_MONITORS; i++) {
        if (active_monitors[i] > 0) {
            kill(active_monitors[i], SIGTERM);
        }
    }
}

static void open_null(int target_fd, int flags)
{
    int fd = open("/dev/null", flags);
    if (fd >= 0) {
        if (fd != target_fd) {
            dup2(fd, target_fd);
            close(fd);
        }
    }
}

static int run_command(const char *const argv[], const char *input, Buffer *output,
                       Buffer *error)
{
    int in_pipe[2] = {-1, -1};
    int out_pipe[2] = {-1, -1};
    int err_pipe[2] = {-1, -1};
    pid_t pid;
    int status = 0;

    if (!argv || !argv[0]) {
        return -1;
    }
    if (input && pipe(in_pipe) < 0) {
        return -1;
    }
    if (pipe(out_pipe) < 0) {
        if (input) {
            close(in_pipe[0]);
            close(in_pipe[1]);
        }
        return -1;
    }
    if (error && pipe(err_pipe) < 0) {
        close(out_pipe[0]);
        close(out_pipe[1]);
        if (input) {
            close(in_pipe[0]);
            close(in_pipe[1]);
        }
        return -1;
    }

    pid = fork();
    if (pid < 0) {
        if (input) {
            close(in_pipe[0]);
            close(in_pipe[1]);
        }
        close(out_pipe[0]);
        close(out_pipe[1]);
        if (error) {
            close(err_pipe[0]);
            close(err_pipe[1]);
        }
        return -1;
    }
    if (pid == 0) {
        if (input) {
            close(in_pipe[1]);
            dup2(in_pipe[0], STDIN_FILENO);
            close(in_pipe[0]);
        } else {
            open_null(STDIN_FILENO, O_RDONLY);
        }
        close(out_pipe[0]);
        if (output) {
            dup2(out_pipe[1], STDOUT_FILENO);
        } else {
            open_null(STDOUT_FILENO, O_WRONLY);
        }
        close(out_pipe[1]);
        if (error) {
            close(err_pipe[0]);
            dup2(err_pipe[1], STDERR_FILENO);
            close(err_pipe[1]);
        } else {
            open_null(STDERR_FILENO, O_WRONLY);
        }
        execvp(argv[0], (char *const *)argv);
        _exit(127);
    }

    if (input) {
        close(in_pipe[0]);
        const char *cursor = input;
        size_t remaining = strlen(input);
        while (remaining) {
            ssize_t written = write(in_pipe[1], cursor, remaining);
            if (written <= 0) {
                break;
            }
            cursor += written;
            remaining -= (size_t)written;
        }
        close(in_pipe[1]);
    }
    close(out_pipe[1]);
    if (error) {
        close(err_pipe[1]);
    }
    if (output) {
        char chunk[LINE_MAX_LEN];
        ssize_t count;
        while ((count = read(out_pipe[0], chunk, sizeof(chunk))) > 0) {
            buffer_append(output, chunk, (size_t)count);
        }
    }
    close(out_pipe[0]);
    if (error) {
        char chunk[LINE_MAX_LEN];
        ssize_t count;
        while ((count = read(err_pipe[0], chunk, sizeof(chunk))) > 0) {
            buffer_append(error, chunk, (size_t)count);
        }
        close(err_pipe[0]);
    }
    waitpid(pid, &status, 0);
    if (WIFEXITED(status)) {
        return WEXITSTATUS(status);
    }
    return 128 + WTERMSIG(status);
}

static int monitor_start(const char *const argv[], pid_t *pid, FILE **stream)
{
    int fds[2];

    if (!argv || !argv[0] || pipe(fds) < 0) {
        return -1;
    }
    *pid = fork();
    if (*pid < 0) {
        close(fds[0]);
        close(fds[1]);
        return -1;
    }
    if (*pid == 0) {
        open_null(STDIN_FILENO, O_RDONLY);
        dup2(fds[1], STDOUT_FILENO);
        close(fds[1]);
        open_null(STDERR_FILENO, O_WRONLY);
        execvp(argv[0], (char *const *)argv);
        _exit(127);
    }
    close(fds[1]);
    *stream = fdopen(fds[0], "r");
    if (!*stream) {
        close(fds[0]);
        kill(*pid, SIGTERM);
        waitpid(*pid, NULL, 0);
        return -1;
    }
    setvbuf(*stream, NULL, _IONBF, 0);
    monitor_register(*pid);
    return 0;
}

static void monitor_stop(pid_t pid, FILE *stream)
{
    monitor_unregister(pid);
    if (stream) {
        fclose(stream);
    }
    if (pid > 0) {
        kill(pid, SIGTERM);
        waitpid(pid, NULL, 0);
    }
}

static char *state_path(const char *name)
{
    const char *root = getenv("XDG_STATE_HOME");
    Buffer path = {0};

    if (root && *root) {
        buffer_puts(&path, root);
    } else {
        const char *home = getenv("HOME");
        buffer_puts(&path, home && *home ? home : ".");
        buffer_puts(&path, "/.local/state");
    }
    buffer_puts(&path, "/");
    buffer_puts(&path, name);
    return buffer_take(&path);
}

static char *config_path(const char *name)
{
    const char *root = getenv("XDG_CONFIG_HOME");
    Buffer path = {0};

    if (root && *root) {
        buffer_puts(&path, root);
    } else {
        const char *home = getenv("HOME");
        buffer_puts(&path, home && *home ? home : ".");
        buffer_puts(&path, "/.config");
    }
    buffer_puts(&path, "/");
    buffer_puts(&path, name);
    return buffer_take(&path);
}

static char *home_path(const char *name)
{
    const char *home = getenv("HOME");
    Buffer path = {0};

    buffer_puts(&path, home && *home ? home : ".");
    buffer_puts(&path, "/");
    buffer_puts(&path, name);
    return buffer_take(&path);
}

typedef struct {
    time_t mtime;
    time_t ctime;
    ino_t ino;
} FileStamp;

static bool file_stamp(const char *path, FileStamp *stamp)
{
    struct stat st;

    if (stat(path, &st) != 0) {
        return false;
    }
    stamp->mtime = st.st_mtime;
    stamp->ctime = st.st_ctime;
    stamp->ino = st.st_ino;
    return true;
}

static bool stamp_equal(const FileStamp *left, const FileStamp *right)
{
    return left->mtime == right->mtime && left->ctime == right->ctime &&
           left->ino == right->ino;
}

static int refresh_kitty_config(const char *path)
{
    if (utimensat(AT_FDCWD, path, NULL, 0) != 0) {
        fprintf(stderr, "dms-companion: cannot refresh %s: %s\n", path,
                strerror(errno));
        return 1;
    }
    puts("Kitty config reload requested");
    return 0;
}

static int kitty_apply(void)
{
    char *path = config_path("kitty/kitty.conf");
    int status = refresh_kitty_config(path);

    free(path);
    return status;
}

static void warn_native_kitty_theme(const char *name)
{
    char *path = config_path(name);

    if (access(path, F_OK) == 0) {
        fprintf(stderr,
                "dms-companion: %s overrides DMS colors; remove it from Chezmoi\n",
                path);
    }
    free(path);
}

static void watch_kitty(void)
{
    char *theme = config_path("kitty/dank-theme.conf");
    char *conf = config_path("kitty/kitty.conf");
    FileStamp last = {0};
    bool have = file_stamp(theme, &last);

    warn_native_kitty_theme("kitty/dark-theme.auto.conf");
    warn_native_kitty_theme("kitty/light-theme.auto.conf");

    while (!stopped) {
        FileStamp now;
        bool exists = file_stamp(theme, &now);

        if (exists && (!have || !stamp_equal(&last, &now))) {
            last = now;
            have = true;
            refresh_kitty_config(conf);
        } else if (!exists) {
            have = false;
        }
        sleep(1);
    }
    free(theme);
    free(conf);
}

static void mkdir_p(const char *path)
{
    char copy[PATH_MAX];
    char *cursor;

    if (strlen(path) >= sizeof(copy)) {
        return;
    }
    strcpy(copy, path);
    for (cursor = copy + 1; *cursor; cursor++) {
        if (*cursor == '/') {
            *cursor = '\0';
            mkdir(copy, 0700);
            *cursor = '/';
        }
    }
    mkdir(copy, 0700);
}

static char *read_state(const char *path)
{
    Buffer content = {0};
    char chunk[LINE_MAX_LEN];
    FILE *file = fopen(path, "r");
    size_t len;

    if (!file) {
        char *empty = xmalloc(1);
        empty[0] = '\0';
        return empty;
    }
    while ((len = fread(chunk, 1, sizeof(chunk), file)) > 0) {
        buffer_append(&content, chunk, len);
    }
    fclose(file);
    while (content.len && isspace((unsigned char)content.data[content.len - 1])) {
        content.data[--content.len] = '\0';
    }
    if (!content.data) {
        char *empty = xmalloc(1);
        empty[0] = '\0';
        return empty;
    }
    return buffer_take(&content);
}

static bool write_state(const char *path, const char *value)
{
    char dir[PATH_MAX];
    char *tmp;
    char *slash;
    FILE *file;
    bool ok = false;

    if (strlen(path) >= sizeof(dir)) {
        return false;
    }
    strcpy(dir, path);
    slash = strrchr(dir, '/');
    if (slash && slash != dir) {
        *slash = '\0';
        mkdir_p(dir);
    }

    tmp = xmalloc(strlen(path) + 5);
    sprintf(tmp, "%s.tmp", path);
    file = fopen(tmp, "w");
    if (file) {
        fprintf(file, "%s\n", value);
        ok = fclose(file) == 0 && rename(tmp, path) == 0;
    }
    if (!ok) {
        unlink(tmp);
    }
    free(tmp);
    return ok;
}

static bool dms_mode_from_ipc(DmsMode *mode)
{
    const char *argv[] = {"dms", "ipc", "call", "theme", "getMode", NULL};
    Buffer output = {0};
    char value[128] = "";
    bool found = false;

    if (run_command(argv, NULL, &output, NULL) == 0) {
        dms_parse_value(output.data, value, sizeof(value));
        if (strcmp(value, "light") == 0 || strcmp(value, "dark") == 0) {
            *mode = strcmp(value, "light") == 0 ? DMS_MODE_LIGHT : DMS_MODE_DARK;
            found = true;
        }
    }
    buffer_free(&output);
    return found;
}

static DmsMode current_dms_mode(void)
{
    DmsMode mode = DMS_MODE_DARK;

    dms_mode_from_ipc(&mode);
    return mode;
}

static bool scheme_mode(const char *path, DmsMode *mode)
{
    static const char *section = "[Colors:Window]";
    static const char *key = "BackgroundNormal=";
    FILE *file = fopen(path, "r");
    char line[LINE_MAX_LEN];
    bool in_window = false;
    bool found = false;
    int red;
    int green;
    int blue;

    if (!file) {
        return false;
    }
    while (fgets(line, sizeof(line), file)) {
        if (line[0] == '[') {
            in_window = strncmp(line, section, strlen(section)) == 0;
            continue;
        }
        if (!in_window || strncmp(line, key, strlen(key)) != 0) {
            continue;
        }
        if (sscanf(line + strlen(key), "%d,%d,%d", &red, &green, &blue) == 3 &&
            red >= 0 && red <= 255 && green >= 0 && green <= 255 && blue >= 0 &&
            blue <= 255) {
            *mode = (red + green + blue) / 3 > 128 ? DMS_MODE_LIGHT : DMS_MODE_DARK;
            found = true;
            break;
        }
    }
    fclose(file);
    return found;
}

static bool resolve_kvantum_mode(DmsMode *mode)
{
    char *scheme;
    bool found;

    if (dms_mode_from_ipc(mode)) {
        return true;
    }
    scheme = home_path(".local/share/color-schemes/DankMatugen.colors");
    found = scheme_mode(scheme, mode);
    free(scheme);
    if (!found) {
        fputs("dms-companion: cannot determine DMS mode\n", stderr);
    }
    return found;
}

static int write_kvantum_config(DmsMode mode)
{
    const char *theme = mode == DMS_MODE_LIGHT ? "DmsGnomishLight" : "DmsGnomish";
    char expected[128];
    char content[160];
    char *path = config_path("Kvantum/kvantum.kvconfig");
    char *current = read_state(path);
    int status = 0;

    snprintf(expected, sizeof(expected), "[General]\ntheme=%s", theme);
    if (strcmp(current, expected) != 0) {
        snprintf(content, sizeof(content), "%s\n", expected);
        if (!write_state(path, content)) {
            fprintf(stderr, "dms-companion: cannot write %s\n", path);
            status = 1;
        } else {
            printf("Kvantum theme=%s\n", theme);
        }
    }
    free(current);
    free(path);
    return status;
}

static int kvantum_apply(void)
{
    DmsMode mode;

    if (!resolve_kvantum_mode(&mode)) {
        return 1;
    }
    return write_kvantum_config(mode);
}

static void watch_kvantum(void)
{
    char *scheme = home_path(".local/share/color-schemes/DankMatugen.colors");
    FileStamp last = {0};
    bool have = file_stamp(scheme, &last);

    kvantum_apply();
    while (!stopped) {
        FileStamp now;
        bool exists = file_stamp(scheme, &now);

        if (exists && (!have || !stamp_equal(&last, &now))) {
            last = now;
            have = true;
            kvantum_apply();
        } else if (!exists) {
            have = false;
        }
        sleep(1);
    }
    free(scheme);
}

static char *path_join(const char *root, const char *name)
{
    Buffer path = {0};
    size_t len;

    if (root && *root) {
        buffer_puts(&path, root);
        len = strlen(root);
        if (root[len - 1] != '/') {
            buffer_puts(&path, "/");
        }
    }
    buffer_puts(&path, name);
    return buffer_take(&path);
}

static bool write_text_atomic(const char *path, const char *text)
{
    char dir[PATH_MAX];
    char *tmp;
    char *slash;
    FILE *file;
    bool ok = false;

    if (!path || strlen(path) >= sizeof(dir)) {
        return false;
    }
    strcpy(dir, path);
    slash = strrchr(dir, '/');
    if (slash && slash != dir) {
        *slash = '\0';
        mkdir_p(dir);
    }
    tmp = xmalloc(strlen(path) + 5);
    sprintf(tmp, "%s.tmp", path);
    file = fopen(tmp, "wb");
    if (file) {
        size_t len = strlen(text);
        bool wrote = fwrite(text, 1, len, file) == len;

        if (fclose(file) != 0) {
            wrote = false;
        }
        ok = wrote && rename(tmp, path) == 0;
    }
    if (!ok) {
        unlink(tmp);
    }
    free(tmp);
    return ok;
}

static char *replace_text(const char *text, const char *from, const char *to)
{
    Buffer out = {0};
    const char *cursor = text;
    const char *hit;
    size_t from_len = strlen(from);

    while ((hit = strstr(cursor, from)) != NULL) {
        buffer_append(&out, cursor, (size_t)(hit - cursor));
        buffer_puts(&out, to);
        cursor = hit + from_len;
    }
    buffer_puts(&out, cursor);
    return buffer_take(&out);
}

static char *papirus_palette_path(DmsMode mode)
{
    return home_path(mode == DMS_MODE_LIGHT
                         ? ".local/share/color-schemes/DankMatugenLight.colors"
                         : ".local/share/color-schemes/DankMatugenDark.colors");
}

static char *papirus_palette_base(void)
{
    return home_path(".local/share/color-schemes/DankMatugen.colors");
}

static void papirus_load_palette(DmsMode mode, DmsPalette *palette)
{
    char *path = papirus_palette_path(mode);
    char *text = read_state(path);

    if (!*text) {
        free(text);
        free(path);
        path = papirus_palette_base();
        text = read_state(path);
    }
    dms_palette_from_text(*text ? text : NULL, mode, palette);
    free(text);
    free(path);
}

static const char *papirus_suffix(void)
{
    const char *value = getenv("DMS_PAPIRUS_SUFFIX");

    return value && *value ? value : "-Gruvbox";
}

static char *papirus_source_root(void)
{
    const char *value = getenv("DMS_PAPIRUS_SOURCE_ROOT");

    return strdup(value && *value ? value : "/usr/share/icons");
}

static char *papirus_target_root(void)
{
    const char *value = getenv("DMS_PAPIRUS_ICON_ROOT");

    if (!value || !*value) {
        value = getenv("PAPIRUS_GRUVBOX_ICON_ROOT");
    }
    if (value && *value) {
        return strdup(value);
    }
    return home_path(".local/share/icons");
}

static char *papirus_theme_name(DmsMode mode)
{
    Buffer name = {0};

    buffer_puts(&name, mode == DMS_MODE_LIGHT ? "Papirus-Light" : "Papirus-Dark");
    buffer_puts(&name, papirus_suffix());
    return buffer_take(&name);
}

static char *papirus_state_key(void)
{
    DmsPalette dark;
    DmsPalette light;
    char *dark_name;
    char *light_name;
    Buffer key = {0};
    char fingerprints[64];

    papirus_load_palette(DMS_MODE_DARK, &dark);
    papirus_load_palette(DMS_MODE_LIGHT, &light);
    dark_name = papirus_theme_name(DMS_MODE_DARK);
    light_name = papirus_theme_name(DMS_MODE_LIGHT);
    snprintf(fingerprints, sizeof(fingerprints), "%08x|%08x",
             dms_palette_fingerprint(&dark), dms_palette_fingerprint(&light));
    buffer_puts(&key, dark_name);
    buffer_puts(&key, "|");
    buffer_puts(&key, light_name);
    buffer_puts(&key, "|");
    buffer_puts(&key, fingerprints);
    free(dark_name);
    free(light_name);
    return buffer_take(&key);
}

static void papirus_hex(unsigned int rgb, char out[8])
{
    snprintf(out, 8, "#%06x", rgb & 0xffffffu);
}

static char *papirus_index_content(const char *parent, const char *name)
{
    Buffer text = {0};
    char line[256];

    buffer_puts(&text, "[Icon Theme]\n");
    snprintf(line, sizeof(line), "Name=%s\n", name);
    buffer_puts(&text, line);
    snprintf(line, sizeof(line),
             "Comment=Papirus %s folders colored from the DMS palette\n", parent);
    buffer_puts(&text, line);
    snprintf(line, sizeof(line),
             "Inherits=%s,hicolor\nFollowsColorScheme=true\nDirectories=", parent);
    buffer_puts(&text, line);
    for (size_t i = 0; i < PAPIRUS_SIZE_COUNT; i++) {
        snprintf(line, sizeof(line), "%s%dx%d/places", i ? "," : "",
                 papirus_sizes[i], papirus_sizes[i]);
        buffer_puts(&text, line);
    }
    buffer_puts(&text, ",48x48/apps\n");
    for (size_t i = 0; i < PAPIRUS_SIZE_COUNT; i++) {
        snprintf(line, sizeof(line), "\n[%dx%d/places]\nSize=%d\nContext=Places\n",
                 papirus_sizes[i], papirus_sizes[i], papirus_sizes[i]);
        buffer_puts(&text, line);
    }
    buffer_puts(&text, "\n[48x48/apps]\nSize=48\nContext=Applications\n");
    return buffer_take(&text);
}

static bool papirus_folder_icon(const char *name)
{
    size_t len = strlen(name);

    if (len < 5 || strcmp(name + len - 4, ".svg") != 0) {
        return false;
    }
    return strcmp(name, "folder.svg") == 0 ||
           strncmp(name, "folder-", 7) == 0 ||
           strncmp(name, "user-", 5) == 0;
}

static char *papirus_teal_name(const char *base)
{
    const char *blue = strstr(base, "blue");
    Buffer name = {0};

    if (!blue) {
        return NULL;
    }
    buffer_append(&name, base, (size_t)(blue - base));
    buffer_puts(&name, "teal");
    buffer_puts(&name, blue + 4);
    return buffer_take(&name);
}

static int papirus_generate_theme(DmsMode mode, const char *source_root,
                                  const char *target_root, bool *wrote)
{
    DmsPalette palette;
    unsigned int body;
    unsigned int edge;
    unsigned int glyph;
    char hex_body[8];
    char hex_edge[8];
    char hex_glyph[8];
    const char *parent = mode == DMS_MODE_LIGHT ? "Papirus-Light" : "Papirus-Dark";
    char *name = papirus_theme_name(mode);
    char *source_dir = path_join(source_root, parent);
    char *source_places = path_join(source_dir, "48x48/places");
    char *target_dir = path_join(target_root, name);
    char *index = papirus_index_content(parent, name);
    char *index_path = path_join(target_dir, "index.theme");
    DIR *dir;
    struct dirent *entry;
    int status = 0;

    *wrote = false;
    dir = opendir(source_places);
    if (!dir) {
        status = 0;
        goto done;
    }
    papirus_load_palette(mode, &palette);
    dms_papirus_shades(&palette, &body, &edge, &glyph);
    papirus_hex(body, hex_body);
    papirus_hex(edge, hex_edge);
    papirus_hex(glyph, hex_glyph);

    for (size_t i = 0; i < PAPIRUS_SIZE_COUNT; i++) {
        char relative[32];
        char *places;

        snprintf(relative, sizeof(relative), "%dx%d/places", papirus_sizes[i],
                 papirus_sizes[i]);
        places = path_join(target_dir, relative);
        mkdir_p(places);
        free(places);
    }
    {
        char *apps = path_join(target_dir, "48x48/apps");
        mkdir_p(apps);
        free(apps);
    }
    if (!write_text_atomic(index_path, index)) {
        fprintf(stderr, "dms-companion: cannot write %s\n", index_path);
        status = -1;
    }

    while ((entry = readdir(dir)) != NULL) {
        char resolved[PATH_MAX];
        const char *base;
        char parent_dir[PATH_MAX];
        char *source_path;
        char *teal_name;
        char *teal_path;
        char *teal_text;
        char *step_one;
        char *step_two;
        char *svg;
        char *slash;

        if (!papirus_folder_icon(entry->d_name)) {
            continue;
        }
        source_path = path_join(source_places, entry->d_name);
        if (!realpath(source_path, resolved)) {
            free(source_path);
            continue;
        }
        free(source_path);
        base = strrchr(resolved, '/');
        base = base ? base + 1 : resolved;
        if (!strstr(base, "folder-blue") && !strstr(base, "user-blue")) {
            continue;
        }
        teal_name = papirus_teal_name(base);
        if (!teal_name) {
            continue;
        }
        snprintf(parent_dir, sizeof(parent_dir), "%s", resolved);
        slash = strrchr(parent_dir, '/');
        if (slash) {
            *slash = '\0';
        } else {
            snprintf(parent_dir, sizeof(parent_dir), ".");
        }
        teal_path = path_join(parent_dir, teal_name);
        free(teal_name);
        teal_text = read_state(teal_path);
        free(teal_path);
        if (!*teal_text) {
            free(teal_text);
            continue;
        }
        step_one = replace_text(teal_text, "#08382e", hex_glyph);
        step_two = replace_text(step_one, "#12806a", hex_edge);
        svg = replace_text(step_two, "#16a085", hex_body);
        free(teal_text);
        free(step_one);
        free(step_two);

        for (size_t i = 0; i < PAPIRUS_SIZE_COUNT; i++) {
            char relative[64];
            char *places;
            char *target_path;

            snprintf(relative, sizeof(relative), "%dx%d/places",
                     papirus_sizes[i], papirus_sizes[i]);
            places = path_join(target_dir, relative);
            target_path = path_join(places, entry->d_name);
            free(places);
            if (!write_text_atomic(target_path, svg)) {
                fprintf(stderr, "dms-companion: cannot write %s\n", target_path);
                status = -1;
            }
            free(target_path);
        }
        free(svg);
    }
    closedir(dir);

    {
        char *kitty_source = path_join(source_dir, "48x48/apps/kitty.svg");
        char *apps = path_join(target_dir, "48x48/apps");
        char *kitty_target = path_join(apps, "kitty.svg");

        if (access(kitty_source, F_OK) == 0) {
            unlink(kitty_target);
            if (symlink(kitty_source, kitty_target) != 0) {
                char *kitty_text = read_state(kitty_source);

                if (!*kitty_text || !write_text_atomic(kitty_target, kitty_text)) {
                    fprintf(stderr, "dms-companion: cannot write %s\n",
                            kitty_target);
                    status = -1;
                }
                free(kitty_text);
            }
        }
        free(kitty_source);
        free(apps);
        free(kitty_target);
    }
    *wrote = true;

done:
    free(name);
    free(source_dir);
    free(source_places);
    free(target_dir);
    free(index);
    free(index_path);
    return status;
}

static void papirus_clear_caches(void)
{
    const char *cache_root = getenv("XDG_CACHE_HOME");
    const char *user = getenv("USER");
    char uid[32];
    char kde_path[PATH_MAX];
    char *path;

    path = cache_root && *cache_root
               ? path_join(cache_root, "icon-cache.kcache")
               : home_path(".cache/icon-cache.kcache");
    unlink(path);
    free(path);
    if (!user || !*user) {
        snprintf(uid, sizeof(uid), "%ld", (long)getuid());
        user = uid;
    }
    snprintf(kde_path, sizeof(kde_path), "/var/tmp/kdecache-%s/icon-cache.kcache",
             user);
    unlink(kde_path);
}

static int papirus_generate_all(void)
{
    DmsMode modes[] = {DMS_MODE_DARK, DMS_MODE_LIGHT};
    char *source_root = papirus_source_root();
    char *target_root = papirus_target_root();
    bool any = false;
    int status = 0;

    for (size_t i = 0; i < sizeof(modes) / sizeof(modes[0]); i++) {
        bool wrote = false;
        char *name = papirus_theme_name(modes[i]);
        int result = papirus_generate_theme(modes[i], source_root, target_root,
                                            &wrote);

        if (result != 0) {
            status = 1;
        } else if (wrote) {
            printf("Papirus icons: %s\n", name);
            any = true;
        }
        free(name);
    }
    free(source_root);
    free(target_root);
    if (any) {
        papirus_clear_caches();
    }
    if (status != 0) {
        return 1;
    }
    if (!any) {
        fputs("dms-companion: Papirus source themes not found\n", stderr);
        return 1;
    }
    return 0;
}

static bool papirus_targets_ready(void)
{
    DmsMode modes[] = {DMS_MODE_DARK, DMS_MODE_LIGHT};
    char *root = papirus_target_root();
    bool ready = true;

    for (size_t i = 0; i < sizeof(modes) / sizeof(modes[0]); i++) {
        char *name = papirus_theme_name(modes[i]);
        char *dir = path_join(root, name);
        char *index = path_join(dir, "index.theme");
        char *places = path_join(dir, "48x48/places");
        struct stat st;

        if (access(index, F_OK) != 0 || stat(places, &st) != 0 ||
            !S_ISDIR(st.st_mode)) {
            ready = false;
        }
        free(name);
        free(dir);
        free(index);
        free(places);
    }
    free(root);
    return ready;
}

static int papirus_apply(bool force, bool *updated)
{
    char *key = papirus_state_key();
    char *path = state_path(PAPIRUS_STATE_FILE);
    char *cached = read_state(path);
    bool ready = papirus_targets_ready();
    int status;

    if (updated) {
        *updated = false;
    }
    if (!force && strcmp(key, cached) == 0 && ready) {
        free(key);
        free(path);
        free(cached);
        return 0;
    }
    puts("DMS palette -> Papirus");
    status = papirus_generate_all();
    if (status == 0) {
        if (!write_state(path, key)) {
            fprintf(stderr, "dms-companion: cannot write %s\n", path);
            status = 1;
        } else if (updated) {
            *updated = true;
        }
    }
    free(key);
    free(path);
    free(cached);
    return status;
}

static void papirus_ensure_themes(DmsMode mode, const char *theme)
{
    char *expected = papirus_theme_name(mode);
    bool matches = strcmp(theme, expected) == 0;

    free(expected);
    if (matches) {
        papirus_apply(false, NULL);
    }
}

static bool dms_icon_theme(DmsMode mode, char *out, size_t len)
{
    const char *key = mode == DMS_MODE_LIGHT ? "iconThemeLight" : "iconThemeDark";
    const char *argv[] = {"dms", "ipc", "call", "settings", "get", key, NULL};
    Buffer output = {0};
    bool found = run_command(argv, NULL, &output, NULL) == 0;

    dms_parse_value(found ? output.data : "", out, len);
    buffer_free(&output);
    return found;
}

static bool apply_flatpak_theme(const char *theme)
{
    const char *list[] = {"flatpak", "list", "--app", "--columns=application", NULL};
    Buffer output = {0};
    char *text;
    char *cursor;
    char *app;
    bool found = false;

    if (run_command(list, NULL, &output, NULL) != 0) {
        fputs("dms-companion: cannot list Flatpak apps\n", stderr);
        buffer_free(&output);
        return false;
    }
    text = buffer_take(&output);
    cursor = text;
    while ((app = dms_next_app(&cursor))) {
        const char *argv[] = {"timeout", "90", "flatpak", "run", "--command=gsettings",
                              app,      "set",  "org.gnome.desktop.interface",
                              "icon-theme", theme, NULL};
        int status = run_command(argv, NULL, NULL, NULL);
        printf("%s: %s\n", app, status == 0 ? theme : "skipped");
        found = true;
    }
    if (!found) {
        puts("no Flatpak apps installed");
    }
    free(text);
    return true;
}

static void sync_flatpak_icons(bool force)
{
    DmsMode mode = current_dms_mode();
    char theme[256] = "";
    char key[320];
    char *path;
    char *cached;

    if (!dms_icon_theme(mode, theme, sizeof(theme)) || !*theme ||
        strcmp(theme, "System Default") == 0) {
        return;
    }
    papirus_ensure_themes(mode, theme);
    path = state_path("dms-flatpak-icons");
    cached = read_state(path);
    if (!dms_should_apply(cached, mode, theme, force)) {
        free(cached);
        free(path);
        return;
    }
    printf("DMS mode=%s theme=%s -> Flatpak\n", dms_mode_name(mode), theme);
    if (apply_flatpak_theme(theme)) {
        snprintf(key, sizeof(key), "%s:%s", dms_mode_name(mode), theme);
        write_state(path, key);
    }
    free(cached);
    free(path);
}

static void watch_flatpak_icons(void)
{
    const char *argv[] = {"gdbus", "monitor", "--session", "--dest",
                          "org.freedesktop.portal.Desktop", NULL};
    DmsMode current = current_dms_mode();
    pid_t pid;
    FILE *stream;
    char line[LINE_MAX_LEN];

    sync_flatpak_icons(false);
    if (monitor_start(argv, &pid, &stream) < 0) {
        fputs("dms-companion: cannot start gdbus monitor\n", stderr);
        return;
    }
    while (!stopped && fgets(line, sizeof(line), stream)) {
        DmsMode mode = dms_parse_color_scheme(line);
        if (mode != DMS_MODE_NONE && mode != current) {
            current = mode;
            sync_flatpak_icons(false);
        }
    }
    monitor_stop(pid, stream);
}

static void watch_papirus_icons(void)
{
    char *last_key = papirus_state_key();
    bool updated = false;
    int ticks = 0;

    if (papirus_apply(false, &updated) == 0 && updated) {
        sync_flatpak_icons(true);
    }
    while (!stopped) {
        char *key;
        bool regenerate;

        sleep(1);
        if (stopped) {
            break;
        }
        ticks++;
        key = papirus_state_key();
        regenerate = strcmp(last_key, key) != 0;
        if (!regenerate && ticks % PAPIRUS_RETRY_TICKS == 0 &&
            !papirus_targets_ready()) {
            regenerate = true;
        }
        if (regenerate) {
            bool wrote = false;

            if (papirus_apply(false, &wrote) == 0 && wrote) {
                sync_flatpak_icons(true);
            }
            free(last_key);
            last_key = key;
        } else {
            free(key);
        }
    }
    free(last_key);
}

static char *libreoffice_xcu_path(void)
{
    return config_path("libreoffice/4/user/registrymodifications.xcu");
}

static char *libreoffice_config_dir(void)
{
    static const char *script =
        "p=$(command -v soffice 2>/dev/null) || exit 0\n"
        "p=$(readlink -f \"$p\" 2>/dev/null) || exit 0\n"
        "d=$(dirname \"$p\" 2>/dev/null) || exit 0\n"
        "d=$(dirname \"$d\" 2>/dev/null) || exit 0\n"
        "printf '%s\\n' \"$d/share/config\"\n";
    const char *argv[] = {"sh", "-c", script, NULL};
    Buffer output = {0};
    char *dir;
    size_t len;

    if (run_command(argv, NULL, &output, NULL) != 0 || !output.data) {
        buffer_free(&output);
        return NULL;
    }
    dir = buffer_take(&output);
    len = strlen(dir);
    while (len && (dir[len - 1] == '\n' || dir[len - 1] == '\r')) {
        dir[--len] = '\0';
    }
    if (!*dir) {
        free(dir);
        return NULL;
    }
    return dir;
}

static int compare_strings(const void *left, const void *right)
{
    const char *const *a = left;
    const char *const *b = right;

    return strcmp(*a, *b);
}

static void free_string_list(char **list, size_t count)
{
    if (!list) {
        return;
    }
    for (size_t i = 0; i < count; i++) {
        free(list[i]);
    }
    free(list);
}

static char **libreoffice_styles(size_t *count)
{
    static const char *prefix = "images_";
    static const char *suffix = ".zip";
    const size_t prefix_len = strlen(prefix);
    const size_t suffix_len = strlen(suffix);
    char *dir = libreoffice_config_dir();
    DIR *entries;
    struct dirent *entry;
    char **styles = NULL;
    size_t total = 0;
    size_t capacity = 0;

    *count = 0;
    if (!dir) {
        return NULL;
    }
    entries = opendir(dir);
    free(dir);
    if (!entries) {
        return NULL;
    }
    while ((entry = readdir(entries)) != NULL) {
        const char *name = entry->d_name;
        size_t len = strlen(name);
        char *style;
        bool duplicate = false;

        if (len <= prefix_len + suffix_len ||
            strncmp(name, prefix, prefix_len) != 0 ||
            strcmp(name + len - suffix_len, suffix) != 0) {
            continue;
        }
        style = strndup(name + prefix_len, len - prefix_len - suffix_len);
        if (!style || !*style || strcmp(style, "helpimg") == 0) {
            free(style);
            continue;
        }
        for (size_t i = 0; i < total; i++) {
            if (strcmp(styles[i], style) == 0) {
                duplicate = true;
                break;
            }
        }
        if (duplicate) {
            free(style);
            continue;
        }
        if (total == capacity) {
            size_t next = capacity ? capacity * 2 : 16;
            char **resized = realloc(styles, next * sizeof(*styles));

            if (!resized) {
                free(style);
                break;
            }
            styles = resized;
            capacity = next;
        }
        styles[total++] = style;
    }
    closedir(entries);
    if (styles) {
        qsort(styles, total, sizeof(*styles), compare_strings);
    }
    *count = total;
    return styles;
}

static char *libreoffice_configured_family(void)
{
    char *path = config_path("dms-companion/libreoffice-icons.conf");
    char *text = read_state(path);
    char *family = dms_libreoffice_config_family(text);

    free(text);
    free(path);
    return family;
}

static void libreoffice_palette(DmsMode mode, DmsPalette *palette)
{
    const char *override = getenv("DMS_TEST_COLOR_SCHEME");
    char *path = override && *override ? strdup(override)
                                      : home_path(".local/share/color-schemes/DankMatugen.colors");
    char *text = read_state(path);

    dms_palette_from_text(text, mode, palette);
    free(text);
    free(path);
}

static bool libreoffice_installed(void)
{
    const char *argv[] = {"sh", "-c", "command -v soffice >/dev/null 2>&1", NULL};
    return run_command(argv, NULL, NULL, NULL) == 0;
}

static bool libreoffice_running(void)
{
    static const char *name = "soffice.bin";
    DIR *dir;

    /* Integration tests supply a fake soffice and mode file. Host LibreOffice
       processes must not change the test result. */
    if (getenv("DMS_TEST_MODE_FILE") != NULL) {
        return false;
    }
    dir = opendir("/proc");
    struct dirent *entry;
    bool found = false;

    if (!dir) {
        return false;
    }
    while ((entry = readdir(dir))) {
        char path[PATH_MAX];
        char comm[64] = "";
        FILE *file;

        if (snprintf(path, sizeof(path), "/proc/%s/comm", entry->d_name) >=
            (int)sizeof(path)) {
            continue;
        }
        file = fopen(path, "r");
        if (!file) {
            continue;
        }
        if (fgets(comm, sizeof(comm), file) && strncmp(comm, name, strlen(name)) == 0) {
            found = true;
        }
        fclose(file);
        if (found) {
            break;
        }
    }
    closedir(dir);
    return found;
}

static bool wait_for_libreoffice_close(int seconds)
{
    for (int i = 0; i < seconds && !stopped; i++) {
        if (!libreoffice_running()) {
            return true;
        }
        sleep(1);
    }
    return !stopped && !libreoffice_running();
}

static bool write_libreoffice_style(DmsMode mode, const char *style,
                                    const DmsPalette *palette)
{
    char *path = libreoffice_xcu_path();
    char *xml;
    char *icon_patched;
    char *patched;

    if (!path) {
        fputs("dms-companion: cannot resolve LibreOffice profile path\n", stderr);
        return false;
    }
    xml = read_state(path);
    icon_patched = dms_libreoffice_patch_xcu(xml, style);
    free(xml);
    if (!icon_patched) {
        fputs("dms-companion: cannot patch LibreOffice configuration\n", stderr);
        free(path);
        return false;
    }
    patched = dms_libreoffice_patch_xcu_appearance(icon_patched, mode, palette);
    free(icon_patched);
    if (!patched) {
        fputs("dms-companion: cannot patch LibreOffice appearance\n", stderr);
        free(path);
        return false;
    }
    if (!write_state(path, patched)) {
        fputs("dms-companion: cannot write LibreOffice configuration\n", stderr);
        free(patched);
        free(path);
        return false;
    }
    printf("DMS mode=%s -> LibreOffice icon style=%s, theme=%s\n",
           dms_mode_name(mode), style, dms_mode_name(mode));
    free(patched);
    free(path);
    return true;
}

static bool libreoffice_profile_current(DmsMode mode, const char *style,
                                        const DmsPalette *palette)
{
    char *path = libreoffice_xcu_path();
    char *xml;
    bool current;

    if (!path) {
        return false;
    }
    xml = read_state(path);
    current = dms_libreoffice_profile_current(xml, mode, style, palette);
    free(xml);
    free(path);
    return current;
}

static bool sync_libreoffice_icons(bool force, bool wait)
{
    DmsMode mode = current_dms_mode();
    DmsPalette palette;
    char *family = libreoffice_configured_family();
    char **available;
    size_t available_count = 0;
    char *style;
    char style_key[256];
    char expected[320];
    char *cache_path;
    char *pending_path;
    char *cached;
    char *pending;
    bool needs;
    bool ok = false;

    if (!family) {
        return false;
    }
    available = libreoffice_styles(&available_count);
    style = dms_libreoffice_symbol_style(mode, family,
                                         (const char *const *)available,
                                         available_count);
    if (!style) {
        free_string_list(available, available_count);
        free(family);
        return false;
    }
    if (!*style) {
        free(style);
        free_string_list(available, available_count);
        free(family);
        return false;
    }
    if (!libreoffice_installed()) {
        puts("LibreOffice not installed; skipped");
        free(style);
        free_string_list(available, available_count);
        free(family);
        return false;
    }
    libreoffice_palette(mode, &palette);
    snprintf(style_key, sizeof(style_key), "%s:theme-v5:%08x", style,
             dms_palette_fingerprint(&palette));
    snprintf(expected, sizeof(expected), "%s:%s", dms_mode_name(mode), style_key);
    cache_path = state_path("dms-libreoffice-icons");
    pending_path = state_path("dms-libreoffice-icons.pending");
    cached = read_state(cache_path);
    pending = read_state(pending_path);
    needs = dms_should_apply(cached, mode, style_key, force) || *pending ||
            !libreoffice_profile_current(mode, style, &palette);

    if (needs && libreoffice_running()) {
        write_state(pending_path, expected);
        printf("LibreOffice running; icon and theme changes deferred until exit: %s\n",
               dms_mode_name(mode));
        if (!wait || !wait_for_libreoffice_close(60)) {
            goto done;
        }
    }
    if (needs && write_libreoffice_style(mode, style, &palette)) {
        write_state(cache_path, expected);
        unlink(pending_path);
        ok = true;
    } else if (!needs) {
        ok = true;
    }

done:
    free(cached);
    free(pending);
    free(cache_path);
    free(pending_path);
    free(style);
    free_string_list(available, available_count);
    free(family);
    return ok;
}

static void watch_libreoffice_icons(void)
{
    const char *argv[] = {"gdbus", "monitor", "--session", "--dest",
                          "org.freedesktop.portal.Desktop", NULL};
    DmsMode current;
    pid_t pid;
    FILE *stream;
    char line[LINE_MAX_LEN];

    current = current_dms_mode();
    sync_libreoffice_icons(false, false);
    if (monitor_start(argv, &pid, &stream) < 0) {
        fputs("dms-companion: cannot start gdbus monitor\n", stderr);
        return;
    }
    while (!stopped) {
        fd_set readfds;
        struct timeval timeout;
        int fd = fileno(stream);
        int ready;
        DmsMode mode;

        if (fd < 0) {
            break;
        }
        FD_ZERO(&readfds);
        FD_SET(fd, &readfds);
        timeout.tv_sec = 5;
        timeout.tv_usec = 0;
        ready = select(fd + 1, &readfds, NULL, NULL, &timeout);
        if (ready < 0) {
            if (errno == EINTR) {
                continue;
            }
            break;
        }
        if (ready == 0) {
            sync_libreoffice_icons(false, false);
            continue;
        }
        if (!fgets(line, sizeof(line), stream)) {
            break;
        }
        mode = dms_parse_color_scheme(line);
        if (mode != DMS_MODE_NONE && mode != current) {
            current = mode;
            sync_libreoffice_icons(false, false);
        }
    }
    monitor_stop(pid, stream);
}

static int workspace_cycle(const char *direction)
{
    const char *output_cmd[] = {"niri", "msg", "--json", "focused-output", NULL};
    const char *name_filter[] = {"jq", "-r", ".name // empty", NULL};
    const char *workspaces_cmd[] = {"niri", "msg", "--json", "workspaces", NULL};
    const char *workspace_filter =
        ".[] | select(.output == $o) | \"\\(.idx)\\t\\(.is_focused)\"";
    const char *filter_cmd[] = {"jq", "-r", "--arg", "o", "", workspace_filter, NULL};
    Buffer raw = {0};
    Buffer parsed_name = {0};
    Buffer parsed_list = {0};
    Workspace list[MAX_WORKSPACES];
    size_t count = 0;
    char output[128] = "";
    char *cursor;
    char *line;
    int target = 0;
    int status = 1;

    if (run_command(output_cmd, NULL, &raw, NULL) != 0 ||
        run_command(name_filter, raw.data, &parsed_name, NULL) != 0) {
        goto done;
    }
    dms_parse_value(parsed_name.data, output, sizeof(output));
    if (!*output) {
        goto done;
    }

    buffer_free(&raw);
    if (run_command(workspaces_cmd, NULL, &raw, NULL) != 0) {
        goto done;
    }
    filter_cmd[4] = output;
    if (run_command(filter_cmd, raw.data, &parsed_list, NULL) != 0) {
        goto done;
    }

    cursor = parsed_list.data;
    while (cursor && *cursor && count < MAX_WORKSPACES) {
        char *newline = strchr(cursor, '\n');
        char *tab;
        if (newline) {
            *newline = '\0';
        }
        line = cursor;
        cursor = newline ? newline + 1 : NULL;
        tab = strchr(line, '\t');
        if (!tab) {
            continue;
        }
        *tab = '\0';
        list[count].idx = atoi(line);
        list[count].output = output;
        list[count].focused = strcmp(tab + 1, "true") == 0;
        count++;
    }

    if (!dms_workspace_target(list, count, direction, &target)) {
        status = 0;
        goto done;
    }
    char target_arg[32];
    snprintf(target_arg, sizeof(target_arg), "%d", target);
    const char *focus_cmd[] = {"niri", "msg", "action", "focus-workspace", target_arg, NULL};
    run_command(focus_cmd, NULL, NULL, NULL);
    status = 0;

done:
    buffer_free(&raw);
    buffer_free(&parsed_name);
    buffer_free(&parsed_list);
    return status;
}

static bool bt_adapter(char *out, size_t len)
{
    const char *argv[] = {"gdbus", "introspect", "--system", "--dest", "org.bluez",
                          "--object-path", "/org/bluez", "--recurse", NULL};
    Buffer output = {0};
    const char *needle = "/org/bluez/hci";
    const char *cursor;
    long best = -1;
    bool found = false;

    if (run_command(argv, NULL, &output, NULL) == 0 && output.data) {
        cursor = output.data;
        while ((cursor = strstr(cursor, needle))) {
            char *end;
            long number;
            cursor += strlen(needle);
            number = strtol(cursor, &end, 10);
            if (end != cursor && (best < 0 || number < best)) {
                best = number;
            }
            cursor = end > cursor ? end : cursor + 1;
        }
    }
    buffer_free(&output);
    if (best < 0) {
        return false;
    }
    snprintf(out, len, "/org/bluez/hci%ld", best);
    found = true;
    return found;
}

static bool bt_powered(const char *adapter, char *out, size_t len)
{
    const char *argv[] = {"gdbus", "call", "--system", "--dest", "org.bluez",
                          "--object-path", adapter, "--method",
                          "org.freedesktop.DBus.Properties.Get", "org.bluez.Adapter1",
                          "Powered", NULL};
    Buffer output = {0};
    bool found = false;

    if (run_command(argv, NULL, &output, NULL) == 0 && output.data) {
        if (strstr(output.data, "true")) {
            snprintf(out, len, "true");
            found = true;
        } else if (strstr(output.data, "false")) {
            snprintf(out, len, "false");
            found = true;
        }
    }
    buffer_free(&output);
    return found;
}

static int bt_set_powered(const char *adapter, const char *value)
{
    const char *argv[] = {"gdbus", "call", "--system", "--dest", "org.bluez",
                          "--object-path", adapter, "--method",
                          "org.freedesktop.DBus.Properties.Set", "org.bluez.Adapter1",
                          "Powered", value, NULL};
    char argument[32];
    char message[512] = "";
    Buffer error = {0};
    int status;

    snprintf(argument, sizeof(argument), "<%s>", value);
    argv[11] = argument;
    status = run_command(argv, NULL, NULL, &error);
    if (status != 0 && error.data) {
        dms_parse_value(error.data, message, sizeof(message));
    }
    if (*message) {
        fprintf(stderr, "dms-companion: BlueZ Set failed: %s\n", message);
    }
    buffer_free(&error);
    return status;
}

static bool bt_soft_blocked(void)
{
    const char *argv[] = {"rfkill", "list", "bluetooth", NULL};
    Buffer output = {0};
    bool blocked = false;

    if (run_command(argv, NULL, &output, NULL) == 0 && output.data) {
        blocked = strstr(output.data, "Soft blocked: yes") != NULL;
    }
    buffer_free(&output);
    return blocked;
}

static int pkexec_script(const char *script)
{
    const char *argv[] = {"pkexec", "bash", "-c", script, NULL};
    return run_command(argv, NULL, NULL, NULL) == 0;
}

static int bluetooth_root_fix(void)
{
    return pkexec_script(ROOT_FIX_SCRIPT) ? 0 : 1;
}

static bool bt_wait_ready(char *adapter, size_t len)
{
    char current[8] = "";

    for (int i = 0; i < 15 && !stopped; i++) {
        if (bt_adapter(adapter, len) && bt_powered(adapter, current, sizeof(current))) {
            return true;
        }
        sleep(1);
    }
    return false;
}

static bool bt_apply_saved_path(const char *path)
{
    char adapter[64] = "";
    char value[8] = "";
    char current[8] = "";
    char *text = read_state(path);
    bool applied = false;

    if (!text) {
        return false;
    }
    dms_parse_value(text, value, sizeof(value));
    free(text);
    if (strcmp(value, "true") != 0 && strcmp(value, "false") != 0) {
        return false;
    }
    if (!bt_wait_ready(adapter, sizeof(adapter))) {
        return false;
    }
    for (int attempt = 0; attempt < 5 && !stopped; attempt++) {
        if (bt_set_powered(adapter, value) == 0 &&
            bt_powered(adapter, current, sizeof(current)) && strcmp(current, value) == 0) {
            applied = true;
            break;
        }
        sleep(1);
    }
    return applied;
}

static int bluetooth_apply_saved(void)
{
    char path[PATH_MAX] = "";
    char adapter[64] = "";
    char raw[32] = "";
    char value[8] = "";
    char current[8] = "";
    FILE *file;
    bool applied = false;

    if (!dms_find_newest_state_file("/home", path, sizeof(path))) {
        puts("no saved Bluetooth state found; skipped");
        return 0;
    }
    file = fopen(path, "r");
    if (file) {
        if (fgets(raw, sizeof(raw), file)) {
            dms_parse_value(raw, value, sizeof(value));
        }
        fclose(file);
    }
    if (strcmp(value, "true") != 0 && strcmp(value, "false") != 0) {
        fprintf(stderr, "dms-companion: invalid Bluetooth state in %s\n", path);
        return 1;
    }

    if (!bt_wait_ready(adapter, sizeof(adapter))) {
        fputs("dms-companion: Bluetooth adapter was not ready\n", stderr);
        return 1;
    }
    for (int attempt = 0; attempt < 5 && !stopped; attempt++) {
        if (bt_set_powered(adapter, value) == 0 &&
            bt_powered(adapter, current, sizeof(current)) && strcmp(current, value) == 0) {
            applied = true;
            break;
        }
        sleep(1);
    }
    if (!applied) {
        fputs("dms-companion: cannot apply saved Bluetooth state\n", stderr);
        return 1;
    }
    printf("applied saved Bluetooth power=%s\n", value);
    return 0;
}

static bool bt_power_to(const char *adapter, const char *desired, char *actual, size_t len)
{
    for (int attempt = 0; attempt < 3 && !stopped; attempt++) {
        if (bt_set_powered(adapter, desired) == 0 &&
            bt_powered(adapter, actual, len) && strcmp(actual, desired) == 0) {
            return true;
        }
        sleep(1);
    }
    return false;
}

static bool bt_unblock_and_wait(char *adapter, size_t len)
{
    if (!pkexec_script(UNBLOCK_SCRIPT)) {
        return false;
    }
    for (int i = 0; i < 15 && !stopped; i++) {
        if (bt_adapter(adapter, len)) {
            return true;
        }
        sleep(1);
    }
    return false;
}

static int bluetooth_toggle(void)
{
    char adapter[64] = "";
    char current[8] = "";
    char desired[8];
    char actual[8] = "";
    char *path;
    char *saved;
    bool has_adapter = bt_adapter(adapter, sizeof(adapter));

    path = state_path("bluetooth/power");
    saved = read_state(path);
    if (has_adapter) {
        bt_powered(adapter, current, sizeof(current));
    } else {
        snprintf(current, sizeof(current), "%s", saved ? saved : "false");
    }
    if (strcmp(current, "true") != 0 && strcmp(current, "false") != 0) {
        snprintf(current, sizeof(current), "false");
    }
    snprintf(desired, sizeof(desired), "%s", strcmp(current, "true") == 0 ? "false" : "true");

    /* No adapter: a power-on request may still need an rfkill unblock first. */
    if (!has_adapter && strcmp(desired, "true") == 0 && bt_soft_blocked()) {
        has_adapter = bt_unblock_and_wait(adapter, sizeof(adapter));
    }

    if (!has_adapter) {
        /* No adapter: only a power-off request can be honoured. */
        if (strcmp(desired, "true") == 0) {
            fputs("Bluetooth adapter not available\n", stderr);
            free(saved);
            free(path);
            return 1;
        }
        snprintf(actual, sizeof(actual), "false");
    } else if (!bt_power_to(adapter, desired, actual, sizeof(actual))) {
        /* BlueZ refused the change: escalate to pkexec only for a real rfkill
         * soft block, matching what the desktop widget can already do. */
        bool recovered = false;
        if (strcmp(desired, "true") == 0 && bt_soft_blocked() &&
            bt_unblock_and_wait(adapter, sizeof(adapter))) {
            recovered = bt_power_to(adapter, desired, actual, sizeof(actual));
        }
        if (!recovered) {
            fputs("Failed to change Bluetooth power\n", stderr);
            free(saved);
            free(path);
            return 1;
        }
    }

    /* Persist the verified power value, never the unconfirmed request. */
    write_state(path, actual);
    puts(actual);
    free(saved);
    free(path);
    return 0;
}

static void watch_bluetooth(void)
{
    char adapter[64] = "";
    char current[8];
    char *path;
    char *saved;
    const char *bt_argv[] = {"gdbus", "monitor", "--system", "--dest", "org.bluez", NULL};
    const char *sleep_argv[] = {"gdbus", "monitor", "--system", "--dest",
                                "org.freedesktop.login1", NULL};
    pid_t pid = -1;
    pid_t sleep_pid = -1;
    FILE *stream = NULL;
    FILE *sleep_stream = NULL;
    char line[LINE_MAX_LEN];
    bool sleeping = false;
    bool restore_pending = false;
    time_t ignore_powered_until = 0;

    while (!stopped && !bt_adapter(adapter, sizeof(adapter))) {
        sleep(1);
    }
    if (stopped) {
        return;
    }

    path = state_path("bluetooth/power");
    saved = read_state(path);
    if (strcmp(saved, "true") == 0 || strcmp(saved, "false") == 0) {
        bt_set_powered(adapter, saved);
    } else if (bt_powered(adapter, current, sizeof(current))) {
        write_state(path, current);
    }
    free(saved);

    /* BlueZ can emit synthetic Powered changes while the adapter settles. */
    ignore_powered_until = time(NULL) + BT_SETTLE_SECONDS;

    if (monitor_start(bt_argv, &pid, &stream) < 0) {
        fputs("dms-companion: cannot start gdbus monitor\n", stderr);
        free(path);
        return;
    }
    if (monitor_start(sleep_argv, &sleep_pid, &sleep_stream) < 0) {
        fputs("dms-companion: cannot start logind monitor\n", stderr);
        monitor_stop(pid, stream);
        free(path);
        return;
    }

    while (!stopped && (stream || sleep_stream)) {
        fd_set fds;
        int maxfd = -1;
        int ready;

        FD_ZERO(&fds);
        if (stream) {
            int fd = fileno(stream);
            if (fd >= 0) {
                FD_SET(fd, &fds);
                if (fd > maxfd) {
                    maxfd = fd;
                }
            }
        }
        if (sleep_stream) {
            int fd = fileno(sleep_stream);
            if (fd >= 0) {
                FD_SET(fd, &fds);
                if (fd > maxfd) {
                    maxfd = fd;
                }
            }
        }
        if (maxfd < 0) {
            break;
        }
        ready = select(maxfd + 1, &fds, NULL, NULL, NULL);
        if (ready < 0) {
            if (errno == EINTR) {
                continue;
            }
            break;
        }

        if (sleep_stream && FD_ISSET(fileno(sleep_stream), &fds)) {
            bool sleep_signal = false;

            while (!stopped && fgets(line, sizeof(line), sleep_stream)) {
                if (strstr(line, "PrepareForSleep true")) {
                    sleeping = true;
                    restore_pending = false;
                    ignore_powered_until = time(NULL) + BT_SETTLE_SECONDS;
                    sleep_signal = false;
                } else if (strstr(line, "PrepareForSleep false")) {
                    sleeping = false;
                    restore_pending = true;
                    ignore_powered_until = time(NULL) + BT_SETTLE_SECONDS;
                    sleep_signal = false;
                } else if (strstr(line, "PrepareForSleep")) {
                    sleep_signal = true;
                } else if (sleep_signal && strstr(line, "boolean true")) {
                    sleeping = true;
                    restore_pending = false;
                    ignore_powered_until = time(NULL) + BT_SETTLE_SECONDS;
                    sleep_signal = false;
                } else if (sleep_signal && strstr(line, "boolean false")) {
                    sleeping = false;
                    restore_pending = true;
                    ignore_powered_until = time(NULL) + BT_SETTLE_SECONDS;
                    sleep_signal = false;
                }
            }
            if (feof(sleep_stream)) {
                monitor_stop(sleep_pid, sleep_stream);
                sleep_stream = NULL;
                sleep_pid = -1;
            }
        }

        if (stream && FD_ISSET(fileno(stream), &fds)) {
            while (!stopped && fgets(line, sizeof(line), stream)) {
                if ((strstr(line, "InterfacesAdded") || strstr(line, "InterfacesRemoved")) &&
                    strstr(line, adapter)) {
                    ignore_powered_until = time(NULL) + BT_SETTLE_SECONDS;
                    if (strstr(line, "InterfacesAdded")) {
                        restore_pending = true;
                    }
                    continue;
                }
                if (sleeping || restore_pending || time(NULL) < ignore_powered_until) {
                    continue;
                }
                if (!strstr(line, "Powered")) {
                    continue;
                }
                if (bt_adapter(adapter, sizeof(adapter)) &&
                    bt_powered(adapter, current, sizeof(current))) {
                    write_state(path, current);
                }
            }
            if (feof(stream)) {
                monitor_stop(pid, stream);
                stream = NULL;
                pid = -1;
            }
        }

        if (restore_pending && !sleeping) {
            ignore_powered_until = time(NULL) + BT_SETTLE_SECONDS;
            bt_apply_saved_path(path);
            restore_pending = false;
        }
    }

    if (sleep_stream) {
        monitor_stop(sleep_pid, sleep_stream);
    }
    if (stream) {
        monitor_stop(pid, stream);
    }
    free(path);
}

static int panel_read(DmsPanelConfig *config)
{
    char *path = config_path("dms-companion/panel.conf");
    char *text = read_state(path);
    bool valid = dms_parse_panel_config(text, config);

    if (!valid) {
        fprintf(stderr, "dms-companion: invalid panel config: %s\n", path);
    }
    free(text);
    free(path);
    return valid ? 0 : 1;
}

static int panel_write(const DmsPanelConfig *config)
{
    char content[512];

    snprintf(content, sizeof(content),
             "[panel]\nautohide=%s\nfullscreen_only=%s\nreveal_delay=%d\nselector=%s\nvalue=%s",
             config->autohide ? "true" : "false",
             config->fullscreen_only ? "true" : "false", config->reveal_delay,
             config->selector, config->value);
    if (!write_state(config_path("dms-companion/panel.conf"), content)) {
        fputs("dms-companion: cannot write panel config\n", stderr);
        return 1;
    }
    return 0;
}

static int panel_ipc(const char *function, const DmsPanelConfig *config, Buffer *output)
{
    const char *argv[] = {"dms", "ipc", "call", "bar", function, config->selector,
                          config->value, NULL};

    return run_command(argv, NULL, output, NULL);
}

static int panel_print_status(const DmsPanelConfig *config)
{
    char value[256] = "";
    Buffer output = {0};
    int status = 0;

    printf("panel.autohide=%s\n", config->autohide ? "true" : "false");
    printf("panel.fullscreen_only=%s\n", config->fullscreen_only ? "true" : "false");
    printf("panel.reveal_delay=%d\n", config->reveal_delay);
    printf("panel.selector=%s\n", config->selector);
    printf("panel.value=%s\n", config->value);

    if (panel_ipc("status", config, &output) != 0) {
        puts("dms.bar=unavailable");
    } else {
        dms_parse_value(output.data, value, sizeof(value));
        printf("dms.bar=%s\n", *value ? value : "unknown");
    }
    buffer_free(&output);
    return status;
}

static int panel_patch_settings(const DmsPanelConfig *config)
{
    static const char script[] =
        "[ -f \"$1\" ] || exit 1\n"
        "tmp=$(mktemp \"$(dirname \"$1\")/.settings.XXXXXX\") || exit 1\n"
        "cp -p \"$1\" \"$1.bak\" 2>/dev/null || true\n"
        "if jq --arg selector \"$2\" --arg value \"$3\" --argjson delay \"$4\" "
        "--argjson autohide \"$5\" --argjson fullscreen \"$6\" '\n"
        "  if $selector == \"index\" then\n"
        "    .barConfigs |= (if .[($value|tonumber)] != null then "
        ".[($value|tonumber)].autoHide = $autohide | "
        ".[($value|tonumber)].autoHideDelay = $delay | "
        ".[($value|tonumber)].hideOnFullscreen = $fullscreen else . end)\n"
        "  else\n"
        "    .barConfigs |= map(if .[$selector] == $value then "
        ".autoHide = $autohide | .autoHideDelay = $delay | "
        ".hideOnFullscreen = $fullscreen else . end)\n"
        "  end\n"
        "' \"$1\" > \"$tmp\"; then\n"
        "  mv \"$tmp\" \"$1\"\n"
        "else\n"
        "  rm -f \"$tmp\"\n"
        "  exit 1\n"
        "fi\n";
    char *path = config_path("dms/settings.json");
    char delay[16];
    char autohide[8];
    char fullscreen[8];
    Buffer error = {0};
    const char *argv[] = {"sh",  "-c",   script,   "sh",     path,
                          config->selector, config->value, delay, autohide, fullscreen,
                          NULL};
    int status;
    bool auto_hide = config->autohide && !config->fullscreen_only;

    if (access(path, F_OK) != 0) {
        free(path);
        return 1;
    }
    snprintf(delay, sizeof(delay), "%d", config->reveal_delay);
    snprintf(autohide, sizeof(autohide), "%s", auto_hide ? "true" : "false");
    snprintf(fullscreen, sizeof(fullscreen), "%s",
             auto_hide || config->fullscreen_only ? "true" : "false");
    status = run_command(argv, NULL, NULL, &error);
    if (status != 0 && error.data && *error.data) {
        fprintf(stderr, "dms-companion: cannot patch DMS settings: %s", error.data);
    }
    buffer_free(&error);
    free(path);
    return status;
}

static int panel_apply(const DmsPanelConfig *config)
{
    Buffer output = {0};
    char value[256] = "";
    int status;

    if (panel_patch_settings(config) == 0) {
        puts("panel config applied to DMS settings");
        return 0;
    }

    status = panel_ipc(config->autohide && !config->fullscreen_only
                           ? "autoHide" : "manualHide", config, &output);
    if (status != 0) {
        fprintf(stderr, "dms-companion: DMS bar IPC unavailable; config saved but not applied\n");
    } else {
        dms_parse_value(output.data, value, sizeof(value));
        if (*value) {
            puts(value);
        }
    }
    buffer_free(&output);
    return status == 0 ? 0 : 1;
}

static int panel_command(int argc, char **argv)
{
    DmsPanelConfig config;
    int status;

    if (panel_read(&config) != 0) {
        return 1;
    }
    if (argc == 3 && strcmp(argv[2], "status") == 0) {
        return panel_print_status(&config);
    }
    if (argc == 3 && strcmp(argv[2], "reload") == 0) {
        return panel_apply(&config);
    }
    if (argc == 3 && (strcmp(argv[2], "enable") == 0 ||
                      strcmp(argv[2], "disable") == 0 ||
                      strcmp(argv[2], "fullscreen") == 0)) {
        config.fullscreen_only = strcmp(argv[2], "fullscreen") == 0;
        config.autohide = strcmp(argv[2], "enable") == 0;
        status = panel_write(&config);
        if (status == 0) {
            status = panel_apply(&config);
        }
        return status;
    }
    if (argc == 4 && strcmp(argv[2], "delay") == 0) {
        DmsPanelConfig next;
        char text[512];

        snprintf(text, sizeof(text),
                 "[panel]\nautohide=%s\nfullscreen_only=%s\nreveal_delay=%s\nselector=%s\nvalue=%s",
                 config.autohide ? "true" : "false",
                 config.fullscreen_only ? "true" : "false", argv[3], config.selector,
                 config.value);
        if (!dms_parse_panel_config(text, &next)) {
            fprintf(stderr, "dms-companion: reveal_delay must be 0-5000 ms\n");
            return 2;
        }
        status = panel_write(&next);
        if (status == 0) {
            status = panel_apply(&next);
        }
        return status;
    }
    if (argc == 5 && strcmp(argv[2], "target") == 0) {
        DmsPanelConfig next;
        char text[512];

        snprintf(text, sizeof(text),
                 "[panel]\nautohide=%s\nfullscreen_only=%s\nreveal_delay=%d\nselector=%s\nvalue=%s",
                 config.autohide ? "true" : "false",
                 config.fullscreen_only ? "true" : "false", config.reveal_delay,
                 argv[3], argv[4]);
        if (!dms_parse_panel_config(text, &next)) {
            fprintf(stderr, "dms-companion: selector must be id|name|index and value a token\n");
            return 2;
        }
        status = panel_write(&next);
        if (status == 0) {
            status = panel_apply(&next);
        }
        return status;
    }
    usage(stderr);
    return 2;
}

static void usage(FILE *stream)
{
    fputs("dms-companion - desktop glue for Niri, DMS, Flatpak, LibreOffice and Bluetooth\n"
          "\n"
          "Usage:\n"
          "  dms-companion <command> <action>\n"
          "  dms-companion --help\n"
          "\n"
          "Commands:\n"
          "  workspace next            Focus next workspace on the focused output\n"
          "  workspace prev            Focus previous workspace on the focused output\n"
          "\n"
          "  flatpak-icons apply       Apply the current DMS icon theme to Flatpak apps\n"
          "  flatpak-icons daemon      Watch DMS mode and sync Flatpak icons\n"
          "\n"
          "  papirus-icons apply       Rebuild Papirus folder themes from the DMS palette\n"
          "  papirus-icons daemon      Watch the DMS palette and rebuild Papirus themes\n"
          "\n"
          "  libreoffice-icons list    Print installed LibreOffice icon styles\n"
          "  libreoffice-icons apply   Apply configured icons and DMS appearance\n"
          "  libreoffice-icons daemon  Watch DMS mode and reapply LibreOffice theme\n"
          "\n"
          "  bluetooth apply-saved     Restore newest saved adapter power\n"
          "  bluetooth toggle          Toggle adapter power and save the result\n"
          "  bluetooth daemon          Watch adapter power and save user toggles\n"
          "  bluetooth root-fix        One-time root fix for rfkill and AutoEnable\n"
          "\n"
          "  kitty apply               Refresh kitty.conf so DMS colors reload\n"
          "  kitty daemon              Watch DMS colors and refresh kitty.conf\n"
          "\n"
          "  kvantum apply             Select the Kvantum theme for the DMS mode\n"
          "  kvantum daemon            Watch DMS colors and switch Kvantum theme\n"
          "\n"
          "  panel status              Print panel config and DMS bar status\n"
          "  panel reload              Re-apply saved panel config to DMS bar IPC\n"
          "  panel enable              Autohide in every condition and apply it to DMS\n"
          "  panel disable             Disable panel autohide and apply it to DMS\n"
          "  panel fullscreen          Autohide only on fullscreen and apply it to DMS\n"
          "  panel delay <ms>          Set reveal delay (0-5000 ms)\n"
          "  panel target <sel> <val>  Choose DMS bar by id, name, or index\n"
          "\n"
          "Files:\n"
          "  Config: ~/.config/dms-companion/libreoffice-icons.conf\n"
          "  Config: ~/.config/dms-companion/panel.conf\n"
          "  State:  $XDG_STATE_HOME/dms-papirus-icons\n"
          "  State:  $XDG_STATE_HOME/bluetooth/power (~/.local/state/bluetooth/power)\n"
          "  Watches: ~/.config/kitty/dank-theme.conf -> kitty.conf\n"
          "  Watches: ~/.local/share/color-schemes/DankMatugen{Light,Dark}.colors\n"
          "           fallback: ~/.local/share/color-schemes/DankMatugen.colors\n"
          "  Note: restart Kitty once after removing native auto themes\n"
          "\n"
          "See 'man dms-companion' for full documentation.\n",
          stream);
}

int main(int argc, char **argv)
{
    setvbuf(stdout, NULL, _IOLBF, 0);

    if (argc == 2 && strcmp(argv[1], "--help") == 0) {
        usage(stdout);
        return 0;
    }
    if (argc < 3) {
        usage(stderr);
        return 2;
    }

    signal(SIGPIPE, SIG_IGN);
    signal(SIGTERM, on_sigterm);

    if (strcmp(argv[1], "workspace") == 0) {
        return workspace_cycle(argv[2]);
    }
    if (strcmp(argv[1], "flatpak-icons") == 0) {
        if (strcmp(argv[2], "apply") == 0) {
            sync_flatpak_icons(true);
            return 0;
        }
        if (strcmp(argv[2], "daemon") == 0) {
            watch_flatpak_icons();
            return 0;
        }
    }
    if (strcmp(argv[1], "papirus-icons") == 0) {
        if (strcmp(argv[2], "apply") == 0) {
            return papirus_apply(true, NULL);
        }
        if (strcmp(argv[2], "daemon") == 0) {
            watch_papirus_icons();
            return 0;
        }
    }
    if (strcmp(argv[1], "libreoffice-icons") == 0) {
        if (strcmp(argv[2], "apply") == 0) {
            return sync_libreoffice_icons(true, true) ? 0 : 1;
        }
        if (strcmp(argv[2], "list") == 0) {
            char **styles;
            size_t count = 0;

            styles = libreoffice_styles(&count);
            for (size_t i = 0; i < count; i++) {
                puts(styles[i]);
                free(styles[i]);
            }
            free(styles);
            return 0;
        }
        if (strcmp(argv[2], "daemon") == 0) {
            watch_libreoffice_icons();
            return 0;
        }
    }
    if (strcmp(argv[1], "bluetooth") == 0) {
        if (strcmp(argv[2], "apply-saved") == 0) {
            return bluetooth_apply_saved();
        }
        if (strcmp(argv[2], "toggle") == 0) {
            return bluetooth_toggle();
        }
        if (strcmp(argv[2], "root-fix") == 0) {
            return bluetooth_root_fix();
        }
        if (strcmp(argv[2], "daemon") == 0) {
            watch_bluetooth();
            return 0;
        }
    }
    if (strcmp(argv[1], "kitty") == 0) {
        if (strcmp(argv[2], "apply") == 0) {
            return kitty_apply();
        }
        if (strcmp(argv[2], "daemon") == 0) {
            watch_kitty();
            return 0;
        }
    }
    if (strcmp(argv[1], "kvantum") == 0) {
        if (strcmp(argv[2], "apply") == 0) {
            return kvantum_apply();
        }
        if (strcmp(argv[2], "daemon") == 0) {
            watch_kvantum();
            return 0;
        }
    }
    if (strcmp(argv[1], "panel") == 0) {
        return panel_command(argc, argv);
    }
    usage(stderr);
    return 2;
}
