#include "downloader.hpp"
#include "library.hpp"

#include <QQmlContext>
#include <QQmlEngine>
#include <QtQuickTest/quicktest.h>

class QmlTestSetup : public QObject {
    Q_OBJECT
  public:
    explicit QmlTestSetup(QObject* parent = nullptr) : QObject(parent) {}

  public slots:
    void qmlEngineAvailable(QQmlEngine* engine) {
        auto* lib = new Library(engine);
        (void)lib->open(":memory:");
        auto* dl = new Downloader(lib, engine);
        engine->rootContext()->setContextProperty(QStringLiteral("testLib"), lib);
        engine->rootContext()->setContextProperty(QStringLiteral("testDownloader"), dl);
    }
};

QUICK_TEST_MAIN_WITH_SETUP(filmspind_qml, QmlTestSetup)

#include "main.moc"
