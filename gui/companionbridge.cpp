#include "companionbridge.h"

#include <QColor>
#include <QCoreApplication>
#include <QDateTime>
#include <QDir>
#include <QDirIterator>
#include <QFile>
#include <QFileInfo>
#include <QHash>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QClipboard>
#include <QGuiApplication>
#include <QJsonValue>
#include <QLocale>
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
         dms-companion-papirus-icons.service \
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
rel_json="${XDG_CACHE_HOME:-$HOME/.cache}/dms/releases.json"
dms_codename=
if [ -f "$rel_json" ]; then
  dms_codename=$(jq -r --arg v "${dms_version#dms v}" \
    '.releases[]? | select(.version == $v) | .codename' "$rel_json" 2>/dev/null | head -n 1)
fi
printf 'dms.codename=%s\n' "$dms_codename"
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
pv=$(rpm -q --qf '%{VERSION}-%{RELEASE}' papirus-icon-theme 2>/dev/null)
[ -n "$pv" ] || pv=$(pacman -Q papirus-icon-theme 2>/dev/null | awk '{print $2}')
[ -n "$pv" ] || pv=$(dpkg-query -W -f='${Version}' papirus-icon-theme 2>/dev/null)
printf 'component.papirus=%s\n' "$pv"
panel_conf="${XDG_CONFIG_HOME:-$HOME/.config}/dms-companion/panel.conf"
panel_sel=$(sed -n 's/^selector=//p' "$panel_conf" 2>/dev/null | tail -n 1)
panel_val=$(sed -n 's/^value=//p' "$panel_conf" 2>/dev/null | tail -n 1)
[ -n "$panel_sel" ] || panel_sel=index
[ -n "$panel_val" ] || panel_val=0
panel_pos=$(timeout 3 dms ipc call bar getPosition "$panel_sel" "$panel_val" 2>/dev/null | tr -d '"[:space:]')
printf 'dms.bar.position=%s\n' "$panel_pos"
dms_settings="${XDG_CONFIG_HOME:-$HOME/.config}/dms/settings.json"
if [ -f "$dms_settings" ]; then
  jq -r --arg sel "$panel_sel" --arg val "$panel_val" '
    (if $sel == "index" then .barConfigs[($val|tonumber)]
     else (.barConfigs // [] | map(select(.[$sel] == $val)) | .[0]) end) as $bar |
    "dms.bar.revealCornersOnly=\(($bar.revealCornersOnly // false) | tostring)",
    "dms.bar.revealCornerSize=\(($bar.revealCornerSize // 160) | tostring)",
    "dms.bar.revealIgnoreApps=\((($bar.revealIgnoreApps // []) | join(",")))",
    "dms.bar.revealSuppressed=\(($bar.revealSuppressed // false) | tostring)"' \
    "$dms_settings" 2>/dev/null ||
    printf '%s\n' 'dms.bar.revealCornersOnly=unknown' 'dms.bar.revealCornerSize=unknown' 'dms.bar.revealIgnoreApps=unknown' 'dms.bar.revealSuppressed=unknown'
else
  printf '%s\n' 'dms.bar.revealCornersOnly=false' 'dms.bar.revealCornerSize=160' 'dms.bar.revealIgnoreApps=' 'dms.bar.revealSuppressed=false'
fi
shell_dir="${XDG_DATA_HOME:-$HOME/.local/share}/dms-shell/companion"
shell_patched=true
for f in Modules/DBar/DBarBody.qml Common/KeyUtils.js; do
  up="/usr/share/quickshell/dms/$f"
  ov="$shell_dir/$f"
  if [ -L "$ov" ] || [ ! -f "$ov" ] || [ ! -f "$up" ] || cmp -s "$ov" "$up"; then
    shell_patched=false
    break
  fi
done
printf 'dms.shell.patched=%s\n' "$shell_patched"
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
    primary: "#45707a", primaryText: "#f8f1de", primaryContainer: "#56828d",
    secondary: "#a85a26", surfaceTint: "#e0d3ac", surface: "#f6ebc9", surfaceText: "#4f3829",
    surfaceVariant: "#f3e7bd", surfaceVariantText: "#6d5136",
    background: "#e9d9ae", backgroundText: "#4f3829", outline: "#a68f6b",
    surfaceContainer: "#eee2b8", surfaceContainerHigh: "#e6d5a9",
    surfaceContainerHighest: "#dcc693"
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
    "color.surfaceContainerLow=\($c.surfaceContainerLow // "")",
    "color.surfaceContainerLowest=\($c.surfaceContainerLowest // "")",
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
    : QObject(parent), m_theme(loadThemeCache()), m_activeCompositor(detectCompositor())
{
    connect(&m_command, QOverload<int, QProcess::ExitStatus>::of(&QProcess::finished), this,
            &CompanionBridge::onCommandFinished);
    connect(&m_command, &QProcess::errorOccurred, this, &CompanionBridge::onCommandError);
    connect(&m_detachedCommand,
            QOverload<int, QProcess::ExitStatus>::of(&QProcess::finished), this,
            &CompanionBridge::onDetachedFinished);
    connect(&m_statusProcess, QOverload<int, QProcess::ExitStatus>::of(&QProcess::finished), this,
            &CompanionBridge::onStatusFinished);
    connect(&m_previewProcess, QOverload<int, QProcess::ExitStatus>::of(&QProcess::finished), this,
            &CompanionBridge::onPreviewFinished);
    connect(&m_daemonLogProcess, QOverload<int, QProcess::ExitStatus>::of(&QProcess::finished), this,
            &CompanionBridge::onDaemonLogFinished);
    connect(&m_previewProcess, &QProcess::errorOccurred, this, [this](QProcess::ProcessError error) {
        if (m_shuttingDown) {
            return;
        }
        if (error == QProcess::FailedToStart) {
            appendLog(lt("quickshellNotFound"));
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
    syncLauncherIcon(m_theme.value(QStringLiteral("color.primary")).toString());
    ensureSplashSetup();
}

CompanionBridge::~CompanionBridge()
{
    m_shuttingDown = true;
    QProcess *processes[] = {&m_command, &m_detachedCommand, &m_statusProcess,
                             &m_previewProcess, &m_daemonLogProcess};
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
            appendLog(lt("splashCopyFailed") + target);
            return;
        }
        appendLog(lt("splashInstalled") + target);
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
        appendLog(lt("splashPrefsSynced"));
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

QStringList CompanionBridge::compositorProcessNames() const
{
    QProcess process;
    process.start(QStringLiteral("ps"),
                  QStringList() << QStringLiteral("-eo") << QStringLiteral("comm="));
    if (!process.waitForStarted(2000) || !process.waitForFinished(3000)) {
        return {};
    }
    QStringList names;
    const QStringList lines = QString::fromUtf8(process.readAllStandardOutput())
                                  .split('\n', Qt::SkipEmptyParts);
    for (const QString &line : lines) {
        names.append(line.trimmed());
    }
    return names;
}

bool CompanionBridge::compositorProcessIs(const QString &name) const
{
    return compositorProcessNames().contains(name);
}

QString CompanionBridge::detectCompositor() const
{
    if (qEnvironmentVariableIsSet("NIRI_SOCKET")) {
        return QStringLiteral("niri");
    }
    // Miracle WM also exports SWAYSOCK/I3SOCK for i3/sway compatibility, so
    // its own socket must be checked before the sway branch below.
    if (qEnvironmentVariableIsSet("MIRACLESOCK")) {
        return QStringLiteral("miracle");
    }
    if (qEnvironmentVariableIsSet("MANGO_INSTANCE_SIGNATURE")) {
        return QStringLiteral("mangowc");
    }
    if (qEnvironmentVariableIsSet("HYPRLAND_INSTANCE_SIGNATURE")) {
        return QStringLiteral("hyprland");
    }
    if (qEnvironmentVariableIsSet("SWAYSOCK") || qEnvironmentVariableIsSet("I3SOCK")) {
        // Scroll is a sway fork sharing the sway IPC environment; the
        // compositor process name is the only reliable way to tell them
        // apart.
        return compositorProcessIs(QStringLiteral("scroll"))
                   ? QStringLiteral("scroll")
                   : QStringLiteral("sway");
    }
    // No compositor socket in the environment (e.g. the GUI was launched
    // outside the session): fall back to the running compositor processes.
    static const struct {
        const char *process;
        const char *id;
    } kCompositors[] = {
        {"niri", "niri"},           {"Hyprland", "hyprland"},
        {"hyprland", "hyprland"},   {"sway", "sway"},
        {"scroll", "scroll"},       {"miracle-wm", "miracle"},
        {"mango", "mangowc"},
    };
    const QStringList names = compositorProcessNames();
    for (const auto &entry : kCompositors) {
        if (names.contains(QLatin1String(entry.process))) {
            return QLatin1String(entry.id);
        }
    }
    return QString();
}

bool CompanionBridge::providerSupportsBindWrite(const QString &provider) const
{
    // `dms keybinds set` only writes niri binds.kdl, the Hyprland Lua binds
    // and the MangoWC binds.conf. Sway, Scroll and Miracle WM keep their
    // keybinds in user-owned compositor configs, so they stay read-only.
    return provider == QLatin1String("niri") ||
           provider == QLatin1String("hyprland") ||
           provider == QLatin1String("mangowc");
}

QString CompanionBridge::workspaceBindAction(const QString &provider,
                                             const QString &command) const
{
    if (provider == QLatin1String("mangowc")) {
        return QStringLiteral("spawn,dms-companion,workspace,") + command;
    }
    if (provider == QLatin1String("niri")) {
        return QStringLiteral("spawn dms-companion workspace ") + command;
    }
    // Hyprland binds are Lua dispatchers; `exec ...` is normalized to
    // hl.dsp.exec_cmd by `dms keybinds set`.
    return QStringLiteral("exec dms-companion workspace ") + command;
}

QVariantList CompanionBridge::bindProviders() const
{
    static const struct {
        const char *id;
        const char *name;
    } kProviders[] = {
        {"niri", "Niri"},       {"sway", "Sway"},
        {"hyprland", "Hyprland"}, {"mangowc", "MangoWC"},
        {"scroll", "Scroll"},   {"miracle", "Miracle WM"},
    };
    QVariantList providers;
    for (const auto &entry : kProviders) {
        const QString id = QLatin1String(entry.id);
        QVariantMap provider;
        provider[QStringLiteral("id")] = id;
        provider[QStringLiteral("name")] = QString::fromLatin1(entry.name);
        provider[QStringLiteral("active")] = id == m_activeCompositor;
        provider[QStringLiteral("writable")] = providerSupportsBindWrite(id);
        providers.append(provider);
    }
    return providers;
}

namespace {

bool isCompanionWorkspaceAction(const QString &action, const QString &command)
{
    // Matches the spawn action across providers: "spawn dms-companion
    // workspace next" (niri/sway-style), "spawn,dms-companion,workspace,next"
    // (mangowc) and hl.dsp.exec_cmd("dms-companion workspace next") (hyprland).
    if (!action.contains(QStringLiteral("dms-companion")) ||
        !action.contains(QStringLiteral("workspace"))) {
        return false;
    }
    static const QRegularExpression nextPattern(QStringLiteral("\\bnext\\b"));
    static const QRegularExpression prevPattern(QStringLiteral("\\bprev\\b"));
    return (command == QLatin1String("next") ? nextPattern : prevPattern)
        .match(action).hasMatch();
}

} // namespace

QVariantMap CompanionBridge::providerWorkspaceBinds(const QString &provider) const
{
    QVariantMap result;
    result[QStringLiteral("provider")] = provider;
    result[QStringLiteral("next")] = QString();
    result[QStringLiteral("prev")] = QString();
    result[QStringLiteral("cooldownMs")] = 0;
    result[QStringLiteral("writable")] = providerSupportsBindWrite(provider);
    result[QStringLiteral("active")] = provider == m_activeCompositor;
    result[QStringLiteral("error")] = QString();

    QJsonObject document;
    QString error;
    if (!runDmsJson(QStringList() << QStringLiteral("keybinds")
                                  << QStringLiteral("show") << provider,
                      &document, &error)) {
        result[QStringLiteral("error")] = error;
        return result;
    }

    // Providers may ship several aliases for the same action (Page keys,
    // letter keys, wheel scroll). Keep every key in *Keys so a later save
    // can collapse them, and pick a keyboard Page_* combo for display.
    QStringList nextKeys;
    QStringList prevKeys;
    QString nextKey;
    QString prevKey;
    int nextScore = -1;
    int prevScore = -1;
    const auto score = [](const QString &key) {
        if (key.contains(QLatin1String("Wheel"))) {
            return 0;
        }
        if (key.contains(QLatin1String("Page"))) {
            return 2;
        }
        return 1;
    };

    const QJsonObject groups = document.value(QStringLiteral("binds")).toObject();
    for (auto groupIt = groups.constBegin(); groupIt != groups.constEnd(); ++groupIt) {
        const QJsonArray binds = groupIt.value().toArray();
        for (const QJsonValue &entry : binds) {
            const QJsonObject bind = entry.toObject();
            const QString action = bind.value(QStringLiteral("action")).toString();
            const QString key = bind.value(QStringLiteral("key")).toString();
            if (key.isEmpty()) {
                continue;
            }
            const QJsonValue cooldownJson =
                bind.value(QStringLiteral("cooldownMs"));
            if (cooldownJson.isDouble() && cooldownJson.toInt() > 0) {
                result[QStringLiteral("cooldownMs")] = cooldownJson.toInt();
            }
            if (isCompanionWorkspaceAction(action, QStringLiteral("next"))) {
                nextKeys.append(key);
                const int s = score(key);
                if (s > nextScore) {
                    nextScore = s;
                    nextKey = key;
                }
            } else if (isCompanionWorkspaceAction(action, QStringLiteral("prev"))) {
                prevKeys.append(key);
                const int s = score(key);
                if (s > prevScore) {
                    prevScore = s;
                    prevKey = key;
                }
            }
        }
    }
    result[QStringLiteral("next")] = nextKey;
    result[QStringLiteral("prev")] = prevKey;
    result[QStringLiteral("nextKeys")] = nextKeys;
    result[QStringLiteral("prevKeys")] = prevKeys;
    return result;
}

QVariantMap CompanionBridge::workspaceBinds(const QString &provider) const
{
    return providerWorkspaceBinds(provider);
}

bool CompanionBridge::setWorkspaceBind(const QString &provider, const QString &command,
                                       const QString &combo)
{
    if (command != QStringLiteral("next") && command != QStringLiteral("prev")) {
        return false;
    }
    if (!providerSupportsBindWrite(provider)) {
        appendLog(lt("compositorBindWriteUnsupported") + provider);
        return false;
    }
    static const QRegularExpression comboPattern(
        QStringLiteral("^[A-Za-z][A-Za-z0-9_]*(\\+[A-Za-z0-9_]+)*$"));
    if (!comboPattern.match(combo).hasMatch()) {
        appendLog(lt("invalidBind") + combo);
        return false;
    }

    const QString action = workspaceBindAction(provider, command);
    const QVariantMap current = providerWorkspaceBinds(provider);
    const QStringList oldKeys =
        current.value(command + QStringLiteral("Keys")).toStringList();

    // The combo may already be bound (re-saving the same value); only write
    // when it is not, then drop every other alias so one combo remains.
    if (!oldKeys.contains(combo)) {
        QStringList args{QStringLiteral("keybinds"), QStringLiteral("set"),
                         provider, combo, action, QStringLiteral("--json")};
        // Keep the existing cooldown on niri binds when rebinding.
        const int cooldown = current.value(QStringLiteral("cooldownMs")).toInt();
        if (provider == QLatin1String("niri") && cooldown > 0) {
            args << QStringLiteral("--cooldown-ms") << QString::number(cooldown);
        }
        QJsonObject result;
        QString error;
        if (!runDmsJson(args, &result, &error)) {
            appendLog(lt("dmsKeybindSetFailed") + error);
            return false;
        }
        if (!result.value(QStringLiteral("success")).toBool()) {
            const QString detail = result.value(QStringLiteral("error")).toString();
            appendLog(lt("dmsKeybindSetFailed") +
                      (detail.isEmpty() ? combo : detail));
            return false;
        }
    }

    for (const QString &oldKey : oldKeys) {
        if (oldKey.isEmpty() || oldKey == combo) {
            continue;
        }
        QJsonObject removed;
        QString removeError;
        runDmsJson(QStringList() << QStringLiteral("keybinds")
                                 << QStringLiteral("remove") << provider
                                 << oldKey << QStringLiteral("--json"),
                   &removed, &removeError);
    }

    appendLog(lt("dmsKeybindSaved") + combo + QStringLiteral(" -> ") +
              provider + QStringLiteral(" ") + command);
    emit prefsChanged();
    return true;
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
        appendLog(lt("invalidPanelDelay"));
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
        appendLog(lt("invalidPanelTarget"));
        return false;
    }
    for (const QChar &c : value) {
        if (!c.isLetterOrNumber() && c != '_' && c != '.' && c != '-') {
            appendLog(lt("invalidBarValue"));
            return false;
        }
    }
    run(QStringList() << QStringLiteral("panel") << QStringLiteral("target") << selector
                      << value);
    return true;
}

bool CompanionBridge::setPanelCornerReveal(bool on)
{
    run(QStringList() << QStringLiteral("panel") << QStringLiteral("reveal-corners")
                      << (on ? QStringLiteral("on") : QStringLiteral("off")));
    return true;
}

bool CompanionBridge::setPanelCornerSize(int pixels)
{
    if (pixels < 24 || pixels > 1200) {
        appendLog(lt("invalidPanelCorner"));
        return false;
    }
    run(QStringList() << QStringLiteral("panel") << QStringLiteral("reveal-corner-size")
                      << QString::number(pixels));
    return true;
}

bool CompanionBridge::setPanelRevealIgnore(const QString &list)
{
    QString cleaned;
    const QStringList parts = list.split(',', Qt::SkipEmptyParts);
    for (const QString &part : parts) {
        const QString token = part.trimmed();
        if (token.isEmpty()) {
            continue;
        }
        if (token.size() > 128) {
            appendLog(lt("invalidPanelRevealIgnore"));
            return false;
        }
        for (const QChar &c : token) {
            if (!c.isLetterOrNumber() && c != '.' && c != '_' && c != '-') {
                appendLog(lt("invalidPanelRevealIgnore"));
                return false;
            }
        }
        if (!cleaned.isEmpty()) {
            cleaned += ',';
        }
        cleaned += token;
    }
    run(QStringList() << QStringLiteral("panel") << QStringLiteral("reveal-ignore")
                      << (cleaned.isEmpty() ? QStringLiteral("clear") : cleaned));
    return true;
}

bool CompanionBridge::setPanelSuppress(bool suppressed)
{
    run(QStringList() << QStringLiteral("panel") << QStringLiteral("suppress")
                      << (suppressed ? QStringLiteral("on") : QStringLiteral("off")));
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
        appendLog(lt("dmsNotFound"));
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
    appendLog(success ? lt("openedDmsSettings")
                      : lt("dmsSettingsFailed").arg(exitCode));
    return success;
}


namespace {
struct LogText {
    const char *key;
    const char *id;
    const char *en;
    const char *es;
    const char *ja;
    const char *zh;
};

const LogText kLogTexts[] = {
    {"quickshellNotFound", "QuickShell tidak ditemukan", "QuickShell not found",
     "QuickShell no encontrado", "QuickShell が見つかりません", "未找到 Quickshell"},
    {"splashCopyFailed", "gagal menyalin splash: ", "splash copy failed: ",
     "error al copiar el splash: ", "スプラッシュのコピーに失敗: ", "复制启动画面失败："},
    {"splashInstalled", "splash companion terpasang: ", "companion splash installed: ",
     "splash companion instalado: ", "companion スプラッシュをインストール: ", "已安装 companion 启动画面："},
    {"splashPrefsSynced", "preferensi splash disamakan dengan splash terdeteksi",
     "splash prefs synced from detected splash",
     "preferencias de splash sincronizadas con la detectada",
     "スプラッシュ設定を検出値に同期しました",
     "启动画面偏好已与检测到的画面同步"},
    {"invalidPanelDelay", "delay panel tidak valid", "invalid panel delay",
     "retardo de panel no válido", "パネル遅延が無効です", "面板延迟无效"},
    {"invalidPanelTarget", "target panel tidak valid", "invalid panel target",
     "objetivo de panel no válido", "パネルターゲットが無効です", "面板目标无效"},
    {"invalidBarValue", "nilai bar tidak valid", "invalid bar value",
     "valor de barra no válido", "バー値が無効です", "栏位值无效"},
    {"invalidPanelCorner", "ukuran zona sudut tidak valid", "invalid corner zone size",
     "tamaño de zona de esquina no válido", "コーナーゾーンサイズが無効です", "角落区域大小无效"},
    {"invalidPanelRevealIgnore", "daftar app id tidak valid", "invalid app id list",
     "lista de id de app no válida", "アプリ ID リストが無効です", "应用 ID 列表无效"},
    {"dmsNotFound", "dms tidak ditemukan", "dms not found",
     "dms no encontrado", "dms が見つかりません", "未找到 dms"},
    {"openedDmsSettings", "pengaturan DMS dibuka", "opened DMS settings",
     "ajustes de DMS abiertos", "DMS 設定を開きました", "已打开 DMS 设置"},
    {"dmsSettingsFailed", "pengaturan DMS gagal (exit %1)", "DMS settings failed (exit %1)",
     "ajustes de DMS fallaron (exit %1)", "DMS 設定に失敗しました (exit %1)", "DMS 设置失败（退出码 %1）"},
    {"commandRunning", "perintah masih berjalan: ", "command still running: ",
     "comando aún en ejecución: ", "コマンド実行中: ", "命令仍在运行："},
    {"dmsCompanionNotFound", "dms-companion tidak ditemukan", "dms-companion not found",
     "dms-companion no encontrado", "dms-companion が見つかりません", "未找到 dms-companion"},
    {"logError", "error: ", "error: ", "error: ", "エラー: ", "错误："},
    {"done", "selesai", "done", "listo", "完了", "完成"},
    {"failedExit", "gagal (exit %1)", "failed (exit %1)", "falló (exit %1)",
     "失敗しました (exit %1)", "失败（退出码 %1）"},
    {"failedToStart", "gagal memulai: ", "failed to start: ", "error al iniciar: ",
     "起動に失敗しました: ", "启动失败："},
    {"invalidSplashPref", "preferensi splash tidak valid: ", "invalid splash pref: ",
     "preferencia de splash no válida: ", "無効なスプラッシュ設定: ", "启动画面偏好无效："},
    {"splashPrefsSaveFailed", "gagal menyimpan preferensi splash", "splash prefs save failed",
     "error al guardar preferencias de splash", "スプラッシュ設定の保存に失敗",
     "启动画面偏好保存失败"},
    {"splashPrefSaved", "preferensi splash tersimpan: ", "splash pref saved: ",
     "preferencia de splash guardada: ", "スプラッシュ設定を保存: ", "启动画面偏好已保存："},
    {"splashPrefsResetFailed", "gagal mereset preferensi splash", "splash prefs reset failed",
     "error al restablecer preferencias de splash", "スプラッシュ設定のリセットに失敗",
     "启动画面偏好重置失败"},
    {"splashPrefsReset", "preferensi splash dikembalikan ke default", "splash prefs reset to defaults",
     "preferencias de splash restablecidas", "スプラッシュ設定をデフォルトにリセット",
     "启动画面偏好已恢复默认"},
    {"previewRunning", "pratinjau sudah berjalan", "preview already running",
     "vista previa ya en ejecución", "プレビューは既に実行中です", "预览已在运行"},
    {"splashConfigNotFound", "konfigurasi splash tidak ditemukan", "splash config not found",
     "configuración de splash no encontrada", "スプラッシュ設定が見つかりません",
     "未找到启动画面配置"},
    {"previewDirFailed", "direktori pratinjau gagal", "preview dir failed",
     "error en el directorio de vista previa", "プレビュー用ディレクトリに失敗",
     "预览目录失败"},
    {"previewWriteFailed", "gagal menulis pratinjau", "preview write failed",
     "error al escribir la vista previa", "プレビューの書き込みに失敗",
     "预览写入失败"},
    {"cannotReadSplash", "tidak dapat membaca splash: ", "cannot read splash: ",
     "no se puede leer el splash: ", "スプラッシュを読み込めません: ", "无法读取启动画面："},
    {"nativePreview", "pratinjau splash native: ", "native splash preview: ",
     "vista previa nativa del splash: ", "ネイティブスプラッシュプレビュー: ",
     "原生启动画面预览："},
    {"previewDone", "pratinjau selesai", "preview done", "vista previa lista",
     "プレビュー完了", "预览完成"},
    {"previewFailed", "pratinjau gagal (exit %1)", "preview failed (exit %1)",
     "vista previa falló (exit %1)", "プレビュー失敗 (exit %1)", "预览失败（退出码 %1）"},
    {"invalidDmsShortcut", "shortcut DMS tidak valid: ", "invalid DMS shortcut: ",
     "atajo de DMS no válido: ", "無効な DMS ショートカット: ", "DMS 快捷键无效："},
    {"dmsKeybindSetFailed", "gagal mengatur keybind DMS: ", "DMS keybind set failed: ",
     "error al establecer el keybind de DMS: ", "DMS キーバインド設定に失敗: ",
     "设置 DMS 键位绑定失败："},
    {"dmsKeybindSaved", "keybind DMS tersimpan: ", "DMS keybind saved: ",
     "keybind de DMS guardado: ", "DMS キーバインドを保存: ", "DMS 键位绑定已保存："},
    {"dmsKeybindRemoveFailed", "gagal menghapus keybind DMS: ", "DMS keybind remove failed: ",
     "error al quitar el keybind de DMS: ", "DMS キーバインド削除に失敗: ",
     "移除 DMS 键位绑定失败："},
    {"dmsKeybindRemoved", "keybind DMS dihapus: ", "DMS keybind removed: ",
     "keybind de DMS eliminado: ", "DMS キーバインドを削除: ", "DMS 键位绑定已移除："},
    {"keybindValidationFailed", "validasi keybind gagal: ", "keybind validation failed: ",
     "validación de keybind falló: ", "キーバインド検証に失敗: ", "键位绑定验证失败："},
    {"keybindNoBinds", "validasi keybind gagal: tidak ada binds", "keybind validation failed: no binds",
     "validación de keybind falló: sin binds", "キーバインド検証に失敗: binds がありません",
     "键位绑定验证失败：没有绑定"},
    {"dmsKeybindsValid", "keybind DMS valid: niri", "DMS keybinds valid: niri",
     "keybinds de DMS válidos: niri", "DMS キーバインドは有効です: niri", "DMS 键位绑定有效：niri"},
    {"invalidNiriBind", "bind Niri tidak valid: ", "invalid Niri bind: ",
     "bind de Niri no válido: ", "無効な Niri バインド: ", "Niri 绑定无效："},
    {"invalidBind", "keybind tidak valid: ", "invalid keybind: ",
     "keybind no válido: ", "無効なキーバインド: ", "键位绑定无效："},
    {"compositorBindWriteUnsupported",
     "penulisan keybind compositor ini belum didukung: ",
     "writing keybinds is not supported for this compositor: ",
     "escritura de keybinds no compatible con este compositor: ",
     "このコンポジターではキーバインドの書き込みは未対応です: ",
     "此合成器暂不支持写入键位绑定："},
    {"bindsKdlNotFound", "binds.kdl tidak ditemukan: ", "binds.kdl not found: ",
     "binds.kdl no encontrado: ", "binds.kdl が見つかりません: ", "未找到 binds.kdl："},
    {"duplicateWorkspaceBind", "bind workspace duplikat: ", "duplicate workspace bind: ",
     "bind de workspace duplicado: ", "ワークスペースバインドが重複: ", "工作区绑定重复："},
    {"noWorkspaceBind", "tidak ada bind workspace", "no workspace bind",
     "sin bind de workspace", "ワークスペースバインドがありません", "没有工作区绑定"},
    {"comboAlreadyUsed", "combo sudah digunakan: ", "combo already used: ",
     "combo ya en uso: ", "コンボは既に使用されています: ", "组合键已被占用："},
    {"bindsBackupFailed", "backup binds.kdl gagal", "binds.kdl backup failed",
     "error al respaldar binds.kdl", "binds.kdl のバックアップに失敗",
     "binds.kdl 备份失败"},
    {"bindsWriteFailed", "gagal menulis binds.kdl", "binds.kdl write failed",
     "error al escribir binds.kdl", "binds.kdl の書き込みに失敗", "binds.kdl 写入失败"},
    {"bindSaved", "bind tersimpan: ", "bind saved: ", "bind guardado: ",
     "バインドを保存: ", "绑定已保存："},
    {"cooldownOutOfRange", "cooldown di luar rentang", "cooldown out of range",
     "cooldown fuera de rango", "クールダウンが範囲外です", "冷却时间超出范围"},
    {"cooldownSaved", "cooldown tersimpan: %1 ms", "cooldown saved: %1 ms",
     "cooldown guardado: %1 ms", "クールダウンを保存: %1 ms", "冷却时间已保存：%1 毫秒"},
    {"invalidFamilyName", "nama family tidak valid", "invalid family name",
     "nombre de familia no válido", "無効なファミリー名", "族名无效"},
    {"loConfSaveFailed", "gagal menyimpan libreoffice-icons.conf: ",
     "libreoffice-icons.conf save failed: ", "error al guardar libreoffice-icons.conf: ",
     "libreoffice-icons.conf の保存に失敗: ", "libreoffice-icons.conf 保存失败："},
    {"loFamilySaved", "family LibreOffice tersimpan: ", "LibreOffice family saved: ",
     "familia de LibreOffice guardada: ", "LibreOffice ファミリーを保存: ",
     "LibreOffice 族已保存："},
};
} // namespace

QString CompanionBridge::systemLanguage() const
{
    const QString name = QLocale::system().name();
    const QString prefix = name.left(2).toLower();
    if (prefix == QLatin1String("id") || prefix == QLatin1String("es") ||
        prefix == QLatin1String("ja") || prefix == QLatin1String("zh")) {
        return prefix;
    }
    return QStringLiteral("en");
}

void CompanionBridge::setLanguage(const QString &language)
{
    const QString lang = language.left(2).toLower();
    const QString normalized = (lang == QLatin1String("id") || lang == QLatin1String("es") ||
                                lang == QLatin1String("ja") || lang == QLatin1String("zh"))
                                   ? lang
                                   : QStringLiteral("en");
    if (m_language != normalized) {
        m_language = normalized;
        emit languageChanged();
    }
}

QString CompanionBridge::lt(const char *key) const
{
    const QString lang = m_language.isEmpty() ? systemLanguage() : m_language;
    for (const LogText &entry : kLogTexts) {
        if (qstrcmp(entry.key, key) != 0) {
            continue;
        }
        const char *text = entry.en;
        if (lang == QLatin1String("id")) {
            text = entry.id;
        } else if (lang == QLatin1String("es")) {
            text = entry.es;
        } else if (lang == QLatin1String("ja")) {
            text = entry.ja;
        } else if (lang == QLatin1String("zh")) {
            text = entry.zh;
        }
        return QString::fromUtf8(text);
    }
    return QString::fromUtf8(key);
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
        appendLog(lt("commandRunning") + label);
        return;
    }
    m_commandLabel = label;
    appendLog(QStringLiteral("$ ") + label);
    setBusy(true);
    setBusyCommand(label);
    emit commandStarted(label);
    m_command.start(program, args);
}

void CompanionBridge::setBusyCommand(const QString &label)
{
    if (m_busyCommand == label) {
        return;
    }
    m_busyCommand = label;
    emit busyCommandChanged();
}

void CompanionBridge::run(const QStringList &args)
{
    const QString binary = resolveBinary();
    if (binary.isEmpty()) {
        appendLog(lt("dmsCompanionNotFound"));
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
        appendLog(lt("logError") + errors);
    }
    appendLog(success ? lt("done")
                      : lt("failedExit").arg(exitCode));
    setBusy(false);
    setBusyCommand(QString());
    emit commandFinished(m_commandLabel, success, output);
}

void CompanionBridge::onCommandError(QProcess::ProcessError error)
{
    if (m_shuttingDown) {
        return;
    }
    if (error == QProcess::FailedToStart) {
        appendLog(lt("failedToStart") + m_commandLabel);
        setBusy(false);
        setBusyCommand(QString());
        emit commandFinished(m_commandLabel, false, QString());
    }
}

void CompanionBridge::runDetached(const QStringList &args)
{
    const QString binary = resolveBinary();
    if (binary.isEmpty()) {
        appendLog(lt("dmsCompanionNotFound"));
        return;
    }
    if (m_detachedCommand.state() != QProcess::NotRunning) {
        appendLog(lt("commandRunning") + m_detachedLabel);
        return;
    }
    m_detachedLabel = QStringLiteral("dms-companion ") + args.join(' ');
    appendLog(QStringLiteral("$ ") + m_detachedLabel);
    setBusyCommand(m_detachedLabel);
    emit commandStarted(m_detachedLabel);
    m_detachedCommand.start(binary, args);
}

void CompanionBridge::onDetachedFinished(int exitCode, QProcess::ExitStatus exitStatus)
{
    if (m_shuttingDown) {
        return;
    }
    const QString output = QString::fromUtf8(m_detachedCommand.readAllStandardOutput()).trimmed();
    const QString errors = QString::fromUtf8(m_detachedCommand.readAllStandardError()).trimmed();
    const bool success = exitStatus == QProcess::NormalExit && exitCode == 0;
    const QString label = m_detachedLabel;

    if (!output.isEmpty()) {
        appendLog(output);
    }
    if (!errors.isEmpty()) {
        appendLog(lt("logError") + errors);
    }
    appendLog(success ? lt("done") : lt("failedExit").arg(exitCode));
    setBusyCommand(QString());
    emit commandFinished(label, success, output);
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
        syncLauncherIcon(next.value(QStringLiteral("color.primary")).toString());
        emit themeChanged();
    }
}

void CompanionBridge::syncLauncherIcon(const QString &accent)
{
    static const QRegularExpression hexColor(QStringLiteral("^#[0-9a-fA-F]{6}$"));
    if (!hexColor.match(accent).hasMatch()) {
        return;
    }
    QFile source(QStringLiteral(":/assets/dms-companion-gui.svg"));
    if (!source.open(QIODevice::ReadOnly)) {
        return;
    }
    QString svg = QString::fromUtf8(source.readAll());
    source.close();
    svg.replace(QStringLiteral("fill=\"#a8a8a8\""),
                QStringLiteral("fill=\"") + accent + QStringLiteral("\""));

    const QString root = QDir::homePath() + QStringLiteral("/.local/share/icons/hicolor");
    const QString scalableDir = root + QStringLiteral("/scalable/apps");
    QDir().mkpath(scalableDir);
    const QString svgPath = scalableDir + QStringLiteral("/dms-companion-gui.svg");

    {
        QFile existing(svgPath);
        const bool same = existing.open(QIODevice::ReadOnly) &&
                          QString::fromUtf8(existing.readAll()) == svg;
        if (!same) {
            QSaveFile out(svgPath);
            if (!out.open(QIODevice::WriteOnly)) {
                return;
            }
            out.write(svg.toUtf8());
            if (!out.commit()) {
                return;
            }
        }
    }
    const QDateTime renderedAfter = QFileInfo(svgPath).lastModified();

    // Best-effort PNG renders so size-based lookups also pick the tinted icon.
    const QStringList renderers = {
        QStringLiteral("rsvg-convert"), QStringLiteral("inkscape"),
        QStringLiteral("magick")};
    for (const QString &size : {QStringLiteral("48"), QStringLiteral("64"),
                                 QStringLiteral("128"), QStringLiteral("256"),
                                 QStringLiteral("512")}) {
        const QString dir = root + QStringLiteral("/") + size + QStringLiteral("x") +
                            size + QStringLiteral("/apps");
        const QString pngPath = dir + QStringLiteral("/dms-companion-gui.png");
        const QFileInfo pngInfo(pngPath);
        if (pngInfo.isFile() && pngInfo.lastModified() >= renderedAfter) {
            continue;
        }
        QDir().mkpath(dir);
        for (const QString &tool : renderers) {
            if (QStandardPaths::findExecutable(tool).isEmpty()) {
                continue;
            }
            QStringList args;
            if (tool == QLatin1String("rsvg-convert")) {
                args << svgPath << QStringLiteral("-o") << pngPath;
            } else if (tool == QLatin1String("inkscape")) {
                args << svgPath << QStringLiteral("--export-type=png")
                     << QStringLiteral("--export-filename=") + pngPath
                     << QStringLiteral("--export-width=") + size
                     << QStringLiteral("--export-height=") + size;
            } else {
                args << svgPath << pngPath;
            }
            QProcess renderer;
            QProcessEnvironment env = QProcessEnvironment::systemEnvironment();
            env.remove(QStringLiteral("QT_QPA_PLATFORM"));
            renderer.setProcessEnvironment(env);
            renderer.start(tool, args);
            if (renderer.waitForFinished(30000) &&
                renderer.exitCode() == 0 && QFileInfo(pngPath).isFile()) {
                break;
            }
        }
    }

    const QString indexPath = root + QStringLiteral("/index.theme");
    if (!QFileInfo(indexPath).isFile()) {
        QFile index(indexPath);
        if (index.open(QIODevice::WriteOnly | QIODevice::Text)) {
            index.write("[icon theme]\n"
                        "Name=Hicolor\n"
                        "Comment=Fallback icon theme\n"
                        "Hidden=true\n"
                        "Directories=scalable/apps 48x48/apps 64x64/apps "
                        "128x128/apps 256x256/apps 512x512/apps\n"
                        "\n[scalable/apps]\n"
                        "Size=48\nContext=apps\nType=Scalable\n"
                        "MinSize=1\nMaxSize=512\n\n"
                        "[48x48/apps]\n"
                        "Size=48\nContext=apps\nType=Fixed\n\n"
                        "[64x64/apps]\n"
                        "Size=64\nContext=apps\nType=Fixed\n\n"
                        "[128x128/apps]\n"
                        "Size=128\nContext=apps\nType=Fixed\n\n"
                        "[256x256/apps]\n"
                        "Size=256\nContext=apps\nType=Fixed\n\n"
                        "[512x512/apps]\n"
                        "Size=512\nContext=apps\nType=Fixed\n");
        }
    }
    const QString cacheTool = QStandardPaths::findExecutable(QStringLiteral("gtk-update-icon-cache"));
    if (!cacheTool.isEmpty()) {
        QProcess::execute(cacheTool, {QStringLiteral("-f"), QStringLiteral("-t"), root});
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
        appendLog(lt("invalidSplashPref") +
                  key + QStringLiteral("=") + v);
        return false;
    }

    QVariantMap values = readIni(splashPrefsPath());
    values[key] = v;
    if (!writeIni(splashPrefsPath(), values)) {
        appendLog(lt("splashPrefsSaveFailed"));
        return false;
    }
    appendLog(lt("splashPrefSaved") + key +
              QStringLiteral("=") + v);
    emit prefsChanged();
    return true;
}

void CompanionBridge::resetSplashPrefs()
{
    const QString path = splashPrefsPath();
    if (QFileInfo(path).exists() && !QFile::remove(path)) {
        appendLog(lt("splashPrefsResetFailed"));
        return;
    }
    appendLog(lt("splashPrefsReset"));
    emit prefsChanged();
}

void CompanionBridge::previewSplash(const QVariantMap &overrides)
{
    if (m_previewProcess.state() != QProcess::NotRunning) {
        appendLog(lt("previewRunning"));
        return;
    }

    // The packaged companion splash is what dms-splash.service actually runs
    // (it reads prefs.conf), so preview it with the draft values. The detected
    // config is only a fallback for installs without the companion splash.
    const QString companionSplash = companionSplashPath();
    const QString activeSplash = splashConfigPath();
    QString source = !companionSplash.isEmpty() ? companionSplash : activeSplash;
    if (source.isEmpty()) {
        appendLog(lt("splashConfigNotFound"));
        return;
    }

    m_previewDir = new QTemporaryDir(QDir::tempPath() +
                                     QStringLiteral("/dms-companion-splash-XXXXXX"));
    if (!m_previewDir->isValid()) {
        appendLog(lt("previewDirFailed"));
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
            appendLog(lt("previewWriteFailed"));
            cleanupPreview();
            return;
        }
        env.insert(QStringLiteral("DMS_COMPANION_SPLASH_CONFIG"), previewPrefs);
        args << QStringLiteral("-p") << companionSplash;
        label = companionSplash + QStringLiteral(" (prefs preview)");
    } else {
        QFile sourceFile(source);
        if (!sourceFile.open(QIODevice::ReadOnly | QIODevice::Text)) {
            appendLog(lt("cannotReadSplash") + source);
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
            appendLog(lt("previewWriteFailed"));
            cleanupPreview();
            return;
        }
        previewFile.write(text.toUtf8());
        previewFile.close();
        args << QStringLiteral("-p") << previewShell;
    }

    m_previewProcess.setProcessEnvironment(env);
    appendLog(lt("nativePreview") + label);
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
    appendLog(success ? lt("previewDone")
                      : lt("previewFailed").arg(exitCode));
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
        QStringLiteral("^[A-Za-z][A-Za-z0-9_]*(\\+[A-Za-z0-9_]+)*$"));
    if (!comboPattern.match(key).hasMatch()) {
        appendLog(lt("invalidDmsShortcut") + key);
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
        appendLog(lt("dmsKeybindSetFailed") + error);
        return false;
    }
    if (!result.value(QStringLiteral("success")).toBool()) {
        const QString detail = result.value(QStringLiteral("error")).toString();
        appendLog(lt("dmsKeybindSetFailed") +
                  (detail.isEmpty() ? key : detail));
        return false;
    }

    appendLog(lt("dmsKeybindSaved") + key + QStringLiteral(" -> ") +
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
        appendLog(lt("dmsKeybindRemoveFailed") + error);
        return false;
    }
    if (!result.value(QStringLiteral("success")).toBool()) {
        const QString detail = result.value(QStringLiteral("error")).toString();
        appendLog(lt("dmsKeybindRemoveFailed") +
                  (detail.isEmpty() ? key : detail));
        return false;
    }
    appendLog(lt("dmsKeybindRemoved") + key);
    emit prefsChanged();
    return true;
}

bool CompanionBridge::validateShortcuts()
{
    QJsonObject document;
    QString error;
    if (!runDmsJson(QStringList() << QStringLiteral("keybinds") << QStringLiteral("show")
                                  << QStringLiteral("niri"), &document, &error)) {
        appendLog(lt("keybindValidationFailed") + error);
        emit validationDone(false);
        return false;
    }
    if (!document.contains(QStringLiteral("binds"))) {
        appendLog(lt("keybindNoBinds"));
        emit validationDone(false);
        return false;
    }
    appendLog(lt("dmsKeybindsValid"));
    emit prefsChanged();
    emit validationDone(true);
    return true;
}

bool CompanionBridge::setNiriCooldown(int milliseconds)
{
    if (milliseconds < 0 || milliseconds > 5000) {
        appendLog(lt("cooldownOutOfRange"));
        return false;
    }

    const QString path = niriBindsPath();
    QFile file(path);
    if (!file.open(QIODevice::ReadOnly | QIODevice::Text)) {
        appendLog(lt("bindsKdlNotFound") + path);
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
        appendLog(lt("noWorkspaceBind"));
        return false;
    }

    const QString backup = path + QStringLiteral(".bak");
    QFile::remove(backup);
    if (!QFile::copy(path, backup)) {
        appendLog(lt("bindsBackupFailed"));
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
        appendLog(lt("bindsWriteFailed"));
        return false;
    }
    appendLog(lt("cooldownSaved").arg(milliseconds));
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
        appendLog(lt("invalidFamilyName"));
        return false;
    }
    QVariantMap values;
    values["family"] = family;
    const QString path = configDir(QStringLiteral("dms-companion")) +
                         QStringLiteral("/libreoffice-icons.conf");
    if (!writeIni(path, values)) {
        appendLog(lt("loConfSaveFailed") + path);
        return false;
    }
    appendLog(lt("loFamilySaved") + family);
    emit prefsChanged();
    return true;
}

void CompanionBridge::clearLog()
{
    m_log.clear();
    QFile::remove(commandLogPath());
    emit logChanged();
}

void CompanionBridge::copyLog()
{
    if (!m_log.isEmpty() && QGuiApplication::clipboard()) {
        QGuiApplication::clipboard()->setText(m_log);
    }
}

void CompanionBridge::refreshDaemonLog()
{
    if (m_daemonLogProcess.state() != QProcess::NotRunning) {
        return;
    }
    static const QStringList units = {
        QStringLiteral("dms-companion-icons.service"),
        QStringLiteral("dms-companion-papirus-icons.service"),
        QStringLiteral("dms-companion-libreoffice-icons.service"),
        QStringLiteral("dms-companion-kitty.service"),
        QStringLiteral("dms-companion-kvantum.service"),
        QStringLiteral("dms-companion-bluetooth.service"),
        QStringLiteral("dms-splash.service"),
    };
    QStringList args{QStringLiteral("--user"), QStringLiteral("--no-pager"),
                     QStringLiteral("-o"), QStringLiteral("short-iso"),
                     QStringLiteral("-n"), QStringLiteral("300")};
    for (const QString &unit : units) {
        args << QStringLiteral("-u") << unit;
    }
    m_daemonLogProcess.start(QStringLiteral("journalctl"), args);
}

void CompanionBridge::onDaemonLogFinished(int, QProcess::ExitStatus)
{
    if (m_shuttingDown) {
        return;
    }
    QString text = QString::fromUtf8(m_daemonLogProcess.readAllStandardOutput()).trimmed();
    if (text.size() > kLogLimit) {
        text = text.right(kLogLimit);
    }
    m_daemonLog = text;
    emit daemonLogChanged();
}

void CompanionBridge::copyDaemonLog()
{
    if (!m_daemonLog.isEmpty() && QGuiApplication::clipboard()) {
        QGuiApplication::clipboard()->setText(m_daemonLog);
    }
}

void CompanionBridge::reportSave(const QString &label, bool ok)
{
    emit saveDone(label, ok);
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
