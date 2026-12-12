#include "SettingsPage.hpp"

#include "Icons.hpp"
#include "Widgets.hpp"
#include "themes/ThemeManager.hpp"

#include <QButtonGroup>
#include <QCheckBox>
#include <QCoreApplication>
#include <QDialogButtonBox>
#include <QFrame>
#include <QHBoxLayout>
#include <QLabel>
#include <QPushButton>
#include <QRadioButton>
#include <QScrollArea>
#include <QSettings>
#include <QVBoxLayout>

namespace entro::ui {

namespace {

const QLatin1String kCompress("transfer/compress");
const QLatin1String kPartial("transfer/keepPartial");

/// A titled settings group: heading and description above a card.
QVBoxLayout *addSection(QVBoxLayout *page, const QString &title, const QString &description)
{
    page->addWidget(makeLabel(title, "heading"));
    auto *hint = makeLabel(description, "secondary");
    hint->setWordWrap(true);
    page->addWidget(hint);
    page->addSpacing(T().space(1));
    QFrame *card = makeCard();
    auto *layout = new QVBoxLayout(card);
    layout->setContentsMargins(T().space(4), T().space(3), T().space(4), T().space(3));
    layout->setSpacing(T().space(2));
    page->addWidget(card);
    page->addSpacing(T().space(4));
    return layout;
}

QWidget *optionRow(QWidget *control, const QString &iconName, const QString &caption)
{
    auto *row = new QWidget;
    auto *layout = new QHBoxLayout(row);
    layout->setContentsMargins(0, 0, 0, 0);
    layout->setSpacing(T().space(2));
    if (!iconName.isEmpty())
        layout->addWidget(new IconLabel(iconName, QStringLiteral("textSecondary")));
    layout->addWidget(control);
    layout->addStretch();
    layout->addWidget(makeLabel(caption, "caption"));
    return row;
}

} // namespace

// ----------------------------------------------------------------- AboutDialog

AboutDialog::AboutDialog(QWidget *parent) : QDialog(parent)
{
    setWindowTitle(tr("About EntroTransfer"));
    setModal(true);

    auto *root = new QVBoxLayout(this);
    root->setContentsMargins(T().space(6), T().space(6), T().space(6), T().space(5));
    root->setSpacing(T().space(2));

    root->addWidget(new BrandLogo(BrandLogo::Kind::Full, T().space(6) * 4), 0, Qt::AlignHCenter);
    root->addSpacing(T().space(4));

    auto *name = makeLabel(QStringLiteral("EntroTransfer"), "title");
    name->setAlignment(Qt::AlignHCenter);
    root->addWidget(name);
    auto *byline = makeLabel(tr("By Entrogic"), "subheading");
    byline->setAlignment(Qt::AlignHCenter);
    root->addWidget(byline);
    auto *version = makeLabel(tr("Version %1").arg(QCoreApplication::applicationVersion()), "caption");
    version->setAlignment(Qt::AlignHCenter);
    root->addWidget(version);
    root->addSpacing(T().space(2));
    auto *about = makeLabel(tr("Secure file transfer to your servers over SSH."), "secondary");
    about->setAlignment(Qt::AlignHCenter);
    about->setWordWrap(true);
    root->addWidget(about);
    auto *qt = makeLabel(tr("Built with Qt %1").arg(QString::fromLatin1(qVersion())), "caption");
    qt->setAlignment(Qt::AlignHCenter);
    root->addWidget(qt);
    root->addSpacing(T().space(4));

    auto *close = makeButton(tr("Close"), "primary");
    close->setDefault(true);
    connect(close, &QPushButton::clicked, this, &QDialog::accept);
    root->addWidget(close, 0, Qt::AlignHCenter);
    setFixedWidth(T().size(QStringLiteral("cardMinWidth")) + T().space(6) * 3);
}

// ---------------------------------------------------------------- SettingsPage

core::TransferOptions SettingsPage::savedTransferOptions()
{
    const QSettings settings;
    core::TransferOptions options;
    options.compress = settings.value(kCompress, options.compress).toBool();
    options.keepPartial = settings.value(kPartial, options.keepPartial).toBool();
    return options;
}

SettingsPage::SettingsPage(QWidget *parent) : QWidget(parent)
{
    setObjectName(QStringLiteral("Page"));
    auto *outer = new QVBoxLayout(this);
    outer->setContentsMargins(0, 0, 0, 0);
    auto *scroll = new QScrollArea;
    scroll->setWidgetResizable(true);
    scroll->setFrameShape(QFrame::NoFrame);
    outer->addWidget(scroll);

    auto *content = new QWidget;
    scroll->setWidget(content);
    auto *row = new QHBoxLayout(content);
    row->setContentsMargins(T().space(5), T().space(5), T().space(5), T().space(5));
    auto *page = new QVBoxLayout;
    page->setSpacing(T().space(1));
    row->addLayout(page, 0);
    row->addStretch(1);
    auto *column = new QWidget; // fixes a comfortable reading width for the settings column
    column->setFixedSize(T().size(QStringLiteral("cardMinWidth")) * 2, 0);
    page->addWidget(column);

    page->addWidget(makeLabel(tr("Settings"), "title"));
    page->addSpacing(T().space(4));

    // Appearance
    QVBoxLayout *appearance = addSection(page, tr("Appearance"), tr("Choose how EntroTransfer looks."));
    m_dark = new QRadioButton(tr("Dark"));
    m_light = new QRadioButton(tr("Light"));
    m_system = new QRadioButton(tr("System"));
    auto *group = new QButtonGroup(this);
    group->addButton(m_dark);
    group->addButton(m_light);
    group->addButton(m_system);
    appearance->addWidget(optionRow(m_dark, QStringLiteral("moon"), tr("Default")));
    appearance->addWidget(makeSeparator(Qt::Horizontal));
    appearance->addWidget(optionRow(m_light, QStringLiteral("sun"), {}));
    appearance->addWidget(makeSeparator(Qt::Horizontal));
    appearance->addWidget(optionRow(m_system, QStringLiteral("monitor"), tr("Follows your operating system")));

    ThemeManager &theme = ThemeManager::instance();
    connect(m_dark, &QRadioButton::clicked, &theme, [&theme] { theme.setMode(ThemeMode::Dark); });
    connect(m_light, &QRadioButton::clicked, &theme, [&theme] { theme.setMode(ThemeMode::Light); });
    connect(m_system, &QRadioButton::clicked, &theme, [&theme] { theme.setMode(ThemeMode::System); });
    connect(&theme, &ThemeManager::modeChanged, this, &SettingsPage::syncThemeButtons);
    syncThemeButtons();

    // Transfers
    QVBoxLayout *transfers = addSection(page, tr("Transfers"), tr("Applies to uploads you start from now on."));
    const core::TransferOptions saved = savedTransferOptions();
    m_compress = new QCheckBox(tr("Compress data during transfer"));
    m_compress->setChecked(saved.compress);
    m_partial = new QCheckBox(tr("Keep partial files so interrupted uploads can resume"));
    m_partial->setChecked(saved.keepPartial);
    transfers->addWidget(m_compress);
    transfers->addWidget(makeSeparator(Qt::Horizontal));
    transfers->addWidget(m_partial);
    auto store = [this] {
        QSettings settings;
        settings.setValue(kCompress, m_compress->isChecked());
        settings.setValue(kPartial, m_partial->isChecked());
        emit transferOptionsChanged(savedTransferOptions());
    };
    connect(m_compress, &QCheckBox::toggled, this, store);
    connect(m_partial, &QCheckBox::toggled, this, store);

    // About
    QVBoxLayout *about = addSection(page, tr("About"), tr("Application and vendor information."));
    auto *aboutRow = new QHBoxLayout;
    aboutRow->setSpacing(T().space(3));
    aboutRow->addWidget(new BrandLogo(BrandLogo::Kind::Symbol, T().space(6) + T().space(2)));
    auto *names = new QVBoxLayout;
    names->setSpacing(0);
    names->addWidget(makeLabel(QStringLiteral("EntroTransfer"), "subheading"));
    names->addWidget(makeLabel(tr("By Entrogic · Version %1").arg(QCoreApplication::applicationVersion()), "caption"));
    aboutRow->addLayout(names, 1);
    auto *aboutButton = makeButton(tr("About EntroTransfer"));
    aboutRow->addWidget(aboutButton);
    about->addLayout(aboutRow);
    connect(aboutButton, &QPushButton::clicked, this, &SettingsPage::aboutRequested);

    page->addStretch();
}

void SettingsPage::syncThemeButtons()
{
    switch (ThemeManager::instance().mode()) {
    case ThemeMode::Dark:
        m_dark->setChecked(true);
        break;
    case ThemeMode::Light:
        m_light->setChecked(true);
        break;
    case ThemeMode::System:
        m_system->setChecked(true);
        break;
    }
}

} // namespace entro::ui
