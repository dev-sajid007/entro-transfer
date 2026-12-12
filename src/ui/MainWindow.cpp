#include "MainWindow.hpp"

#include "FilesPage.hpp"
#include "Icons.hpp"
#include "ServersPage.hpp"
#include "SettingsPage.hpp"
#include "TransfersPage.hpp"
#include "Widgets.hpp"
#include "themes/ThemeManager.hpp"

#include <QAction>
#include <QButtonGroup>
#include <QCloseEvent>
#include <QHBoxLayout>
#include <QLabel>
#include <QMessageBox>
#include <QPushButton>
#include <QSettings>
#include <QShortcut>
#include <QStackedWidget>
#include <QStatusBar>
#include <QToolBar>
#include <QToolButton>
#include <QVBoxLayout>

namespace entro::ui {

MainWindow::MainWindow(core::ServerStore *store, core::TransferQueue *queue, core::History *history, QWidget *parent)
    : QMainWindow(parent), m_store(store), m_queue(queue), m_history(history)
{
    setWindowTitle(QStringLiteral("EntroTransfer"));
    setWindowIcon(QIcon(QStringLiteral(":/branding/app-icon.svg")));
    setMinimumSize(T().size(QStringLiteral("sidebar")) * 4, T().size(QStringLiteral("sidebar")) * 2 + T().space(6) * 3);
    resize(T().size(QStringLiteral("sidebar")) * 5 + T().space(6) * 2, T().size(QStringLiteral("sidebar")) * 3 + T().space(6) * 2);

    m_servers = new ServersPage(store);
    m_files = new FilesPage(store);
    m_transfers = new TransfersPage(queue, history);
    m_settings = new SettingsPage;

    m_stack = new QStackedWidget;
    m_stack->addWidget(m_servers);
    m_stack->addWidget(m_files);
    m_stack->addWidget(m_transfers);
    m_stack->addWidget(m_settings);

    auto *central = new QWidget;
    auto *layout = new QHBoxLayout(central);
    layout->setContentsMargins(0, 0, 0, 0);
    layout->setSpacing(0);
    layout->addWidget(buildSidebar());
    layout->addWidget(m_stack, 1);
    setCentralWidget(central);

    buildToolbar();
    buildStatusBar();

    connect(m_servers, &ServersPage::currentServerChanged, this, [this](int index) {
        m_files->setCurrentServer(index);
        updateStatus();
    });
    connect(m_servers, &ServersPage::connectionStateChanged, this, &MainWindow::updateStatus);
    connect(m_servers, &ServersPage::uploadRequested, this, [this](int index) {
        m_files->setCurrentServer(index);
        showPage(Files);
    });
    connect(m_servers, &ServersPage::statusMessage, this, [this](const QString &m) { statusBar()->showMessage(m, 6000); });
    connect(m_files, &FilesPage::statusMessage, this, [this](const QString &m) { statusBar()->showMessage(m, 6000); });
    connect(m_files, &FilesPage::uploadRequested, this, &MainWindow::startUpload);
    connect(m_settings, &SettingsPage::aboutRequested, this, &MainWindow::showAbout);
    connect(m_settings, &SettingsPage::transferOptionsChanged, m_queue, &core::TransferQueue::setOptions);
    connect(m_queue, &core::TransferQueue::jobAdded, this, &MainWindow::updateStatus);
    connect(m_queue, &core::TransferQueue::jobsReset, this, &MainWindow::updateStatus);
    connect(m_queue, &core::TransferQueue::jobFinished, this, [this](const core::TransferJob &job) {
        m_history->append(job);
        switch (job.state) {
        case core::TransferJob::State::Completed:
            statusBar()->showMessage(tr("Uploaded %1 to %2").arg(job.source, job.server.name), 8000);
            break;
        case core::TransferJob::State::Failed:
            statusBar()->showMessage(tr("Upload to %1 failed: %2").arg(job.server.name, job.error), 12000);
            break;
        default:
            statusBar()->showMessage(tr("Upload cancelled"), 6000);
        }
        updateStatus();
    });
    connect(&ThemeManager::instance(), &ThemeManager::themeChanged, this, &MainWindow::updateStatus);
    connect(&ThemeManager::instance(), &ThemeManager::modeChanged, this, &MainWindow::updateStatus);

    // Ctrl+1..4 switch pages.
    for (int i = 0; i < PageCount; ++i) {
        auto *shortcut = new QShortcut(QKeySequence(Qt::CTRL | static_cast<Qt::Key>(Qt::Key_1 + i)), this);
        connect(shortcut, &QShortcut::activated, this, [this, i] { showPage(static_cast<Page>(i)); });
    }

    restoreGeometry(QSettings().value(QStringLiteral("window/geometry")).toByteArray());
    showPage(Servers);
    updateStatus();
}

QWidget *MainWindow::buildSidebar()
{
    auto *sidebar = new QFrame;
    sidebar->setObjectName(QStringLiteral("Sidebar"));
    sidebar->setFixedWidth(T().size(QStringLiteral("sidebar")));
    auto *layout = new QVBoxLayout(sidebar);
    layout->setContentsMargins(0, T().space(4), 0, T().space(3));
    layout->setSpacing(0);

    // Brand block
    auto *brand = new QHBoxLayout;
    brand->setContentsMargins(T().space(4), 0, T().space(3), 0);
    brand->setSpacing(T().space(2));
    brand->addWidget(new BrandLogo(BrandLogo::Kind::Symbol, T().space(6)));
    auto *names = new QVBoxLayout;
    names->setSpacing(0);
    auto *name = makeLabel(QStringLiteral("EntroTransfer"));
    name->setObjectName(QStringLiteral("BrandName"));
    auto *byline = makeLabel(tr("By Entrogic"));
    byline->setObjectName(QStringLiteral("BrandByline"));
    names->addWidget(name);
    names->addWidget(byline);
    brand->addLayout(names, 1);
    layout->addLayout(brand);
    layout->addSpacing(T().space(5));

    auto *overline = makeLabel(tr("WORKSPACE"), "overline");
    overline->setContentsMargins(T().space(4), 0, 0, T().space(1));
    layout->addWidget(overline);

    m_nav = new QButtonGroup(this);
    m_nav->setExclusive(true);
    const struct {
        Page page;
        const char *icon;
        QString text;
    } items[] = {
        {Servers, "server", tr("Servers")},
        {Files, "files", tr("Files")},
        {Transfers, "transfers", tr("Transfers")},
        {Settings, "settings", tr("Settings")},
    };
    for (const auto &item : items) {
        if (item.page == Settings)
            layout->addStretch();
        auto *button = new QToolButton;
        button->setProperty("nav", true);
        button->setText(QLatin1Char(' ') + item.text); // breathing room between icon and label
        button->setIcon(Icons::get(QLatin1String(item.icon), QStringLiteral("textSecondary"), QStringLiteral("text")));
        button->setIconSize(QSize(T().size(QStringLiteral("icon")), T().size(QStringLiteral("icon"))));
        button->setToolButtonStyle(Qt::ToolButtonTextBesideIcon);
        button->setCheckable(true);
        // Tab reaches the current item; arrow keys move between items (exclusive group behavior).
        button->setFocusPolicy(Qt::StrongFocus);
        button->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);
        button->setToolTip(tr("%1 (Ctrl+%2)").arg(item.text).arg(item.page + 1));
        m_nav->addButton(button, item.page);
        layout->addWidget(button);
    }
    connect(m_nav, &QButtonGroup::idClicked, this, [this](int id) { showPage(static_cast<Page>(id)); });
    return sidebar;
}

void MainWindow::buildToolbar()
{
    auto *toolbar = addToolBar(tr("Main toolbar"));
    toolbar->setMovable(false);
    toolbar->setFloatable(false);
    toolbar->setContextMenuPolicy(Qt::PreventContextMenu);
    toolbar->setToolButtonStyle(Qt::ToolButtonTextBesideIcon);
    toolbar->setIconSize(QSize(T().size(QStringLiteral("icon")), T().size(QStringLiteral("icon"))));
    toolbar->setFixedHeight(T().size(QStringLiteral("toolbar")));

    auto icon = [](const char *name) { return Icons::get(QLatin1String(name), QStringLiteral("text")); };

    QAction *add = toolbar->addAction(icon("plus"), tr("Add server"), this, [this] {
        showPage(Servers);
        m_servers->addServer();
    });
    add->setShortcut(QKeySequence::New);
    add->setToolTip(tr("Add server (%1)").arg(add->shortcut().toString(QKeySequence::NativeText)));

    QAction *upload = toolbar->addAction(icon("upload"), tr("Upload"), this, [this] {
        if (m_stack->currentIndex() == Files && !m_files->selectedPaths().isEmpty())
            m_files->uploadSelection();
        else
            showPage(Files);
    });
    upload->setShortcut(QKeySequence(Qt::CTRL | Qt::Key_U));
    upload->setToolTip(tr("Upload the selected files (Ctrl+U)"));

    toolbar->addSeparator();

    QAction *test = toolbar->addAction(icon("plug"), tr("Test connection"), m_servers, &ServersPage::testCurrent);
    test->setShortcut(QKeySequence(Qt::CTRL | Qt::Key_T));
    test->setToolTip(tr("Check the SSH connection to the selected server (Ctrl+T)"));

    QAction *refresh = toolbar->addAction(icon("refresh"), tr("Refresh"), this, [this] {
        m_files->refresh();
        m_transfers->reloadHistory();
        QString error;
        if (!m_store->load(&error))
            statusBar()->showMessage(error, 8000);
    });
    refresh->setShortcut(QKeySequence::Refresh);
    refresh->setToolTip(tr("Refresh (%1)").arg(refresh->shortcut().toString(QKeySequence::NativeText)));

    auto *spacer = new QWidget;
    spacer->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Preferred);
    toolbar->addWidget(spacer);

    m_themeButton = makeIconButton(QStringLiteral("moon"), tr("Switch theme"), QStringLiteral("text"));
    connect(m_themeButton, &QToolButton::clicked, this, &MainWindow::cycleTheme);
    toolbar->addWidget(m_themeButton);
    auto *about = makeIconButton(QStringLiteral("info"), tr("About EntroTransfer"), QStringLiteral("text"));
    connect(about, &QToolButton::clicked, this, &MainWindow::showAbout);
    toolbar->addWidget(about);
}

void MainWindow::buildStatusBar()
{
    statusBar()->setSizeGripEnabled(false);
    auto *connection = new QWidget;
    auto *layout = new QHBoxLayout(connection);
    layout->setContentsMargins(T().space(2), 0, 0, 0);
    layout->setSpacing(0);
    m_connectionIcon = new IconLabel(QStringLiteral("server"), QStringLiteral("textMuted"), T().space(3) + T().space(0));
    m_connectionText = new QLabel;
    layout->addWidget(m_connectionIcon);
    layout->addWidget(m_connectionText);
    statusBar()->addPermanentWidget(connection);
    m_transferText = new QLabel;
    statusBar()->addPermanentWidget(m_transferText);
    m_themeText = new QLabel;
    statusBar()->addPermanentWidget(m_themeText);
}

void MainWindow::updateStatus()
{
    // Selected server and its connection state. Green is reserved for "connected".
    const int index = m_servers->currentIndex();
    if (index < 0 || index >= m_store->profiles().size()) {
        m_connectionIcon->setIcon(QStringLiteral("server"), QStringLiteral("textMuted"));
        m_connectionText->setText(tr("No server selected"));
        setStyleProperty(m_connectionText, "status", QStringLiteral("idle"));
    } else {
        const core::ServerProfile &profile = m_store->profiles().at(index);
        switch (m_servers->connectionState(profile.name)) {
        case ConnectionState::Connected:
            m_connectionIcon->setIcon(QStringLiteral("check-circle"), QStringLiteral("successText"));
            m_connectionText->setText(tr("%1: connected").arg(profile.name));
            setStyleProperty(m_connectionText, "status", QStringLiteral("connected"));
            break;
        case ConnectionState::Failed:
            m_connectionIcon->setIcon(QStringLiteral("alert-triangle"), QStringLiteral("danger"));
            m_connectionText->setText(tr("%1: can't connect").arg(profile.name));
            setStyleProperty(m_connectionText, "status", QStringLiteral("error"));
            break;
        case ConnectionState::Testing:
            m_connectionIcon->setIcon(QStringLiteral("refresh"), QStringLiteral("textSecondary"));
            m_connectionText->setText(tr("%1: checking…").arg(profile.name));
            setStyleProperty(m_connectionText, "status", QStringLiteral("idle"));
            break;
        case ConnectionState::Unknown:
            m_connectionIcon->setIcon(QStringLiteral("server"), QStringLiteral("textSecondary"));
            m_connectionText->setText(profile.name);
            setStyleProperty(m_connectionText, "status", QStringLiteral("idle"));
            break;
        }
    }

    const int active = m_queue->activeCount();
    m_transferText->setText(active == 0 ? tr("No active transfers") : active == 1 ? tr("1 active transfer") : tr("%1 active transfers").arg(active));

    const ThemeManager &theme = ThemeManager::instance();
    const bool dark = theme.effectiveTheme() == Theme::Dark;
    QString name = dark ? tr("Dark") : tr("Light");
    if (theme.mode() == ThemeMode::System)
        name = tr("System (%1)").arg(name);
    m_themeText->setText(name);
    m_themeButton->setIcon(Icons::get(theme.mode() == ThemeMode::System ? QStringLiteral("monitor")
                                      : dark ? QStringLiteral("moon") : QStringLiteral("sun"),
                                      QStringLiteral("text")));
    m_themeButton->setToolTip(tr("Theme: %1. Click to switch.").arg(name));
}

void MainWindow::cycleTheme()
{
    ThemeManager &theme = ThemeManager::instance();
    switch (theme.mode()) {
    case ThemeMode::Dark:
        theme.setMode(ThemeMode::Light);
        break;
    case ThemeMode::Light:
        theme.setMode(ThemeMode::System);
        break;
    case ThemeMode::System:
        theme.setMode(ThemeMode::Dark);
        break;
    }
}

void MainWindow::showPage(Page page)
{
    m_stack->setCurrentIndex(page);
    if (auto *button = m_nav->button(page))
        button->setChecked(true);
}

void MainWindow::showAbout()
{
    AboutDialog dialog(this);
    dialog.exec();
}

void MainWindow::startUpload(const core::ServerProfile &server, const QStringList &sources, const QString &destination)
{
    for (const QString &source : sources)
        m_queue->enqueue(server, source, destination);
    statusBar()->showMessage(sources.size() == 1 ? tr("Queued 1 item for %1").arg(server.name) : tr("Queued %1 items for %2").arg(sources.size()).arg(server.name), 6000);
    showPage(Transfers);
}

void MainWindow::closeEvent(QCloseEvent *event)
{
    if (m_queue->activeCount() > 0) {
        QMessageBox box(this);
        box.setWindowTitle(tr("Transfers in progress"));
        box.setIconPixmap(Icons::pixmap(QStringLiteral("alert-triangle"), QStringLiteral("warningText"), T().space(6), devicePixelRatioF()));
        box.setText(m_queue->activeCount() == 1 ? tr("Quit and stop 1 transfer?") : tr("Quit and stop %1 transfers?").arg(m_queue->activeCount()));
        box.setInformativeText(tr("Unfinished uploads will be cancelled."));
        auto *stay = makeButton(tr("Keep transferring"), "primary");
        auto *quit = makeButton(tr("Quit"), "danger", QStringLiteral("alert-circle"));
        box.addButton(stay, QMessageBox::RejectRole);
        box.addButton(quit, QMessageBox::DestructiveRole);
        box.setDefaultButton(stay);
        box.setEscapeButton(stay);
        box.exec();
        if (box.clickedButton() != quit) {
            event->ignore();
            return;
        }
    }
    QSettings().setValue(QStringLiteral("window/geometry"), saveGeometry());
    event->accept();
}

} // namespace entro::ui
