#include "app_i18n.hpp"
#include "downloader.hpp"
#include "library.hpp"

#include <QApplication>
#include <QDebug>
#include <QIcon>
#include <QLibraryInfo>
#include <QLocale>
#include <QMessageBox>
#include <QMetaMethod>
#include <QMetaObject>
#include <QMetaProperty>
#include <QQmlApplicationEngine>
#include <QQuickStyle>
#include <QQuickWindow>
#include <QScreen>
#include <QSettings>
#include <QTimer>
#include <QTranslator>
#include <algorithm>
#include <memory>
#include <vector>

namespace {

void installTranslations(QApplication& app, std::vector<std::unique_ptr<QTranslator>>& storage) {
    const QString path = QLibraryInfo::path(QLibraryInfo::TranslationsPath);
    const QLocale germanLocale(QLocale::German);
    const QLocale systemLocale;
    for (const char* catalog : {"qtbase", "qtdeclarative"}) {
        auto translator = std::make_unique<QTranslator>();
        if (translator->load(germanLocale, QLatin1StringView(catalog), "_", path) ||
            translator->load(systemLocale, QLatin1StringView(catalog), "_", path)) {
            app.installTranslator(translator.get());
            storage.push_back(std::move(translator));
        }
    }
}

} // namespace

int main(int argc, char* argv[]) {
    QQuickStyle::setStyle(QStringLiteral("Material"));

    QApplication app(argc, argv);
    {
        const QString bootLang =
            (QLocale::system().language() == QLocale::German) ? QStringLiteral("de") : QStringLiteral("en");
        AppI18n::setLanguage(bootLang);
    }
    app.setApplicationName(QStringLiteral("Filmspind"));
    app.setApplicationVersion(QStringLiteral(FILMSPIND_VERSION));
    app.setDesktopFileName(QStringLiteral("io.github.filmspind.Filmspind"));
    app.setWindowIcon(QIcon(QStringLiteral(":/filmspind/icon.png")));

    const QByteArray binDir = app.applicationDirPath().toLocal8Bit();
    if (!binDir.isEmpty()) {
        const QByteArray oldPath = qgetenv("PATH");
        qputenv("PATH", oldPath.isEmpty() ? binDir : (binDir + ':' + oldPath));
    }

    std::vector<std::unique_ptr<QTranslator>> translators;
    installTranslations(app, translators);

    const bool smokeTest = app.arguments().contains(QStringLiteral("--smoke-test"));

    Library library;
    if (auto res = library.open(); !res) {
        qCritical().noquote() << "Database error:" << res.error();
        if (!smokeTest) {
            QMessageBox::critical(nullptr, QStringLiteral("Filmspind"),
                                  AppI18n::tr("Could not open database:\n\n") + res.error());
        }
        return 1;
    }

    QSettings settings(QSettings::IniFormat, QSettings::UserScope, QStringLiteral("Filmspind"),
                       QStringLiteral("filmspind"));

    Downloader downloader(&library);
    const QString savedDlDir =
        settings.value(QStringLiteral("downloadDir"), Downloader::defaultDownloadDir()).toString();
    downloader.setDownloadDir(savedDlDir);
    downloader.setQuality(
        settings.value(QStringLiteral("downloadQuality"), QStringLiteral("best")).toString());

    QQmlApplicationEngine engine;
    engine.setInitialProperties({
        {QStringLiteral("lib"), QVariant::fromValue(&library)},
        {QStringLiteral("downloader"), QVariant::fromValue(&downloader)},
    });
    QObject::connect(
        &engine, &QQmlApplicationEngine::objectCreationFailed, &app, [] { QCoreApplication::exit(1); },
        Qt::QueuedConnection);
    engine.loadFromModule(QStringLiteral("Filmspind"), QStringLiteral("Main"));

    auto* window = qobject_cast<QQuickWindow*>(engine.rootObjects().value(0));
    if (!window) {
        return 1;
    }

    const QString savedView = settings.value(QStringLiteral("viewMode"), QStringLiteral("grid")).toString();
    if (savedView == QStringLiteral("grid") || savedView == QStringLiteral("list")) {
        window->setProperty("viewMode", savedView);
    }
    window->setProperty("sidebarCollapsed",
                        settings.value(QStringLiteral("sidebarCollapsed"), false).toBool());
    const QString savedDensity =
        settings.value(QStringLiteral("cardDensity"), QStringLiteral("normal")).toString();
    if (savedDensity == QStringLiteral("compact") || savedDensity == QStringLiteral("normal") ||
        savedDensity == QStringLiteral("large")) {
        window->setProperty("cardDensity", savedDensity);
    }
    {
        QString savedLang = settings.value(QStringLiteral("uiLanguage")).toString();
        if (savedLang != QStringLiteral("de") && savedLang != QStringLiteral("en")) {
            // Prefer system language when unset: English systems get English UI.
            savedLang = (QLocale::system().language() == QLocale::German) ? QStringLiteral("de")
                                                                          : QStringLiteral("en");
        }
        window->setProperty("uiLanguage", savedLang);
        AppI18n::setLanguage(savedLang);
    }
    QSize savedSize = settings.value(QStringLiteral("size"), window->size()).toSize();
    if (savedSize.isValid()) {
        int targetW = std::max(savedSize.width(), window->minimumWidth());
        int targetH = std::max(savedSize.height(), window->minimumHeight());
        if (const QScreen* screen = window->screen()) {
            const QSize avail = screen->availableGeometry().size();
            if (avail.isValid()) {
                targetW = std::min(targetW, std::max(window->minimumWidth(), avail.width()));
                targetH = std::min(targetH, std::max(window->minimumHeight(), avail.height()));
            }
        }
        window->resize(targetW, targetH);
    }
    const bool startMaximized = !smokeTest && settings.value(QStringLiteral("maximized"), false).toBool();

    struct WindowGeometryState {
        bool maximized{false};
        bool windowed{true};
        QSize normalSize{};
    };
    auto geomState = std::make_shared<WindowGeometryState>(WindowGeometryState{
        .maximized = startMaximized,
        .windowed = !startMaximized,
        .normalSize = window->size(),
    });
    const auto recordNormalSize = [window, geomState] {
        const auto vis = window->visibility();
        if (geomState->windowed && (vis == QWindow::Windowed || vis == QWindow::AutomaticVisibility) &&
            window->width() >= window->minimumWidth() && window->height() >= window->minimumHeight()) {
            geomState->normalSize = window->size();
        }
    };
    QObject::connect(
        window, &QWindow::visibilityChanged, window, [geomState, recordNormalSize](QWindow::Visibility vis) {
            // Hidden/Minimized beim Schließen über das Fenster-X ignorieren
            if (vis == QWindow::Hidden || vis == QWindow::Minimized) {
                return;
            }
            geomState->maximized = (vis == QWindow::Maximized);
            geomState->windowed = (vis == QWindow::Windowed || vis == QWindow::AutomaticVisibility);
            recordNormalSize();
        });
    QObject::connect(window, &QWindow::widthChanged, window, recordNormalSize);
    QObject::connect(window, &QWindow::heightChanged, window, recordNormalSize);

    if (smokeTest) {
        QObject::connect(window, &QQuickWindow::frameSwapped, &app, &QCoreApplication::quit,
                         Qt::SingleShotConnection);
        QTimer::singleShot(3000, &app, &QCoreApplication::quit);
    }

    if (startMaximized) {
        window->showMaximized();
    } else {
        window->show();
    }

    const auto savePreferences = [window, &downloader, &settings, smokeTest] {
        if (smokeTest) {
            return;
        }
        settings.setValue(QStringLiteral("viewMode"), window->property("viewMode").toString());
        settings.setValue(QStringLiteral("sidebarCollapsed"), window->property("sidebarCollapsed").toBool());
        settings.setValue(QStringLiteral("cardDensity"), window->property("cardDensity").toString());
        settings.setValue(QStringLiteral("uiLanguage"), window->property("uiLanguage").toString());
        settings.setValue(QStringLiteral("downloadDir"), downloader.downloadDir());
        settings.setValue(QStringLiteral("downloadQuality"), downloader.quality());
        settings.sync();
    };

    QTimer prefSaveTimer;
    prefSaveTimer.setSingleShot(true);
    prefSaveTimer.setInterval(0);
    QObject::connect(&prefSaveTimer, &QTimer::timeout, window, savePreferences);
    QObject::connect(&downloader, &Downloader::downloadDirChanged, &prefSaveTimer,
                     qOverload<>(&QTimer::start));
    QObject::connect(&downloader, &Downloader::qualityChanged, &prefSaveTimer, qOverload<>(&QTimer::start));
    if (const QMetaObject* winMeta = window->metaObject()) {
        const QMetaMethod startSlot =
            prefSaveTimer.metaObject()->method(prefSaveTimer.metaObject()->indexOfSlot("start()"));
        if (startSlot.isValid()) {
            for (const char* propName : {"viewMode", "sidebarCollapsed", "cardDensity", "uiLanguage"}) {
                const int idx = winMeta->indexOfProperty(propName);
                if (idx >= 0 && winMeta->property(idx).hasNotifySignal()) {
                    QObject::connect(window, winMeta->property(idx).notifySignal(), &prefSaveTimer,
                                     startSlot);
                }
            }
        }
    }

    QObject::connect(&app, &QCoreApplication::aboutToQuit, window,
                     [window, &downloader, &settings, &prefSaveTimer, savePreferences, geomState, smokeTest] {
                         downloader.stopAndWait();
                         prefSaveTimer.stop();
                         if (smokeTest) {
                             return;
                         }
                         settings.setValue(QStringLiteral("maximized"), geomState->maximized);
                         if (geomState->normalSize.isValid() &&
                             geomState->normalSize.width() >= window->minimumWidth() &&
                             geomState->normalSize.height() >= window->minimumHeight()) {
                             settings.setValue(QStringLiteral("size"), geomState->normalSize);
                         }
                         savePreferences();
                     });

    return app.exec();
}
