#include "companionbridge.h"

#include <QCoreApplication>
#include <QGuiApplication>
#include <QIcon>
#include <QQmlApplicationEngine>
#include <QQmlComponent>
#include <QQmlContext>
#include <QQmlError>
#include <QList>
#include <QQuickItem>
#include <QQuickWindow>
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
    // DMS_GUI_SHOT=<png> DMS_GUI_WIDTH=<px> DMS_GUI_PAGE=<n> renders the
    // window offscreen and saves a screenshot for visual inspection.
    const QString shotPath = qEnvironmentVariable("DMS_GUI_SHOT");
    const int shotWidth = qEnvironmentVariableIntValue("DMS_GUI_WIDTH");
    const int shotPage = qEnvironmentVariableIntValue("DMS_GUI_PAGE");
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
    if (!shotPath.isEmpty()) {
        if (shotWidth > 0) {
            root->setProperty("width", shotWidth);
        }
        if (shotPage >= 0) {
            root->setProperty("currentPage", shotPage);
        }
        QTimer::singleShot(1200, &app, [root, shotPath, &app]() {
            if (auto *window = qobject_cast<QQuickWindow *>(root)) {
                // Report items whose visual bounds exceed their parent —
                // these are the clipped/"cut off" controls.
                QList<QQuickItem *> stack{window->contentItem()};
                while (!stack.isEmpty()) {
                    QQuickItem *item = stack.takeFirst();
                    if (!item || !item->parentItem()) {
                        continue;
                    }
                    const QRectF self = item->mapRectToItem(
                        item->parentItem(), QRectF(0, 0, item->width(),
                                                   item->height()));
                    const qreal pw = item->parentItem()->width();
                    const qreal ph = item->parentItem()->height();
                    if (self.right() > pw + 2 || self.bottom() > ph + 2 ||
                        self.left() < -2 || self.top() < -2) {
                        std::fprintf(stderr,
                                     "OVERFLOW %s (%s) x=%.0f y=%.0f "
                                     "w=%.0f h=%.0f parent=%s "
                                     "pw=%.0f ph=%.0f\n",
                                     item->metaObject()->className(),
                                     qPrintable(item->objectName()),
                                     self.x(), self.y(), self.width(),
                                     self.height(),
                                     item->parentItem()
                                         ->metaObject()
                                         ->className(),
                                     pw, ph);
                    }
                    for (QQuickItem *child : item->childItems()) {
                        stack.append(child);
                    }
                }
                window->grabWindow().save(shotPath);
            }
            app.quit();
        });
    } else if (smokeMode) {
        QTimer::singleShot(0, &app, [&app]() { app.quit(); });
    }
    return app.exec();
}
