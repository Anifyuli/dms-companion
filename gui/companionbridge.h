#ifndef DMS_COMPANION_GUI_BRIDGE_H
#define DMS_COMPANION_GUI_BRIDGE_H

#include <QObject>
#include <QProcess>
#include <QTemporaryDir>
#include <QString>
#include <QStringList>
#include <QVariantMap>

class CompanionBridge : public QObject
{
    Q_OBJECT
    Q_PROPERTY(QString log READ log NOTIFY logChanged)
    Q_PROPERTY(bool busy READ busy NOTIFY busyChanged)
    Q_PROPERTY(QString busyCommand READ busyCommand NOTIFY busyCommandChanged)
    Q_PROPERTY(QVariantMap status READ status NOTIFY statusChanged)
    Q_PROPERTY(QVariantMap dmsTheme READ dmsTheme NOTIFY themeChanged)
    Q_PROPERTY(QVariantMap splashInfo READ splashInfo NOTIFY splashInfoChanged)
    Q_PROPERTY(QVariantMap splashPrefs READ splashPrefs NOTIFY prefsChanged)
    Q_PROPERTY(QVariantMap guiShortcuts READ guiShortcuts NOTIFY prefsChanged)
    Q_PROPERTY(QVariantList bindProviders READ bindProviders NOTIFY prefsChanged)
    Q_PROPERTY(QString activeCompositor READ activeCompositor NOTIFY prefsChanged)
    Q_PROPERTY(QVariantMap panelPrefs READ panelPrefs NOTIFY prefsChanged)
    Q_PROPERTY(QString libreOfficeFamily READ libreOfficeFamily NOTIFY prefsChanged)
    Q_PROPERTY(QString language READ language WRITE setLanguage NOTIFY languageChanged)
    Q_PROPERTY(QString daemonLog READ daemonLog NOTIFY daemonLogChanged)

public:
    explicit CompanionBridge(QObject *parent = nullptr);
    ~CompanionBridge() override;

    QString log() const;
    bool busy() const { return m_busy; }
    QString busyCommand() const { return m_busyCommand; }
    QVariantMap status() const { return m_status; }
    QVariantMap dmsTheme() const { return m_theme; }

    Q_INVOKABLE void run(const QStringList &args);
    Q_INVOKABLE void runDetached(const QStringList &args);
    Q_INVOKABLE void runSystemctl(const QStringList &args);
    Q_INVOKABLE void refresh();
    Q_INVOKABLE void clearLog();
    Q_INVOKABLE void copyLog();
    Q_INVOKABLE void refreshDaemonLog();
    Q_INVOKABLE void copyDaemonLog();
    Q_INVOKABLE void reportSave(const QString &label, bool ok);

    QVariantMap splashInfo() const;
    Q_INVOKABLE void refreshSplashInfo();
    Q_INVOKABLE void previewSplash(const QVariantMap &overrides = QVariantMap());
    QVariantMap splashPrefs() const;
    Q_INVOKABLE bool setSplashPref(const QString &key, const QString &value);
    Q_INVOKABLE void resetSplashPrefs();
    QVariantMap guiShortcuts() const;
    Q_INVOKABLE bool setGuiShortcut(const QString &name, const QString &sequence);
    Q_INVOKABLE bool clearGuiShortcut(const QString &name);
    Q_INVOKABLE bool validateShortcuts();

    Q_INVOKABLE bool setNiriCooldown(int milliseconds);

    QVariantList bindProviders() const;
    QString activeCompositor() const { return m_activeCompositor; }
    Q_INVOKABLE QVariantMap workspaceBinds(const QString &provider) const;
    Q_INVOKABLE bool setWorkspaceBind(const QString &provider, const QString &command,
                                      const QString &combo);

    QVariantMap panelPrefs() const;
    Q_INVOKABLE bool setPanelMode(const QString &mode);
    Q_INVOKABLE bool setPanelDelay(int delay);
    Q_INVOKABLE bool setPanelTarget(const QString &selector, const QString &value);
    Q_INVOKABLE bool setPanelCornerReveal(bool on);
    Q_INVOKABLE bool setPanelCornerSize(int pixels);
    Q_INVOKABLE bool setPanelRevealIgnore(const QString &list);
    Q_INVOKABLE bool setPanelSuppress(bool suppressed);

    QString libreOfficeFamily() const;
    QString daemonLog() const { return m_daemonLog; }
    QString language() const { return m_language; }
    void setLanguage(const QString &language);
    Q_INVOKABLE bool setLibreOfficeFamily(const QString &family);
    Q_INVOKABLE QStringList libreOfficeStyles() const;

    Q_INVOKABLE QString companionBinary() const;
    Q_INVOKABLE bool openDmsSettings();
    Q_INVOKABLE bool openDmsSettingsWith(const QString &tab);

signals:
    void logChanged();
    void daemonLogChanged();
    void languageChanged();
    void busyChanged();
    void busyCommandChanged();
    void statusChanged();
    void themeChanged();
    void prefsChanged();
    void splashInfoChanged();
    void commandFinished(const QString &label, bool success, const QString &output);
    void commandStarted(const QString &label);
    void validationDone(bool ok);
    void saveDone(const QString &label, bool ok);

private slots:
    void onCommandFinished(int exitCode, QProcess::ExitStatus exitStatus);
    void onCommandError(QProcess::ProcessError error);
    void onDetachedFinished(int exitCode, QProcess::ExitStatus exitStatus);
    void onStatusFinished(int exitCode, QProcess::ExitStatus exitStatus);
    void onDaemonLogFinished(int exitCode, QProcess::ExitStatus exitStatus);
    void onPreviewFinished(int exitCode, QProcess::ExitStatus exitStatus);

private:
    // Declared before QProcess members so it stays alive while they are destroyed.
    bool m_shuttingDown = false;

    QString systemLanguage() const;
    QString lt(const char *key) const;
    void appendLog(const QString &line);
    void ensureSplashSetup();
    void syncSplashPrefsFromDetected();
    void setBusy(bool busy);
    void setBusyCommand(const QString &label);
    void parseStatus(const QString &output);
    void syncLauncherIcon(const QString &accent);
    void parseTheme(const QString &output);
    void cleanupPreview();
    void startCommand(const QString &program, const QStringList &args, const QString &label);
    QString resolveBinary() const;
    QString splashConfigPath() const;
    QString commandLogPath() const;
    void loadCommandLog();
    QString themeCachePath() const;
    QVariantMap loadThemeCache() const;
    QString splashPrefsPath() const;
    QString companionSplashPath() const;
    QString detectDistroLogo() const;
    QString detectDuxLogo() const;
    QString configDir(const QString &name) const;
    QVariantMap readIni(const QString &path) const;
    bool writeIni(const QString &path, const QVariantMap &values) const;
    QString niriBindsPath() const;
    QString detectCompositor() const;
    QStringList compositorProcessNames() const;
    bool compositorProcessIs(const QString &name) const;
    QVariantMap providerWorkspaceBinds(const QString &provider) const;
    bool providerSupportsBindWrite(const QString &provider) const;
    QString workspaceBindAction(const QString &provider, const QString &command) const;

    QProcess m_command;
    QProcess m_detachedCommand;
    QString m_detachedLabel;
    QProcess m_statusProcess;
    QProcess m_previewProcess;
    QProcess m_daemonLogProcess;
    QTemporaryDir *m_previewDir = nullptr;
    QString m_log;
    QString m_daemonLog;
    QString m_language;
    QString m_commandLabel;
    QString m_busyCommand;
    QVariantMap m_status;
    QVariantMap m_theme;
    QString m_activeCompositor;
    bool m_busy = false;
};

#endif
