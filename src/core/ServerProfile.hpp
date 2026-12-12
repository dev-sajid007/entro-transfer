#pragma once

#include <QJsonObject>
#include <QList>
#include <QObject>
#include <QString>

namespace entro::core {

/// One saved VPS profile. The JSON layout matches the original
/// entro-transfer.sh script (~/.config/entro-transfer/servers.json).
struct ServerProfile {
    QString name;
    QString host;
    QString user = QStringLiteral("root");
    int port = 22;
    QString keyPath;
    QString destination = QStringLiteral("/var/www/");

    /// "user@host"
    QString target() const { return user + QLatin1Char('@') + host; }
    /// Empty when the profile is valid, otherwise a user-facing message.
    QString validationError() const;

    QJsonObject toJson() const;
    static ServerProfile fromJson(const QJsonObject &object);

    bool operator==(const ServerProfile &) const = default;
};

class ServerStore : public QObject {
    Q_OBJECT
public:
    explicit ServerStore(QString filePath = defaultFilePath(), QObject *parent = nullptr);

    static QString defaultFilePath();
    QString filePath() const { return m_filePath; }

    const QList<ServerProfile> &profiles() const { return m_profiles; }
    int indexOf(const QString &name) const;

    /// Reads the file. A missing file is an empty list, not an error.
    bool load(QString *error = nullptr);
    bool save(QString *error = nullptr) const;

    /// Each mutator validates, rejects duplicate names and persists on success.
    bool add(const ServerProfile &profile, QString *error = nullptr);
    bool update(int index, const ServerProfile &profile, QString *error = nullptr);
    bool remove(int index, QString *error = nullptr);

signals:
    void changed();

private:
    QString m_filePath;
    QList<ServerProfile> m_profiles;
};

} // namespace entro::core
