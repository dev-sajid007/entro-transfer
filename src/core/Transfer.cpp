#include "Transfer.hpp"

#include <QProcess>
#include <QRegularExpression>

namespace entro::core {

namespace Commands {

QStringList sshOptions(const ServerProfile &server)
{
    // BatchMode: the GUI has no terminal, so fail fast instead of waiting for a password prompt.
    QStringList args{QStringLiteral("-o"), QStringLiteral("BatchMode=yes"),
                     QStringLiteral("-o"), QStringLiteral("ConnectTimeout=10"),
                     QStringLiteral("-p"), QString::number(server.port)};
    if (!server.keyPath.trimmed().isEmpty())
        args << QStringLiteral("-i") << server.keyPath;
    return args;
}

QString rsyncRemoteShell(const ServerProfile &server)
{
    QStringList words{QStringLiteral("ssh")};
    for (const QString &arg : sshOptions(server)) {
        QString quoted = arg;
        quoted.replace(QLatin1Char('\''), QLatin1String("'\\''"));
        words << QLatin1Char('\'') + quoted + QLatin1Char('\'');
    }
    return words.join(QLatin1Char(' '));
}

QStringList rsyncArguments(const ServerProfile &server, const QString &source, const QString &destination,
                           const TransferOptions &options)
{
    QStringList args{QStringLiteral("-a"), QStringLiteral("--protect-args"), QStringLiteral("--mkpath"),
                     QStringLiteral("--info=progress2"), QStringLiteral("--no-inc-recursive")};
    if (options.compress)
        args << QStringLiteral("-z");
    if (options.keepPartial)
        args << QStringLiteral("--partial");
    args << QStringLiteral("-e") << rsyncRemoteShell(server);
    args << QStringLiteral("--") << source << server.target() + QLatin1Char(':') + destination;
    return args;
}

QStringList sshTestArguments(const ServerProfile &server)
{
    return sshOptions(server) << QStringLiteral("--") << server.target() << QStringLiteral("true");
}

std::optional<RsyncProgress> parseProgress(const QByteArray &chunk)
{
    static const QRegularExpression re(QStringLiteral(R"((\d{1,3})%\s+(\S+/s))"));
    const QString text = QString::fromUtf8(chunk);
    std::optional<RsyncProgress> result;
    auto it = re.globalMatch(text);
    while (it.hasNext()) {
        const auto match = it.next();
        result = RsyncProgress{qBound(0, match.captured(1).toInt(), 100), match.captured(2)};
    }
    return result;
}

} // namespace Commands

namespace {

QString lastLine(const QByteArray &output)
{
    const QStringList lines = QString::fromUtf8(output).split(QLatin1Char('\n'), Qt::SkipEmptyParts);
    return lines.isEmpty() ? QString() : lines.last().trimmed();
}

} // namespace

TransferQueue::TransferQueue(QObject *parent) : QObject(parent) {}

TransferQueue::~TransferQueue()
{
    if (m_process) {
        m_process->disconnect(this);
        m_process->kill();
        m_process->waitForFinished(1000);
    }
}

int TransferQueue::rowOf(int id) const
{
    for (int i = 0; i < m_jobs.size(); ++i) {
        if (m_jobs.at(i).id == id)
            return i;
    }
    return -1;
}

int TransferQueue::activeCount() const
{
    int count = 0;
    for (const TransferJob &job : m_jobs)
        count += job.isFinished() ? 0 : 1;
    return count;
}

int TransferQueue::enqueue(const ServerProfile &server, const QString &source, const QString &destination)
{
    TransferJob job;
    job.id = m_nextId++;
    job.server = server;
    job.source = source;
    job.destination = destination;
    m_jobs.append(job);
    emit jobAdded(m_jobs.size() - 1);
    startNext();
    return job.id;
}

void TransferQueue::cancel(int id)
{
    const int row = rowOf(id);
    if (row < 0 || m_jobs.at(row).isFinished())
        return;
    if (id == m_currentId && m_process) {
        m_cancelRequested = true;
        m_process->terminate(); // rsync cleans up and keeps the partial file
        return;
    }
    m_jobs[row].state = TransferJob::State::Cancelled;
    emit jobChanged(row);
    emit jobFinished(m_jobs.at(row));
}

void TransferQueue::clearFinished()
{
    m_jobs.removeIf([](const TransferJob &job) { return job.isFinished(); });
    emit jobsReset();
}

void TransferQueue::startNext()
{
    if (m_process)
        return;
    int row = -1;
    for (int i = 0; i < m_jobs.size(); ++i) {
        if (m_jobs.at(i).state == TransferJob::State::Queued) {
            row = i;
            break;
        }
    }
    if (row < 0)
        return;

    TransferJob &job = m_jobs[row];
    job.state = TransferJob::State::Running;
    m_currentId = job.id;
    m_cancelRequested = false;
    m_stderr.clear();
    emit jobChanged(row);

    m_process = new QProcess(this);
    connect(m_process, &QProcess::readyReadStandardOutput, this, [this] {
        const auto progress = Commands::parseProgress(m_process->readAllStandardOutput());
        const int r = rowOf(m_currentId);
        if (!progress || r < 0)
            return;
        m_jobs[r].percent = progress->percent;
        m_jobs[r].speed = progress->speed;
        emit jobChanged(r);
    });
    connect(m_process, &QProcess::readyReadStandardError, this,
            [this] { m_stderr += m_process->readAllStandardError(); });
    connect(m_process, &QProcess::errorOccurred, this, [this](QProcess::ProcessError error) {
        if (error == QProcess::FailedToStart)
            finishCurrent(TransferJob::State::Failed, tr("rsync isn't installed or couldn't be started."));
    });
    connect(m_process, &QProcess::finished, this, [this](int exitCode, QProcess::ExitStatus status) {
        if (m_cancelRequested)
            finishCurrent(TransferJob::State::Cancelled, {});
        else if (status == QProcess::NormalExit && exitCode == 0)
            finishCurrent(TransferJob::State::Completed, {});
        else {
            QString message = lastLine(m_stderr);
            if (message.isEmpty())
                message = tr("rsync exited with code %1.").arg(exitCode);
            finishCurrent(TransferJob::State::Failed, message);
        }
    });
    m_process->start(m_program, Commands::rsyncArguments(job.server, job.source, job.destination, m_options));
}

void TransferQueue::finishCurrent(TransferJob::State state, const QString &error)
{
    if (!m_process)
        return;
    m_process->disconnect(this);
    m_process->deleteLater();
    m_process = nullptr;

    const int row = rowOf(m_currentId);
    m_currentId = 0;
    if (row >= 0) {
        TransferJob &job = m_jobs[row];
        job.state = state;
        job.error = error;
        job.speed.clear();
        if (state == TransferJob::State::Completed)
            job.percent = 100;
        emit jobChanged(row);
        emit jobFinished(job);
    }
    startNext();
}

ConnectionTest::ConnectionTest(QObject *parent) : QObject(parent) {}

bool ConnectionTest::isRunning() const
{
    return m_process != nullptr;
}

void ConnectionTest::start(const ServerProfile &server)
{
    if (m_process)
        return;
    m_process = new QProcess(this);
    auto done = [this](bool ok, const QString &message) {
        if (!m_process)
            return;
        m_process->disconnect(this);
        m_process->deleteLater();
        m_process = nullptr;
        emit finished(ok, message);
    };
    connect(m_process, &QProcess::errorOccurred, this, [done](QProcess::ProcessError error) {
        if (error == QProcess::FailedToStart)
            done(false, tr("ssh isn't installed or couldn't be started."));
    });
    connect(m_process, &QProcess::finished, this, [this, done](int exitCode, QProcess::ExitStatus status) {
        const bool ok = status == QProcess::NormalExit && exitCode == 0;
        QString message = lastLine(m_process->readAllStandardError());
        if (!ok && message.isEmpty())
            message = tr("ssh exited with code %1.").arg(exitCode);
        done(ok, ok ? tr("Connected") : message);
    });
    m_process->start(QStringLiteral("ssh"), Commands::sshTestArguments(server));
}

} // namespace entro::core
