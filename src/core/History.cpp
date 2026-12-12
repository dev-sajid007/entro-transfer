#include "History.hpp"

#include <QDir>
#include <QFile>
#include <QFileInfo>

namespace entro::core {

namespace {
QString clean(QString field)
{
    return field.replace(QLatin1Char('\t'), QLatin1Char(' ')).replace(QLatin1Char('\n'), QLatin1Char(' '));
}
} // namespace

History::History(QString filePath) : m_filePath(std::move(filePath)) {}

QString History::defaultFilePath()
{
    return QDir::homePath() + QStringLiteral("/.config/entro-transfer/transfers.tsv");
}

QString History::statusText(TransferJob::State state)
{
    switch (state) {
    case TransferJob::State::Queued:
        return QStringLiteral("Queued");
    case TransferJob::State::Running:
        return QStringLiteral("Uploading");
    case TransferJob::State::Completed:
        return QStringLiteral("Completed");
    case TransferJob::State::Failed:
        return QStringLiteral("Failed");
    case TransferJob::State::Cancelled:
        return QStringLiteral("Cancelled");
    }
    return {};
}

bool History::append(const TransferJob &job) const
{
    QDir().mkpath(QFileInfo(m_filePath).absolutePath());
    QFile file(m_filePath);
    if (!file.open(QIODevice::Append | QIODevice::Text))
        return false;
    const QStringList fields{QDateTime::currentDateTime().toString(Qt::ISODate), statusText(job.state),
                             clean(job.server.name), clean(job.source), clean(job.destination)};
    return file.write(fields.join(QLatin1Char('\t')).toUtf8() + '\n') > 0;
}

QList<HistoryEntry> History::read(int limit) const
{
    QList<HistoryEntry> entries;
    QFile file(m_filePath);
    if (!file.open(QIODevice::ReadOnly | QIODevice::Text))
        return entries;
    const QList<QByteArray> lines = file.readAll().split('\n');
    for (auto it = lines.crbegin(); it != lines.crend() && entries.size() < limit; ++it) {
        const QStringList f = QString::fromUtf8(*it).split(QLatin1Char('\t'));
        if (f.size() < 5)
            continue;
        entries.append({QDateTime::fromString(f.at(0), Qt::ISODate), f.at(1), f.at(2), f.at(3), f.at(4)});
    }
    return entries;
}

} // namespace entro::core
