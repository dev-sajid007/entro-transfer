#include "ServerProfile.hpp"

#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QJsonArray>
#include <QJsonDocument>
#include <QSaveFile>
#include <QStandardPaths>

namespace entro::core {

QString ServerProfile::validationError() const
{
    if (name.trimmed().isEmpty())
        return QObject::tr("Enter a name for this server.");
    if (host.trimmed().isEmpty())
        return QObject::tr("Enter the server's IP address or hostname.");
    if (host.contains(QLatin1Char(' ')) || host.startsWith(QLatin1Char('-')))
        return QObject::tr("The hostname can't contain spaces or start with a dash.");
    if (user.trimmed().isEmpty())
        return QObject::tr("Enter the SSH username.");
    if (user.contains(QLatin1Char(' ')) || user.contains(QLatin1Char('@')) || user.startsWith(QLatin1Char('-')))
        return QObject::tr("The username can't contain spaces or @, or start with a dash.");
    if (port < 1 || port > 65535)
        return QObject::tr("The SSH port must be between 1 and 65535.");
    if (destination.trimmed().isEmpty())
        return QObject::tr("Enter the default remote folder.");
    return {};
}

QJsonObject ServerProfile::toJson() const
{
    return {
        {QStringLiteral("name"), name},
        {QStringLiteral("host"), host},
        {QStringLiteral("user"), user},
        {QStringLiteral("port"), QString::number(port)}, // the shell script stores the port as a string
        {QStringLiteral("key"), keyPath},
        {QStringLiteral("dest"), destination},
    };
}

ServerProfile ServerProfile::fromJson(const QJsonObject &object)
{
    ServerProfile p;
    p.name = object.value(QLatin1String("name")).toString();
    p.host = object.value(QLatin1String("host")).toString();
    p.user = object.value(QLatin1String("user")).toString(p.user);
    const QJsonValue port = object.value(QLatin1String("port"));
    p.port = port.isString() ? port.toString().toInt() : port.toInt(22);
    p.keyPath = object.value(QLatin1String("key")).toString();
    p.destination = object.value(QLatin1String("dest")).toString(p.destination);
    return p;
}

ServerStore::ServerStore(QString filePath, QObject *parent) : QObject(parent), m_filePath(std::move(filePath)) {}

QString ServerStore::defaultFilePath()
{
    // Same location the shell script uses, so existing profiles carry over.
    return QDir::homePath() + QStringLiteral("/.config/entro-transfer/servers.json");
}

int ServerStore::indexOf(const QString &name) const
{
    for (int i = 0; i < m_profiles.size(); ++i) {
        if (m_profiles.at(i).name == name)
            return i;
    }
    return -1;
}

bool ServerStore::load(QString *error)
{
    m_profiles.clear();
    QFile file(m_filePath);
    if (!file.exists()) {
        emit changed();
        return true;
    }
    if (!file.open(QIODevice::ReadOnly)) {
        if (error)
            *error = tr("Couldn't read %1: %2").arg(m_filePath, file.errorString());
        emit changed();
        return false;
    }
    QJsonParseError parseError;
    const QJsonDocument doc = QJsonDocument::fromJson(file.readAll(), &parseError);
    if (parseError.error != QJsonParseError::NoError || !doc.isArray()) {
        if (error)
            *error = tr("%1 isn't a valid server list.").arg(m_filePath);
        emit changed();
        return false;
    }
    for (const QJsonValue &value : doc.array())
        m_profiles.append(ServerProfile::fromJson(value.toObject()));
    emit changed();
    return true;
}

bool ServerStore::save(QString *error) const
{
    QJsonArray array;
    for (const ServerProfile &profile : m_profiles)
        array.append(profile.toJson());

    QDir().mkpath(QFileInfo(m_filePath).absolutePath());
    QSaveFile file(m_filePath);
    if (!file.open(QIODevice::WriteOnly) || file.write(QJsonDocument(array).toJson()) < 0 || !file.commit()) {
        if (error)
            *error = tr("Couldn't save %1: %2").arg(m_filePath, file.errorString());
        return false;
    }
    return true;
}

bool ServerStore::add(const ServerProfile &profile, QString *error)
{
    return update(-1, profile, error);
}

bool ServerStore::update(int index, const ServerProfile &profile, QString *error)
{
    auto fail = [error](const QString &message) {
        if (error)
            *error = message;
        return false;
    };
    if (index >= m_profiles.size())
        return fail(tr("That server no longer exists."));
    if (const QString invalid = profile.validationError(); !invalid.isEmpty())
        return fail(invalid);
    const int existing = indexOf(profile.name);
    if (existing >= 0 && existing != index)
        return fail(tr("A server named \"%1\" already exists.").arg(profile.name));

    const QList<ServerProfile> previous = m_profiles;
    if (index < 0)
        m_profiles.append(profile);
    else
        m_profiles[index] = profile;
    if (!save(error)) {
        m_profiles = previous;
        return false;
    }
    emit changed();
    return true;
}

bool ServerStore::remove(int index, QString *error)
{
    if (index < 0 || index >= m_profiles.size()) {
        if (error)
            *error = tr("That server no longer exists.");
        return false;
    }
    const QList<ServerProfile> previous = m_profiles;
    m_profiles.removeAt(index);
    if (!save(error)) {
        m_profiles = previous;
        return false;
    }
    emit changed();
    return true;
}

} // namespace entro::core
