#include "DesignTokens.hpp"

#include <QFile>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>

#include <algorithm>
#include <cmath>

namespace entro::ui {

namespace {

QStringList toStringList(const QJsonValue &value)
{
    QStringList out;
    for (const QJsonValue &v : value.toArray())
        out << v.toString();
    return out;
}

QString cssFamilyList(const QStringList &families)
{
    static const QStringList generic{QStringLiteral("sans-serif"), QStringLiteral("serif"), QStringLiteral("monospace")};
    QStringList quoted;
    for (const QString &family : families)
        quoted << (generic.contains(family) ? family : QLatin1Char('"') + family + QLatin1Char('"'));
    return quoted.join(QStringLiteral(", "));
}

double channelLuminance(double c)
{
    return c <= 0.03928 ? c / 12.92 : std::pow((c + 0.055) / 1.055, 2.4);
}

double luminance(const QColor &c)
{
    return 0.2126 * channelLuminance(c.redF()) + 0.7152 * channelLuminance(c.greenF())
         + 0.0722 * channelLuminance(c.blueF());
}

} // namespace

const DesignTokens &DesignTokens::instance()
{
    static const DesignTokens tokens = [] {
        QFile file(QStringLiteral(":/themes/tokens.json"));
        QString error = QStringLiteral("cannot open resource");
        DesignTokens loaded;
        if (file.open(QIODevice::ReadOnly))
            loaded = fromJson(file.readAll(), &error);
        if (!loaded.isValid())
            qFatal("EntroTransfer: design tokens failed to load: %s", qPrintable(error));
        return loaded;
    }();
    return tokens;
}

DesignTokens DesignTokens::fromJson(const QByteArray &json, QString *error)
{
    auto fail = [error](const QString &message) {
        if (error)
            *error = message;
        return DesignTokens{};
    };

    QJsonParseError parseError;
    const QJsonDocument doc = QJsonDocument::fromJson(json, &parseError);
    if (parseError.error != QJsonParseError::NoError || !doc.isObject())
        return fail(QStringLiteral("invalid JSON: %1").arg(parseError.errorString()));
    const QJsonObject root = doc.object();

    DesignTokens t;

    const QJsonObject brand = root.value(QLatin1String("brand")).toObject();
    for (auto it = brand.begin(); it != brand.end(); ++it) {
        const QColor color(it.value().toString());
        if (!color.isValid())
            return fail(QStringLiteral("brand.%1 is not a color").arg(it.key()));
        t.m_brand.insert(it.key(), color);
    }
    if (t.m_brand.isEmpty())
        return fail(QStringLiteral("missing \"brand\" colors"));

    const QJsonObject colors = root.value(QLatin1String("color")).toObject();
    auto readSet = [&](const QString &name, QHash<QString, QColor> &target) -> QString {
        const QJsonObject set = colors.value(name).toObject();
        if (set.isEmpty())
            return QStringLiteral("missing \"color.%1\"").arg(name);
        for (auto it = set.begin(); it != set.end(); ++it) {
            const QString raw = it.value().toString();
            QColor color;
            if (raw.startsWith(QLatin1String("{brand.")) && raw.endsWith(QLatin1Char('}')))
                color = t.m_brand.value(raw.mid(7, raw.size() - 8));
            else
                color = QColor(raw);
            if (!color.isValid())
                return QStringLiteral("color.%1.%2 has invalid value \"%3\"").arg(name, it.key(), raw);
            target.insert(it.key(), color);
        }
        return {};
    };
    if (const QString e = readSet(QStringLiteral("dark"), t.m_dark); !e.isEmpty())
        return fail(e);
    if (const QString e = readSet(QStringLiteral("light"), t.m_light); !e.isEmpty())
        return fail(e);
    for (const QString &key : t.m_dark.keys()) {
        if (!t.m_light.contains(key))
            return fail(QStringLiteral("color.light is missing \"%1\"").arg(key));
    }
    for (const QString &key : t.m_light.keys()) {
        if (!t.m_dark.contains(key))
            return fail(QStringLiteral("color.dark is missing \"%1\"").arg(key));
    }

    auto readMetrics = [&](const QString &prefix, const QJsonObject &object) {
        for (auto it = object.begin(); it != object.end(); ++it)
            t.m_metrics.insert(prefix + it.key(), it.value().toInt());
    };
    readMetrics(QStringLiteral("space."), root.value(QLatin1String("space")).toObject());
    readMetrics(QStringLiteral("radius."), root.value(QLatin1String("radius")).toObject());
    readMetrics(QStringLiteral("size."), root.value(QLatin1String("size")).toObject());

    const QJsonObject font = root.value(QLatin1String("font")).toObject();
    readMetrics(QStringLiteral("font.size."), font.value(QLatin1String("size")).toObject());
    readMetrics(QStringLiteral("font.weight."), font.value(QLatin1String("weight")).toObject());
    t.m_fontFamilies = toStringList(font.value(QLatin1String("family")));
    t.m_monoFamilies = toStringList(font.value(QLatin1String("mono")));
    if (t.m_fontFamilies.isEmpty() || !t.hasMetric(QStringLiteral("font.size.md")))
        return fail(QStringLiteral("missing \"font\" definitions"));

    t.m_valid = true;
    return t;
}

QColor DesignTokens::color(Theme theme, const QString &key) const
{
    const auto &set = theme == Theme::Dark ? m_dark : m_light;
    const auto it = set.constFind(key);
    if (it == set.constEnd()) {
        qWarning("DesignTokens: unknown color token \"%s\"", qPrintable(key));
        return QColor(Qt::magenta); // deliberately loud so a typo is noticed
    }
    return *it;
}

QColor DesignTokens::brand(const QString &key) const
{
    return m_brand.value(key);
}

QStringList DesignTokens::colorKeys(Theme theme) const
{
    return (theme == Theme::Dark ? m_dark : m_light).keys();
}

QFont DesignTokens::baseFont() const
{
    return font(QStringLiteral("md"), QStringLiteral("regular"));
}

QFont DesignTokens::font(const QString &sizeKey, const QString &weightKey) const
{
    QFont f;
    QStringList families = m_fontFamilies;
    families.removeAll(QStringLiteral("sans-serif"));
    f.setFamilies(families);
    f.setStyleHint(QFont::SansSerif);
    f.setPixelSize(fontSize(sizeKey));
    f.setWeight(static_cast<QFont::Weight>(fontWeight(weightKey)));
    return f;
}

QHash<QString, QString> DesignTokens::flattened(Theme theme) const
{
    QHash<QString, QString> out;
    for (auto it = m_brand.begin(); it != m_brand.end(); ++it)
        out.insert(QStringLiteral("brand.") + it.key(), it.value().name(QColor::HexRgb).toUpper());
    const auto &set = theme == Theme::Dark ? m_dark : m_light;
    for (auto it = set.begin(); it != set.end(); ++it)
        out.insert(QStringLiteral("color.") + it.key(), it.value().name(QColor::HexRgb).toUpper());
    for (auto it = m_metrics.begin(); it != m_metrics.end(); ++it) {
        const bool unitless = it.key().startsWith(QLatin1String("font.weight."));
        out.insert(it.key(), unitless ? QString::number(it.value()) : QString::number(it.value()) + QStringLiteral("px"));
    }
    out.insert(QStringLiteral("font.family"), cssFamilyList(m_fontFamilies));
    out.insert(QStringLiteral("font.mono"), cssFamilyList(m_monoFamilies));
    return out;
}

double DesignTokens::contrastRatio(const QColor &a, const QColor &b)
{
    const double la = luminance(a);
    const double lb = luminance(b);
    return (std::max(la, lb) + 0.05) / (std::min(la, lb) + 0.05);
}

} // namespace entro::ui
