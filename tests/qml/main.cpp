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
        m_lib = new Library(engine);
        (void)m_lib->open(":memory:");
        auto* dl = new Downloader(m_lib, engine);
        engine->rootContext()->setContextProperty(QStringLiteral("testLib"), m_lib);
        engine->rootContext()->setContextProperty(QStringLiteral("testDownloader"), dl);
        engine->rootContext()->setContextProperty(QStringLiteral("testSetup"), this);
    }

    bool resetTestLibrary() {
        if (!m_lib) {
            return false;
        }
        m_lib->clearSelection();
        const bool ok = m_lib->open(QStringLiteral(":memory:")).has_value();
        m_lib->search(QString(), 0);
        m_lib->setFilter({});
        return ok;
    }

    bool addTestVideo(const QString& title, const QString& channel = {}) {
        if (!m_lib) {
            return false;
        }
        ++m_videoCounter;
        const auto res = m_lib->importProbedMedia(Media{
            .path = QStringLiteral("/tmp/filmspind-qml-video-%1.mp4").arg(m_videoCounter),
            .title = title,
            .channel = channel,
            .description = {},
            .hash = QStringLiteral("qmltesthash%1").arg(m_videoCounter),
            .videoId = {},
            .sourceUrl = {},
            .duration = 120.0,
            .fps = 30.0,
            .width = 1280,
            .height = 720,
            .size = 1024,
        });
        return res.outcome == Library::SingleImportResult::Outcome::Added;
    }

  private:
    Library* m_lib = nullptr;
    int m_videoCounter = 0;
};

QUICK_TEST_MAIN_WITH_SETUP(filmspind_qml, QmlTestSetup)

#include "main.moc"
