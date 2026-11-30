#include "companionbridge.h"

#include <QColor>
#include <QCoreApplication>
#include <QDateTime>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QKeySequence>
#include <QProcess>
#include <QProcessEnvironment>
#include <QRegularExpression>
#include <QSaveFile>
#include <QTextStream>

namespace {

constexpr int kLogLimit = 20000;
constexpr int kSplashPreviewMs = 5000;

QStringList captures(const QString &text, const QRegularExpression &pattern)
{
    QStringList result;
    QRegularExpressionMatchIterator it = pattern.globalMatch(text);
    while (it.hasNext()) {
        result.append(it.next().captured(1));
    }
    return result;
}

const char *const kStatusScript =
    "set +e\n"
    "for u in dms-companion-icons.service dms-companion-libreoffice-icons.service "
    "dms-companion-kitty.service dms-companion-kvantum.service dms-companion-bluetooth.service; do\n"
    "  s=$(systemctl --user is-active \"$u\" 2>/dev/null)\n"
    "  [ -z \"$s\" ] && s=inactive\n"
    "  e=$(systemctl --user is-enabled \"$u\" 2>/dev/null)\n"
    "  [ -z \"$e\" ] && e=disabled\n"
    "  key=${u%.service}\n"
    "  key=${key#dms-companion-}\n"
    "  printf '%s.active=%s\\n' \"$key\" \"$s\"\n"
    "  printf '%s.enabled=%s\\n' \"$key\" \"$e\"\n"
    "done\n"
    "mode=$(timeout 3 dms ipc call theme getMode 2>/dev/null | tr -d '\"[:space:]')\n"
    "printf 'mode=%s\\n' \"$mode\"\n"
    "state=\"${XDG_STATE_HOME:-$HOME/.local/state}\"\n"
    "printf 'bluetooth.power=%s\\n' \"$(cat \"$state/bluetooth/power\" 2>/dev/null || true)\"\n";

// Reads live DMS settings/theme through IPC and jq. No config file is written.
const char *const kThemeScript = R"SH(
set +e
mode=$(timeout 3 dms ipc call theme getMode 2>/dev/null | tr -d '"[:space:]')
[ -n "$mode" ] || mode=dark
settings=$(timeout 3 dms ipc call settings dump 2>/dev/null | jq -c '{currentThemeName,customThemeFile,registryThemeVariants}' 2>/dev/null)
[ -n "$settings" ] || settings='{}'
printf 'theme.mode=%s\n' "$mode"
file=$(printf '%s' "$settings" | jq -r '.customThemeFile // empty' 2>/dev/null)
if [ ! -f "$file" ]; then
  name=$(printf '%s' "$settings" | jq -r '.currentThemeName // empty' 2>/dev/null)
  for base in "$HOME/.local/share/dms/themes" "$HOME/.config/dms/themes" /usr/share/dms/themes; do
    if [ -n "$name" ] && [ -f "$base/$name/theme.json" ]; then
      file="$base/$name/theme.json"
      break
    fi
  done
fi
theme='{}'
if [ -f "$file" ]; then
  theme=$(jq -c '.' "$file" 2>/dev/null)
  [ -n "$theme" ] || theme='{}'
fi
jq -n -r --arg mode "$mode" --arg file "$file" --argjson settings "$settings" --argjson theme "$theme" '
  def lightDefaults: {
    primary: "#6750a4", primaryText: "#ffffff", primaryContainer: "#eaddff",
    secondary: "#7d5260", surface: "#f2e5bc", surfaceText: "#4f3829",
    surfaceVariant: "#fbf1c7", surfaceVariantText: "#654735",
    background: "#fbf1c7", backgroundText: "#4f3829", outline: "#7c6f64",
    surfaceContainer: "#f4e8be", surfaceContainerHigh: "#eee0b7",
    surfaceContainerHighest: "#ddccab"
  };
  def darkDefaults: {
    primary: "#a9b665", primaryText: "#1b1b1b", primaryContainer: "#555c34",
    secondary: "#e78a4e", surface: "#1b1b1b", surfaceText: "#ddc7a1",
    surfaceVariant: "#282828", surfaceVariantText: "#d4be98",
    background: "#1d2021", backgroundText: "#ddc7a1", outline: "#a89984",
    surfaceContainer: "#282828", surfaceContainerHigh: "#3c3836",
    surfaceContainerHighest: "#504945"
  };
  (if $mode == "light" then lightDefaults else darkDefaults end) as $d
  | ($settings.customThemeFile // "" | split("/") | .[-2]) as $fileId
  | ($settings.currentThemeName // $fileId // "unknown") as $settingName
  | (if $fileId != "" then $fileId else $settingName end) as $id
  | ($settings.registryThemeVariants[$id][$mode] // $theme.variants.defaults[$mode] // {}) as $variant
  | ($variant.accent // "primary") as $accentName
  | ($variant.flavor // $theme.variants.default // "medium") as $flavor
  | ($theme.variants.accents // [] | map(select(.id == $accentName)) | .[0] // {}) as $accObj
  | ($accObj[$flavor] // {}) as $acc
  | ($theme.variants.flavors // [] | map(select(.id == $flavor)) | .[0] // {}) as $flavorObj
  | ($flavorObj[$mode] // {}) as $fl
  | ($theme.variants.options // [] | map(select(.id == $flavor)) | .[0] // {}) as $optObj
  | ($optObj[$mode] // {}) as $opt
  | ($theme[$mode] // {}) as $root
  | ($root + $fl + $opt + $acc) as $c
  | "name=\($theme.name // $settingName)",
    "id=\($theme.id // $id)",
    "accent=\($accentName)",
    "flavor=\($flavor)",
    "source=\($file)",
    "color.primary=\($c.primary // $d.primary)",
    "color.primaryText=\($c.primaryText // $d.primaryText)",
    "color.primaryContainer=\($c.primaryContainer // $d.primaryContainer)",
    "color.secondary=\($c.secondary // $d.secondary)",
    "color.surface=\($c.surface // $d.surface)",
    "color.surfaceText=\($c.surfaceText // $d.surfaceText)",
    "color.surfaceVariant=\($c.surfaceVariant // $d.surfaceVariant)",
    "color.surfaceVariantText=\($c.surfaceVariantText // $d.surfaceVariantText)",
    "color.background=\($c.background // $d.background)",
    "color.backgroundText=\($c.backgroundText // $d.backgroundText)",
    "color.outline=\($c.outline // $d.outline)",
    "color.surfaceContainer=\($c.surfaceContainer // $d.surfaceContainer)",
    "color.surfaceContainerHigh=\($c.surfaceContainerHigh // $d.surfaceContainerHigh)",
    "color.surfaceContainerHighest=\($c.surfaceContainerHighest // $d.surfaceContainerHighest)"
' </dev/null
)SH";

QVariantMap defaultTheme()
{
    QVariantMap theme;
    theme["mode"] = QStringLiteral("dark");
    theme["name"] = QStringLiteral("DMS");
    theme["id"] = QStringLiteral("default");
    theme["accent"] = QStringLiteral("primary");
    theme["flavor"] = QStringLiteral("medium");
    theme["source"] = QString();
    theme["color.primary"] = QStringLiteral("#6750a4");
    theme["color.primaryText"] = QStringLiteral("#ffffff");
    theme["color.primaryContainer"] = QStringLiteral("#4f4685");
    theme["color.secondary"] = QStringLiteral("#cfc4e1");
    theme["color.surface"] = QStringLiteral("#1b1b1b");
    theme["color.surfaceText"] = QStringLiteral("#ddc7a1");
    theme["color.surfaceVariant"] = QStringLiteral("#282828");
    theme["color.surfaceVariantText"] = QStringLiteral("#d4be98");
    theme["color.background"] = QStringLiteral("#1d2021");
    theme["color.backgroundText"] = QStringLiteral("#ddc7a1");
    theme["color.outline"] = QStringLiteral("#a89984");
    theme["color.surfaceContainer"] = QStringLiteral("#282828");
    theme["color.surfaceContainerHigh"] = QStringLiteral("#3c3836");
    theme["color.surfaceContainerHighest"] = QStringLiteral("#504945");
    const QStringList keys = theme.keys();
    for (const QString &key : keys) {
        if (key.startsWith(QStringLiteral("color."))) {
            theme[key.mid(6)] = theme.value(key);
        }
    }
    return theme;
}

QString cleanedLine(const QString &line)
{
    QString value = line.trimmed();
    if (value.startsWith('"') && value.endsWith('"') && value.size() >= 2) {
        value = value.mid(1, value.size() - 2);
    }
    if (value.startsWith('\'') && value.endsWith('\'') && value.size() >= 2) {
        value = value.mid(1, value.size() - 2);
    }
    return value;
}

bool validToken(const QString &value, int maxLength)
{
    static const QRegularExpression pattern(QStringLiteral("^[A-Za-z0-9_.-]{1,%1}$").arg(maxLength));
    return pattern.match(value).hasMatch();
}

} // namespace

CompanionBridge::CompanionBridge(QObject *parent)
    : QObject(parent), m_theme(defaultTheme())
{
    connect(&m_command, QOverload<int, QProcess::ExitStatus>::of(&QProcess::finished), this,
            &CompanionBridge::onCommandFinished);
    connect(&m_command, &QProcess::errorOccurred, this, &CompanionBridge::onCommandError);
    connect(&m_statusProcess, QOverload<int, QProcess::ExitStatus>::of(&QProcess::finished), this,
            &CompanionBridge::onStatusFinished);
    connect(&m_previewProcess, QOverload<int, QProcess::ExitStatus>::of(&QProcess::finished), this,
            &CompanionBridge::onPreviewFinished);
    connect(&m_previewProcess, &QProcess::errorOccurred, this, [this](QProcess::ProcessError error) {
        if (m_shuttingDown) {
            return;
        }
        if (error == QProcess::FailedToStart) {
            appendLog(QStringLiteral("QuickShell tidak ditemukan / not found"));
            cleanupPreview();
        }
    });
    connect(this, &CompanionBridge::commandFinished, this,
            [this](const QString &label, bool) {
                if (label.startsWith(QStringLiteral("dms-companion panel"))) {
                    emit prefsChanged();
                }
            });
}

CompanionBridge::~CompanionBridge()
{
    m_shuttingDown = true;
    QProcess *processes[] = {&m_command, &m_statusProcess, &m_previewProcess};
    for (QProcess *process : processes) {
        if (process->state() != QProcess::NotRunning) {
            process->kill();
            process->waitForFinished(1000);
        }
    }
    delete m_previewDir;
    m_previewDir = nullptr;
}

QString CompanionBridge::log() const
{
    return m_log;
}

QVariantMap CompanionBridge::splashInfo() const
{
    QVariantMap info;
    const QString path = splashConfigPath();
    info[QStringLiteral("path")] = path;
    info[QStringLiteral("available")] = !path.isEmpty() && QFileInfo(path).isFile();
    if (!info.value(QStringLiteral("available")).toBool()) {
        return info;
    }

    QFile file(path);
    if (!file.open(QIODevice::ReadOnly | QIODevice::Text)) {
        info[QStringLiteral("available")] = false;
        info[QStringLiteral("error")] = file.errorString();
        return info;
    }
    const QString text = QString::fromUtf8(file.readAll());

    const QStringList colors = captures(text, QRegularExpression(
        QStringLiteral(R"DL(color:\s*"(#[0-9a-fA-F]{3,8})")DL")));
    const QStringList sources = captures(text, QRegularExpression(
        QStringLiteral(R"DL(source:\s*"([^"]+)")DL")));
    const QStringList labels = captures(text, QRegularExpression(
        QStringLiteral(R"DL(text:\s*"([^"]+)")DL")));
    const QStringList fonts = captures(text, QRegularExpression(
        QStringLiteral(R"DL(font\.family:\s*"([^"]+)")DL")));
    const QStringList strokes = captures(text, QRegularExpression(
        QStringLiteral(R"DL(strokeStyle\s*=\s*"([^"]+)")DL")));
    const QStringList widths = captures(text, QRegularExpression(
        QStringLiteral(R"DL(lineWidth\s*=\s*([0-9.]+))DL")));
    const QStringList steps = captures(text, QRegularExpression(
        QStringLiteral(R"DL(root\.angle\s*=\s*\(root\.angle\s*\+\s*(\d+))DL")));

    int smallestInterval = -1;
    int largestInterval = -1;
    const QStringList intervals = captures(text, QRegularExpression(
        QStringLiteral(R"DL(interval:\s*(\d+))DL")));
    for (const QString &interval : intervals) {
        bool ok = false;
        const int value = interval.toInt(&ok);
        if (!ok) {
            continue;
        }
        if (smallestInterval < 0 || value < smallestInterval) {
            smallestInterval = value;
        }
        if (value > largestInterval) {
            largestInterval = value;
        }
    }

    info[QStringLiteral("configName")] = QFileInfo(path).absoluteDir().dirName();
    info[QStringLiteral("brand")] = labels.value(0);
    info[QStringLiteral("background")] = colors.value(0);
    info[QStringLiteral("textColor")] = colors.value(1, colors.value(0));
    info[QStringLiteral("logo")] = sources.value(0);
    info[QStringLiteral("footerLogo")] = sources.value(1);
    info[QStringLiteral("fontFamily")] = fonts.value(0);
    info[QStringLiteral("spinnerTrack")] = strokes.value(0);
    info[QStringLiteral("spinnerActive")] = strokes.value(1, strokes.value(0));
    info[QStringLiteral("spinnerWidth")] = widths.value(0);
    info[QStringLiteral("spinnerInterval")] = smallestInterval;
    info[QStringLiteral("spinnerStep")] = steps.value(0);
    info[QStringLiteral("timeoutMs")] = largestInterval;
    info[QStringLiteral("exitOnReady")] =
        text.contains(QStringLiteral("dms ipc call theme getMode")) &&
        text.contains(QStringLiteral("Qt.exit(0)"));
    info[QStringLiteral("versionFromCommand")] =
        QRegularExpression(QStringLiteral(R"DL("dms"\s*,\s*"version")DL")).match(text).hasMatch();
    info[QStringLiteral("bytes")] = static_cast<int>(file.size());
    return info;
}

void CompanionBridge::refreshSplashInfo()
{
    emit splashInfoChanged();
}

QVariantMap CompanionBridge::guiShortcuts() const
{
    QVariantMap shortcuts;
    shortcuts["open"] = QStringLiteral("Ctrl+G");
    shortcuts["refresh"] = QStringLiteral("Ctrl+R");
    shortcuts["apply"] = QStringLiteral("Ctrl+Return");
    shortcuts["bluetooth"] = QStringLiteral("Ctrl+B");

    const QVariantMap stored = readIni(configDir(QStringLiteral("dms-companion-gui")) +
                                       QStringLiteral("/shortcuts.conf"));
    for (auto it = stored.cbegin(); it != stored.cend(); ++it) {
        if (shortcuts.contains(it.key())) {
            shortcuts[it.key()] = it.value();
        }
    }
    return shortcuts;
}

QVariantMap CompanionBridge::niriBinds() const
{
    QVariantMap result;
    result["next"] = QString();
    result["prev"] = QString();
    result["path"] = niriBindsPath();

    QFile file(niriBindsPath());
    if (!file.open(QIODevice::ReadOnly | QIODevice::Text)) {
        return result;
    }
    const QStringList lines = QString::fromUtf8(file.readAll()).split('\n');
    for (const QString &line : lines) {
        if (!line.contains(QStringLiteral("dms-companion")) ||
            !line.contains(QStringLiteral("workspace"))) {
            continue;
        }
        const int brace = line.indexOf('{');
        if (brace <= 0) {
            continue;
        }
        const QString combo = line.left(brace).trimmed();
        if (line.contains(QStringLiteral("\"next\""))) {
            result["next"] = combo;
        } else if (line.contains(QStringLiteral("\"prev\""))) {
            result["prev"] = combo;
        }
    }
    return result;
}

QString CompanionBridge::niriBindsText() const
{
    QFile file(niriBindsPath());
    if (!file.open(QIODevice::ReadOnly | QIODevice::Text)) {
        return QString();
    }
    return QString::fromUtf8(file.readAll());
}

QVariantMap CompanionBridge::panelPrefs() const
{
    QVariantMap prefs;
    prefs["autohide"] = true;
    prefs["reveal_delay"] = 150;
    prefs["selector"] = QStringLiteral("index");
    prefs["value"] = QStringLiteral("0");

    const QVariantMap stored =
        readIni(configDir(QStringLiteral("dms-companion")) + QStringLiteral("/panel.conf"));
    static const QStringList keys = {QStringLiteral("autohide"),
                                     QStringLiteral("reveal_delay"),
                                     QStringLiteral("selector"), QStringLiteral("value")};
    for (const QString &key : keys) {
        if (!stored.contains(key)) {
            continue;
        }
        const QString value = stored.value(key).toString();
        if (key == QStringLiteral("autohide")) {
            if (value == QStringLiteral("true") || value == QStringLiteral("false")) {
                prefs[key] = value == QStringLiteral("true");
            }
        } else if (key == QStringLiteral("reveal_delay")) {
            bool ok = false;
            const int delay = value.toInt(&ok);
            if (ok && delay >= 0 && delay <= 5000) {
                prefs[key] = delay;
            }
        } else if (key == QStringLiteral("selector")) {
            if (value == QStringLiteral("id") || value == QStringLiteral("name") ||
                value == QStringLiteral("index")) {
                prefs[key] = value;
            }
        } else {
            prefs[key] = value;
        }
    }
    return prefs;
}

bool CompanionBridge::setPanelAutohide(bool enabled)
{
    run(QStringList() << QStringLiteral("panel")
                      << (enabled ? QStringLiteral("enable") : QStringLiteral("disable")));
    return true;
}

bool CompanionBridge::setPanelDelay(int delay)
{
    if (delay < 0 || delay > 5000) {
        appendLog(QStringLiteral("delay panel tidak valid / invalid panel delay"));
        return false;
    }
    run(QStringList() << QStringLiteral("panel") << QStringLiteral("delay")
                      << QString::number(delay));
    return true;
}

bool CompanionBridge::setPanelTarget(const QString &selector, const QString &value)
{
    static const QStringList allowed = {QStringLiteral("id"), QStringLiteral("name"),
                                        QStringLiteral("index")};
    if (!allowed.contains(selector) || value.isEmpty() || value.size() > 127) {
        appendLog(QStringLiteral("target panel tidak valid / invalid panel target"));
        return false;
    }
    for (const QChar &c : value) {
        if (!c.isLetterOrNumber() && c != '_' && c != '.' && c != '-') {
            appendLog(QStringLiteral("nilai bar tidak valid / invalid bar value"));
            return false;
        }
    }
    run(QStringList() << QStringLiteral("panel") << QStringLiteral("target") << selector
                      << value);
    return true;
}

QString CompanionBridge::libreOfficeFamily() const
{
    const QString path = configDir(QStringLiteral("dms-companion")) +
                         QStringLiteral("/libreoffice-icons.conf");
    const QString family = readIni(path).value(QStringLiteral("family")).toString();
    return validToken(family, 64) ? family : QStringLiteral("papirus");
}

QString CompanionBridge::companionBinary() const
{
    return resolveBinary();
}

QString CompanionBridge::guiConfigDir() const
{
    return configDir(QStringLiteral("dms-companion-gui"));
}

void CompanionBridge::appendLog(const QString &line)
{
    m_log += QStringLiteral("[%1] %2\n")
                 .arg(QDateTime::currentDateTime().toString(QStringLiteral("HH:mm:ss")), line);
    if (m_log.size() > kLogLimit) {
        m_log = m_log.right(kLogLimit);
    }
    emit logChanged();
}

void CompanionBridge::setBusy(bool busy)
{
    if (m_busy == busy) {
        return;
    }
    m_busy = busy;
    emit busyChanged();
}

void CompanionBridge::startCommand(const QString &program, const QStringList &args,
                                   const QString &label)
{
    if (m_command.state() != QProcess::NotRunning) {
        appendLog(QStringLiteral("perintah masih berjalan / command still running: ") + label);
        return;
    }
    m_commandLabel = label;
    appendLog(QStringLiteral("$ ") + label);
    setBusy(true);
    m_command.start(program, args);
}

void CompanionBridge::run(const QStringList &args)
{
    const QString binary = resolveBinary();
    if (binary.isEmpty()) {
        appendLog(QStringLiteral("dms-companion tidak ditemukan / not found"));
        return;
    }
    startCommand(binary, args, QStringLiteral("dms-companion ") + args.join(' '));
}

void CompanionBridge::runSystemctl(const QStringList &args)
{
    QStringList full;
    full << QStringLiteral("--user");
    full.append(args);
    startCommand(QStringLiteral("systemctl"), full,
                 QStringLiteral("systemctl --user ") + args.join(' '));
}

void CompanionBridge::onCommandFinished(int exitCode, QProcess::ExitStatus exitStatus)
{
    if (m_shuttingDown) {
        return;
    }
    const QString output = QString::fromUtf8(m_command.readAllStandardOutput()).trimmed();
    const QString errors = QString::fromUtf8(m_command.readAllStandardError()).trimmed();
    const bool success = exitStatus == QProcess::NormalExit && exitCode == 0;

    if (!output.isEmpty()) {
        appendLog(output);
    }
    if (!errors.isEmpty()) {
        appendLog(QStringLiteral("error: ") + errors);
    }
    appendLog(success ? QStringLiteral("selesai / done")
                      : QStringLiteral("gagal / failed (exit %1)").arg(exitCode));
    setBusy(false);
    emit commandFinished(m_commandLabel, success, output);
}

void CompanionBridge::onCommandError(QProcess::ProcessError error)
{
    if (m_shuttingDown) {
        return;
    }
    if (error == QProcess::FailedToStart) {
        appendLog(QStringLiteral("gagal menjalankan / failed to start: ") + m_commandLabel);
        setBusy(false);
        emit commandFinished(m_commandLabel, false, QString());
    }
}

void CompanionBridge::refresh()
{
    if (m_statusProcess.state() == QProcess::NotRunning) {
        const QString script = QString::fromUtf8(kStatusScript) + QChar('\n') +
                               QString::fromUtf8(kThemeScript);
        m_statusProcess.start(QStringLiteral("sh"), QStringList() << QStringLiteral("-c")
                                                          << script);
    }
    emit splashInfoChanged();
}

void CompanionBridge::onStatusFinished(int, QProcess::ExitStatus)
{
    if (m_shuttingDown) {
        return;
    }
    const QString output = QString::fromUtf8(m_statusProcess.readAllStandardOutput());
    parseStatus(output);
    parseTheme(output);
}

void CompanionBridge::parseTheme(const QString &output)
{
    QVariantMap next = defaultTheme();
    const QStringList lines = output.split('\n', Qt::SkipEmptyParts);
    for (const QString &line : lines) {
        const int eq = line.indexOf('=');
        if (eq <= 0) {
            continue;
        }
        const QString key = line.left(eq).trimmed();
        const QString value = line.mid(eq + 1).trimmed();
        if (key == QStringLiteral("theme.mode") &&
            (value == QStringLiteral("dark") || value == QStringLiteral("light"))) {
            next[QStringLiteral("mode")] = value;
        } else if (!value.isEmpty() && value.size() <= 256 &&
                   (key.startsWith(QStringLiteral("color.")) || key == QStringLiteral("name") ||
                    key == QStringLiteral("id") || key == QStringLiteral("accent") ||
                    key == QStringLiteral("flavor") || key == QStringLiteral("source"))) {
            next[key] = value;
            if (key.startsWith(QStringLiteral("color."))) {
                next[key.mid(6)] = value;
            }
        }
    }
    if (next != m_theme) {
        m_theme = next;
        emit themeChanged();
    }
}

void CompanionBridge::parseStatus(const QString &output)
{
    QVariantMap next;
    const QStringList lines = output.split('\n', Qt::SkipEmptyParts);
    for (const QString &line : lines) {
        const int eq = line.indexOf('=');
        if (eq <= 0) {
            continue;
        }
        const QString key = line.left(eq).trimmed();
        if (key.startsWith(QStringLiteral("color.")) || key.startsWith(QStringLiteral("theme.")) ||
            key == QStringLiteral("name") || key == QStringLiteral("id") ||
            key == QStringLiteral("accent") || key == QStringLiteral("flavor") ||
            key == QStringLiteral("source")) {
            continue;
        }
        next[key] = line.mid(eq + 1).trimmed();
    }
    if (next != m_status) {
        m_status = next;
        emit statusChanged();
    }
}

QString CompanionBridge::configDir(const QString &name) const
{
    const QByteArray xdg = qgetenv("XDG_CONFIG_HOME");
    const QString base = !xdg.isEmpty() ? QString::fromLocal8Bit(xdg)
                                        : QDir::homePath() + QStringLiteral("/.config");
    return base + '/' + name;
}

QString CompanionBridge::niriBindsPath() const
{
    const QByteArray xdg = qgetenv("XDG_CONFIG_HOME");
    const QString base = !xdg.isEmpty() ? QString::fromLocal8Bit(xdg)
                                        : QDir::homePath() + QStringLiteral("/.config");
    return base + QStringLiteral("/niri/dms/binds.kdl");
}

QVariantMap CompanionBridge::readIni(const QString &path) const
{
    QVariantMap values;
    QFile file(path);
    if (!file.open(QIODevice::ReadOnly | QIODevice::Text)) {
        return values;
    }
    QTextStream stream(&file);
    while (!stream.atEnd()) {
        const QString line = stream.readLine().trimmed();
        if (line.isEmpty() || line.startsWith('#') || line.startsWith('[')) {
            continue;
        }
        const int eq = line.indexOf('=');
        if (eq <= 0) {
            continue;
        }
        values[line.left(eq).trimmed()] = cleanedLine(line.mid(eq + 1));
    }
    return values;
}

bool CompanionBridge::writeIni(const QString &path, const QVariantMap &values) const
{
    if (!QDir().mkpath(QFileInfo(path).absolutePath())) {
        return false;
    }
    QSaveFile file(path);
    if (!file.open(QIODevice::WriteOnly | QIODevice::Truncate | QIODevice::Text)) {
        return false;
    }
    QStringList keys = values.keys();
    keys.sort();
    for (const QString &key : keys) {
        file.write((key + '=' + values.value(key).toString() + '\n').toUtf8());
    }
    file.setPermissions(QFileDevice::ReadOwner | QFileDevice::WriteOwner | QFileDevice::ReadGroup |
                        QFileDevice::ReadOther);
    return file.commit();
}

QString CompanionBridge::splashConfigPath() const
{
    const QByteArray override = qgetenv("DMS_COMPANION_SPLASH_SHELL");
    const QByteArray xdgConfig = qgetenv("XDG_CONFIG_HOME");
    const QString configRoot = !xdgConfig.isEmpty()
                                   ? QString::fromLocal8Bit(xdgConfig)
                                   : QDir::cleanPath(QDir::homePath() + QStringLiteral("/.config"));

    QStringList candidates;
    if (!override.isEmpty()) {
        candidates.append(QString::fromLocal8Bit(override));
    }
    candidates.append(configRoot + QStringLiteral("/quickshell/dms-splash/shell.qml"));
    candidates.append(QStringLiteral("/usr/share/quickshell/dms-splash/shell.qml"));
    candidates.append(QStringLiteral("/etc/xdg/quickshell/dms-splash/shell.qml"));

    for (const QString &candidate : candidates) {
        if (QFileInfo(candidate).isFile()) {
            return candidate;
        }
    }
    return QString();
}

void CompanionBridge::previewSplash()
{
    if (m_previewProcess.state() != QProcess::NotRunning) {
        appendLog(QStringLiteral("pratinjau masih berjalan / preview already running"));
        return;
    }

    const QString source = splashConfigPath();
    if (source.isEmpty()) {
        appendLog(QStringLiteral("konfigurasi splash tidak ditemukan / splash config not found"));
        return;
    }
    QFile sourceFile(source);
    if (!sourceFile.open(QIODevice::ReadOnly | QIODevice::Text)) {
        appendLog(QStringLiteral("gagal membaca splash / cannot read splash: ") + source);
        return;
    }
    QString text = QString::fromUtf8(sourceFile.readAll());

    // Preview uses a temporary copy: ready-exit is neutralised and the long
    // fallback timeout is shortened. The user's shell.qml is never written.
    const int timeout = splashInfo().value(QStringLiteral("timeoutMs"), 60000).toInt();
    if (timeout > 0) {
        const QRegularExpression timeoutPattern(QStringLiteral("interval:\\s*") +
                                                QString::number(timeout));
        text.replace(timeoutPattern,
                     QStringLiteral("interval: %1").arg(kSplashPreviewMs));
    }
    text.replace(QStringLiteral("onExited: Qt.exit(0)"), QStringLiteral("onExited: {}"));

    m_previewDir = new QTemporaryDir(QDir::tempPath() +
                                     QStringLiteral("/dms-companion-splash-XXXXXX"));
    if (!m_previewDir->isValid()) {
        appendLog(QStringLiteral("gagal membuat pratinjau / preview dir failed"));
        delete m_previewDir;
        m_previewDir = nullptr;
        return;
    }
    const QString previewShell = m_previewDir->filePath(QStringLiteral("shell.qml"));
    QFile previewFile(previewShell);
    if (!previewFile.open(QIODevice::WriteOnly | QIODevice::Text)) {
        appendLog(QStringLiteral("gagal menulis pratinjau / preview write failed"));
        cleanupPreview();
        return;
    }
    previewFile.write(text.toUtf8());
    previewFile.close();

    m_previewProcess.setProcessEnvironment(QProcessEnvironment::systemEnvironment());
    appendLog(QStringLiteral("pratinjau splash asli / native splash preview: ") + source);
    setBusy(true);
    m_previewProcess.start(QStringLiteral("quickshell"),
                           QStringList() << QStringLiteral("-p") << previewShell);
}

void CompanionBridge::cleanupPreview()
{
    setBusy(false);
    delete m_previewDir;
    m_previewDir = nullptr;
}

void CompanionBridge::onPreviewFinished(int exitCode, QProcess::ExitStatus exitStatus)
{
    if (m_shuttingDown) {
        return;
    }
    const bool success = exitStatus == QProcess::NormalExit && exitCode == 0;
    appendLog(success ? QStringLiteral("pratinjau selesai / preview done")
                      : QStringLiteral("pratinjau gagal / preview failed (exit %1)").arg(exitCode));
    cleanupPreview();
}

bool CompanionBridge::setGuiShortcut(const QString &name, const QString &sequence)
{
    static const QStringList allowed = {QStringLiteral("open"), QStringLiteral("refresh"),
                                        QStringLiteral("apply"), QStringLiteral("bluetooth")};
    if (!allowed.contains(name)) {
        return false;
    }
    const QKeySequence key = QKeySequence::fromString(sequence, QKeySequence::PortableText);
    if (key.isEmpty()) {
        appendLog(QStringLiteral("shortcut tidak valid / invalid shortcut: ") + sequence);
        return false;
    }
    QVariantMap shortcuts = guiShortcuts();
    shortcuts[name] = key.toString(QKeySequence::PortableText);
    const QString path = configDir(QStringLiteral("dms-companion-gui")) +
                         QStringLiteral("/shortcuts.conf");
    if (!writeIni(path, shortcuts)) {
        appendLog(QStringLiteral("gagal menyimpan shortcut / save failed: ") + path);
        return false;
    }
    appendLog(QStringLiteral("shortcut disimpan / saved: ") + name + '=' +
              shortcuts.value(name).toString());
    emit prefsChanged();
    return true;
}

bool CompanionBridge::setNiriBind(const QString &command, const QString &combo)
{
    if (command != QStringLiteral("next") && command != QStringLiteral("prev")) {
        return false;
    }
    static const QRegularExpression comboPattern(
        QStringLiteral("^[A-Za-z][A-Za-z0-9_]*(\\+[A-Za-z0-9_]+)+$"));
    if (!comboPattern.match(combo).hasMatch()) {
        appendLog(QStringLiteral("keybind Niri tidak valid / invalid Niri bind: ") + combo);
        return false;
    }

    const QString path = niriBindsPath();
    QFile file(path);
    if (!file.open(QIODevice::ReadOnly | QIODevice::Text)) {
        appendLog(QStringLiteral("binds.kdl tidak ditemukan / not found: ") + path);
        return false;
    }
    QStringList lines = QString::fromUtf8(file.readAll()).split('\n');
    const QString needle = QStringLiteral("\"workspace\"") + QStringLiteral(" \"") + command +
                           QStringLiteral("\"");
    int target = -1;
    for (int i = 0; i < lines.size(); ++i) {
        const QString &line = lines.at(i);
        if (!line.contains(QStringLiteral("dms-companion")) || !line.contains(needle)) {
            continue;
        }
        if (target >= 0) {
            appendLog(QStringLiteral("bind workspace ganda / duplicate workspace bind: ") + command);
            return false;
        }
        target = i;
    }
    if (target < 0) {
        appendLog(QStringLiteral("bind workspace tidak ditemukan / no workspace bind: ") + command);
        return false;
    }
    for (int i = 0; i < lines.size(); ++i) {
        if (i == target) {
            continue;
        }
        const int brace = lines.at(i).indexOf('{');
        if (brace > 0 && lines.at(i).left(brace).trimmed() == combo) {
            appendLog(QStringLiteral("keybind sudah dipakai / combo already used: ") + combo);
            return false;
        }
    }

    const int brace = lines.at(target).indexOf('{');
    if (brace < 0) {
        return false;
    }
    lines[target] = QStringLiteral("    ") + combo + QStringLiteral(" ") + lines.at(target).mid(brace);

    const QString backup = path + QStringLiteral(".bak");
    QFile::remove(backup);
    if (!QFile::copy(path, backup)) {
        appendLog(QStringLiteral("gagal backup binds.kdl / backup failed"));
        return false;
    }
    QSaveFile out(path);
    if (!out.open(QIODevice::WriteOnly | QIODevice::Truncate | QIODevice::Text)) {
        return false;
    }
    out.write(lines.join('\n').toUtf8());
    out.setPermissions(QFileDevice::ReadOwner | QFileDevice::WriteOwner | QFileDevice::ReadGroup |
                       QFileDevice::ReadOther);
    if (!out.commit()) {
        appendLog(QStringLiteral("gagal menulis binds.kdl / write failed"));
        return false;
    }
    appendLog(QStringLiteral("bind Niri disimpan / bind saved: ") + combo + QStringLiteral(" -> ") +
              command);
    emit prefsChanged();
    return true;
}

QStringList CompanionBridge::libreOfficeStyles() const
{
    QStringList styles;
    const QString binary = resolveBinary();
    if (binary.isEmpty()) {
        return QStringList() << QStringLiteral("papirus");
    }
    QProcess process;
    process.start(binary, QStringList() << QStringLiteral("libreoffice-icons") << QStringLiteral("list"));
    if (!process.waitForFinished(3000)) {
        process.kill();
        process.waitForFinished(1000);
    }
    const QStringList lines = QString::fromUtf8(process.readAllStandardOutput())
                                  .split('\n', Qt::SkipEmptyParts);
    for (const QString &line : lines) {
        const QString style = line.trimmed();
        if (validToken(style, 64) && !styles.contains(style)) {
            styles.append(style);
        }
    }
    return styles.isEmpty() ? QStringList() << QStringLiteral("papirus") : styles;
}

bool CompanionBridge::setLibreOfficeFamily(const QString &family)
{
    if (!validToken(family, 64)) {
        appendLog(QStringLiteral("nama family tidak valid / invalid family name"));
        return false;
    }
    QVariantMap values;
    values["family"] = family;
    const QString path = configDir(QStringLiteral("dms-companion")) +
                         QStringLiteral("/libreoffice-icons.conf");
    if (!writeIni(path, values)) {
        appendLog(QStringLiteral("gagal menyimpan family / save failed: ") + path);
        return false;
    }
    appendLog(QStringLiteral("family LibreOffice disimpan / LibreOffice family saved: ") + family);
    emit prefsChanged();
    return true;
}

void CompanionBridge::clearLog()
{
    m_log.clear();
    emit logChanged();
}

QString CompanionBridge::resolveBinary() const
{
    const QByteArray env = qgetenv("DMS_COMPANION_BIN");
    if (!env.isEmpty()) {
        const QString candidate = QString::fromLocal8Bit(env);
        if (QFileInfo(candidate).isExecutable()) {
            return candidate;
        }
    }
    const QString local = QCoreApplication::applicationDirPath() +
                          QStringLiteral("/dms-companion");
    if (QFileInfo(local).isExecutable()) {
        return local;
    }
    const QString installed = QStringLiteral("/usr/bin/dms-companion");
    return QFileInfo(installed).isExecutable() ? installed : QString();
}
