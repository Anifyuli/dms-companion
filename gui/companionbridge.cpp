#include "companionbridge.h"

#include <QColor>
#include <QCoreApplication>
#include <QDateTime>
#include <QDir>
#include <QDirIterator>
#include <QFile>
#include <QFileInfo>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QJsonValue>
#include <QProcess>
#include <QProcessEnvironment>
#include <QRegularExpression>
#include <QSaveFile>
#include <QStandardPaths>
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

const char *const kStatusScript = R"SH(
set +e
for u in dms-companion-icons.service dms-companion-libreoffice-icons.service \
         dms-companion-kitty.service dms-companion-kvantum.service \
         dms-companion-bluetooth.service; do
  s=$(systemctl --user is-active "$u" 2>/dev/null)
  [ -z "$s" ] && s=inactive
  e=$(systemctl --user is-enabled "$u" 2>/dev/null)
  [ -z "$e" ] && e=disabled
  key=${u%.service}
  key=${key#dms-companion-}
  printf '%s.active=%s\n' "$key" "$s"
  printf '%s.enabled=%s\n' "$key" "$e"
done
mode=$(timeout 3 dms ipc call theme getMode 2>/dev/null | tr -d '"[:space:]')
printf 'mode=%s\n' "$mode"
dms_version=$(timeout 3 dms version 2>/dev/null | head -n 1 | tr -d '\r')
printf 'dms.version=%s\n' "$dms_version"
adapter=$(gdbus introspect --system --dest org.bluez --object-path /org/bluez --recurse \
          2>/dev/null | grep -o '/org/bluez/hci[0-9][0-9]*' | sort -V | head -n 1)
power=
if [ -n "$adapter" ]; then
  power=$(timeout 3 gdbus call --system --dest org.bluez --object-path "$adapter" \
          --method org.freedesktop.DBus.Properties.Get org.bluez.Adapter1 Powered 2>/dev/null)
  case "$power" in
    *true*) power=true ;;
    *false*) power=false ;;
    *) power= ;;
  esac
fi
state="${XDG_STATE_HOME:-$HOME/.local/state}"
[ -n "$power" ] || power=$(cat "$state/bluetooth/power" 2>/dev/null || true)
printf 'bluetooth.power=%s\n' "$power"
for u in dms.service dms-splash.service niri.service; do
  s=$(systemctl --user is-active "$u" 2>/dev/null)
  [ -z "$s" ] && s=inactive
  e=$(systemctl --user is-enabled "$u" 2>/dev/null)
  [ -z "$e" ] && e=disabled
  key=${u%.service}
  printf 'unit.%s.active=%s\n' "$key" "$s"
  printf 'unit.%s.enabled=%s\n' "$key" "$e"
done
for u in bluetooth.service dms-battery-threshold.service \
         dms-companion-bluetooth-early.service; do
  s=$(systemctl is-active "$u" 2>/dev/null)
  [ -z "$s" ] && s=inactive
  e=$(systemctl is-enabled "$u" 2>/dev/null)
  [ -z "$e" ] && e=disabled
  key=${u%.service}
  printf 'unit.%s.active=%s\n' "$key" "$s"
  printf 'unit.%s.enabled=%s\n' "$key" "$e"
done
comp() {
  k=$1; shift
  if command -v "$1" >/dev/null 2>&1; then
    out=$(timeout 4 "$@" --version 2>/dev/null | head -n 1 | tr -d '\r')
    [ -n "$out" ] || out=installed
    printf 'component.%s=%s\n' "$k" "$out"
  else
    printf 'component.%s=\n' "$k"
  fi
}
comp quickshell quickshell
comp niri niri
comp libreoffice soffice
comp kitty kitty
comp kvantum kvantummanager
comp bluez bluetoothctl
comp flatpak flatpak
)SH";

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
    secondary: "#7d5260", surfaceTint: "#dadec0", surface: "#f2e5bc", surfaceText: "#4f3829",
    surfaceVariant: "#fbf1c7", surfaceVariantText: "#654735",
    background: "#fbf1c7", backgroundText: "#4f3829", outline: "#7c6f64",
    surfaceContainer: "#f4e8be", surfaceContainerHigh: "#eee0b7",
    surfaceContainerHighest: "#ddccab"
  };
  def darkDefaults: {
    primary: "#a9b665", primaryText: "#1b1b1b", primaryContainer: "#555c34",
    secondary: "#e78a4e", surfaceTint: "#374141", surface: "#1b1b1b", surfaceText: "#ddc7a1",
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
    "color.surfaceTint=\($c.surfaceTint // $d.surfaceTint)",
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
    theme["color.surfaceTint"] = QStringLiteral("#374141");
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

struct ShortcutSpec {
    const char *name;
    const char *action;
    const char *description;
};

const ShortcutSpec kShortcutSpecs[] = {
    {"open", "spawn dms-companion-gui", "Open DMS Companion"},
    {"refresh", "spawn dms-companion panel reload", "Refresh DMS Companion"},
    {"apply", "spawn dms-companion flatpak-icons apply", "Apply DMS Companion icons"},
    {"bluetooth", "spawn dms-companion bluetooth toggle", "Toggle DMS Companion Bluetooth"},
};

bool runDmsJson(const QStringList &args, QJsonObject *result, QString *error)
{
    const QString binary = QStandardPaths::findExecutable(QStringLiteral("dms"));
    if (binary.isEmpty()) {
        if (error) {
            *error = QStringLiteral("dms not found");
        }
        return false;
    }

    QProcess process;
    process.start(binary, args);
    if (!process.waitForStarted(3000)) {
        if (error) {
            *error = process.errorString();
        }
        return false;
    }
    if (!process.waitForFinished(5000)) {
        process.kill();
        process.waitForFinished(1000);
        if (error) {
            *error = QStringLiteral("dms keybinds timeout");
        }
        return false;
    }

    QJsonParseError parseError;
    const QJsonDocument document = QJsonDocument::fromJson(process.readAllStandardOutput(),
                                                           &parseError);
    if (!document.isObject()) {
        if (error) {
            const QString stderrText = QString::fromLocal8Bit(process.readAllStandardError()).trimmed();
            *error = stderrText.isEmpty() ? parseError.errorString() : stderrText;
        }
        return false;
    }
    *result = document.object();
    return true;
}

} // namespace

CompanionBridge::CompanionBridge(QObject *parent)
    : QObject(parent), m_theme(loadThemeCache())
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
            appendLog(QStringLiteral("QuickShell not found"));
            cleanupPreview();
        }
    });
    connect(this, &CompanionBridge::commandFinished, this,
            [this](const QString &label, bool) {
                if (label.startsWith(QStringLiteral("dms-companion panel"))) {
                    emit prefsChanged();
                }
            });
    loadCommandLog();
    ensureSplashSetup();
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

void CompanionBridge::ensureSplashSetup()
{
    // First-run bootstrap: users without a Quickshell splash config get the
    // packaged companion splash (driven by prefs.conf) at the conventional
    // path. The dms-splash user unit is created when missing and always
    // re-enabled so the splash actually runs at the next login.
    const QString target = configDir(QStringLiteral("quickshell")) +
                           QStringLiteral("/dms-splash/shell.qml");
    if (!QFileInfo(target).isFile()) {
        const QString source = companionSplashPath();
        if (source.isEmpty()) {
            return;
        }
        QDir().mkpath(QFileInfo(target).absolutePath());
        if (!QFile::copy(source, target)) {
            appendLog(QStringLiteral("splash copy failed: ") + target);
            return;
        }
        appendLog(QStringLiteral("companion splash installed: ") +
                  target);
    }

    syncSplashPrefsFromDetected();

    const QString unitDirPath = configDir(QStringLiteral("systemd/user"));
    const QString unitPath = unitDirPath + QStringLiteral("/dms-splash.service");
    if (!QFileInfo(unitPath).exists()) {
        QDir().mkpath(unitDirPath);
        QFile unit(unitPath);
        if (unit.open(QIODevice::WriteOnly | QIODevice::Text)) {
            unit.write("[Unit]\n"
                       "Description=DMS loading splash (dms-companion)\n"
                       "PartOf=graphical-session.target\n"
                       "After=graphical-session-pre.target\n"
                       "Before=graphical-session.target dms.service\n"
                       "Wants=dms.service\n"
                       "\n"
                       "[Service]\n"
                       "Type=simple\n"
                       "Environment=QS_DISABLE_CRASH_HANDLER=1\n"
                       "Environment=QT_LOGGING_RULES=qt.qpa.services.warning=false\n"
                       "ExecStart=/usr/bin/quickshell --no-duplicate -p %h/.config/quickshell/dms-splash/shell.qml\n"
                       "Restart=on-failure\n"
                       "RestartSec=1\n"
                       "\n"
                       "[Install]\n"
                       "WantedBy=graphical-session.target\n");
        }
    }
    QProcess::execute(QStringLiteral("systemctl"),
                      {QStringLiteral("--user"), QStringLiteral("daemon-reload")});
    QProcess::execute(QStringLiteral("systemctl"),
                      {QStringLiteral("--user"), QStringLiteral("enable"),
                       QStringLiteral("dms-splash.service")});
    emit splashInfoChanged();
}

void CompanionBridge::syncSplashPrefsFromDetected()
{
    // Keep the companion splash 1:1 with the detected Quickshell splash:
    // whenever the detected config is newer than prefs.conf, copy its
    // visual parameters into the prefs the packaged splash consumes.
    const QString detected = splashConfigPath();
    const QString prefsPath = splashPrefsPath();
    if (detected.isEmpty()) {
        return;
    }
    const QFileInfo detInfo(detected);
    QVariantMap values = readIni(prefsPath);
    const QString stamp = QString::number(detInfo.lastModified().toSecsSinceEpoch());
    if (values.value(QStringLiteral("detectedStamp")).toString() == stamp) {
        return;
    }

    QFile file(detected);
    if (!file.open(QIODevice::ReadOnly | QIODevice::Text)) {
        return;
    }
    const QString text = QString::fromUtf8(file.readAll());

    const QStringList colors = captures(text, QRegularExpression(
        QStringLiteral(R"DL(color:\s*"(#[0-9a-fA-F]{6})")DL")));
    const QStringList sources = captures(text, QRegularExpression(
        QStringLiteral(R"DL(source:\s*"([^"]+)")DL")));
    const QStringList labels = captures(text, QRegularExpression(
        QStringLiteral(R"DL(text:\s*"([^"]+)")DL")));
    const QStringList fonts = captures(text, QRegularExpression(
        QStringLiteral(R"DL(font\.family:\s*"([^"]+)")DL")));
    const QStringList strokes = captures(text, QRegularExpression(
        QStringLiteral(R"DL(strokeStyle\s*=\s*"(#[0-9a-fA-F]{6})")DL")));

    auto setHex = [&values](const char *key, const QString &color) {
        if (!color.isEmpty()) {
            values[QLatin1String(key)] = color;
        }
    };
    setHex("bgColor", colors.value(0));
    setHex("textColor", colors.value(1, colors.value(0)));
    setHex("indicatorColor", strokes.value(1, strokes.value(0)));
    if (!fonts.value(0).isEmpty() && fonts.value(0).size() <= 64) {
        values[QStringLiteral("font")] = fonts.value(0);
    }
    if (!labels.value(0).isEmpty() && labels.value(0).size() <= 120) {
        values[QStringLiteral("title")] = labels.value(0);
    }
    QString logo = sources.value(0);
    if (logo.startsWith(QStringLiteral("file://"))) {
        logo = logo.mid(7);
    }
    if (!logo.isEmpty() && logo.size() <= 300) {
        values[QStringLiteral("logo")] = logo;
    }

    // Logo sizes: first source -> logoSize, second -> duxLogoSize.
    int cursor = 0;
    for (int i = 0; i < sources.size() && i < 2; ++i) {
        const int pos = text.indexOf(sources[i], cursor);
        if (pos < 0) {
            break;
        }
        const QRegularExpression widthRe(QStringLiteral(R"DL(width:\s*(\d+))DL"));
        const auto m = widthRe.match(text, pos);
        bool ok = false;
        const int width = m.hasMatch() ? m.captured(1).toInt(&ok) : 0;
        if (ok && width >= 8 && width <= 512) {
            values[QLatin1String(i == 0 ? "logoSize" : "duxLogoSize")] =
                QString::number(width);
        }
        cursor = pos + sources[i].size();
    }

    values[QStringLiteral("layout")] = QStringLiteral("brand");
    values[QStringLiteral("indicator")] = QStringLiteral("spinner");
    values[QStringLiteral("spinnerStyle")] = QStringLiteral("arc");
    values[QStringLiteral("message")] = QString();
    values[QStringLiteral("showVersion")] = QStringLiteral("true");
    values[QStringLiteral("enabled")] = QStringLiteral("true");
    values[QStringLiteral("detectedStamp")] = stamp;

    if (writeIni(prefsPath, values)) {
        appendLog(QStringLiteral("preferensi splash disamakan dengan splash terdeteksi / "
                                 "splash prefs synced from detected splash"));
        emit prefsChanged();
    }
}

void CompanionBridge::refreshSplashInfo()
{
    emit splashInfoChanged();
}

QVariantMap CompanionBridge::guiShortcuts() const
{
    QVariantMap shortcuts;
    for (const ShortcutSpec &spec : kShortcutSpecs) {
        shortcuts[QString::fromLatin1(spec.name)] = QString();
    }

    QJsonObject document;
    if (!runDmsJson(QStringList() << QStringLiteral("keybinds") << QStringLiteral("show")
                                  << QStringLiteral("niri"), &document, nullptr)) {
        return shortcuts;
    }

    const QJsonObject groups = document.value(QStringLiteral("binds")).toObject();
    for (const ShortcutSpec &spec : kShortcutSpecs) {
        const QString action = QString::fromLatin1(spec.action);
        for (auto groupIt = groups.constBegin(); groupIt != groups.constEnd(); ++groupIt) {
            const QJsonArray binds = groupIt.value().toArray();
            for (const QJsonValue &entry : binds) {
                const QJsonObject bind = entry.toObject();
                if (bind.value(QStringLiteral("action")).toString() != action) {
                    continue;
                }
                shortcuts[QString::fromLatin1(spec.name)] =
                    bind.value(QStringLiteral("key")).toString();
                break;
            }
            if (!shortcuts.value(QString::fromLatin1(spec.name)).toString().isEmpty()) {
                break;
            }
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
    result["cooldownMs"] = 150;

    QFile file(niriBindsPath());
    if (!file.open(QIODevice::ReadOnly | QIODevice::Text)) {
        return result;
    }
    const QStringList lines = QString::fromUtf8(file.readAll()).split('\n');
    static const QRegularExpression cooldownPattern(
        QStringLiteral("cooldown-ms=(\\d+)"));
    for (const QString &line : lines) {
        if (!line.contains(QStringLiteral("dms-companion")) ||
            !line.contains(QStringLiteral("workspace"))) {
            continue;
        }
        const int brace = line.indexOf('{');
        if (brace <= 0) {
            continue;
        }
        const QString prefix = line.left(brace).trimmed();
        const QString combo = prefix.section(' ', 0, 0);
        const QRegularExpressionMatch cooldown = cooldownPattern.match(prefix);
        if (cooldown.hasMatch()) {
            result["cooldownMs"] = cooldown.captured(1).toInt();
        }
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
    prefs["fullscreen_only"] = false;
    prefs["reveal_delay"] = 150;
    prefs["selector"] = QStringLiteral("index");
    prefs["value"] = QStringLiteral("0");

    const QVariantMap stored =
        readIni(configDir(QStringLiteral("dms-companion")) + QStringLiteral("/panel.conf"));
    static const QStringList keys = {QStringLiteral("autohide"),
                                     QStringLiteral("fullscreen_only"),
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

bool CompanionBridge::setPanelMode(const QString &mode)
{
    const QString action = mode == QStringLiteral("always")   ? QStringLiteral("enable")
                           : mode == QStringLiteral("fullscreen") ? QStringLiteral("fullscreen")
                                                                 : QStringLiteral("disable");
    run(QStringList() << QStringLiteral("panel") << action);
    return true;
}

bool CompanionBridge::setPanelDelay(int delay)
{
    if (delay < 0 || delay > 5000) {
        appendLog(QStringLiteral("invalid panel delay"));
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
        appendLog(QStringLiteral("invalid panel target"));
        return false;
    }
    for (const QChar &c : value) {
        if (!c.isLetterOrNumber() && c != '_' && c != '.' && c != '-') {
            appendLog(QStringLiteral("invalid bar value"));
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

bool CompanionBridge::openDmsSettings()
{
    return openDmsSettingsWith(QString());
}

bool CompanionBridge::openDmsSettingsWith(const QString &tab)
{
    const QString binary = QStandardPaths::findExecutable(QStringLiteral("dms"));
    if (binary.isEmpty()) {
        appendLog(QStringLiteral("dms not found"));
        return false;
    }
    QStringList args;
    args << QStringLiteral("ipc") << QStringLiteral("call") << QStringLiteral("settings");
    if (tab.isEmpty()) {
        args << QStringLiteral("focusOrToggle");
    } else {
        args << QStringLiteral("focusOrToggleWith") << tab;
    }
    const int exitCode = QProcess::execute(binary, args);
    const bool success = exitCode == 0;
    appendLog(success ? QStringLiteral("opened DMS settings")
                      : QStringLiteral("DMS settings failed (exit %1)")
                             .arg(exitCode));
    return success;
}

void CompanionBridge::appendLog(const QString &line)
{
    const QString entry = QStringLiteral("[%1] %2\n")
                              .arg(QDateTime::currentDateTime().toString(QStringLiteral("HH:mm:ss")),
                                   line);
    m_log += entry;
    if (m_log.size() > kLogLimit) {
        m_log = m_log.right(kLogLimit);
    }
    const QString path = commandLogPath();
    QDir().mkpath(QFileInfo(path).absolutePath());
    QFile file(path);
    if (file.open(QIODevice::Append | QIODevice::Text)) {
        file.write(entry.toUtf8());
    }
    emit logChanged();
}

void CompanionBridge::loadCommandLog()
{
    QFile file(commandLogPath());
    if (!file.open(QIODevice::ReadOnly | QIODevice::Text)) {
        return;
    }
    QString history = QString::fromUtf8(file.readAll());
    if (history.size() > kLogLimit) {
        history = history.right(kLogLimit);
    }
    if (!history.isEmpty()) {
        m_log = history;
        emit logChanged();
    }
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
        appendLog(QStringLiteral("command still running: ") + label);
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
        appendLog(QStringLiteral("dms-companion not found"));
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
    appendLog(success ? QStringLiteral("done")
                      : QStringLiteral("failed (exit %1)").arg(exitCode));
    setBusy(false);
    emit commandFinished(m_commandLabel, success, output);
}

void CompanionBridge::onCommandError(QProcess::ProcessError error)
{
    if (m_shuttingDown) {
        return;
    }
    if (error == QProcess::FailedToStart) {
        appendLog(QStringLiteral("failed to start: ") + m_commandLabel);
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
        writeIni(themeCachePath(), next);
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

QString CompanionBridge::commandLogPath() const
{
    const QByteArray xdg = qgetenv("XDG_STATE_HOME");
    const QString base = !xdg.isEmpty() ? QString::fromLocal8Bit(xdg)
                                        : QDir::homePath() + QStringLiteral("/.local/state");
    return base + QStringLiteral("/dms-companion-gui/commands.log");
}

QString CompanionBridge::themeCachePath() const
{
    return configDir(QStringLiteral("dms-companion-gui")) +
           QStringLiteral("/theme.conf");
}

QVariantMap CompanionBridge::loadThemeCache() const
{
    const QVariantMap cached = readIni(themeCachePath());
    if (cached.isEmpty()) {
        return defaultTheme();
    }
    QVariantMap theme = defaultTheme();
    for (auto it = cached.constBegin(); it != cached.constEnd(); ++it) {
        theme[it.key()] = it.value();
    }
    return theme;
}

QString CompanionBridge::splashPrefsPath() const
{
    const QByteArray xdg = qgetenv("XDG_CONFIG_HOME");
    const QString base = !xdg.isEmpty() ? QString::fromLocal8Bit(xdg)
                                        : QDir::homePath() + QStringLiteral("/.config");
    return base + QStringLiteral("/dms-companion-gui/prefs.conf");
}

QString CompanionBridge::companionSplashPath() const
{
    const QByteArray override = qgetenv("DMS_COMPANION_SPLASH");
    QStringList candidates;
    if (!override.isEmpty()) {
        candidates.append(QString::fromLocal8Bit(override));
    }
    candidates.append(QCoreApplication::applicationDirPath() +
                      QStringLiteral("/../share/dms-companion/splash/shell.qml"));
    candidates.append(QStringLiteral("/usr/local/share/dms-companion/splash/shell.qml"));
    candidates.append(QStringLiteral("/usr/share/dms-companion/splash/shell.qml"));
    for (const QString &candidate : candidates) {
        if (QFileInfo(candidate).isFile()) {
            return candidate;
        }
    }
    return QString();
}

QString CompanionBridge::detectDistroLogo() const
{
    QString id;
    QFile osr(QStringLiteral("/etc/os-release"));
    if (osr.open(QIODevice::ReadOnly | QIODevice::Text)) {
        while (!osr.atEnd()) {
            const QString line = QString::fromUtf8(osr.readLine()).trimmed();
            if (line.startsWith(QStringLiteral("ID="))) {
                id = line.mid(3).trimmed();
                break;
            }
        }
    }

    QStringList candidates;
    if (id == QStringLiteral("fedora")) {
        candidates << QStringLiteral("/usr/share/icons/hicolor/256x256/apps/fedora-logo-icon.png")
                   << QStringLiteral("/usr/share/icons/hicolor/scalable/apps/fedora-logo-icon.svg")
                   << QStringLiteral("/usr/share/pixmaps/fedora-logo-icon.png");
    } else if (id == QStringLiteral("arch")) {
        candidates << QStringLiteral("/usr/share/pixmaps/archlinux.png")
                   << QStringLiteral("/usr/share/icons/hicolor/256x256/apps/archlinux-icon.png");
    } else if (id == QStringLiteral("ubuntu")) {
        candidates << QStringLiteral("/usr/share/icons/hicolor/256x256/apps/ubuntu-logo-icon.png")
                   << QStringLiteral("/usr/share/pixmaps/ubuntu-logo-icon.png");
    }
    for (const QString &candidate : candidates) {
        if (QFileInfo(candidate).isFile()) {
            return QStringLiteral("file://") + candidate;
        }
    }

    // Generic fallback: first *logo* image found in the usual icon dirs.
    const QStringList dirs = {QStringLiteral("/usr/share/pixmaps"),
                              QStringLiteral("/usr/share/icons/hicolor/256x256/apps"),
                              QStringLiteral("/usr/share/icons/hicolor/scalable/apps")};
    for (const QString &dir : dirs) {
        QDirIterator it(dir, {QStringLiteral("*logo*.png"), QStringLiteral("*logo*.svg")},
                        QDir::Files, QDirIterator::NoIteratorFlags);
        if (it.hasNext()) {
            return QStringLiteral("file://") + it.next();
        }
    }
    return QString();
}

QString CompanionBridge::detectDuxLogo() const
{
    QStringList candidates;
    candidates << QStringLiteral("/usr/share/quickshell/dms/assets/danklogo.svg")
               << QStringLiteral("/usr/share/dankdesktop/assets/danklogo.svg")
               << QStringLiteral("/usr/share/quickshell/dms/assets/logo.svg");
    for (const QString &candidate : candidates) {
        if (QFileInfo(candidate).isFile()) {
            return QStringLiteral("file://") + candidate;
        }
    }
    QDirIterator it(QStringLiteral("/usr/share/quickshell"),
                    {QStringLiteral("*logo*.svg"), QStringLiteral("*logo*.png")},
                    QDir::Files, QDirIterator::Subdirectories);
    if (it.hasNext()) {
        return QStringLiteral("file://") + it.next();
    }
    return QString();
}

QVariantMap CompanionBridge::splashPrefs() const
{
    QVariantMap prefs;
    prefs[QStringLiteral("enabled")] = true;
    prefs[QStringLiteral("theme")] = QStringLiteral("dark");
    prefs[QStringLiteral("accent")] = QStringLiteral("#8ab4f8");
    prefs[QStringLiteral("title")] = QStringLiteral("DMS Companion");
    prefs[QStringLiteral("message")] = QStringLiteral("Desktop starting…");
    prefs[QStringLiteral("duration")] = 1800;
    prefs[QStringLiteral("layout")] = QStringLiteral("center");
    prefs[QStringLiteral("logo")] = QString();
    prefs[QStringLiteral("font")] = QString();
    prefs[QStringLiteral("bgColor")] = QString();
    prefs[QStringLiteral("textColor")] = QString();
    prefs[QStringLiteral("logoDistro")] = detectDistroLogo();
    prefs[QStringLiteral("logoDux")] = detectDuxLogo();
    prefs[QStringLiteral("indicator")] = QStringLiteral("bar");
    prefs[QStringLiteral("logoSize")] = 0;
    prefs[QStringLiteral("duxLogoSize")] = 0;
    prefs[QStringLiteral("indicatorColor")] = QString();
    prefs[QStringLiteral("spinnerStyle")] = QStringLiteral("arc");
    prefs[QStringLiteral("showVersion")] = QStringLiteral("false");
    prefs[QStringLiteral("splashAvailable")] = !companionSplashPath().isEmpty();

    const QVariantMap stored = readIni(splashPrefsPath());
    const QString enabled = stored.value(QStringLiteral("enabled")).toString();
    if (enabled == QStringLiteral("true") || enabled == QStringLiteral("false")) {
        prefs[QStringLiteral("enabled")] = enabled == QStringLiteral("true");
    }
    const QString theme = stored.value(QStringLiteral("theme")).toString();
    if (theme == QStringLiteral("dark") || theme == QStringLiteral("light") ||
        theme == QStringLiteral("system") || theme == QStringLiteral("accent")) {
        prefs[QStringLiteral("theme")] = theme;
    }
    const QString layout = stored.value(QStringLiteral("layout")).toString();
    if (layout == QStringLiteral("center") || layout == QStringLiteral("minimal") ||
        layout == QStringLiteral("bottom") || layout == QStringLiteral("brand")) {
        prefs[QStringLiteral("layout")] = layout;
    }
    const QString logo = stored.value(QStringLiteral("logo")).toString();
    if (logo.length() <= 300) {
        prefs[QStringLiteral("logo")] = logo;
    }
    const QString font = stored.value(QStringLiteral("font")).toString();
    if (font.length() <= 64) {
        prefs[QStringLiteral("font")] = font;
    }
    static const QRegularExpression hexColor(QStringLiteral("^#[0-9a-fA-F]{6}$"));
    for (const char *key : {"bgColor", "textColor"}) {
        const QString color = stored.value(QLatin1String(key)).toString();
        if (hexColor.match(color).hasMatch()) {
            prefs[QLatin1String(key)] = color;
        }
    }
    const QString indicator = stored.value(QStringLiteral("indicator")).toString();
    if (indicator == QStringLiteral("bar") || indicator == QStringLiteral("spinner") ||
        indicator == QStringLiteral("none")) {
        prefs[QStringLiteral("indicator")] = indicator;
    }
    bool logoSizeOk = false;
    const int logoSize = stored.value(QStringLiteral("logoSize")).toInt(&logoSizeOk);
    if (logoSizeOk && (logoSize == 0 || (logoSize >= 32 && logoSize <= 256))) {
        prefs[QStringLiteral("logoSize")] = logoSize;
    }
    bool duxLogoSizeOk = false;
    const int duxLogoSize = stored.value(QStringLiteral("duxLogoSize")).toInt(&duxLogoSizeOk);
    if (duxLogoSizeOk && (duxLogoSize == 0 || (duxLogoSize >= 8 && duxLogoSize <= 256))) {
        prefs[QStringLiteral("duxLogoSize")] = duxLogoSize;
    }
    const QString indicatorColor = stored.value(QStringLiteral("indicatorColor")).toString();
    if (indicatorColor.isEmpty() || hexColor.match(indicatorColor).hasMatch()) {
        prefs[QStringLiteral("indicatorColor")] = indicatorColor;
    }
    const QString spinnerStyle = stored.value(QStringLiteral("spinnerStyle")).toString();
    if (spinnerStyle == QStringLiteral("arc") || spinnerStyle == QStringLiteral("dots") ||
        spinnerStyle == QStringLiteral("pulse")) {
        prefs[QStringLiteral("spinnerStyle")] = spinnerStyle;
    }
    const QString showVersion = stored.value(QStringLiteral("showVersion")).toString();
    if (showVersion == QStringLiteral("true") || showVersion == QStringLiteral("false")) {
        prefs[QStringLiteral("showVersion")] = showVersion;
    }
    const QString accent = stored.value(QStringLiteral("accent")).toString();
    if (hexColor.match(accent).hasMatch()) {
        prefs[QStringLiteral("accent")] = accent;
    }
    const QString title = stored.value(QStringLiteral("title")).toString();
    if (!title.isEmpty() && title.length() <= 120) {
        prefs[QStringLiteral("title")] = title;
    }
    const QString message = stored.value(QStringLiteral("message")).toString();
    if (message.length() <= 120) {
        prefs[QStringLiteral("message")] = message;
    }
    bool ok = false;
    const int duration = stored.value(QStringLiteral("duration")).toString().toInt(&ok);
    if (ok && duration >= 200 && duration <= 15000) {
        prefs[QStringLiteral("duration")] = duration;
    }
    return prefs;
}

bool CompanionBridge::setSplashPref(const QString &key, const QString &value)
{
    const QString v = value.trimmed();
    bool valid = false;
    if (key == QStringLiteral("enabled")) {
        valid = v == QStringLiteral("true") || v == QStringLiteral("false");
    } else if (key == QStringLiteral("theme")) {
        valid = v == QStringLiteral("dark") || v == QStringLiteral("light") ||
                v == QStringLiteral("system") || v == QStringLiteral("accent");
    } else if (key == QStringLiteral("layout")) {
        valid = v == QStringLiteral("center") || v == QStringLiteral("minimal") ||
                v == QStringLiteral("bottom") || v == QStringLiteral("brand");
    } else if (key == QStringLiteral("accent")) {
        static const QRegularExpression hexColor(QStringLiteral("^#[0-9a-fA-F]{6}$"));
        valid = hexColor.match(v).hasMatch();
    } else if (key == QStringLiteral("logo")) {
        valid = v.length() <= 300;
    } else if (key == QStringLiteral("font")) {
        valid = v.length() <= 64;
    } else if (key == QStringLiteral("bgColor") || key == QStringLiteral("textColor")) {
        static const QRegularExpression hexColor(QStringLiteral("^#[0-9a-fA-F]{6}$"));
        valid = v.isEmpty() || hexColor.match(v).hasMatch();
    } else if (key == QStringLiteral("indicator")) {
        valid = v == QStringLiteral("bar") || v == QStringLiteral("spinner") ||
                v == QStringLiteral("none");
    } else if (key == QStringLiteral("logoSize")) {
        bool ok = false;
        const int size = v.toInt(&ok);
        valid = ok && (size == 0 || (size >= 32 && size <= 256));
    } else if (key == QStringLiteral("duxLogoSize")) {
        bool ok = false;
        const int size = v.toInt(&ok);
        valid = ok && (size == 0 || (size >= 8 && size <= 256));
    } else if (key == QStringLiteral("indicatorColor")) {
        static const QRegularExpression hexColor(QStringLiteral("^#[0-9a-fA-F]{6}$"));
        valid = v.isEmpty() || hexColor.match(v).hasMatch();
    } else if (key == QStringLiteral("spinnerStyle")) {
        valid = v == QStringLiteral("arc") || v == QStringLiteral("dots") ||
                v == QStringLiteral("pulse");
    } else if (key == QStringLiteral("showVersion")) {
        valid = v == QStringLiteral("true") || v == QStringLiteral("false");
    } else if (key == QStringLiteral("title")) {
        valid = !v.isEmpty() && v.length() <= 120;
    } else if (key == QStringLiteral("message")) {
        valid = v.length() <= 120;
    } else if (key == QStringLiteral("duration")) {
        bool ok = false;
        const int duration = v.toInt(&ok);
        valid = ok && duration >= 200 && duration <= 15000;
    }
    if (!valid) {
        appendLog(QStringLiteral("invalid splash pref: ") +
                  key + QStringLiteral("=") + v);
        return false;
    }

    QVariantMap values = readIni(splashPrefsPath());
    values[key] = v;
    if (!writeIni(splashPrefsPath(), values)) {
        appendLog(QStringLiteral("splash prefs save failed"));
        return false;
    }
    appendLog(QStringLiteral("splash pref saved: ") + key +
              QStringLiteral("=") + v);
    emit prefsChanged();
    return true;
}

void CompanionBridge::resetSplashPrefs()
{
    const QString path = splashPrefsPath();
    if (QFileInfo(path).exists() && !QFile::remove(path)) {
        appendLog(QStringLiteral("splash prefs reset failed"));
        return;
    }
    appendLog(QStringLiteral("splash prefs reset to defaults"));
    emit prefsChanged();
}

void CompanionBridge::previewSplash(const QVariantMap &overrides)
{
    if (m_previewProcess.state() != QProcess::NotRunning) {
        appendLog(QStringLiteral("preview already running"));
        return;
    }

    // The active Quickshell dms-splash stays the primary splash; the packaged
    // companion splash is only a fallback when no active config exists.
    const QString companionSplash = companionSplashPath();
    const QString activeSplash = splashConfigPath();
    QString source = !activeSplash.isEmpty() ? activeSplash : companionSplash;
    if (source.isEmpty()) {
        appendLog(QStringLiteral("splash config not found"));
        return;
    }

    m_previewDir = new QTemporaryDir(QDir::tempPath() +
                                     QStringLiteral("/dms-companion-splash-XXXXXX"));
    if (!m_previewDir->isValid()) {
        appendLog(QStringLiteral("preview dir failed"));
        delete m_previewDir;
        m_previewDir = nullptr;
        return;
    }

    QProcessEnvironment env = QProcessEnvironment::systemEnvironment();
    QStringList args;
    QString label = source;

    if (!companionSplash.isEmpty() && source == companionSplash) {
        // The companion splash reads prefs.conf; preview uses a capped-duration
        // copy so the real saved config stays untouched.
        const QVariantMap prefs = splashPrefs();
        QVariantMap values;
        values[QStringLiteral("enabled")] = QStringLiteral("true");
        values[QStringLiteral("theme")] = prefs.value(QStringLiteral("theme")).toString();
        values[QStringLiteral("accent")] = prefs.value(QStringLiteral("accent")).toString();
        values[QStringLiteral("title")] = prefs.value(QStringLiteral("title")).toString();
        values[QStringLiteral("message")] = prefs.value(QStringLiteral("message")).toString();
        values[QStringLiteral("layout")] = prefs.value(QStringLiteral("layout")).toString();
        for (const char *key : {"logo", "font", "bgColor", "textColor", "indicator",
                                "logoSize", "duxLogoSize", "indicatorColor", "spinnerStyle",
                                "showVersion"}) {
            values[QLatin1String(key)] = prefs.value(QLatin1String(key)).toString();
        }
        const int duration = prefs.value(QStringLiteral("duration")).toInt();
        values[QStringLiteral("duration")] =
            QString::number(qMin(duration > 0 ? duration : kSplashPreviewMs,
                                kSplashPreviewMs));
        // Draft overrides from the GUI let the preview reflect unsaved edits.
        for (const char *key : {"enabled", "theme", "layout", "accent", "title",
                                "message", "duration", "logo", "font", "bgColor",
                                "textColor", "indicator", "logoSize", "duxLogoSize",
                                "indicatorColor", "spinnerStyle", "showVersion"}) {
            const QVariant ov = overrides.value(QLatin1String(key));
            if (ov.isValid()) {
                values[QLatin1String(key)] = ov.toString();
            }
        }
        if (overrides.contains(QStringLiteral("enabled"))) {
            values[QStringLiteral("enabled")] =
                overrides.value(QStringLiteral("enabled")).toBool() ? QStringLiteral("true")
                                                                  : QStringLiteral("false");
        }
        if (overrides.contains(QStringLiteral("showVersion"))) {
            values[QStringLiteral("showVersion")] =
                overrides.value(QStringLiteral("showVersion")).toBool()
                    ? QStringLiteral("true")
                    : QStringLiteral("false");
        }
        const QString previewPrefs = m_previewDir->filePath(QStringLiteral("prefs.conf"));
        if (!writeIni(previewPrefs, values)) {
            appendLog(QStringLiteral("preview write failed"));
            cleanupPreview();
            return;
        }
        env.insert(QStringLiteral("DMS_COMPANION_SPLASH_CONFIG"), previewPrefs);
        args << QStringLiteral("-p") << companionSplash;
        label = companionSplash + QStringLiteral(" (prefs preview)");
    } else {
        QFile sourceFile(source);
        if (!sourceFile.open(QIODevice::ReadOnly | QIODevice::Text)) {
            appendLog(QStringLiteral("cannot read splash: ") + source);
            cleanupPreview();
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

        const QString previewShell =
            m_previewDir->filePath(QStringLiteral("shell.qml"));
        QFile previewFile(previewShell);
        if (!previewFile.open(QIODevice::WriteOnly | QIODevice::Text)) {
            appendLog(QStringLiteral("preview write failed"));
            cleanupPreview();
            return;
        }
        previewFile.write(text.toUtf8());
        previewFile.close();
        args << QStringLiteral("-p") << previewShell;
    }

    m_previewProcess.setProcessEnvironment(env);
    appendLog(QStringLiteral("native splash preview: ") + label);
    setBusy(true);
    m_previewProcess.start(QStringLiteral("quickshell"), args);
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
    appendLog(success ? QStringLiteral("preview done")
                      : QStringLiteral("preview failed (exit %1)").arg(exitCode));
    cleanupPreview();
}

bool CompanionBridge::setGuiShortcut(const QString &name, const QString &sequence)
{
    const ShortcutSpec *spec = nullptr;
    for (const ShortcutSpec &candidate : kShortcutSpecs) {
        if (name == QLatin1String(candidate.name)) {
            spec = &candidate;
            break;
        }
    }
    if (!spec) {
        return false;
    }

    const QString key = sequence.trimmed();
    static const QRegularExpression comboPattern(
        QStringLiteral("^[A-Za-z][A-Za-z0-9_]*(\\+[A-Za-z0-9_]+)+$"));
    if (!comboPattern.match(key).hasMatch()) {
        appendLog(QStringLiteral("invalid DMS shortcut: ") + key);
        return false;
    }

    QStringList args;
    args << QStringLiteral("keybinds") << QStringLiteral("set") << QStringLiteral("niri")
         << key << QString::fromLatin1(spec->action)
         << QStringLiteral("--desc") << QString::fromLatin1(spec->description)
         << QStringLiteral("--json");
    const QString oldKey = guiShortcuts().value(name).toString();
    if (!oldKey.isEmpty() && oldKey != key) {
        args << QStringLiteral("--replace-key") << oldKey;
    }

    QJsonObject result;
    QString error;
    if (!runDmsJson(args, &result, &error)) {
        appendLog(QStringLiteral("DMS keybind set failed: ") + error);
        return false;
    }
    if (!result.value(QStringLiteral("success")).toBool()) {
        const QString detail = result.value(QStringLiteral("error")).toString();
        appendLog(QStringLiteral("DMS keybind set failed: ") +
                  (detail.isEmpty() ? key : detail));
        return false;
    }

    appendLog(QStringLiteral("DMS keybind saved: ") + key + QStringLiteral(" -> ") +
              QString::fromLatin1(spec->action));
    emit prefsChanged();
    return true;
}

bool CompanionBridge::clearGuiShortcut(const QString &name)
{
    const ShortcutSpec *spec = nullptr;
    for (const ShortcutSpec &candidate : kShortcutSpecs) {
        if (name == QLatin1String(candidate.name)) {
            spec = &candidate;
            break;
        }
    }
    if (!spec) {
        return false;
    }

    const QString key = guiShortcuts().value(name).toString();
    if (key.isEmpty()) {
        return true;
    }

    QJsonObject result;
    QString error;
    const QStringList args = QStringList() << QStringLiteral("keybinds")
                                           << QStringLiteral("remove")
                                           << QStringLiteral("niri") << key
                                           << QStringLiteral("--json");
    if (!runDmsJson(args, &result, &error)) {
        appendLog(QStringLiteral("DMS keybind remove failed: ") + error);
        return false;
    }
    if (!result.value(QStringLiteral("success")).toBool()) {
        const QString detail = result.value(QStringLiteral("error")).toString();
        appendLog(QStringLiteral("DMS keybind remove failed: ") +
                  (detail.isEmpty() ? key : detail));
        return false;
    }
    appendLog(QStringLiteral("DMS keybind removed: ") + key);
    emit prefsChanged();
    return true;
}

bool CompanionBridge::validateShortcuts()
{
    QJsonObject document;
    QString error;
    if (!runDmsJson(QStringList() << QStringLiteral("keybinds") << QStringLiteral("show")
                                  << QStringLiteral("niri"), &document, &error)) {
        appendLog(QStringLiteral("keybind validation failed: ") + error);
        emit validationDone(false);
        return false;
    }
    if (!document.contains(QStringLiteral("binds"))) {
        appendLog(QStringLiteral("keybind validation failed: no binds"));
        emit validationDone(false);
        return false;
    }
    appendLog(QStringLiteral("DMS keybinds valid: niri"));
    emit prefsChanged();
    emit validationDone(true);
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
        appendLog(QStringLiteral("invalid Niri bind: ") + combo);
        return false;
    }

    const QString path = niriBindsPath();
    QFile file(path);
    if (!file.open(QIODevice::ReadOnly | QIODevice::Text)) {
        appendLog(QStringLiteral("binds.kdl not found: ") + path);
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
            appendLog(QStringLiteral("duplicate workspace bind: ") + command);
            return false;
        }
        target = i;
    }
    if (target < 0) {
        appendLog(QStringLiteral("no workspace bind: ") + command);
        return false;
    }
    for (int i = 0; i < lines.size(); ++i) {
        if (i == target) {
            continue;
        }
        const int brace = lines.at(i).indexOf('{');
        if (brace > 0 && lines.at(i).left(brace).trimmed().section(' ', 0, 0) == combo) {
            appendLog(QStringLiteral("combo already used: ") + combo);
            return false;
        }
    }

    const int brace = lines.at(target).indexOf('{');
    if (brace < 0) {
        return false;
    }
    const QString oldPrefix = lines.at(target).left(brace).trimmed();
    const int space = oldPrefix.indexOf(' ');
    const QString attributes = space > 0 ? oldPrefix.mid(space).trimmed() : QString();
    QString prefix = combo;
    if (!attributes.isEmpty()) {
        prefix += ' ' + attributes;
    }
    lines[target] = QStringLiteral("    ") + prefix + QStringLiteral(" ") +
                    lines.at(target).mid(brace);

    const QString backup = path + QStringLiteral(".bak");
    QFile::remove(backup);
    if (!QFile::copy(path, backup)) {
        appendLog(QStringLiteral("binds.kdl backup failed"));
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
        appendLog(QStringLiteral("binds.kdl write failed"));
        return false;
    }
    appendLog(QStringLiteral("bind saved: ") + combo + QStringLiteral(" -> ") +
              command);
    emit prefsChanged();
    return true;
}

bool CompanionBridge::setNiriCooldown(int milliseconds)
{
    if (milliseconds < 0 || milliseconds > 5000) {
        appendLog(QStringLiteral("cooldown out of range"));
        return false;
    }

    const QString path = niriBindsPath();
    QFile file(path);
    if (!file.open(QIODevice::ReadOnly | QIODevice::Text)) {
        appendLog(QStringLiteral("binds.kdl not found: ") + path);
        return false;
    }
    QStringList lines = QString::fromUtf8(file.readAll()).split('\n');
    static const QRegularExpression cooldownPattern(
        QStringLiteral("cooldown-ms=\\d+"));
    int updated = 0;
    for (int i = 0; i < lines.size(); ++i) {
        const QString &line = lines.at(i);
        if (!line.contains(QStringLiteral("dms-companion")) ||
            !line.contains(QStringLiteral("workspace"))) {
            continue;
        }
        const int brace = line.indexOf('{');
        if (brace <= 0) {
            continue;
        }
        QString prefix = line.left(brace).trimmed();
        prefix.replace(cooldownPattern, QString());
        const QString combo = prefix.section(' ', 0, 0).trimmed();
        if (combo.isEmpty()) {
            continue;
        }
        const int space = prefix.indexOf(' ');
        const QString attributes = space > 0 ? prefix.mid(space).trimmed() : QString();
        prefix = combo + QStringLiteral(" cooldown-ms=%1").arg(milliseconds);
        if (!attributes.isEmpty()) {
            prefix += ' ' + attributes;
        }
        lines[i] = QStringLiteral("    ") + prefix + QStringLiteral(" ") +
                   line.mid(brace);
        ++updated;
    }
    if (updated == 0) {
        appendLog(QStringLiteral("no workspace bind"));
        return false;
    }

    const QString backup = path + QStringLiteral(".bak");
    QFile::remove(backup);
    if (!QFile::copy(path, backup)) {
        appendLog(QStringLiteral("binds.kdl backup failed"));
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
        appendLog(QStringLiteral("binds.kdl write failed"));
        return false;
    }
    appendLog(QStringLiteral("cooldown saved: %1 ms").arg(milliseconds));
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
        appendLog(QStringLiteral("invalid family name"));
        return false;
    }
    QVariantMap values;
    values["family"] = family;
    const QString path = configDir(QStringLiteral("dms-companion")) +
                         QStringLiteral("/libreoffice-icons.conf");
    if (!writeIni(path, values)) {
        appendLog(QStringLiteral("libreoffice-icons.conf save failed: ") + path);
        return false;
    }
    appendLog(QStringLiteral("LibreOffice family saved: ") + family);
    emit prefsChanged();
    return true;
}

void CompanionBridge::clearLog()
{
    m_log.clear();
    QFile::remove(commandLogPath());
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
