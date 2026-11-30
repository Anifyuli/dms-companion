#include "companionbridge.h"

#include <QCoreApplication>
#include <QGuiApplication>
#include <QIcon>
#include <QQmlApplicationEngine>
#include <QQmlComponent>
#include <QQmlContext>
#include <QQmlError>
#include <QTimer>
#include <QUrl>
#include <cstdio>

int main(int argc, char *argv[])
{
    QGuiApplication app(argc, argv);
    QGuiApplication::setApplicationName(QStringLiteral("dms-companion-gui"));
    QGuiApplication::setOrganizationName(QStringLiteral("dms-companion"));
    QGuiApplication::setWindowIcon(
        QIcon(QStringLiteral("qrc:/assets/dms-companion-gui.png")));

    if (qgetenv("QT_QUICK_CONTROLS_STYLE").isEmpty()) {
        qputenv("QT_QUICK_CONTROLS_STYLE", "Material");
    }

    const bool smokeMode = argc > 1 && QByteArray(argv[1]) == "--smoke";
    CompanionBridge companion;
    QQmlApplicationEngine engine;
    engine.rootContext()->setContextProperty(QStringLiteral("companion"), &companion);
    engine.rootContext()->setContextProperty(QStringLiteral("smokeMode"), smokeMode);

    QQmlComponent component(&engine, QUrl(QStringLiteral("qrc:/qml/Main.qml")));
    if (component.isError()) {
        for (const QQmlError &error : component.errors()) {
            std::fprintf(stderr, "QML: %s\n", qPrintable(error.toString()));
        }
        return 1;
    }
    QObject *root = component.create();
    if (!root) {
        for (const QQmlError &error : component.errors()) {
            std::fprintf(stderr, "QML: %s\n", qPrintable(error.toString()));
        }
        return 1;
    }
    if (smokeMode) {
        QTimer::singleShot(0, &app, [&app]() { app.quit(); });
    }
    return app.exec();
}
