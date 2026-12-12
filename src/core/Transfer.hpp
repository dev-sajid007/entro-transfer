#pragma once

#include "ServerProfile.hpp"

#include <QList>
#include <QObject>
#include <QString>
#include <QStringList>

#include <optional>

class QProcess;

namespace entro::core {

struct TransferOptions {
    bool compress = true;  ///< rsync -z
    bool keepPartial = true; ///< rsync --partial, so interrupted uploads can resume
};

struct RsyncProgress {
    int percent = 0;
    QString speed; ///< e.g. "1.23MB/s"
};

/// Pure helpers that build the ssh/rsync command lines. No shell is involved:
/// every value is passed as a separate argument.
namespace Commands {
/// Options shared by every ssh invocation (non-interactive, key, port).
QStringList sshOptions(const ServerProfile &server);
/// The single string rsync expects for -e, with each word quoted for rsync's own parser.
QString rsyncRemoteShell(const ServerProfile &server);
QStringList rsyncArguments(const ServerProfile &server, const QString &source, const QString &destination,
                           const TransferOptions &options);
/// Arguments for a connection check: ssh ... user@host true
QStringList sshTestArguments(const ServerProfile &server);
/// Parses the latest --info=progress2 line contained in \a chunk.
std::optional<RsyncProgress> parseProgress(const QByteArray &chunk);
} // namespace Commands

struct TransferJob {
    enum class State { Queued, Running, Completed, Failed, Cancelled };

    int id = 0;
    ServerProfile server;
    QString source;
    QString destination;
    State state = State::Queued;
    int percent = 0;
    QString speed;
    QString error;

    bool isFinished() const { return state != State::Queued && state != State::Running; }
};

/// Runs uploads one at a time with rsync over ssh.
class TransferQueue : public QObject {
    Q_OBJECT
public:
    explicit TransferQueue(QObject *parent = nullptr);
    ~TransferQueue() override;

    void setOptions(const TransferOptions &options) { m_options = options; }
    TransferOptions options() const { return m_options; }
    /// Overrides the rsync executable (used by tests).
    void setProgram(const QString &program) { m_program = program; }

    const QList<TransferJob> &jobs() const { return m_jobs; }
    int rowOf(int id) const;
    int activeCount() const;

    int enqueue(const ServerProfile &server, const QString &source, const QString &destination);
    void cancel(int id);
    void clearFinished();

signals:
    void jobAdded(int row);
    void jobChanged(int row);
    void jobsReset();
    void jobFinished(const entro::core::TransferJob &job);

private:
    void startNext();
    void finishCurrent(TransferJob::State state, const QString &error);

    QList<TransferJob> m_jobs;
    TransferOptions m_options;
    QString m_program = QStringLiteral("rsync");
    QProcess *m_process = nullptr;
    int m_currentId = 0;
    int m_nextId = 1;
    QByteArray m_stderr;
    bool m_cancelRequested = false;
};

/// One-shot SSH reachability check for a profile.
class ConnectionTest : public QObject {
    Q_OBJECT
public:
    explicit ConnectionTest(QObject *parent = nullptr);
    void start(const ServerProfile &server);
    bool isRunning() const;

signals:
    void finished(bool ok, const QString &message);

private:
    QProcess *m_process = nullptr;
};

} // namespace entro::core
