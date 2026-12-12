#pragma once

#include "Transfer.hpp"

#include <QDateTime>
#include <QList>
#include <QString>

namespace entro::core {

struct HistoryEntry {
    QDateTime time;
    QString status;
    QString server;
    QString source;
    QString destination;
};

/// Append-only, tab-separated log of finished transfers.
class History {
public:
    explicit History(QString filePath = defaultFilePath());
    static QString defaultFilePath();

    bool append(const TransferJob &job) const;
    /// Newest first, at most \a limit entries.
    QList<HistoryEntry> read(int limit = 500) const;

    static QString statusText(TransferJob::State state);

private:
    QString m_filePath;
};

} // namespace entro::core
