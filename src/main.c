#define _XOPEN_SOURCE 700

#include "core.h"

#include <ctype.h>
#include <dirent.h>
#include <errno.h>
#include <fcntl.h>
#include <limits.h>
#include <math.h>
#include <pwd.h>
#include <signal.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/select.h>
#include <sys/socket.h>
#include <sys/stat.h>
#include <sys/types.h>
#include <sys/un.h>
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

static void buffer_putc(Buffer *buf, char ch)
{
    buffer_append(buf, &ch, 1);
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

static char *cache_path(const char *name)
{
    const char *root = getenv("XDG_CACHE_HOME");
    Buffer path = {0};

    if (root && *root) {
        buffer_puts(&path, root);
    } else {
        const char *home = getenv("HOME");
        buffer_puts(&path, home && *home ? home : ".");
        buffer_puts(&path, "/.cache");
    }
    buffer_puts(&path, "/");
    buffer_puts(&path, name);
    return buffer_take(&path);
}

static char *find_on_path(const char *name)
{
    const char *env = getenv("PATH");
    const char *cursor = env && *env ? env : "/usr/local/bin:/usr/bin:/bin";
    Buffer candidate = {0};

    while (cursor && *cursor) {
        const char *end = strchr(cursor, ':');
        size_t len = end ? (size_t)(end - cursor) : strlen(cursor);

        if (len > 0 && len < PATH_MAX) {
            buffer_free(&candidate);
            buffer_append(&candidate, cursor, len);
            buffer_putc(&candidate, '/');
            buffer_puts(&candidate, name);
            if (access(candidate.data, X_OK) == 0) {
                return buffer_take(&candidate);
            }
        }
        cursor = end ? end + 1 : NULL;
    }
    buffer_free(&candidate);
    return NULL;
}

static char *greeter_json_string(const char *json, const char *key)
{
    Buffer needle = {0};
    const char *hit;
    const char *cursor;
    const char *end;
    char *out;

    buffer_putc(&needle, '"');
    buffer_puts(&needle, key);
    buffer_puts(&needle, "\"");
    hit = strstr(json, needle.data);
    buffer_free(&needle);
    if (!hit) {
        return NULL;
    }
    cursor = hit + strlen(key) + 2;
    cursor = strchr(cursor, ':');
    if (!cursor) {
        return NULL;
    }
    cursor++;
    while (*cursor == ' ' || *cursor == '\t') {
        cursor++;
    }
    if (*cursor != '"') {
        return NULL;
    }
    cursor++;
    end = strchr(cursor, '"');
    if (!end || end == cursor) {
        return NULL;
    }
    out = xmalloc((size_t)(end - cursor) + 1);
    memcpy(out, cursor, (size_t)(end - cursor));
    out[end - cursor] = '\0';
    return out;
}

static char *greeter_expand_home(const char *path)
{
    const char *home = getenv("HOME");
    Buffer out = {0};
    char *copy;

    if (path[0] == '~' && path[1] == '/' && home && *home) {
        buffer_puts(&out, home);
        buffer_puts(&out, path + 1);
        return buffer_take(&out);
    }
    copy = xmalloc(strlen(path) + 1);
    strcpy(copy, path);
    return copy;
}

static void greeter_key_path(Buffer *key, const char *path)
{
    struct stat st;
    char stamp[96];

    if (!path || lstat(path, &st) != 0) {
        buffer_puts(key, "-|" );
        return;
    }
    snprintf(stamp, sizeof(stamp), "%lld:%lld:%llu:%lld|",
             (long long)st.st_mtime, (long long)st.st_ctime,
             (unsigned long long)st.st_ino, (long long)st.st_size);
    buffer_puts(key, stamp);
}

static void greeter_key_dir(Buffer *key, const char *path)
{
    DIR *dir = opendir(path);
    struct stat st;
    struct dirent *entry;
    long count = 0;
    long newest = 0;
    char stamp[64];
    char child[PATH_MAX];

    if (!dir) {
        buffer_puts(key, "d-|");
        return;
    }
    if (stat(path, &st) == 0) {
        newest = (long)st.st_mtime;
    }
    while ((entry = readdir(dir)) != NULL) {
        if (entry->d_name[0] == '.') {
            continue;
        }
        if (snprintf(child, sizeof(child), "%s/%s", path, entry->d_name) >=
            (int)sizeof(child)) {
            continue;
        }
        if (stat(child, &st) == 0) {
            count++;
            if ((long)st.st_mtime > newest) {
                newest = (long)st.st_mtime;
            }
        }
    }
    closedir(dir);
    snprintf(stamp, sizeof(stamp), "d%ld:%ld|", count, newest);
    buffer_puts(key, stamp);
}

static char *greeter_state_key(void)
{
    Buffer key = {0};
    char *settings = config_path("dms/settings.json");
    char *session = state_path("dms/session.json");
    char *colors_state = state_path("dms/dms-colors.json");
    char *colors_cache = cache_path("dms-colors.json");
    char *video = cache_path("dms/video-wallpaper");
    char *face = home_path(".face");
    char *face_icon = home_path(".face.icon");
    char *custom = NULL;
    char *icon = NULL;
    char *text;
    struct passwd *pw = getpwuid(getuid());
    char *paths[10];
    size_t count = 0;

    text = read_state(settings);
    custom = greeter_json_string(text, "customThemeFile");
    free(text);
    if (custom) {
        char *expanded = greeter_expand_home(custom);
        free(custom);
        custom = expanded;
    }
    if (pw && pw->pw_name) {
        Buffer icon_path = {0};
        buffer_puts(&icon_path, "/var/lib/AccountsService/icons/");
        buffer_puts(&icon_path, pw->pw_name);
        icon = buffer_take(&icon_path);
    }

    paths[count++] = settings;
    paths[count++] = session;
    paths[count++] = colors_state;
    paths[count++] = colors_cache;
    paths[count++] = custom;
    paths[count++] = face;
    paths[count++] = face_icon;
    paths[count++] = icon;

    buffer_puts(&key, "v1|");
    for (size_t i = 0; i < count; i++) {
        greeter_key_path(&key, paths[i]);
    }
    greeter_key_dir(&key, video);

    free(settings);
    free(session);
    free(colors_state);
    free(colors_cache);
    free(video);
    free(face);
    free(face_icon);
    free(custom);
    free(icon);
    return buffer_take(&key);
}

static int greeter_sync_profile(const char *binary)
{
    const char *argv[] = {binary, "sync", "--profile", NULL};
    Buffer out = {0};
    Buffer err = {0};
    int rc = run_command(argv, NULL, &out, &err);

    if (out.data && *out.data) {
        fputs(out.data, stdout);
    }
    if (rc != 0 && err.data && *err.data) {
        fputs(err.data, stderr);
    }
    buffer_free(&out);
    buffer_free(&err);
    return rc == 0 ? 0 : 1;
}

static void watch_greeter(void)
{
    char *binary = find_on_path("dms-greeter");
    char *last_key = NULL;

    while (!stopped) {
        char *key = binary ? greeter_state_key() : NULL;

        if (key && (!last_key || strcmp(last_key, key) != 0)) {
            free(last_key);
            last_key = key;
            key = NULL;
            greeter_sync_profile(binary);
        } else {
            free(key);
        }
        if (!binary) {
            binary = find_on_path("dms-greeter");
        }
        sleep(2);
    }
    free(binary);
    free(last_key);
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

    return value && *value ? value : "-DMS";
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

static char *papirus_base_name(void)
{
    Buffer name = {0};

    buffer_puts(&name, "Papirus");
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
    buffer_puts(&key, "v3|");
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

static bool papirus_folder_icon(const char *name);
static char *papirus_teal_name(const char *base);

static bool papirus_places_escaped(const char *target_dir, int size)
{
    char relative[64];
    char *size_dir;
    char *places;
    struct stat st;
    bool escaped = false;

    snprintf(relative, sizeof(relative), "%dx%d", size, size);
    size_dir = path_join(target_dir, relative);
    if (lstat(size_dir, &st) == 0 && S_ISLNK(st.st_mode)) {
        escaped = true;
    } else {
        places = path_join(size_dir, "places");
        if (lstat(places, &st) == 0 && S_ISLNK(st.st_mode)) {
            escaped = true;
        }
        free(places);
    }
    free(size_dir);
    return escaped;
}

static int papirus_generate_folders(const char *source_places,
                                    const char *target_dir,
                                    const char *hex_body, const char *hex_edge,
                                    const char *hex_glyph)
{
    DIR *dir = opendir(source_places);
    struct dirent *entry;
    int status = 0;

    if (!dir) {
        return 0;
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

            if (papirus_places_escaped(target_dir, papirus_sizes[i])) {
                continue;
            }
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
    return status;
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

static double papirus_rgb_hue(unsigned int rgb, double *sat, double *lum)
{
    double r = ((rgb >> 16) & 0xffu) / 255.0;
    double g = ((rgb >> 8) & 0xffu) / 255.0;
    double b = (rgb & 0xffu) / 255.0;
    double max = r > g ? (r > b ? r : b) : (g > b ? g : b);
    double min = r < g ? (r < b ? r : b) : (g < b ? g : b);
    double h = 0.0;
    double l = (max + min) / 2.0;
    double s = 0.0;

    if (max != min) {
        double d = max - min;
        s = l > 0.5 ? d / (2.0 - max - min) : d / (max + min);
        if (max == r) {
            h = (g - b) / d + (g < b ? 6.0 : 0.0);
        } else if (max == g) {
            h = (b - r) / d + 2.0;
        } else {
            h = (r - g) / d + 4.0;
        }
        h *= 60.0;
    }
    if (sat) {
        *sat = s;
    }
    if (lum) {
        *lum = l;
    }
    return h;
}

#define PAPIRUS_RECOLOR_MAX 512

typedef struct {
    char from[12];
    char to[12];
} PapirusRecolor;

static size_t papirus_hex_len(const char *hash)
{
    size_t i = 1;

    while (isxdigit((unsigned char)hash[i])) {
        i++;
    }
    return i - 1;
}

/* Chromatic colors are blended toward the DMS accent so icons visibly
 * follow the theme even when the accent hue is close to Papirus' own
 * teal signature (a pure hue rotation would be a no-op there). Neutrals
 * are left untouched. */
#define PAPIRUS_ACCENT_BLEND 0.35

static const char *papirus_recolor_lookup(PapirusRecolor *map, size_t count,
                                          const char *hex, char out[12],
                                          unsigned int accent, bool *added)
{
    size_t i;

    *added = false;
    for (i = 0; i < count; i++) {
        if (strcmp(map[i].from, hex) == 0) {
            memcpy(out, map[i].to, 12);
            return out;
        }
    }
    if (count >= PAPIRUS_RECOLOR_MAX) {
        return hex;
    }
    {
        unsigned int rgb = 0;
        unsigned int alpha = 0;
        size_t digits = strlen(hex) - 1;
        char *end = NULL;
        double s;
        double l;
        unsigned int shifted;

        if (digits == 6 || digits == 8) {
            rgb = (unsigned int)strtoul(hex + 1, &end, 16);
        } else if (digits == 3) {
            unsigned int v = (unsigned int)strtoul(hex + 1, &end, 16);
            if (end && !*end && v <= 0xfffu) {
                rgb = ((v >> 8) & 0xfu) * 0x1100u |
                      ((v >> 4) & 0xfu) * 0x1100u |
                      (v & 0xfu) * 0x1100u;
            }
        }
        if (!end || *end || !rgb) {
            return hex;
        }
        if (digits == 8) {
            alpha = rgb & 0xffu;
            rgb >>= 8;
        }
        papirus_rgb_hue(rgb, &s, &l);
        if (s >= 0.08) {
            double r = ((rgb >> 16) & 0xffu) / 255.0;
            double g = ((rgb >> 8) & 0xffu) / 255.0;
            double b = (rgb & 0xffu) / 255.0;
            double ar = ((accent >> 16) & 0xffu) / 255.0;
            double ag = ((accent >> 8) & 0xffu) / 255.0;
            double ab = (accent & 0xffu) / 255.0;
            double keep = 1.0 - PAPIRUS_ACCENT_BLEND;

            r = r * keep + ar * PAPIRUS_ACCENT_BLEND;
            g = g * keep + ag * PAPIRUS_ACCENT_BLEND;
            b = b * keep + ab * PAPIRUS_ACCENT_BLEND;
            shifted = ((unsigned int)(r * 255.0 + 0.5) << 16) |
                      ((unsigned int)(g * 255.0 + 0.5) << 8) |
                      (unsigned int)(b * 255.0 + 0.5);
        } else {
            shifted = rgb;
        }
        if (digits == 8) {
            snprintf(out, 12, "#%06x%02x", shifted, alpha);
        } else {
            snprintf(out, 12, "#%06x", shifted);
        }
        snprintf(map[count].from, sizeof(map[count].from), "%s", hex);
        memcpy(map[count].to, out, 12);
        *added = true;
        return out;
    }
}

static char *papirus_recolor_svg(const char *text, unsigned int accent)
{
    PapirusRecolor map[PAPIRUS_RECOLOR_MAX];
    size_t map_count = 0;
    Buffer out = {0};
    const char *cursor = text;
    const char *hash;

    while ((hash = strchr(cursor, '#')) != NULL) {
        size_t digits = papirus_hex_len(hash);
        size_t hex_len = digits + 1;
        char hex[12];
        char mapped[12];
        const char *repl;
        bool added = false;

        buffer_append(&out, cursor, (size_t)(hash - cursor));
        if (digits != 3 && digits != 6 && digits != 8) {
            buffer_putc(&out, '#');
            cursor = hash + 1;
            continue;
        }
        if (hex_len >= sizeof(hex)) {
            buffer_putc(&out, '#');
            cursor = hash + 1;
            continue;
        }
        memcpy(hex, hash, hex_len);
        hex[hex_len] = '\0';
        repl = papirus_recolor_lookup(map, map_count, hex, mapped, accent,
                                      &added);
        buffer_puts(&out, repl);
        if (added) {
            map_count++;
        }
        cursor = hash + hex_len;
    }
    buffer_puts(&out, cursor);
    return buffer_take(&out);
}

/* UI-semantic contexts must keep their original colors: symbolic icons are
 * tinted by the toolkit, and panel/status/emotes/emblems carry meaning
 * (red = error, green = ok) that hue rotation would destroy. */
static bool papirus_neutral_context(const char *rel)
{
    static const char *const contexts[] = {
        "/symbolic/", "/panel/", "/status/", "/emotes/", "/emblems/",
    };
    size_t i;

    for (i = 0; i < sizeof(contexts) / sizeof(contexts[0]); i++) {
        if (strstr(rel, contexts[i]) != NULL) {
            return true;
        }
    }
    return false;
}

typedef struct {
    const char *src_theme;
    const char *dst_theme;
    const char *base_src;
    const char *base_dst;
    unsigned int accent;
    bool expand_dirs;
    bool materialize_places;
    bool deep;
} PapirusCtx;

static bool papirus_within(const char *root, const char *path)
{
    size_t len = strlen(root);

    return strncmp(path, root, len) == 0 && path[len] == '/';
}

static char *papirus_normalize(const char *path)
{
    Buffer out = {0};
    const char *p = path;

    buffer_putc(&out, '/');
    while (*p) {
        const char *start;
        size_t len;

        while (*p == '/') {
            p++;
        }
        start = p;
        while (*p && *p != '/') {
            p++;
        }
        len = (size_t)(p - start);
        if (!len) {
            break;
        }
        if (len == 1 && start[0] == '.') {
            continue;
        }
        if (len == 2 && start[0] == '.' && start[1] == '.') {
            if (out.data && out.len > 1) {
                char *slash = strrchr(out.data, '/');
                out.len = slash ? (size_t)(slash - out.data) : 1;
                if (!out.len) {
                    out.len = 1;
                }
                out.data[out.len] = '\0';
            }
            continue;
        }
        if (out.len > 1) {
            buffer_putc(&out, '/');
        }
        buffer_append(&out, start, len);
    }
    return buffer_take(&out);
}

static int papirus_split(const char *path, const char **parts,
                         size_t *lens, int max)
{
    int n = 0;
    const char *p = path;

    while (*p == '/') {
        p++;
    }
    while (*p && n < max) {
        parts[n] = p;
        lens[n] = strcspn(p, "/");
        p += lens[n];
        while (*p == '/') {
            p++;
        }
        n++;
    }
    return n;
}

static char *papirus_relative(const char *from_dir, const char *to_abs)
{
    const char *fp[64];
    const char *tp[64];
    size_t fl[64];
    size_t tl[64];
    int nf = papirus_split(from_dir, fp, fl, 64);
    int nt = papirus_split(to_abs, tp, tl, 64);
    int common = 0;
    Buffer out = {0};

    while (common < nf && common < nt && fl[common] == tl[common] &&
           memcmp(fp[common], tp[common], fl[common]) == 0) {
        common++;
    }
    for (int i = common; i < nf; i++) {
        buffer_puts(&out, "../");
    }
    for (int i = common; i < nt; i++) {
        if (out.len && out.data[out.len - 1] != '/') {
            buffer_putc(&out, '/');
        }
        buffer_append(&out, tp[i], tl[i]);
    }
    if (!out.len) {
        buffer_puts(&out, ".");
    }
    return buffer_take(&out);
}

static int papirus_recolor_tree(const char *source, const char *target,
                                const char *rel, const PapirusCtx *ctx);

static int papirus_expand_link(const char *resolved, const char *dst_dir,
                               const char *rel, const PapirusCtx *ctx)
{
    DIR *dir = opendir(resolved);
    struct dirent *entry;
    const char *inside = resolved + strlen(ctx->base_src);
    char *base_inside_dst;
    int status = 0;

    if (*inside == '/') {
        inside++;
    }
    base_inside_dst = path_join(ctx->base_dst, inside);
    mkdir_p(dst_dir);
    if (!dir) {
        free(base_inside_dst);
        return 0;
    }
    while ((entry = readdir(dir)) != NULL) {
        char *entry_src;
        char *entry_dst;
        char *entry_base_dst;
        char *linktext;

        if (strcmp(entry->d_name, ".") == 0 ||
            strcmp(entry->d_name, "..") == 0) {
            continue;
        }
        entry_dst = path_join(dst_dir, entry->d_name);
        if (ctx->materialize_places && strcmp(entry->d_name, "places") == 0) {
            char child_rel[PATH_MAX];
            PapirusCtx sub = *ctx;

            snprintf(child_rel, sizeof(child_rel), "%s/places", rel);
            sub.deep = true;
            entry_src = path_join(resolved, entry->d_name);
            status |= papirus_recolor_tree(entry_src, entry_dst, child_rel,
                                           &sub);
            free(entry_src);
        } else {
            entry_base_dst = path_join(base_inside_dst, entry->d_name);
            linktext = papirus_relative(dst_dir, entry_base_dst);
            unlink(entry_dst);
            if (symlink(linktext, entry_dst) != 0) {
                fprintf(stderr, "dms-companion: cannot link %s: %s\n",
                        entry_dst, strerror(errno));
                status = -1;
            }
            free(linktext);
            free(entry_base_dst);
        }
        free(entry_dst);
    }
    closedir(dir);
    free(base_inside_dst);
    return status;
}

static int papirus_copy_link(const char *src_link, const char *dst_link,
                             const char *src_parent, const char *dst_parent,
                             const char *rel, const PapirusCtx *ctx)
{
    char raw[PATH_MAX];
    ssize_t len = readlink(src_link, raw, sizeof(raw) - 1);
    const char *use = raw;
    char *resolved = NULL;
    char *rel_link = NULL;
    int status = 0;
    struct stat st;

    if (len <= 0) {
        return 0;
    }
    raw[len] = '\0';
    if (raw[0] == '/') {
        resolved = papirus_normalize(raw);
    } else {
        Buffer joined = {0};

        buffer_puts(&joined, src_parent);
        buffer_putc(&joined, '/');
        buffer_puts(&joined, raw);
        resolved = papirus_normalize(joined.data ? joined.data : "/");
        buffer_free(&joined);
    }
    if (papirus_within(ctx->base_src, resolved) &&
        !papirus_within(ctx->src_theme, resolved) &&
        stat(resolved, &st) == 0) {
        if (S_ISDIR(st.st_mode)) {
            const char *base_name = strrchr(resolved, '/');

            base_name = base_name ? base_name + 1 : resolved;
            if (ctx->materialize_places && strcmp(base_name, "places") == 0) {
                PapirusCtx sub = *ctx;

                sub.deep = true;
                status = papirus_recolor_tree(resolved, dst_link, rel, &sub);
                free(resolved);
                return status;
            }
            if (ctx->expand_dirs) {
                status = papirus_expand_link(resolved, dst_link, rel, ctx);
                free(resolved);
                return status;
            }
        }
        {
            const char *inside = resolved + strlen(ctx->base_src);
            char *new_abs;

            if (*inside == '/') {
                inside++;
            }
            new_abs = path_join(ctx->base_dst, inside);
            rel_link = papirus_relative(dst_parent, new_abs);
            free(new_abs);
            use = rel_link;
        }
    }
    mkdir_p(dst_parent);
    unlink(dst_link);
    if (symlink(use, dst_link) != 0) {
        fprintf(stderr, "dms-companion: cannot link %s: %s\n", dst_link,
                strerror(errno));
        status = -1;
    }
    free(resolved);
    free(rel_link);
    return status;
}

static int papirus_recolor_tree(const char *source, const char *target,
                                const char *rel, const PapirusCtx *ctx)
{
    DIR *dir = opendir(source);
    struct dirent *entry;
    int status = 0;

    if (!dir) {
        return 0;
    }
    mkdir_p(target);
    while ((entry = readdir(dir)) != NULL) {
        char child_rel[PATH_MAX];
        char *child_source;
        char *child_target;
        struct stat st;

        if (strcmp(entry->d_name, ".") == 0 ||
            strcmp(entry->d_name, "..") == 0) {
            continue;
        }
        if (rel[0]) {
            snprintf(child_rel, sizeof(child_rel), "%s/%s", rel, entry->d_name);
        } else {
            snprintf(child_rel, sizeof(child_rel), "%s", entry->d_name);
        }
        child_source = path_join(source, entry->d_name);
        if ((ctx->deep ? stat : lstat)(child_source, &st) != 0) {
            free(child_source);
            continue;
        }
        child_target = path_join(target, entry->d_name);
        if (S_ISDIR(st.st_mode)) {
            status |= papirus_recolor_tree(child_source, child_target,
                                           child_rel, ctx);
        } else if (!ctx->deep && S_ISLNK(st.st_mode)) {
            status |= papirus_copy_link(child_source, child_target,
                                        source, target, child_rel, ctx);
        } else if (S_ISREG(st.st_mode)) {
            size_t len = strlen(entry->d_name);
            if (len > 4 && strcmp(entry->d_name + len - 4, ".svg") == 0) {
                char *text = read_state(child_source);
                char *svg = papirus_neutral_context(child_rel)
                                ? strdup(*text ? text : "")
                                : papirus_recolor_svg(*text ? text : "",
                                                      ctx->accent);

                if (!write_text_atomic(child_target, svg)) {
                    fprintf(stderr, "dms-companion: cannot write %s\n",
                            child_target);
                    status = -1;
                }
                free(svg);
                free(text);
            }
        }
        free(child_target);
        free(child_source);
    }
    closedir(dir);
    return status;
}

static char *papirus_index_from_source(const char *source_index,
                                       const char *parent, const char *name)
{
    char *text = read_state(source_index);
    Buffer out = {0};
    char *cursor = text;
    bool name_done = false;
    bool inherits_done = false;

    if (!*text) {
        free(text);
        return NULL;
    }
    while (*cursor) {
        char *eol = strchr(cursor, '\n');
        size_t len = eol ? (size_t)(eol - cursor) : strlen(cursor);
        char line[512];

        if (len >= sizeof(line)) {
            len = sizeof(line) - 1;
        }
        memcpy(line, cursor, len);
        line[len] = '\0';
        if (!name_done && strncmp(line, "Name=", 5) == 0) {
            buffer_puts(&out, "Name=");
            buffer_puts(&out, name);
            buffer_putc(&out, '\n');
            name_done = true;
        } else if (!inherits_done && strncmp(line, "Inherits=", 9) == 0) {
            buffer_puts(&out, "Inherits=");
            buffer_puts(&out, parent);
            buffer_putc(&out, ',');
            buffer_puts(&out, line + 9);
            if (eol) {
                buffer_putc(&out, '\n');
            }
            inherits_done = true;
        } else {
            buffer_append(&out, cursor, len);
            if (eol) {
                buffer_putc(&out, '\n');
            }
        }
        if (!eol) {
            break;
        }
        cursor = eol + 1;
    }
    free(text);
    if (!name_done || !inherits_done) {
        buffer_free(&out);
        return NULL;
    }
    return buffer_take(&out);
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
    char *source_index;
    char *index = NULL;
    char *index_path = path_join(target_dir, "index.theme");
    DIR *dir;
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

    source_index = path_join(source_dir, "index.theme");
    index = papirus_index_from_source(source_index, parent, name);
    free(source_index);
    if (!index) {
        index = papirus_index_content(parent, name);
    }

    if (!write_text_atomic(index_path, index)) {
        fprintf(stderr, "dms-companion: cannot write %s\n", index_path);
        status = -1;
    }

    {
        unsigned int accent = palette.color[DMS_LO_ACCENT_COLOR];
        double sat = 0.0;
        double lum = 0.0;
        PapirusCtx ctx;
        char *base_src = path_join(source_root, "Papirus");
        char *base_name = papirus_base_name();
        char *base_dst = path_join(target_root, base_name);

        papirus_rgb_hue(accent, &sat, &lum);
        if (sat < 0.05) {
            accent = palette.color[DMS_LO_ACTIVE_COLOR];
        }
        ctx.src_theme = source_dir;
        ctx.dst_theme = target_dir;
        ctx.base_src = base_src;
        ctx.base_dst = base_dst;
        ctx.accent = accent;
        ctx.expand_dirs = mode == DMS_MODE_LIGHT;
        ctx.materialize_places = mode == DMS_MODE_LIGHT;
        ctx.deep = false;
        if (papirus_recolor_tree(source_dir, target_dir, "", &ctx) != 0) {
            status = -1;
        }
        free(base_src);
        free(base_name);
        free(base_dst);
    }

    closedir(dir);
    dir = NULL;
    if (papirus_generate_folders(source_places, target_dir, hex_body, hex_edge,
                                 hex_glyph) != 0) {
        status = -1;
    }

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

static int papirus_generate_base_theme(const char *source_root,
                                       const char *target_root,
                                       unsigned int accent)
{
    char *base_src = path_join(source_root, "Papirus");
    char *base_name = papirus_base_name();
    char *base_dst = path_join(target_root, base_name);
    char *index_src = path_join(base_src, "index.theme");
    char *index;
    char *index_path;
    PapirusCtx ctx;
    int status = 0;
    struct stat st;

    if (stat(base_src, &st) != 0 || !S_ISDIR(st.st_mode)) {
        free(base_src);
        free(base_name);
        free(base_dst);
        free(index_src);
        return 0;
    }
    index = papirus_index_from_source(index_src, "Papirus", base_name);
    free(index_src);
    if (!index) {
        index = papirus_index_content("Papirus", base_name);
    }
    index_path = path_join(base_dst, "index.theme");
    mkdir_p(base_dst);
    if (!write_text_atomic(index_path, index)) {
        fprintf(stderr, "dms-companion: cannot write %s\n", index_path);
        status = -1;
    }
    ctx.src_theme = base_src;
    ctx.dst_theme = base_dst;
    ctx.base_src = base_src;
    ctx.base_dst = base_dst;
    ctx.accent = accent;
    ctx.expand_dirs = false;
    ctx.materialize_places = false;
    ctx.deep = false;
    if (papirus_recolor_tree(base_src, base_dst, "", &ctx) != 0) {
        status = -1;
    }
    {
        DmsPalette palette;
        unsigned int body;
        unsigned int edge;
        unsigned int glyph;
        char hex_body[8];
        char hex_edge[8];
        char hex_glyph[8];
        char *places = path_join(base_src, "48x48/places");

        papirus_load_palette(DMS_MODE_DARK, &palette);
        dms_papirus_shades(&palette, &body, &edge, &glyph);
        papirus_hex(body, hex_body);
        papirus_hex(edge, hex_edge);
        papirus_hex(glyph, hex_glyph);
        if (papirus_generate_folders(places, base_dst, hex_body, hex_edge,
                                     hex_glyph) != 0) {
            status = -1;
        }
        free(places);
    }
    free(base_src);
    free(base_name);
    free(base_dst);
    free(index);
    free(index_path);
    return status;
}

static int papirus_generate_all(void)
{
    DmsMode modes[] = {DMS_MODE_DARK, DMS_MODE_LIGHT};
    char *source_root = papirus_source_root();
    char *target_root = papirus_target_root();
    bool any = false;
    int status = 0;

    {
        DmsPalette dark;
        unsigned int accent;
        double sat = 0.0;
        double lum = 0.0;

        papirus_load_palette(DMS_MODE_DARK, &dark);
        accent = dark.color[DMS_LO_ACCENT_COLOR];
        papirus_rgb_hue(accent, &sat, &lum);
        if (sat < 0.05) {
            accent = dark.color[DMS_LO_ACTIVE_COLOR];
        }
        if (papirus_generate_base_theme(source_root, target_root, accent) != 0) {
            status = 1;
        }
    }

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
    char *src_root = papirus_source_root();
    char *base_src = path_join(src_root, "Papirus");
    struct stat st;
    bool base_needed = stat(base_src, &st) == 0 && S_ISDIR(st.st_mode);
    bool ready = true;

    if (base_needed) {
        char *base_name = papirus_base_name();
        char *base_dir = path_join(root, base_name);
        char *base_index = path_join(base_dir, "index.theme");

        if (access(base_index, F_OK) != 0) {
            ready = false;
        }
        free(base_name);
        free(base_dir);
        free(base_index);
    }
    free(base_src);
    free(src_root);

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
    char legacy[64];
    bool matches = strcmp(theme, expected) == 0;

    if (!matches) {
        snprintf(legacy, sizeof(legacy), "%s-Gruvbox",
                 mode == DMS_MODE_LIGHT ? "Papirus-Light" : "Papirus-Dark");
        if (strcmp(theme, legacy) == 0) {
            const char *key = mode == DMS_MODE_LIGHT ? "iconThemeLight"
                                                   : "iconThemeDark";
            const char *argv[] = {"dms", "ipc", "call", "settings", "set",
                                  key, expected, NULL};

            if (run_command(argv, NULL, NULL, NULL) == 0) {
                printf("DMS %s -> %s\n", key, expected);
                matches = true;
            }
        }
    }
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

static int workspace_cycle_niri(const char *direction)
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
        list[count].name = NULL;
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

static bool process_running(const char *name)
{
    const char *argv[] = {"ps", "-eo", "comm=", NULL};
    Buffer output = {0};
    bool found = false;

    if (run_command(argv, NULL, &output, NULL) != 0 || !output.data) {
        buffer_free(&output);
        return false;
    }
    char *cursor = output.data;
    const size_t len = strlen(name);
    while (cursor && *cursor) {
        char *end = strpbrk(cursor, "\r\n");
        char *line;
        char *tail;
        if (end) {
            *end = '\0';
        }
        line = cursor;
        cursor = end ? end + 1 : NULL;
        while (*line == ' ' || *line == '\t') {
            line++;
        }
        tail = line + strlen(line);
        while (tail > line && (tail[-1] == ' ' || tail[-1] == '\t' ||
                               tail[-1] == '\r')) {
            *--tail = '\0';
        }
        if (strlen(line) == len && strcmp(line, name) == 0) {
            found = true;
            break;
        }
    }
    buffer_free(&output);
    return found;
}

typedef enum {
    DMS_COMP_NONE = 0,
    DMS_COMP_NIRI,
    DMS_COMP_HYPRLAND,
    DMS_COMP_SWAY,
    DMS_COMP_SCROLL,
    DMS_COMP_MIRACLE,
    DMS_COMP_MANGO
} DmsCompositor;

// Mirrors CompanionBridge::detectCompositor() in the GUI so the binds page
// and `dms-companion workspace` agree on which compositor is in use.
static DmsCompositor detect_compositor(void)
{
    if (getenv("NIRI_SOCKET")) {
        return DMS_COMP_NIRI;
    }
    // Miracle WM exports SWAYSOCK/I3SOCK for i3/sway compatibility, so its
    // own socket must be checked before the sway branch below.
    if (getenv("MIRACLESOCK")) {
        return DMS_COMP_MIRACLE;
    }
    if (getenv("MANGO_INSTANCE_SIGNATURE")) {
        return DMS_COMP_MANGO;
    }
    if (getenv("HYPRLAND_INSTANCE_SIGNATURE")) {
        return DMS_COMP_HYPRLAND;
    }
    if (getenv("SWAYSOCK") || getenv("I3SOCK")) {
        if (process_running("miracle-wm")) {
            return DMS_COMP_MIRACLE;
        }
        // Scroll is a sway fork sharing the sway IPC environment; the
        // compositor process name is the only reliable way to tell them
        // apart.
        return process_running("scroll") ? DMS_COMP_SCROLL : DMS_COMP_SWAY;
    }
    static const struct {
        const char *process;
        DmsCompositor comp;
    } kCompositors[] = {
        {"niri", DMS_COMP_NIRI},       {"Hyprland", DMS_COMP_HYPRLAND},
        {"hyprland", DMS_COMP_HYPRLAND}, {"sway", DMS_COMP_SWAY},
        {"scroll", DMS_COMP_SCROLL},   {"miracle-wm", DMS_COMP_MIRACLE},
        {"mango", DMS_COMP_MANGO},
    };
    const char *argv[] = {"ps", "-eo", "comm=", NULL};
    Buffer output = {0};
    DmsCompositor found = DMS_COMP_NONE;

    if (run_command(argv, NULL, &output, NULL) == 0 && output.data) {
        char *cursor = output.data;
        while (cursor && *cursor && found == DMS_COMP_NONE) {
            char *end = strpbrk(cursor, "\r\n");
            char *line;
            if (end) {
                *end = '\0';
            }
            line = cursor;
            cursor = end ? end + 1 : NULL;
            while (*line == ' ' || *line == '\t') {
                line++;
            }
            for (size_t i = 0; i < sizeof(kCompositors) / sizeof(kCompositors[0]); i++) {
                if (strcmp(line, kCompositors[i].process) == 0) {
                    found = kCompositors[i].comp;
                    break;
                }
            }
        }
    }
    buffer_free(&output);
    return found;
}

// Same wrap-around rule as dms_workspace_target(), but returns the position
// in the list so callers can reach name-based switch identifiers.
static int workspace_cycle_index(const Workspace *list, size_t count,
                                 const char *direction)
{
    size_t focused = count;

    if (!list || count < 2 || !direction) {
        return -1;
    }
    for (size_t i = 0; i < count; i++) {
        if (list[i].focused) {
            focused = i;
            break;
        }
    }
    if (focused == count) {
        return 0;
    }
    if (strcmp(direction, "next") == 0) {
        return focused == count - 1 ? 0 : (int)focused + 1;
    }
    if (strcmp(direction, "prev") == 0) {
        return focused == 0 ? (int)count - 1 : (int)focused - 1;
    }
    return -1;
}

// Parses jq rows of "<num>\t<name>\t<focused>" into Workspace entries; the
// name pointer aliases the (mutable) buffer and must outlive the dispatch.
static size_t parse_workspace_rows(char *data, Workspace *list, size_t capacity,
                                   const char *output)
{
    size_t count = 0;
    char *cursor = data;

    while (cursor && *cursor && count < capacity) {
        char *newline = strpbrk(cursor, "\r\n");
        char *line = cursor;
        char *tab1;
        char *tab2;
        if (newline) {
            *newline = '\0';
        }
        cursor = newline ? newline + 1 : NULL;
        tab1 = strchr(line, '\t');
        if (!tab1) {
            continue;
        }
        tab2 = strchr(tab1 + 1, '\t');
        if (!tab2) {
            continue;
        }
        *tab1 = '\0';
        *tab2 = '\0';
        list[count].idx = atoi(line);
        list[count].name = tab1 + 1;
        list[count].output = output;
        list[count].focused = strcmp(tab2 + 1, "true") == 0;
        count++;
    }
    return count;
}

static int workspace_cycle_hyprland(const char *direction)
{
    const char *mon_cmd[] = {"hyprctl", "-j", "monitors", NULL};
    const char *mon_filter[] = {"jq", "-r",
                                ".[] | select(.focused == true) | "
                                "\"\\(.name)\\t\\(.id)\"",
                                NULL};
    const char *aw_cmd[] = {"hyprctl", "-j", "activeworkspace", NULL};
    const char *ws_cmd[] = {"hyprctl", "-j", "workspaces", NULL};
    Buffer raw = {0};
    Buffer parsed = {0};
    Buffer parsed_ws = {0};
    Workspace list[MAX_WORKSPACES];
    size_t count = 0;
    char monitor[160] = "";
    char monid[32] = "0";
    char active[32] = "0";
    char *cursor;
    int target;
    int status = 1;

    if (run_command(mon_cmd, NULL, &raw, NULL) != 0 ||
        run_command(mon_filter, raw.data, &parsed, NULL) != 0) {
        goto done;
    }
    cursor = strpbrk(parsed.data ? parsed.data : "", "\r\n");
    if (cursor) {
        *cursor = '\0';
    }
    cursor = parsed.data ? strchr(parsed.data, '\t') : NULL;
    if (!cursor) {
        goto done;
    }
    *cursor = '\0';
    snprintf(monitor, sizeof(monitor), "%s", parsed.data);
    snprintf(monid, sizeof(monid), "%s", cursor + 1);
    if (!*monitor) {
        goto done;
    }
    buffer_free(&raw);
    buffer_free(&parsed);

    // activeworkspace has no monitorID; match on the monitor name only.
    {
        const char *name_only[] = {"jq", "-r", "--arg", "m", monitor,
                                   ".[] | select(.monitor == $m) | .id // empty",
                                   NULL};
        if (run_command(aw_cmd, NULL, &raw, NULL) != 0 ||
            run_command(name_only, raw.data, &parsed, NULL) != 0) {
            goto done;
        }
    }
    dms_parse_value(parsed.data, active, sizeof(active));
    if (!*active || strspn(active, "0123456789") != strlen(active)) {
        snprintf(active, sizeof(active), "0");
    }
    buffer_free(&raw);
    buffer_free(&parsed);

    {
        const char *ws_filter[] = {"jq", "-r", "--arg", "m", monitor,
                                   "--argjson", "mid", monid, "--argjson", "aid",
                                   active,
                                   "[.[] | select((((.monitor == $m) or "
                                   "(.monitor == $mid) or (.monitorID == $mid)) "
                                   "and (((.name // \"\") | startswith("
                                   "\"special:\")) | not)))] | sort_by(.id) | "
                                   ".[] | \"\\(.id)\\t\\(.name // \"\")\\t"
                                   "\\(.id == $aid)\"",
                                   NULL};
        if (run_command(ws_cmd, NULL, &raw, NULL) != 0 ||
            run_command(ws_filter, raw.data, &parsed_ws, NULL) != 0) {
            goto done;
        }
    }
    count = parse_workspace_rows(parsed_ws.data, list, MAX_WORKSPACES, monitor);
    buffer_free(&raw);
    buffer_free(&parsed_ws);

    target = workspace_cycle_index(list, count, direction);
    if (target < 0) {
        status = 0;
        goto done;
    }
    {
        char arg[256];
        const char *name = list[target].name;
        const char *disp[5];
        if (name && *name) {
            snprintf(arg, sizeof(arg), "%s", name);
        } else {
            snprintf(arg, sizeof(arg), "%d", list[target].idx);
        }
        disp[0] = "hyprctl";
        disp[1] = "dispatch";
        disp[2] = "workspace";
        disp[3] = arg;
        disp[4] = NULL;
        run_command(disp, NULL, NULL, NULL);
    }
    status = 0;

done:
    buffer_free(&raw);
    buffer_free(&parsed);
    buffer_free(&parsed_ws);
    return status;
}

// sway, Scroll and Miracle WM all speak the i3/sway IPC: `-t get_outputs`
// and `-t get_workspaces` return the same JSON shape, and the runtime
// command is `workspace <name>`. Candidates are tried in order so a renamed
// IPC helper on a fork still resolves.
static int workspace_cycle_swaylike(const char *direction,
                                    const char *const *candidates,
                                    size_t candidate_count)
{
    const char *msg = NULL;
    Buffer raw = {0};
    Buffer parsed = {0};
    Buffer parsed_ws = {0};
    Workspace list[MAX_WORKSPACES];
    size_t count = 0;
    char output[160] = "";
    int target;
    int status = 1;

    for (size_t i = 0; i < candidate_count && !msg; i++) {
        const char *probe[] = {candidates[i], "-t", "get_outputs", NULL};
        const char *pf[] = {"jq", "-r",
                            ".[] | select(.focused == true) | .name // empty",
                            NULL};
        buffer_free(&raw);
        buffer_free(&parsed);
        if (run_command(probe, NULL, &raw, NULL) != 0 ||
            run_command(pf, raw.data, &parsed, NULL) != 0) {
            continue;
        }
        dms_parse_value(parsed.data, output, sizeof(output));
        if (*output) {
            msg = candidates[i];
        }
    }
    if (!msg) {
        goto done;
    }
    buffer_free(&raw);
    buffer_free(&parsed);

    {
        const char *ws_cmd[] = {msg, "-t", "get_workspaces", NULL};
        const char *ws_filter[] = {"jq", "-r", "--arg", "m", output,
                                   "[.[] | select(.output == $m)] | "
                                   "sort_by(.num // 0, .name // \"\") | "
                                   ".[] | \"\\(.num // 0)\\t\\(.name // \"\")"
                                   "\\t\\(.focused == true)\"",
                                   NULL};
        if (run_command(ws_cmd, NULL, &raw, NULL) != 0 ||
            run_command(ws_filter, raw.data, &parsed_ws, NULL) != 0) {
            goto done;
        }
    }
    count = parse_workspace_rows(parsed_ws.data, list, MAX_WORKSPACES, output);
    buffer_free(&raw);
    buffer_free(&parsed_ws);

    target = workspace_cycle_index(list, count, direction);
    if (target < 0) {
        status = 0;
        goto done;
    }
    {
        char command[600];
        const char *name = list[target].name;
        const char *disp[3];
        if (name && *name) {
            snprintf(command, sizeof(command), "workspace %s", name);
        } else {
            snprintf(command, sizeof(command), "workspace %d", list[target].idx);
        }
        disp[0] = msg;
        disp[1] = command;
        disp[2] = NULL;
        run_command(disp, NULL, NULL, NULL);
    }
    status = 0;

done:
    buffer_free(&raw);
    buffer_free(&parsed);
    buffer_free(&parsed_ws);
    return status;
}

// MangoWC exposes a JSON-over-Unix-socket IPC at $MANGO_INSTANCE_SIGNATURE:
// one `watch <target>` verb streams newline-delimited snapshots, and each
// non-watch `dispatch <cmd>` gets a reply then the connection closes.
static int mango_rpc(const char *command, Buffer *output)
{
    const char *socket_path = getenv("MANGO_INSTANCE_SIGNATURE");
    struct sockaddr_un addr;
    char request[512];
    int len;
    int fd;
    bool watch;
    Buffer buf = {0};

    if (!socket_path || !*socket_path || !output) {
        return -1;
    }
    fd = socket(AF_UNIX, SOCK_STREAM, 0);
    if (fd < 0) {
        return -1;
    }
    memset(&addr, 0, sizeof(addr));
    addr.sun_family = AF_UNIX;
    strncpy(addr.sun_path, socket_path, sizeof(addr.sun_path) - 1);
    if (connect(fd, (struct sockaddr *)&addr, sizeof(addr)) < 0) {
        close(fd);
        return -1;
    }
    len = snprintf(request, sizeof(request), "%s\n", command);
    if (len <= 0 || len >= (int)sizeof(request) ||
        send(fd, request, (size_t)len, 0) < 0) {
        close(fd);
        return -1;
    }
    watch = strncmp(command, "watch ", 6) == 0;
    for (;;) {
        fd_set rfds;
        struct timeval tv;
        char chunk[8192];
        ssize_t n;

        FD_ZERO(&rfds);
        FD_SET(fd, &rfds);
        tv.tv_sec = 2;
        tv.tv_usec = 0;
        if (select(fd + 1, &rfds, NULL, NULL, &tv) <= 0) {
            break;
        }
        n = recv(fd, chunk, sizeof(chunk), 0);
        if (n <= 0) {
            break;
        }
        buffer_append(&buf, chunk, (size_t)n);
        if (buf.len > (4u << 20)) {
            break;
        }
        // The watch snapshot is a single JSON line; updates keep streaming
        // after it, so stop as soon as the first line is complete.
        if (watch && memchr(buf.data, '\n', buf.len)) {
            break;
        }
    }
    close(fd);
    if (buf.len == 0) {
        buffer_free(&buf);
        return -1;
    }
    *output = buf;
    return 0;
}

static int workspace_cycle_mango(const char *direction)
{
    const char *name_filter[] = {"jq", "-r",
                                 ".monitors[] | select(.active == true) | "
                                 ".name // empty",
                                 NULL};
    // Mango tags are 1-based; emit an empty name field so the shared row
    // parser accepts "index\t\tis_active" shaped rows.
    const char *tag_filter[] = {"jq", "-r",
                                "[.monitors[] | select(.active == true) | "
                                ".tags[]] | sort_by(.index) | .[] | "
                                "\"\\(.index)\\t\\t\\(.is_active)\"",
                                NULL};
    Buffer raw = {0};
    Buffer parsed = {0};
    Buffer parsed_tags = {0};
    Buffer reply = {0};
    Workspace list[MAX_WORKSPACES];
    size_t count = 0;
    char output[160] = "";
    char command[600];
    int target;
    int status = 1;

    if (mango_rpc("watch all-monitors", &raw) != 0 ||
        run_command(name_filter, raw.data, &parsed, NULL) != 0) {
        goto done;
    }
    dms_parse_value(parsed.data, output, sizeof(output));
    if (!*output) {
        goto done;
    }
    if (run_command(tag_filter, raw.data, &parsed_tags, NULL) != 0) {
        goto done;
    }
    count = parse_workspace_rows(parsed_tags.data, list, MAX_WORKSPACES, output);
    buffer_free(&raw);
    buffer_free(&parsed);
    buffer_free(&parsed_tags);

    target = workspace_cycle_index(list, count, direction);
    if (target < 0) {
        status = 0;
        goto done;
    }
    snprintf(command, sizeof(command), "dispatch focusmon,%s", output);
    if (mango_rpc(command, &reply) != 0) {
        buffer_free(&reply);
        goto done;
    }
    buffer_free(&reply);
    snprintf(command, sizeof(command), "dispatch view,%d", list[target].idx);
    if (mango_rpc(command, &reply) != 0) {
        buffer_free(&reply);
        goto done;
    }
    buffer_free(&reply);
    status = 0;

done:
    buffer_free(&raw);
    buffer_free(&parsed);
    buffer_free(&parsed_tags);
    buffer_free(&reply);
    return status;
}

static int workspace_cycle(const char *direction)
{
    static const char *const kSway[] = {"swaymsg"};
    static const char *const kScroll[] = {"swaymsg", "scrollmsg"};
    static const char *const kMiracle[] = {"i3-msg", "miracle-msg", "swaymsg"};

    if (!direction) {
        return 1;
    }
    switch (detect_compositor()) {
    case DMS_COMP_NIRI:
        return workspace_cycle_niri(direction);
    case DMS_COMP_HYPRLAND:
        return workspace_cycle_hyprland(direction);
    case DMS_COMP_SWAY:
        return workspace_cycle_swaylike(direction, kSway,
                                         sizeof(kSway) / sizeof(kSway[0]));
    case DMS_COMP_SCROLL:
        return workspace_cycle_swaylike(direction, kScroll,
                                         sizeof(kScroll) / sizeof(kScroll[0]));
    case DMS_COMP_MIRACLE:
        return workspace_cycle_swaylike(direction, kMiracle,
                                         sizeof(kMiracle) / sizeof(kMiracle[0]));
    case DMS_COMP_MANGO:
        return workspace_cycle_mango(direction);
    default:
        return 1;
    }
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

static bool rfkill_has_tpacpi(void);
static bool bt_rfkill_unblock(void);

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

    /* Firmware BT keys can leave the adapter soft-blocked at boot. */
    if (rfkill_has_tpacpi()) {
        bt_rfkill_unblock();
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

static bool bt_rfkill_unblock(void)
{
    const char *argv[] = {"rfkill", "unblock", "bluetooth", NULL};
    return run_command(argv, NULL, NULL, NULL) == 0;
}

static bool bt_unblock_and_wait(char *adapter, size_t len)
{
    /* /dev/rfkill is usually writable by the session user; only fall back
     * to pkexec on locked-down systems. */
    if (!bt_rfkill_unblock() && !pkexec_script(UNBLOCK_SCRIPT)) {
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

static bool rfkill_has_tpacpi(void)
{
    const char *argv[] = {"rfkill", "list", "bluetooth", NULL};
    Buffer output = {0};
    bool found = false;

    if (run_command(argv, NULL, &output, NULL) == 0 && output.data) {
        found = strstr(output.data, "tpacpi") != NULL;
    }
    buffer_free(&output);
    return found;
}

/* Hardware BT keys (e.g. ThinkPad Fn+F10) flip a rfkill switch in
 * firmware, which would hide the adapter entirely. Undo the soft block
 * so the adapter stays visible and Powered alone decides the radio,
 * like the Bluetooth switch does on Windows. On machines where the key
 * only emits an event, it falls back to plain toggle semantics. */
static int bluetooth_key(void)
{
    char adapter[64] = "";
    char actual[8] = "";
    char *path;
    char *saved;
    const char *desired;
    struct timespec settle = {0, 300000000};
    struct timespec pause = {0, 100000000};

    /* Let the EC toggle start landing, then keep undoing the soft block
     * until the adapter shows up: the EC may apply its block slightly
     * after we run, so a single unblock can lose the race. */
    nanosleep(&settle, NULL);
    bool tpacpi = rfkill_has_tpacpi();
    for (int i = 0; i < 30 && !stopped; i++) {
        if (bt_adapter(adapter, sizeof(adapter))) {
            break;
        }
        if (tpacpi) {
            bt_rfkill_unblock();
        }
        nanosleep(&pause, NULL);
    }

    path = state_path("bluetooth/power");
    if (!bt_adapter(adapter, sizeof(adapter))) {
        /* Adapter stayed hidden: the radio is genuinely off. Record it so
         * the next boot does not power Bluetooth back on. */
        if (tpacpi) {
            write_state(path, "false");
        }
        free(path);
        return 0;
    }

    /* The saved state is the source of truth: a rfkill block/unblock cycle
     * destroys BlueZ's Powered flag, so it cannot be trusted right after
     * the EC toggle. Fall back to Powered only when nothing was saved. */
    saved = read_state(path);
    if (strcmp(saved, "true") == 0) {
        desired = "false";
    } else if (strcmp(saved, "false") == 0) {
        desired = "true";
    } else {
        char current[8] = "";
        desired = bt_powered(adapter, current, sizeof(current)) &&
                          strcmp(current, "true") == 0
                      ? "false"
                      : "true";
    }
    free(saved);

    if (bt_power_to(adapter, desired, actual, sizeof(actual))) {
        write_state(path, actual);
        puts(actual);
    } else if (!bt_adapter(adapter, sizeof(adapter)) && tpacpi) {
        /* The EC blocked the radio while we were working: it is off. */
        write_state(path, "false");
    }
    free(path);
    return 0;
}

/* Install the XF86Bluetooth bind once so the machine's own BT key works
 * out of the box. Only niri is wired today; other compositors can be
 * added the same way later. */
static void ensure_bluetooth_key_bind(void)
{
    const char *home = getenv("HOME");
    char path[LINE_MAX_LEN];
    char *text;
    const char *argv_set[] = {"dms", "keybinds", "set", "niri", "XF86Bluetooth",
                              "spawn dms-companion bluetooth key", "--desc",
                              "Bluetooth key", NULL};
    Buffer output = {0};

    if (!home || !*home) {
        return;
    }
    snprintf(path, sizeof(path), "%s/.config/niri/dms/binds.kdl", home);
    text = read_state(path);
    bool ours = strstr(text, "bluetooth key") != NULL;
    bool taken = strstr(text, "XF86Bluetooth") != NULL;
    free(text);
    if (ours) {
        return;
    }
    if (taken) {
        /* The keysym is bound to something else (e.g. an older manual
         * bind): take it over so the hardware key keeps working. */
        const char *argv_del[] = {"dms", "keybinds", "remove", "niri",
                                  "XF86Bluetooth", NULL};
        Buffer drop = {0};
        run_command(argv_del, NULL, &drop, NULL);
        buffer_free(&drop);
    }
    run_command(argv_set, NULL, &output, NULL);
    buffer_free(&output);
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
    char iface_needle[LINE_MAX_LEN];
    time_t ignore_powered_until = 0;

    ensure_bluetooth_key_bind();
    /* Keep the adapter visible even when the firmware BT key soft-blocked
     * it, so the DMS quick control never shows "no adapter". Keep
     * unblocking while it is gone: a block can also land outside the
     * `bluetooth key` retry window. */
    bool tpacpi = rfkill_has_tpacpi();
    int wait_i = 0;
    while (!stopped && !bt_adapter(adapter, sizeof(adapter))) {
        if (tpacpi && ++wait_i % 5 == 0) {
            bt_rfkill_unblock();
        }
        sleep(1);
    }
    if (stopped) {
        return;
    }
    /* Match the adapter's own object path exactly: a plain substring
     * search would also hit '/org/bluez/hci0/dev_...' device paths. */
    snprintf(iface_needle, sizeof(iface_needle), "'%s'", adapter);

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
        struct timeval timeout = {5, 0};
        ready = select(maxfd + 1, &fds, NULL, NULL, &timeout);
        if (ready == 0) {
            /* Safety net: a single unblock can lose a race with the EC,
             * leaving the adapter gone. Retry every few seconds. */
            if (tpacpi && !bt_adapter(adapter, sizeof(adapter))) {
                bt_rfkill_unblock();
            }
            continue;
        }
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
                    strstr(line, iface_needle)) {
                    ignore_powered_until = time(NULL) + BT_SETTLE_SECONDS;
                    if (strstr(line, "InterfacesAdded")) {
                        restore_pending = true;
                    } else if (tpacpi) {
                        /* The firmware BT key cut the radio: bring the
                         * adapter back so it never stays gone. */
                        bt_rfkill_unblock();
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

static int panel_ipc_extra(const char *function, const DmsPanelConfig *config,
                           const char *extra, Buffer *output)
{
    const char *argv[] = {"dms", "ipc", "call", "bar", function, config->selector,
                          config->value, extra, NULL};

    return run_command(argv, NULL, output, NULL);
}

static int panel_ipc(const char *function, const DmsPanelConfig *config, Buffer *output)
{
    return panel_ipc_extra(function, config, NULL, output);
}

static int panel_read_reveal_fields(const DmsPanelConfig *config, Buffer *output)
{
    static const char script[] =
        "settings=\"$1\"\n"
        "if [ ! -f \"$settings\" ]; then\n"
        "  printf '%s\\n' 'dms.bar.revealCornersOnly=false' 'dms.bar.revealCornerSize=160' \\\n"
        "    'dms.bar.revealIgnoreApps=' 'dms.bar.revealSuppressed=false'\n"
        "  exit 0\n"
        "fi\n"
        "jq -r --arg selector \"$2\" --arg value \"$3\" '\n"
        "  (if $selector == \"index\" then .barConfigs[($value|tonumber)]\n"
        "   else (.barConfigs // [] | map(select(.[$selector] == $value)) | .[0]) end) as $bar |\n"
        "  \"dms.bar.revealCornersOnly=\\(($bar.revealCornersOnly // false) | tostring)\",\n"
        "  \"dms.bar.revealCornerSize=\\(($bar.revealCornerSize // 160) | tostring)\",\n"
        "  \"dms.bar.revealIgnoreApps=\\((($bar.revealIgnoreApps // []) | join(\",\")))\",\n"
        "  \"dms.bar.revealSuppressed=\\(($bar.revealSuppressed // false) | tostring)\"\n"
        "' \"$settings\" 2>/dev/null ||\n"
        "  printf '%s\\n' 'dms.bar.revealCornersOnly=unknown' 'dms.bar.revealCornerSize=unknown' \\\n"
        "    'dms.bar.revealIgnoreApps=unknown' 'dms.bar.revealSuppressed=unknown'\n";
    char *path = config_path("dms/settings.json");
    const char *argv[] = {"sh",  "-c",   script,   "sh",     path,
                          config->selector, config->value, NULL};
    int status;

    status = run_command(argv, NULL, output, NULL);
    free(path);
    return status;
}

static int panel_patch_bar_field(const DmsPanelConfig *config, const char *field,
                                 const char *json_value)
{
    static const char script[] =
        "[ -f \"$1\" ] || exit 1\n"
        "tmp=$(mktemp \"$(dirname \"$1\")/.settings.XXXXXX\") || exit 1\n"
        "cp -p \"$1\" \"$1.bak\" 2>/dev/null || true\n"
        "if jq --arg selector \"$2\" --arg value \"$3\" --arg field \"$4\" "
        "--argjson val \"$5\" '\n"
        "  .barConfigs |= (\n"
        "    if $selector == \"index\" then\n"
        "      (if .[($value|tonumber)] != null then "
        ".[($value|tonumber)] |= (.[$field] = $val) else . end)\n"
        "    else\n"
        "      map(if .[$selector] == $value then .[$field] = $val else . end)\n"
        "    end)\n"
        "' \"$1\" > \"$tmp\"; then\n"
        "  mv \"$tmp\" \"$1\"\n"
        "else\n"
        "  rm -f \"$tmp\"\n"
        "  exit 1\n"
        "fi\n";
    char *path = config_path("dms/settings.json");
    Buffer error = {0};
    const char *argv[] = {"sh",  "-c",   script,   "sh",     path,
                          config->selector, config->value, field, json_value,
                          NULL};
    int status;

    if (access(path, F_OK) != 0) {
        free(path);
        return 1;
    }
    status = run_command(argv, NULL, NULL, &error);
    if (status != 0 && error.data && *error.data) {
        fprintf(stderr, "dms-companion: cannot patch DMS settings: %s", error.data);
    }
    buffer_free(&error);
    free(path);
    return status;
}

static int panel_print_status(const DmsPanelConfig *config)
{
    char value[256] = "";
    char position[64] = "";
    Buffer output = {0};
    Buffer position_output = {0};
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

    if (panel_ipc("getPosition", config, &position_output) != 0) {
        puts("dms.bar.position=unavailable");
    } else {
        dms_parse_value(position_output.data, position, sizeof(position));
        printf("dms.bar.position=%s\n", *position ? position : "unknown");
    }
    buffer_free(&position_output);

    {
        Buffer reveal = {0};
        if (panel_read_reveal_fields(config, &reveal) == 0 && reveal.data &&
            *reveal.data) {
            fputs(reveal.data, stdout);
        } else {
            puts("dms.bar.revealCornersOnly=unknown");
            puts("dms.bar.revealCornerSize=unknown");
            puts("dms.bar.revealIgnoreApps=unknown");
            puts("dms.bar.revealSuppressed=unknown");
        }
        buffer_free(&reveal);
    }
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
    if (argc == 4 && strcmp(argv[2], "reveal-ignore") == 0) {
        char json[2048];
        size_t n = 0;
        bool first = true;
        const char *p = argv[3];

        if (strcmp(argv[3], "status") == 0) {
            Buffer fields = {0};
            panel_read_reveal_fields(&config, &fields);
            if (fields.data && *fields.data) {
                fputs(fields.data, stdout);
            } else {
                puts("dms.bar.revealCornersOnly=unknown");
                puts("dms.bar.revealCornerSize=unknown");
                puts("dms.bar.revealIgnoreApps=unknown");
                puts("dms.bar.revealSuppressed=unknown");
            }
            buffer_free(&fields);
            return 0;
        }
        if (strcmp(argv[3], "clear") == 0) {
            p = "";
        }
        json[n++] = '[';
        while (*p && n < sizeof(json) - 160) {
            const char *start;
            const char *end;
            size_t len;
            const char *c;

            while (*p == ' ' || *p == '\t' || *p == ',')
                p++;
            start = p;
            while (*p && *p != ',')
                p++;
            end = p;
            while (end > start && (end[-1] == ' ' || end[-1] == '\t'))
                end--;
            len = (size_t)(end - start);
            if (len == 0)
                break;
            if (len > 128)
                return 2;
            for (c = start; c < end; c++) {
                if (!isalnum((unsigned char)*c) && *c != '.' && *c != '_' && *c != '-') {
                    fprintf(stderr, "dms-companion: app ids allow letters, digits, '.', '_' and '-'\n");
                    return 2;
                }
            }
            if (!first)
                json[n++] = ',';
            first = false;
            json[n++] = '"';
            memcpy(json + n, start, len);
            n += len;
            json[n++] = '"';
        }
        json[n++] = ']';
        json[n] = '\0';
        status = panel_patch_bar_field(&config, "revealIgnoreApps", json);
        if (status == 0) {
            puts("panel reveal ignore list applied to DMS settings");
        }
        return status;
    }
    if (argc == 4 && strcmp(argv[2], "reveal-corners") == 0) {
        const char *json_value;

        if (strcmp(argv[3], "status") == 0) {
            Buffer fields = {0};
            panel_read_reveal_fields(&config, &fields);
            if (fields.data && *fields.data) {
                fputs(fields.data, stdout);
            } else {
                puts("dms.bar.revealCornersOnly=unknown");
                puts("dms.bar.revealCornerSize=unknown");
                puts("dms.bar.revealIgnoreApps=unknown");
                puts("dms.bar.revealSuppressed=unknown");
            }
            buffer_free(&fields);
            return 0;
        }
        if (strcmp(argv[3], "on") == 0) {
            json_value = "true";
        } else if (strcmp(argv[3], "off") == 0) {
            json_value = "false";
        } else {
            fprintf(stderr, "dms-companion: reveal-corners must be on|off|status\n");
            return 2;
        }
        status = panel_patch_bar_field(&config, "revealCornersOnly", json_value);
        if (status == 0) {
            puts("panel reveal corners applied to DMS settings");
        }
        return status;
    }
    if (argc == 4 && strcmp(argv[2], "suppress") == 0) {
        const char *json_value = NULL;

        if (strcmp(argv[3], "status") == 0) {
            Buffer fields = {0};
            panel_read_reveal_fields(&config, &fields);
            if (fields.data && *fields.data) {
                fputs(fields.data, stdout);
            } else {
                puts("dms.bar.revealSuppressed=unknown");
            }
            buffer_free(&fields);
            return 0;
        }
        if (strcmp(argv[3], "on") == 0) {
            json_value = "true";
        } else if (strcmp(argv[3], "off") == 0) {
            json_value = "false";
        } else if (strcmp(argv[3], "toggle") == 0) {
            Buffer fields = {0};
            const char *line;
            bool current = false;
            bool known = false;

            panel_read_reveal_fields(&config, &fields);
            line = fields.data ? strstr(fields.data, "dms.bar.revealSuppressed=") : NULL;
            if (line) {
                line += strlen("dms.bar.revealSuppressed=");
                if (strncmp(line, "true", 4) == 0) {
                    current = true;
                    known = true;
                } else if (strncmp(line, "false", 5) == 0) {
                    known = true;
                }
            }
            buffer_free(&fields);
            if (!known) {
                fprintf(stderr, "dms-companion: cannot read current suppress state\n");
                return 1;
            }
            json_value = current ? "false" : "true";
        } else {
            fprintf(stderr, "dms-companion: suppress must be on|off|toggle|status\n");
            return 2;
        }
        status = panel_patch_bar_field(&config, "revealSuppressed", json_value);
        if (status == 0) {
            printf("panel suppress %s applied to DMS settings\n", json_value);
        }
        return status;
    }
    if (argc == 4 && strcmp(argv[2], "reveal-corner-size") == 0) {
        char *end = NULL;
        long pixels = strtol(argv[3], &end, 10);
        char json[24];

        if (!end || *end != '\0' || pixels < 24 || pixels > 1200) {
            fprintf(stderr, "dms-companion: reveal-corner-size must be 24-1200 px\n");
            return 2;
        }
        snprintf(json, sizeof(json), "%ld", pixels);
        status = panel_patch_bar_field(&config, "revealCornerSize", json);
        if (status == 0) {
            puts("panel reveal corner size applied to DMS settings");
        }
        return status;
    }
    usage(stderr);
    return 2;
}

/* ---- patched DMS shell overlay ---- */

static char *data_path(const char *name)
{
    const char *dir = getenv("DMS_COMPANION_DATA_DIR");
    Buffer path = {0};

    if (dir && *dir) {
        buffer_puts(&path, dir);
    } else {
        const char *root = getenv("XDG_DATA_HOME");
        if (root && *root) {
            buffer_puts(&path, root);
        } else {
            const char *home = getenv("HOME");
            buffer_puts(&path, home && *home ? home : ".");
            buffer_puts(&path, "/.local/share");
        }
        buffer_puts(&path, "/dms-companion");
    }
    buffer_puts(&path, "/");
    buffer_puts(&path, name);
    return buffer_take(&path);
}

static char *xdg_data_path(const char *name)
{
    const char *root = getenv("XDG_DATA_HOME");
    const char *home = getenv("HOME");
    Buffer path = {0};

    if (root && *root) {
        buffer_puts(&path, root);
    } else {
        buffer_puts(&path, home && *home ? home : ".");
        buffer_puts(&path, "/.local/share");
    }
    buffer_puts(&path, "/");
    buffer_puts(&path, name);
    return buffer_take(&path);
}

static char *dms_upstream_dir(void)
{
    const char *dir = getenv("DMS_UPSTREAM_DIR");
    char base[PATH_MAX];
    DIR *d;
    struct dirent *e;
    char best[PATH_MAX] = "";
    time_t best_mtime = 0;

    if (dir && *dir) {
        return strdup(dir);
    }
    /* DMS 2.2+ extracts its shell to $XDG_RUNTIME_DIR/dms-shell/<hash>; the
       hash changes every update, so resolve the newest dir holding a real
       shell.qml instead of trusting the stale /usr/share path. */
    const char *rt = getenv("XDG_RUNTIME_DIR");
    if (rt && *rt) {
        snprintf(base, sizeof(base), "%s/dms-shell", rt);
    } else {
        snprintf(base, sizeof(base), "/run/user/%ld/dms-shell", (long)getuid());
    }
    d = opendir(base);
    if (d) {
        while ((e = readdir(d)) != NULL) {
            char cand[PATH_MAX];
            char qml[PATH_MAX];
            struct stat st;
            if (strcmp(e->d_name, ".") == 0 || strcmp(e->d_name, "..") == 0) {
                continue;
            }
            snprintf(cand, sizeof(cand), "%s/%s", base, e->d_name);
            snprintf(qml, sizeof(qml), "%s/shell.qml", cand);
            if (stat(qml, &st) != 0) {
                continue;
            }
            if (best[0] == '\0' || st.st_mtime > best_mtime) {
                snprintf(best, sizeof(best), "%s", cand);
                best_mtime = st.st_mtime;
            }
        }
        closedir(d);
    }
    if (best[0]) {
        return strdup(best);
    }
    return strdup("/usr/share/quickshell/dms");
}

static char *shell_overlay_dir(void)
{
    return xdg_data_path("dms-shell/companion");
}

static bool fs_exists(const char *path)
{
    struct stat st;
    return lstat(path, &st) == 0;
}

static bool fs_is_dir(const char *path)
{
    struct stat st;
    return stat(path, &st) == 0 && S_ISDIR(st.st_mode);
}

/* Mirror an upstream tree into the overlay: missing entries become
   symlinks, existing real dirs are recursed into, existing files/links
   are kept (patched files stay real). */
static int shell_overlay_sync(const char *up, const char *ov)
{
    DIR *d = opendir(up);
    struct dirent *e;
    int rc = 0;

    if (!d) {
        return -1;
    }
    while ((e = readdir(d)) != NULL) {
        char upath[PATH_MAX];
        char opath[PATH_MAX];
        struct stat st;
        struct stat ot;
        bool oexists;

        if (strcmp(e->d_name, ".") == 0 || strcmp(e->d_name, "..") == 0) {
            continue;
        }
        snprintf(upath, sizeof(upath), "%s/%s", up, e->d_name);
        snprintf(opath, sizeof(opath), "%s/%s", ov, e->d_name);
        if (lstat(upath, &st) != 0) {
            continue;
        }
        oexists = lstat(opath, &ot) == 0;
        /* Mirror links point into the upstream tree; when upstream moves
           (e.g. the dms-shell hash dir changes on update) they dangle.
           Re-point any symlink that does not already target upath. */
        if (oexists && S_ISLNK(ot.st_mode)) {
            char lbuf[PATH_MAX];
            ssize_t n = readlink(opath, lbuf, sizeof(lbuf) - 1);
            bool repoint = true;
            if (n > 0) {
                lbuf[n] = '\0';
                repoint = strcmp(lbuf, upath) != 0;
            }
            if (repoint) {
                if (unlink(opath) != 0) {
                    rc = -1;
                    continue;
                }
                oexists = false;
            }
        }
        if (S_ISDIR(st.st_mode) && !S_ISLNK(st.st_mode)) {
            if (!oexists) {
                if (symlink(upath, opath) != 0) {
                    rc = -1;
                }
            } else if (S_ISDIR(ot.st_mode) && !S_ISLNK(ot.st_mode)) {
                if (shell_overlay_sync(upath, opath) != 0) {
                    rc = -1;
                }
            }
        } else if (!oexists && symlink(upath, opath) != 0) {
            rc = -1;
        }
    }
    closedir(d);
    return rc;
}

/* Make every ancestor directory of rel inside overlay a real directory,
   replacing symlinks so patched files never write into /usr/share. */
static int shell_ensure_real_parents(const char *overlay, const char *rel)
{
    char cur[PATH_MAX];
    char tmp[PATH_MAX];
    char *save = NULL;
    char *tok;

    snprintf(tmp, sizeof(tmp), "%s", rel);
    {
        char *slash = strrchr(tmp, '/');
        if (!slash) {
            return 0;
        }
        *slash = '\0';
    }
    snprintf(cur, sizeof(cur), "%s", overlay);
    for (tok = strtok_r(tmp, "/", &save); tok; tok = strtok_r(NULL, "/", &save)) {
        size_t len = strlen(cur);
        struct stat st;

        if (len + strlen(tok) + 2 >= sizeof(cur)) {
            return -1;
        }
        snprintf(cur + len, sizeof(cur) - len, "/%s", tok);
        if (lstat(cur, &st) != 0) {
            if (mkdir(cur, 0755) != 0) {
                return -1;
            }
        } else if (S_ISLNK(st.st_mode)) {
            if (unlink(cur) != 0 || mkdir(cur, 0755) != 0) {
                return -1;
            }
        } else if (!S_ISDIR(st.st_mode)) {
            return -1;
        }
    }
    return 0;
}

/* Extract the b/ path a patch writes to (first "+++ b/..." line). */
static int shell_patch_target(const char *path, char *out, size_t outsz)
{
    FILE *f = fopen(path, "r");
    char line[4096];
    int found = 0;

    if (!f) {
        return -1;
    }
    while (fgets(line, sizeof(line), f) != NULL) {
        if (strncmp(line, "+++ b/", 6) == 0) {
            char *p = line + 6;
            size_t n = strlen(p);

            while (n > 0 && (p[n - 1] == '\n' || p[n - 1] == '\r' ||
                             p[n - 1] == ' ' || p[n - 1] == '\t')) {
                p[--n] = '\0';
            }
            snprintf(out, outsz, "%s", p);
            found = 1;
            break;
        }
    }
    fclose(f);
    return found ? 0 : -1;
}

static int shell_patch_state(const char *upstream, const char *overlay,
                             const char *rel, char *state, size_t state_sz)
{
    char upfile[PATH_MAX];
    char ovfile[PATH_MAX];
    struct stat st;
    bool same;

    snprintf(upfile, sizeof(upfile), "%s/%s", upstream, rel);
    snprintf(ovfile, sizeof(ovfile), "%s/%s", overlay, rel);
    if (lstat(ovfile, &st) != 0) {
        snprintf(state, state_sz, "missing");
        return 0;
    }
    if (!S_ISREG(st.st_mode)) {
        snprintf(state, state_sz, "stock");
        return 0;
    }
    {
        const char *cmp_argv[] = {"cmp", "-s", upfile, ovfile, NULL};
        Buffer out = {0};
        Buffer err = {0};
        int rc = run_command(cmp_argv, NULL, &out, &err);
        buffer_free(&out);
        buffer_free(&err);
        same = rc == 0;
    }
    snprintf(state, state_sz, same ? "unpatched" : "patched");
    return 0;
}

static int shell_collect_patches(const char *dir, char names[][256],
                                 char targets[][PATH_MAX], char files[][PATH_MAX],
                                 int *count, int max)
{
    DIR *d = opendir(dir);
    struct dirent *e;
    int n = 0;

    if (!d) {
        return -1;
    }
    while ((e = readdir(d)) != NULL && n < max) {
        size_t len;
        char path[PATH_MAX];
        char target[PATH_MAX];

        len = strlen(e->d_name);
        if (len < 6 || strcmp(e->d_name + len - 6, ".patch") != 0) {
            continue;
        }
        snprintf(path, sizeof(path), "%s/%s", dir, e->d_name);
        if (shell_patch_target(path, target, sizeof(target)) != 0 ||
            !target[0] || strstr(target, "..") != NULL) {
            continue;
        }
        snprintf(names[n], 256, "%.*s", (int)(len - 6), e->d_name);
        snprintf(targets[n], PATH_MAX, "%s", target);
        snprintf(files[n], PATH_MAX, "%s", path);
        n++;
    }
    closedir(d);
    *count = n;
    return n > 0 ? 0 : -1;
}

static int shell_collect_all_patches(char names[][256], char targets[][PATH_MAX],
                                     char files[][PATH_MAX], int *count, int max)
{
    static const char *dirs[] = {
        "/usr/share/dms-companion/shell",
        NULL
    };
    char names2[32][256];
    char targets2[32][PATH_MAX];
    char files2[32][PATH_MAX];
    char *user_dir = data_path("shell");
    int n = 0;
    int i;

    /* User/data dir first so dev checkouts and local overrides win. */
    if (user_dir && shell_collect_patches(user_dir, names, targets, files, &n, max) != 0) {
        n = 0;
    }
    free(user_dir);
    for (i = 0; dirs[i] && n < max; i++) {
        int m = 0;
        int j;

        if (shell_collect_patches(dirs[i], names2, targets2, files2, &m, 32) != 0) {
            continue;
        }
        for (j = 0; j < m && n < max; j++) {
            int k;
            bool dup = false;

            for (k = 0; k < n; k++) {
                if (strcmp(names[k], names2[j]) == 0) {
                    dup = true;
                    break;
                }
            }
            if (!dup) {
                snprintf(names[n], 256, "%s", names2[j]);
                snprintf(targets[n], PATH_MAX, "%s", targets2[j]);
                snprintf(files[n], PATH_MAX, "%s", files2[j]);
                n++;
            }
        }
    }
    *count = n;
    return n > 0 ? 0 : -1;
}

static int shell_write_systemd_dropin(const char *overlay)
{
    char *dir = config_path("systemd/user/dms.service.d");
    char path[PATH_MAX];
    char qmlpath[PATH_MAX];
    Buffer content = {0};

    if (!dir) {
        return -1;
    }
    /* DMS 2.2+ ships an embedded shell (no /usr/share/quickshell/dms/shell.qml).
       Pointing DMS_SHELL_DIR at an overlay without shell.qml makes dms.service
       crash-loop. Guard to avoid breaking login. */
    snprintf(qmlpath, sizeof(qmlpath), "%s/shell.qml", overlay);
    if (!fs_exists(qmlpath)) {
        char dropin[PATH_MAX];
        snprintf(dropin, sizeof(dropin), "%s/dms-companion-shell.conf", dir);
        if (fs_exists(dropin)) {
            unlink(dropin);
            fprintf(stderr,
                    "dms-companion: removed stale DMS_SHELL_DIR drop-in (overlay has no shell.qml): %s\n",
                    overlay);
            {
                const char *argv[] = {"systemctl", "--user", "daemon-reload", NULL};
                Buffer out = {0}; Buffer err = {0};
                run_command(argv, NULL, &out, &err);
                buffer_free(&out); buffer_free(&err);
            }
        } else {
            fprintf(stderr,
                    "dms-companion: refusing to set DMS_SHELL_DIR: no shell.qml in %s\n",
                    overlay);
        }
        free(dir);
        return -1;
    }
    mkdir_p(dir);
    snprintf(path, sizeof(path), "%s/dms-companion-shell.conf", dir);
    free(dir);
    if (fs_exists(path)) {
        /* Refresh existing drop-in to keep path current. */
        unlink(path);
    }
    buffer_puts(&content, "[Service]\nEnvironment=DMS_SHELL_DIR=");
    buffer_puts(&content, overlay);
    buffer_puts(&content, "\n");
    if (!write_state(path, content.data ? content.data : "")) {
        buffer_free(&content);
        return -1;
    }
    buffer_free(&content);
    {
        const char *argv[] = {"systemctl", "--user", "daemon-reload", NULL};
        Buffer out = {0};
        Buffer err = {0};
        int cmd = run_command(argv, NULL, &out, &err);
        buffer_free(&out);
        buffer_free(&err);
        if (cmd != 0) {
            fprintf(stderr, "dms-companion: systemctl --user daemon-reload failed\n");
            return -1;
        }
    }
    return 0;
}

static int shell_restart_dms(void)
{
    const char *argv[] = {"systemctl", "--user", "try-restart", "dms.service", NULL};
    Buffer out = {0};
    Buffer err = {0};
    int rc = run_command(argv, NULL, &out, &err);

    buffer_free(&out);
    buffer_free(&err);
    return rc;
}

static int shell_print_status(void)
{
    char *upstream = dms_upstream_dir();
    char *overlay = shell_overlay_dir();
    static char names[32][256];
    static char targets[32][PATH_MAX];
    static char files[32][PATH_MAX];
    int count = 0;
    int i;

    printf("dms.shell.upstream=%s\n", upstream);
    printf("dms.shell.upstream.present=%s\n", fs_is_dir(upstream) ? "true" : "false");
    printf("dms.shell.overlay=%s\n", overlay);
    printf("dms.shell.overlay.present=%s\n", fs_is_dir(overlay) ? "true" : "false");
    {
        char qmlpath[PATH_MAX];
        snprintf(qmlpath, sizeof(qmlpath), "%s/shell.qml", upstream);
        printf("dms.shell.upstream.qml=%s\n", fs_exists(qmlpath) ? "true" : "false");
    }
    if (shell_collect_all_patches(names, targets, files, &count, 32) == 0) {
        for (i = 0; i < count; i++) {
            char state[32];
            shell_patch_state(upstream, overlay, targets[i], state, sizeof(state));
            printf("dms.shell.%s=%s\n", names[i], state);
        }
    } else {
        puts("dms.shell.patches=none");
    }
    {
        const char *argv[] = {"systemctl", "--user", "show", "dms.service",
                              "--property=Environment", NULL};
        Buffer out = {0};
        Buffer err = {0};
        char *env;
        run_command(argv, NULL, &out, &err);
        buffer_free(&err);
        env = out.data ? out.data : "";
        printf("dms.shell.env=%s\n",
               !strstr(env, "DMS_SHELL_DIR=") ? "stock"
               : strstr(env, overlay) ? "companion" : "other");
        buffer_free(&out);
    }
    free(upstream);
    free(overlay);
    return 0;
}

static int shell_apply(void)
{
    char *upstream = dms_upstream_dir();
    char *overlay = shell_overlay_dir();
    static char names[32][256];
    static char targets[32][PATH_MAX];
    static char files[32][PATH_MAX];
    int count = 0;
    int i;
    int rc = 0;

    if (!fs_is_dir(upstream)) {
        fprintf(stderr, "dms-companion: DMS shell not found at %s\n", upstream);
        free(upstream);
        free(overlay);
        return 1;
    }
    if (shell_collect_all_patches(names, targets, files, &count, 32) != 0) {
        fprintf(stderr, "dms-companion: no shell patches bundled\n");
        free(upstream);
        free(overlay);
        return 1;
    }
    mkdir_p(overlay);
    for (i = 0; i < count; i++) {
        if (shell_ensure_real_parents(overlay, targets[i]) != 0) {
            fprintf(stderr, "dms-companion: cannot prepare overlay path for %s\n", targets[i]);
            rc = 1;
        }
    }
    if (rc == 0 && shell_overlay_sync(upstream, overlay) != 0) {
        fprintf(stderr, "dms-companion: failed to mirror %s into %s\n", upstream, overlay);
        rc = 1;
    }
    for (i = 0; rc == 0 && i < count; i++) {
        char upfile[PATH_MAX];
        char ovfile[PATH_MAX];
        char patchpath[PATH_MAX];
        const char *argv[8];
        Buffer out = {0};
        Buffer err = {0};
        int cmd;

        snprintf(upfile, sizeof(upfile), "%s/%s", upstream, targets[i]);
        snprintf(ovfile, sizeof(ovfile), "%s/%s", overlay, targets[i]);
        snprintf(patchpath, sizeof(patchpath), "%s", files[i]);
        if (!fs_is_dir(upstream) || access(upfile, R_OK) != 0) {
            fprintf(stderr, "dms-companion: patch %s target missing upstream: %s\n",
                    names[i], targets[i]);
            rc = 1;
            break;
        }
        unlink(ovfile);
        {
            const char *cp_argv[] = {"cp", "--", upfile, ovfile, NULL};
            Buffer cout = {0};
            Buffer cerr = {0};
            cmd = run_command(cp_argv, NULL, &cout, &cerr);
            buffer_free(&cout);
            if (cmd != 0) {
                fprintf(stderr, "dms-companion: cannot stage %s\n", targets[i]);
                buffer_free(&cerr);
                rc = 1;
                break;
            }
            buffer_free(&cerr);
        }
        argv[0] = "patch";
        argv[1] = "-d";
        argv[2] = overlay;
        argv[3] = "-p1";
        argv[4] = "--forward";
        argv[5] = "-i";
        argv[6] = patchpath;
        argv[7] = NULL;
        cmd = run_command(argv, NULL, &out, &err);
        if (cmd != 0) {
            fprintf(stderr,
                    "dms-companion: patch %s failed — upstream DMS changed; "
                    "rebase the bundled patch\n", names[i]);
            if (err.data && *err.data) {
                fputs(err.data, stderr);
            }
            rc = 1;
        } else {
            printf("shell patch %s applied to %s\n", names[i], targets[i]);
        }
        buffer_free(&out);
        buffer_free(&err);
    }
    if (rc == 0) {
        char qmlpath[PATH_MAX];
        snprintf(qmlpath, sizeof(qmlpath), "%s/shell.qml", overlay);
        if (!fs_exists(qmlpath)) {
            fprintf(stderr,
                    "dms-companion: overlay has no shell.qml (%s); "
                    "this DMS version may use an embedded shell that cannot be patched. "
                    "Skipping DMS_SHELL_DIR drop-in to avoid breaking dms.service\n",
                    qmlpath);
            rc = 1;
        } else if (shell_write_systemd_dropin(overlay) != 0) {
            fprintf(stderr, "dms-companion: failed to write systemd drop-in\n");
            rc = 1;
        } else {
            puts("shell overlay applied; DMS_SHELL_DIR drop-in ensured");
            if (shell_restart_dms() == 0) {
                puts("dms.service restarted (try-restart)");
            } else {
                puts("note: dms.service was not restarted; run: systemctl --user restart dms");
            }
        }
    }
    free(upstream);
    free(overlay);
    return rc;
}

static int shell_restore(void)
{
    char *upstream = dms_upstream_dir();
    char *overlay = shell_overlay_dir();
    static char names[32][256];
    static char targets[32][PATH_MAX];
    static char files[32][PATH_MAX];
    int count = 0;
    int i;
    int rc = 0;

    if (shell_collect_all_patches(names, targets, files, &count, 32) != 0) {
        fprintf(stderr, "dms-companion: no shell patches bundled\n");
        free(upstream);
        free(overlay);
        return 1;
    }
    for (i = 0; i < count; i++) {
        char upfile[PATH_MAX];
        char ovfile[PATH_MAX];

        snprintf(upfile, sizeof(upfile), "%s/%s", upstream, targets[i]);
        snprintf(ovfile, sizeof(ovfile), "%s/%s", overlay, targets[i]);
        if (!fs_exists(ovfile)) {
            continue;
        }
        unlink(ovfile);
        if (symlink(upfile, ovfile) != 0) {
            fprintf(stderr, "dms-companion: cannot restore %s\n", targets[i]);
            rc = 1;
        } else {
            printf("shell patch %s reverted for %s\n", names[i], targets[i]);
        }
    }
    if (rc == 0) {
        puts("shell patches reverted; overlay entries are symlinks again");
        if (shell_restart_dms() == 0) {
            puts("dms.service restarted (try-restart)");
        }
    }
    free(upstream);
    free(overlay);
    return rc;
}

static int shell_command(int argc, char **argv)
{
    if (argc == 3 && strcmp(argv[2], "status") == 0) {
        return shell_print_status();
    }
    if (argc == 3 && strcmp(argv[2], "apply") == 0) {
        return shell_apply();
    }
    if (argc == 3 && strcmp(argv[2], "restore") == 0) {
        return shell_restore();
    }
    if (argc == 2 || (argc == 3 && strcmp(argv[2], "help") == 0)) {
        fputs("usage: dms-companion shell status|apply|restore\n", stderr);
        return 2;
    }
    fputs("usage: dms-companion shell status|apply|restore\n", stderr);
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
          "  bluetooth key             Follow the machine's hardware BT key\n"
          "  bluetooth daemon          Watch adapter power and save user toggles\n"
          "  bluetooth root-fix        One-time root fix for rfkill and AutoEnable\n"
          "\n"
          "  kitty apply               Refresh kitty.conf so DMS colors reload\n"
          "  kitty daemon              Watch DMS colors and refresh kitty.conf\n"
          "\n"
          "  kvantum apply             Select the Kvantum theme for the DMS mode\n"
          "  kvantum daemon            Watch DMS colors and switch Kvantum theme\n"
          "\n"
          "  greeter sync              Refresh your dms-greeter theme slot once\n"
          "  greeter daemon            Watch DMS theme files and resync the slot\n"
          "\n"
          "  panel status              Print panel config and DMS bar status\n"
          "  panel reload              Re-apply saved panel config to DMS bar IPC\n"
          "  panel enable              Autohide in every condition and apply it to DMS\n"
          "  panel disable             Disable panel autohide and apply it to DMS\n"
          "  panel fullscreen          Autohide only on fullscreen and apply it to DMS\n"
          "  panel delay <ms>          Set reveal delay (0-5000 ms)\n"
          "  panel target <sel> <val>  Choose DMS bar by id, name, or index\n"
          "  panel reveal-corners <on|off|status>\n"
          "                           Restrict hover reveal to the bar corners\n"
          "  panel reveal-corner-size <px>\n"
          "                           Corner reveal zone size (24-1200 px)\n"
          "  panel reveal-ignore <ids|clear|status>\n"
          "                           App id substrings where the bar auto-hides\n"
          "  panel suppress <on|off|toggle|status>\n"
          "                           Manually hide the bar until toggled back\n"
          "\n"
          "  shell status               Show patched-shell overlay state\n"
          "  shell apply                Rebuild the patched DMS shell overlay\n"
          "  shell restore              Revert patched files to upstream symlinks\n"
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
        if (strcmp(argv[2], "key") == 0) {
            return bluetooth_key();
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
    if (strcmp(argv[1], "greeter") == 0) {
        if (strcmp(argv[2], "sync") == 0) {
            char *binary = find_on_path("dms-greeter");
            int rc;

            if (!binary) {
                fputs("dms-companion: dms-greeter not found in PATH\n", stderr);
                return 1;
            }
            rc = greeter_sync_profile(binary);
            free(binary);
            return rc;
        }
        if (strcmp(argv[2], "daemon") == 0) {
            watch_greeter();
            return 0;
        }
    }
    if (strcmp(argv[1], "panel") == 0) {
        return panel_command(argc, argv);
    }
    if (strcmp(argv[1], "shell") == 0) {
        return shell_command(argc, argv);
    }
    usage(stderr);
    return 2;
}
