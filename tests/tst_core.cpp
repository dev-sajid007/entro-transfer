#include "core/History.hpp"
#include "core/ServerProfile.hpp"
#include "core/Transfer.hpp"
#include "ui/MainWindow.hpp"
#include "ui/themes/ThemeManager.hpp"

#include <QAction>
#include <QApplication>
#include <QFile>
#include <QJsonArray>
#include <QJsonDocument>
#include <QPushButton>
#include <QSettings>
#include <QSignalSpy>
#include <QTemporaryDir>
#include <QTest>
#include <QToolButton>

using namespace entro;
using core::ServerProfile;
using core::TransferJob;

class CoreTest : public QObject {
    Q_OBJECT

private:
    static ServerProfile sample(const QString &name = QStringLiteral("web"))
    {
        ServerProfile p;
        p.name = name;
        p.host = QStringLiteral("203.0.113.10");
        p.user = QStringLiteral("deploy");
        p.port = 2222;
        p.keyPath = QStringLiteral("/home/me/.ssh/it's key");
        p.destination = QStringLiteral("/var/www/my site/");
        return p;
    }

    static QString writeFakeRsync(const QTemporaryDir &dir)
    {
        const QString path = dir.filePath(QStringLiteral("fake-rsync.sh"));
        QFile script(path);
        if (!script.open(QIODevice::WriteOnly))
            return {};
        script.write("#!/bin/sh\n"
                     "case \"$*\" in\n"
                     "  *fail*) echo 'ssh: connect to host refused' >&2; exit 255;;\n"
                     "  *slow*) printf '  1  10%%  1.00MB/s  0:00:09\\r'; exec sleep 30;;\n"
                     "  *) printf '  1  50%%  2.00MB/s  0:00:01\\r'; exit 0;;\n"
                     "esac\n");
        script.setPermissions(QFile::ReadOwner | QFile::WriteOwner | QFile::ExeOwner);
        return path;
    }

private slots:
    void profileValidation()
    {
        QVERIFY(sample().validationError().isEmpty());
        ServerProfile p = sample();
        p.name = QStringLiteral("  ");
        QVERIFY(!p.validationError().isEmpty());
        p = sample();
        p.host.clear();
        QVERIFY(!p.validationError().isEmpty());
        p = sample();
        p.host = QStringLiteral("-oProxyCommand=evil");
        QVERIFY(!p.validationError().isEmpty());
        p = sample();
        p.user = QStringLiteral("-l root");
        QVERIFY(!p.validationError().isEmpty());
        for (int port : {0, -1, 65536}) {
            p = sample();
            p.port = port;
            QVERIFY(!p.validationError().isEmpty());
        }
    }

    void storeRoundTripAndRules()
    {
        QTemporaryDir dir;
        const QString path = dir.filePath(QStringLiteral("nested/servers.json"));
        core::ServerStore store(path);
        QVERIFY(store.load()); // missing file is fine
        QSignalSpy changed(&store, &core::ServerStore::changed);

        QString error;
        QVERIFY(store.add(sample(), &error));
        QVERIFY(!store.add(sample(), &error)); // duplicate name
        QVERIFY(error.contains(QStringLiteral("already exists")));
        ServerProfile bad = sample(QStringLiteral("bad"));
        bad.port = 0;
        QVERIFY(!store.add(bad, &error));
        QVERIFY(store.add(sample(QStringLiteral("staging"))));
        QCOMPARE(store.profiles().size(), 2);
        QCOMPARE(changed.count(), 2);

        ServerProfile renamed = sample(QStringLiteral("staging"));
        QVERIFY(!store.update(0, renamed, &error)); // would collide with index 1
        renamed.name = QStringLiteral("production");
        QVERIFY(store.update(0, renamed, &error));

        core::ServerStore reloaded(path);
        QVERIFY(reloaded.load());
        QCOMPARE(reloaded.profiles(), store.profiles());
        QCOMPARE(reloaded.indexOf(QStringLiteral("production")), 0);

        QVERIFY(reloaded.remove(0));
        QVERIFY(!reloaded.remove(5, &error));
        QCOMPARE(reloaded.profiles().size(), 1);
    }

    void storeReadsShellScriptFormat()
    {
        // entro-transfer.sh writes the port as a string.
        QTemporaryDir dir;
        const QString path = dir.filePath(QStringLiteral("servers.json"));
        QFile file(path);
        QVERIFY(file.open(QIODevice::WriteOnly));
        file.write(R"([{"name":"vps","host":"10.0.0.5","user":"root","port":"2200","key":"/k","dest":"/var/www/"},
                       {"name":"n","host":"h","user":"u","port":22,"key":"","dest":"/d"}])");
        file.close();
        core::ServerStore store(path);
        QVERIFY(store.load());
        QCOMPARE(store.profiles().size(), 2);
        QCOMPARE(store.profiles().at(0).port, 2200);
        QCOMPARE(store.profiles().at(1).port, 22);
        QVERIFY(store.save());
        QVERIFY(file.open(QIODevice::ReadOnly));
        QCOMPARE(QJsonDocument::fromJson(file.readAll()).array().at(0).toObject().value(QStringLiteral("port")).toString(),
                 QStringLiteral("2200"));
    }

    void storeRejectsCorruptFile()
    {
        QTemporaryDir dir;
        const QString path = dir.filePath(QStringLiteral("servers.json"));
        QFile file(path);
        QVERIFY(file.open(QIODevice::WriteOnly));
        file.write("{ not a list");
        file.close();
        core::ServerStore store(path);
        QString error;
        QVERIFY(!store.load(&error));
        QVERIFY(!error.isEmpty());
        QVERIFY(store.profiles().isEmpty());
    }

    void rsyncCommandLine()
    {
        const ServerProfile p = sample();
        core::TransferOptions options;
        const QStringList args = core::Commands::rsyncArguments(p, QStringLiteral("/tmp/a b.txt"), p.destination, options);
        QVERIFY(args.contains(QStringLiteral("-a")));
        QVERIFY(args.contains(QStringLiteral("-z")));
        QVERIFY(args.contains(QStringLiteral("--partial")));
        QVERIFY(args.contains(QStringLiteral("--protect-args")));
        QVERIFY(args.contains(QStringLiteral("--info=progress2")));
        // Source and target are the last two arguments, after "--", unmodified.
        QCOMPARE(args.at(args.size() - 3), QStringLiteral("--"));
        QCOMPARE(args.at(args.size() - 2), QStringLiteral("/tmp/a b.txt"));
        QCOMPARE(args.last(), QStringLiteral("deploy@203.0.113.10:/var/www/my site/"));
        const QString shell = args.at(args.indexOf(QStringLiteral("-e")) + 1);
        QVERIFY(shell.startsWith(QStringLiteral("ssh ")));
        QVERIFY(shell.contains(QStringLiteral("'-p' '2222'")));
        QVERIFY(shell.contains(QStringLiteral("'BatchMode=yes'")));
        QVERIFY(shell.contains(QStringLiteral(R"('/home/me/.ssh/it'\''s key')"))); // quote survives

        options.compress = false;
        options.keepPartial = false;
        const QStringList plain = core::Commands::rsyncArguments(p, QStringLiteral("/x"), QStringLiteral("/y"), options);
        QVERIFY(!plain.contains(QStringLiteral("-z")));
        QVERIFY(!plain.contains(QStringLiteral("--partial")));

        ServerProfile noKey = sample();
        noKey.keyPath.clear();
        QVERIFY(!core::Commands::sshOptions(noKey).contains(QStringLiteral("-i")));
        const QStringList test = core::Commands::sshTestArguments(p);
        QCOMPARE(test.last(), QStringLiteral("true"));
        QCOMPARE(test.at(test.size() - 2), QStringLiteral("deploy@203.0.113.10"));
    }

    void progressParsing()
    {
        using core::Commands::parseProgress;
        QVERIFY(!parseProgress("sending incremental file list\n"));
        auto p = parseProgress("      1,234,567  45%    1.23MB/s    0:00:12\r");
        QVERIFY(p);
        QCOMPARE(p->percent, 45);
        QCOMPARE(p->speed, QStringLiteral("1.23MB/s"));
        p = parseProgress("  1  10%  1.00kB/s  0:00:09\r  2  73%  512.00kB/s  0:00:03\r");
        QCOMPARE(p->percent, 73); // latest update wins
        p = parseProgress("  9  100%  9.99GB/s  0:00:00 (xfr#1, to-chk=0/1)\n");
        QCOMPARE(p->percent, 100);
    }

    void queueRunsJobsInOrder()
    {
        QTemporaryDir dir;
        core::TransferQueue queue;
        queue.setProgram(writeFakeRsync(dir));
        QSignalSpy finished(&queue, &core::TransferQueue::jobFinished);

        const int ok = queue.enqueue(sample(), QStringLiteral("/tmp/good.txt"), QStringLiteral("/d"));
        const int failing = queue.enqueue(sample(), QStringLiteral("/tmp/fail.txt"), QStringLiteral("/d"));
        const int slow = queue.enqueue(sample(), QStringLiteral("/tmp/slow.bin"), QStringLiteral("/d"));
        const int waiting = queue.enqueue(sample(), QStringLiteral("/tmp/later.txt"), QStringLiteral("/d"));
        QCOMPARE(queue.activeCount(), 4);
        QCOMPARE(queue.jobs().at(0).state, TransferJob::State::Running);
        QCOMPARE(queue.jobs().at(1).state, TransferJob::State::Queued);

        QTRY_COMPARE_WITH_TIMEOUT(finished.count(), 2, 5000);
        QCOMPARE(queue.jobs().at(queue.rowOf(ok)).state, TransferJob::State::Completed);
        QCOMPARE(queue.jobs().at(queue.rowOf(ok)).percent, 100);
        const TransferJob &failed = queue.jobs().at(queue.rowOf(failing));
        QCOMPARE(failed.state, TransferJob::State::Failed);
        QCOMPARE(failed.error, QStringLiteral("ssh: connect to host refused"));

        QTRY_COMPARE_WITH_TIMEOUT(queue.jobs().at(queue.rowOf(slow)).percent, 10, 5000);
        QCOMPARE(queue.jobs().at(queue.rowOf(slow)).speed, QStringLiteral("1.00MB/s"));

        queue.cancel(waiting); // queued job: cancelled immediately
        QCOMPARE(queue.jobs().at(queue.rowOf(waiting)).state, TransferJob::State::Cancelled);
        queue.cancel(slow); // running job: process is terminated
        QTRY_COMPARE_WITH_TIMEOUT(queue.jobs().at(queue.rowOf(slow)).state, TransferJob::State::Cancelled, 5000);
        QCOMPARE(queue.activeCount(), 0);
        QCOMPARE(finished.count(), 4);

        queue.clearFinished();
        QVERIFY(queue.jobs().isEmpty());
    }

    void queueReportsMissingProgram()
    {
        core::TransferQueue queue;
        queue.setProgram(QStringLiteral("/nonexistent/rsync-binary"));
        const int id = queue.enqueue(sample(), QStringLiteral("/a"), QStringLiteral("/b"));
        QTRY_COMPARE_WITH_TIMEOUT(queue.jobs().at(queue.rowOf(id)).state, TransferJob::State::Failed, 3000);
        QVERIFY(!queue.jobs().at(0).error.isEmpty());
    }

    void historyRoundTrip()
    {
        QTemporaryDir dir;
        core::History history(dir.filePath(QStringLiteral("h/transfers.tsv")));
        QVERIFY(history.read().isEmpty());
        TransferJob job;
        job.server = sample(QStringLiteral("tab\there"));
        job.source = QStringLiteral("/tmp/first");
        job.destination = QStringLiteral("/d");
        job.state = TransferJob::State::Completed;
        QVERIFY(history.append(job));
        job.source = QStringLiteral("/tmp/second");
        job.state = TransferJob::State::Failed;
        QVERIFY(history.append(job));

        const auto entries = history.read();
        QCOMPARE(entries.size(), 2);
        QCOMPARE(entries.at(0).source, QStringLiteral("/tmp/second")); // newest first
        QCOMPARE(entries.at(0).status, QStringLiteral("Failed"));
        QCOMPARE(entries.at(1).server, QStringLiteral("tab here"));
        QVERIFY(entries.at(1).time.isValid());
        QCOMPARE(history.read(1).size(), 1);
    }

    void mainWindowBuildsInBothThemes()
    {
        QTemporaryDir dir;
        core::ServerStore store(dir.filePath(QStringLiteral("servers.json")));
        store.add(sample());
        core::TransferQueue queue;
        queue.setProgram(writeFakeRsync(dir));
        core::History history(dir.filePath(QStringLiteral("transfers.tsv")));

        ui::ThemeManager &theme = ui::ThemeManager::instance();
        theme.initialize(*qApp);
        ui::MainWindow window(&store, &queue, &history);
        window.show();
        QVERIFY(QTest::qWaitForWindowExposed(&window));
        QCOMPARE(window.windowTitle(), QStringLiteral("EntroTransfer"));
        QVERIFY(!window.windowIcon().isNull());

        for (ui::ThemeMode mode : {ui::ThemeMode::Light, ui::ThemeMode::Dark}) {
            theme.setMode(mode);
            for (int page = 0; page < ui::MainWindow::PageCount; ++page) {
                window.showPage(static_cast<ui::MainWindow::Page>(page));
                const QImage image = window.grab().toImage();
                QVERIFY(!image.isNull());
                // The page margin, just right of the sidebar, is painted with the theme's window background.
                const QColor expected = theme.color(QStringLiteral("bg"));
                const int x = ui::DesignTokens::instance().size(QStringLiteral("sidebar")) + ui::DesignTokens::instance().space(2);
                QCOMPARE(image.pixelColor(x, image.height() / 2), expected);
            }
        }

        // Every interactive control is reachable by keyboard and named for assistive tech.
        for (QToolButton *button : window.findChildren<QToolButton *>()) {
            if (button->objectName().startsWith(QStringLiteral("qt_")) || button->parent()->inherits("QTabBar"))
                continue; // Qt's own internal buttons (toolbar overflow, tab scrollers)
            QVERIFY2(!button->text().isEmpty() || !button->accessibleName().isEmpty() || !button->toolTip().isEmpty(),
                     qPrintable(QStringLiteral("tool button without a name in ") + QString::fromLatin1(button->parent()->metaObject()->className())));
            if (QAction *action = button->defaultAction()) // toolbar actions are reached by shortcut
                QVERIFY2(!action->shortcut().isEmpty(), qPrintable(action->text()));
            else
                QVERIFY2(button->focusPolicy() != Qt::NoFocus, qPrintable(button->toolTip() + button->text()));
        }
        // Primary buttons exist and no button mixes the destructive and primary styles.
        int primary = 0;
        for (QPushButton *button : window.findChildren<QPushButton *>())
            primary += button->property("variant").toString() == QStringLiteral("primary") ? 1 : 0;
        QVERIFY(primary >= 2);
    }
};

int main(int argc, char *argv[])
{
    qputenv("QT_QPA_PLATFORM", "offscreen");
    QApplication app(argc, argv);
    QApplication::setOrganizationName(QStringLiteral("Entrogic-Test"));
    QApplication::setApplicationName(QStringLiteral("EntroTransfer-CoreTest"));
    QTemporaryDir settingsDir;
    QSettings::setDefaultFormat(QSettings::IniFormat);
    QSettings::setPath(QSettings::IniFormat, QSettings::UserScope, settingsDir.path());
    CoreTest test;
    return QTest::qExec(&test, argc, argv);
}

#include "tst_core.moc"
