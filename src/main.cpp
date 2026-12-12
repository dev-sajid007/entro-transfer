#include "core/History.hpp"
#include "core/ServerProfile.hpp"
#include "core/Transfer.hpp"
#include "ui/FilesPage.hpp"
#include "ui/MainWindow.hpp"
#include "ui/ServersPage.hpp"
#include "ui/SettingsPage.hpp"
#include "ui/themes/ThemeManager.hpp"

#include <QApplication>
#include <QCommandLineParser>
#include <QDir>
#include <QFile>
#include <QIcon>
#include <QSettings>
#include <QStatusBar>
#include <QTemporaryDir>
#include <QTimer>

using namespace entro;

namespace {

/// Developer tool: renders every page in both themes to PNG files, using sample
/// data and a stand-in for rsync, so the design can be reviewed without a server.
int renderScreenshots(QApplication &app, const QString &outputDir)
{
    QTemporaryDir temp;
    QDir().mkpath(outputDir);

    core::ServerStore store(temp.filePath(QStringLiteral("servers.json")));
    const struct {
        const char *name, *host, *user;
        int port;
        const char *dest;
    } samples[] = {
        {"Production web", "203.0.113.10", "deploy", 22, "/var/www/app/"},
        {"Staging", "staging.example.com", "root", 2222, "/srv/staging/"},
        {"Backups", "198.51.100.24", "backup", 22, "/mnt/backups/incoming/"},
    };
    for (const auto &s : samples) {
        core::ServerProfile p;
        p.name = QLatin1String(s.name);
        p.host = QLatin1String(s.host);
        p.user = QLatin1String(s.user);
        p.port = s.port;
        p.keyPath = QStringLiteral("~/.ssh/id_ed25519");
        p.destination = QLatin1String(s.dest);
        store.add(p);
    }

    // Stand-in transfer program: behaviour depends on the source name.
    const QString fake = temp.filePath(QStringLiteral("fake-rsync.sh"));
    {
        QFile script(fake);
        if (!script.open(QIODevice::WriteOnly))
            return 1;
        script.write("#!/bin/sh\n"
                     "case \"$*\" in\n"
                     "  *done*) printf '  9,000  100%%  4.10MB/s  0:00:02\\r'; exit 0;;\n"
                     "  *fail*) echo 'rsync: connection unexpectedly closed' >&2; exit 12;;\n"
                     "  *) printf '  4,000  62%%  3.40MB/s  0:00:09\\r'; exec sleep 60;;\n"
                     "esac\n");
        script.setPermissions(QFile::ReadOwner | QFile::WriteOwner | QFile::ExeOwner);
    }
    core::TransferQueue queue;
    queue.setProgram(fake);
    core::History history(temp.filePath(QStringLiteral("history.tsv")));
    ui::MainWindow window(&store, &queue, &history);
    window.resize(1180, 740);

    // Sample project folder, so the screenshots never show the developer's own files.
    QDir sampleDir(temp.filePath(QStringLiteral("site")));
    for (const char *folder : {"assets", "config", "public", "src", "storage"})
        sampleDir.mkpath(QLatin1String(folder));
    const struct {
        const char *name;
        int bytes;
    } sampleFiles[] = {{"README.md", 2140}, {"deploy.sh", 860}, {"index.html", 5320},
                       {"package.json", 1270}, {"release-2.4.0.zip", 482000}};
    for (const auto &f : sampleFiles) {
        QFile file(sampleDir.filePath(QLatin1String(f.name)));
        if (file.open(QIODevice::WriteOnly))
            file.write(QByteArray(f.bytes, ' '));
    }
    window.filesPage()->setDirectory(sampleDir.absolutePath());
    window.show();

    const core::ServerProfile server = store.profiles().first();
    queue.enqueue(server, QStringLiteral("/home/dev/site/done-assets.tar.gz"), server.destination);
    queue.enqueue(server, QStringLiteral("/home/dev/site/fail-database.sql"), server.destination);
    queue.enqueue(server, QStringLiteral("/home/dev/site/release-2.4.0.zip"), server.destination);
    queue.enqueue(store.profiles().at(1), QStringLiteral("/home/dev/site/public"), QStringLiteral("/srv/staging/"));

    auto grab = [&](QWidget *widget, const QString &name) {
        QApplication::processEvents();
        widget->grab().save(QDir(outputDir).filePath(name + QStringLiteral(".png")));
    };

    // Give the stand-in jobs time to reach their final states.
    QTimer::singleShot(1500, &app, [&] {
        const char *pages[] = {"servers", "files", "transfers", "settings"};
        for (ui::ThemeMode mode : {ui::ThemeMode::Dark, ui::ThemeMode::Light}) {
            ui::ThemeManager::instance().setMode(mode);
            const QString theme = ui::ThemeManager::modeToString(mode);
            for (int i = 0; i < ui::MainWindow::PageCount; ++i) {
                window.showPage(static_cast<ui::MainWindow::Page>(i));
                grab(&window, QStringLiteral("%1-%2").arg(theme, QLatin1String(pages[i])));
            }
            ui::AboutDialog about(&window);
            about.show();
            grab(&about, theme + QStringLiteral("-about"));
            ui::ServerDialog dialog(server, false, &window);
            dialog.showError(QObject::tr("A server named \"Staging\" already exists."));
            dialog.show();
            grab(&dialog, theme + QStringLiteral("-server-dialog"));
        }
        app.exit(0);
    });
    return app.exec();
}

} // namespace

int main(int argc, char *argv[])
{
    QApplication app(argc, argv);
    QApplication::setApplicationName(QStringLiteral("EntroTransfer"));
    QApplication::setApplicationDisplayName(QStringLiteral("EntroTransfer"));
    QApplication::setOrganizationName(QStringLiteral("Entrogic"));
    QApplication::setApplicationVersion(QStringLiteral(ENTROTRANSFER_VERSION));
    QApplication::setDesktopFileName(QStringLiteral("entrotransfer"));
    QApplication::setWindowIcon(QIcon(QStringLiteral(":/branding/app-icon.svg")));

    QCommandLineParser parser;
    parser.setApplicationDescription(QStringLiteral("EntroTransfer by Entrogic: secure file transfer over SSH."));
    parser.addHelpOption();
    parser.addVersionOption();
    const QCommandLineOption screenshots(QStringLiteral("screenshots"),
                                         QStringLiteral("Render every page in both themes into <dir> and exit."),
                                         QStringLiteral("dir"));
    parser.addOption(screenshots);
    parser.process(app);

    if (parser.isSet(screenshots)) {
        // Keep the developer tool away from the user's saved preferences.
        QTemporaryDir settingsDir;
        QSettings::setDefaultFormat(QSettings::IniFormat);
        QSettings::setPath(QSettings::IniFormat, QSettings::UserScope, settingsDir.path());
        ui::ThemeManager::instance().initialize(app);
        return renderScreenshots(app, parser.value(screenshots));
    }

    ui::ThemeManager::instance().initialize(app);

    core::ServerStore store;
    QString loadError;
    store.load(&loadError);
    core::TransferQueue queue;
    queue.setOptions(ui::SettingsPage::savedTransferOptions());
    core::History history;

    ui::MainWindow window(&store, &queue, &history);
    window.show();
    if (!loadError.isEmpty())
        window.statusBar()->showMessage(loadError, 15000);
    return app.exec();
}
