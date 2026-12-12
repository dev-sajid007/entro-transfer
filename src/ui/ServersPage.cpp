#include "ServersPage.hpp"

#include "Icons.hpp"
#include "Widgets.hpp"

#include <QContextMenuEvent>
#include <QDialogButtonBox>
#include <QDir>
#include <QFileDialog>
#include <QFormLayout>
#include <QGridLayout>
#include <QHBoxLayout>
#include <QKeyEvent>
#include <QLabel>
#include <QLineEdit>
#include <QMenu>
#include <QMessageBox>
#include <QPushButton>
#include <QScrollArea>
#include <QSpinBox>
#include <QStackedWidget>
#include <QToolButton>
#include <QVBoxLayout>

namespace entro::ui {

// ---------------------------------------------------------------- ServerDialog

ServerDialog::ServerDialog(const core::ServerProfile &initial, bool isNew, QWidget *parent) : QDialog(parent)
{
    setWindowTitle(isNew ? tr("Add server") : tr("Edit server"));
    setModal(true);
    setMinimumWidth(T().size(QStringLiteral("cardMinWidth")) + T().space(6) * 5);

    auto *root = new QVBoxLayout(this);
    root->setContentsMargins(T().space(5), T().space(5), T().space(5), T().space(4));
    root->setSpacing(T().space(4));
    root->addWidget(makeLabel(windowTitle(), "dialogTitle"));

    auto *form = new QFormLayout;
    form->setHorizontalSpacing(T().space(4));
    form->setVerticalSpacing(T().space(3));
    form->setLabelAlignment(Qt::AlignLeft | Qt::AlignVCenter);
    form->setFieldGrowthPolicy(QFormLayout::AllNonFixedFieldsGrow);

    m_name = new QLineEdit(initial.name);
    m_name->setPlaceholderText(tr("Production web"));
    m_host = new QLineEdit(initial.host);
    m_host->setPlaceholderText(tr("203.0.113.10 or vps.example.com"));
    m_user = new QLineEdit(initial.user);
    m_port = new QSpinBox;
    m_port->setRange(1, 65535);
    m_port->setValue(initial.port);
    m_key = new QLineEdit(initial.keyPath);
    m_key->setProperty("role", QStringLiteral("path"));
    m_key->setPlaceholderText(tr("Uses your SSH defaults when empty"));
    m_dest = new QLineEdit(initial.destination);
    m_dest->setProperty("role", QStringLiteral("path"));

    auto *keyRow = new QHBoxLayout;
    keyRow->setSpacing(T().space(2));
    keyRow->addWidget(m_key, 1);
    auto *browse = makeButton(tr("Browse…"));
    keyRow->addWidget(browse);
    connect(browse, &QPushButton::clicked, this, [this] {
        const QString start = m_key->text().isEmpty() ? QDir::homePath() + QStringLiteral("/.ssh") : m_key->text();
        const QString file = QFileDialog::getOpenFileName(this, tr("Choose SSH private key"), start);
        if (!file.isEmpty())
            m_key->setText(file);
    });

    form->addRow(tr("Name"), m_name);
    form->addRow(tr("Host"), m_host);
    form->addRow(tr("Username"), m_user);
    form->addRow(tr("SSH port"), m_port);
    form->addRow(tr("Private key"), keyRow);
    form->addRow(tr("Remote folder"), m_dest);
    root->addLayout(form);

    m_errorRow = new QWidget;
    auto *errorLayout = new QHBoxLayout(m_errorRow);
    errorLayout->setContentsMargins(0, 0, 0, 0);
    errorLayout->setSpacing(T().space(2));
    errorLayout->addWidget(new IconLabel(QStringLiteral("alert-circle"), QStringLiteral("danger")));
    m_errorText = makeLabel({}, "error");
    m_errorText->setWordWrap(true);
    errorLayout->addWidget(m_errorText, 1);
    m_errorRow->hide();
    root->addWidget(m_errorRow);

    auto *buttons = new QDialogButtonBox;
    auto *cancel = makeButton(tr("Cancel"));
    auto *save = makeButton(isNew ? tr("Add server") : tr("Save changes"), "primary");
    save->setDefault(true);
    buttons->addButton(cancel, QDialogButtonBox::RejectRole);
    buttons->addButton(save, QDialogButtonBox::AcceptRole);
    connect(buttons, &QDialogButtonBox::accepted, this, &QDialog::accept);
    connect(buttons, &QDialogButtonBox::rejected, this, &QDialog::reject);
    root->addWidget(buttons);

    m_name->setFocus();
}

core::ServerProfile ServerDialog::profile() const
{
    core::ServerProfile p;
    p.name = m_name->text().trimmed();
    p.host = m_host->text().trimmed();
    p.user = m_user->text().trimmed();
    p.port = m_port->value();
    p.keyPath = m_key->text().trimmed();
    p.destination = m_dest->text().trimmed();
    return p;
}

void ServerDialog::showError(const QString &message)
{
    m_errorText->setText(message);
    m_errorRow->setVisible(!message.isEmpty());
}

// ------------------------------------------------------------------ ServerCard

ServerCard::ServerCard(const core::ServerProfile &profile, QWidget *parent) : QFrame(parent)
{
    setProperty("card", true);
    setFocusPolicy(Qt::StrongFocus);
    setAccessibleName(tr("Server %1").arg(profile.name));
    setMinimumWidth(T().size(QStringLiteral("cardMinWidth")));

    auto *root = new QVBoxLayout(this);
    root->setContentsMargins(T().space(4), T().space(4), T().space(4), T().space(3));
    root->setSpacing(T().space(2));

    auto *header = new QHBoxLayout;
    header->setSpacing(T().space(2));
    header->addWidget(new IconLabel(QStringLiteral("server"), QStringLiteral("text"), T().size(QStringLiteral("iconLg"))));
    auto *name = makeLabel(profile.name, "subheading");
    name->setTextInteractionFlags(Qt::NoTextInteraction);
    header->addWidget(name, 1);
    m_statusIcon = new IconLabel(QStringLiteral("clock"), QStringLiteral("textMuted"));
    header->addWidget(m_statusIcon);
    m_statusText = makeLabel(tr("Not checked"), "caption");
    header->addWidget(m_statusText);
    root->addLayout(header);

    root->addWidget(makeLabel(QStringLiteral("%1:%2").arg(profile.target()).arg(profile.port), "mono"));
    auto *dest = makeLabel(profile.destination, "mono");
    dest->setToolTip(tr("Default remote folder"));
    root->addWidget(dest);
    root->addSpacing(T().space(1));
    root->addWidget(makeSeparator(Qt::Horizontal));

    auto *actions = new QHBoxLayout;
    actions->setSpacing(T().space(1));
    auto *upload = makeButton(tr("Upload"), "ghost", QStringLiteral("upload"));
    auto *test = makeButton(tr("Test"), "ghost", QStringLiteral("plug"));
    test->setToolTip(tr("Check the SSH connection"));
    auto *edit = makeIconButton(QStringLiteral("edit"), tr("Edit server"));
    auto *remove = makeIconButton(QStringLiteral("trash"), tr("Delete server"), QStringLiteral("danger"));
    actions->addWidget(upload);
    actions->addWidget(test);
    actions->addStretch();
    actions->addWidget(edit);
    actions->addWidget(remove);
    root->addLayout(actions);

    connect(upload, &QPushButton::clicked, this, [this] { emit selected(); emit uploadRequested(); });
    connect(test, &QPushButton::clicked, this, [this] { emit selected(); emit testRequested(); });
    connect(edit, &QToolButton::clicked, this, &ServerCard::editRequested);
    connect(remove, &QToolButton::clicked, this, &ServerCard::deleteRequested);
}

void ServerCard::setSelected(bool on)
{
    setStyleProperty(this, "selected", on);
}

void ServerCard::setConnectionState(ConnectionState state, const QString &message)
{
    switch (state) {
    case ConnectionState::Unknown:
        m_statusIcon->setIcon(QStringLiteral("clock"), QStringLiteral("textMuted"));
        m_statusText->setText(tr("Not checked"));
        setStyleProperty(m_statusText, "status", QStringLiteral("idle"));
        break;
    case ConnectionState::Testing:
        m_statusIcon->setIcon(QStringLiteral("refresh"), QStringLiteral("textSecondary"));
        m_statusText->setText(tr("Checking…"));
        setStyleProperty(m_statusText, "status", QStringLiteral("idle"));
        break;
    case ConnectionState::Connected:
        m_statusIcon->setIcon(QStringLiteral("check-circle"), QStringLiteral("successText"));
        m_statusText->setText(tr("Connected"));
        setStyleProperty(m_statusText, "status", QStringLiteral("connected"));
        break;
    case ConnectionState::Failed:
        m_statusIcon->setIcon(QStringLiteral("alert-triangle"), QStringLiteral("danger"));
        m_statusText->setText(tr("Can't connect"));
        setStyleProperty(m_statusText, "status", QStringLiteral("error"));
        break;
    }
    m_statusText->setToolTip(message);
}

void ServerCard::mousePressEvent(QMouseEvent *event)
{
    emit selected();
    QFrame::mousePressEvent(event);
}

void ServerCard::keyPressEvent(QKeyEvent *event)
{
    switch (event->key()) {
    case Qt::Key_Return:
    case Qt::Key_Enter:
    case Qt::Key_Space:
        emit selected();
        return;
    case Qt::Key_Delete:
        emit deleteRequested();
        return;
    case Qt::Key_F2:
        emit editRequested();
        return;
    default:
        QFrame::keyPressEvent(event);
    }
}

void ServerCard::contextMenuEvent(QContextMenuEvent *event)
{
    emit selected();
    QMenu menu(this);
    menu.addAction(Icons::get(QStringLiteral("upload"), QStringLiteral("text")), tr("Upload files…"), this, &ServerCard::uploadRequested);
    menu.addAction(Icons::get(QStringLiteral("plug"), QStringLiteral("text")), tr("Test connection"), this, &ServerCard::testRequested);
    menu.addAction(Icons::get(QStringLiteral("edit"), QStringLiteral("text")), tr("Edit…"), this, &ServerCard::editRequested);
    menu.addSeparator();
    menu.addAction(Icons::get(QStringLiteral("trash"), QStringLiteral("danger")), tr("Delete…"), this, &ServerCard::deleteRequested);
    menu.exec(event->globalPos());
}

// ----------------------------------------------------------------- ServersPage

ServersPage::ServersPage(core::ServerStore *store, QWidget *parent)
    : QWidget(parent), m_store(store), m_test(new core::ConnectionTest(this))
{
    setObjectName(QStringLiteral("Page"));
    auto *root = new QVBoxLayout(this);
    root->setContentsMargins(T().space(5), T().space(5), T().space(5), T().space(5));
    root->setSpacing(T().space(4));

    auto *header = new QHBoxLayout;
    auto *titles = new QVBoxLayout;
    titles->setSpacing(T().space(1));
    titles->addWidget(makeLabel(tr("Servers"), "title"));
    m_count = makeLabel({}, "secondary");
    titles->addWidget(m_count);
    header->addLayout(titles, 1);
    auto *add = makeButton(tr("Add server"), "primary", QStringLiteral("plus"));
    header->addWidget(add, 0, Qt::AlignBottom);
    root->addLayout(header);
    connect(add, &QPushButton::clicked, this, &ServersPage::addServer);

    m_stack = new QStackedWidget;
    auto *emptyAdd = makeButton(tr("Add server"), "primary", QStringLiteral("plus"));
    connect(emptyAdd, &QPushButton::clicked, this, &ServersPage::addServer);
    m_stack->addWidget(makeEmptyState(QStringLiteral("server"), tr("No servers yet"),
                                      tr("Add a server to start uploading files over SSH."), emptyAdd));
    m_scroll = new QScrollArea;
    m_scroll->setWidgetResizable(true);
    m_scroll->setFrameShape(QFrame::NoFrame);
    m_grid = new QWidget;
    m_gridLayout = new QGridLayout(m_grid);
    m_gridLayout->setContentsMargins(0, 0, 0, 0);
    m_gridLayout->setSpacing(T().space(3));
    m_scroll->setWidget(m_grid);
    m_stack->addWidget(m_scroll);
    root->addWidget(m_stack, 1);

    connect(m_store, &core::ServerStore::changed, this, &ServersPage::rebuild);
    connect(m_test, &core::ConnectionTest::finished, this, [this](bool ok, const QString &message) {
        const QString name = m_testingName;
        m_testingName.clear();
        m_status[name] = {ok ? ConnectionState::Connected : ConnectionState::Failed, message};
        const int index = m_store->indexOf(name);
        if (index >= 0 && index < m_cards.size())
            m_cards.at(index)->setConnectionState(m_status[name].state, message);
        emit connectionStateChanged(name);
        emit statusMessage(ok ? tr("Connected to %1").arg(name) : tr("Can't connect to %1: %2").arg(name, message));
    });
    rebuild();
}

ConnectionState ServersPage::connectionState(const QString &serverName) const
{
    return m_status.value(serverName).state;
}

void ServersPage::rebuild()
{
    qDeleteAll(m_cards);
    m_cards.clear();
    const auto &profiles = m_store->profiles();
    for (int i = 0; i < profiles.size(); ++i) {
        auto *card = new ServerCard(profiles.at(i), m_grid);
        const Status status = m_status.value(profiles.at(i).name);
        card->setConnectionState(status.state, status.message);
        connect(card, &ServerCard::selected, this, [this, card] { select(m_cards.indexOf(card)); });
        connect(card, &ServerCard::testRequested, this, [this, card] { testServer(m_cards.indexOf(card)); });
        connect(card, &ServerCard::editRequested, this, [this, card] { editServer(m_cards.indexOf(card)); });
        connect(card, &ServerCard::deleteRequested, this, [this, card] { deleteServer(m_cards.indexOf(card)); });
        connect(card, &ServerCard::uploadRequested, this, [this, card] { emit uploadRequested(m_cards.indexOf(card)); });
        m_cards.append(card);
    }
    m_count->setText(profiles.isEmpty() ? tr("Saved SSH destinations") : profiles.size() == 1 ? tr("1 saved server") : tr("%1 saved servers").arg(profiles.size()));
    m_stack->setCurrentIndex(profiles.isEmpty() ? 0 : 1);
    m_columns = 0;
    relayout();
    select(profiles.isEmpty() ? -1 : qBound(0, m_current, profiles.size() - 1));
}

void ServersPage::relayout()
{
    const int gap = T().space(3);
    const int cardWidth = T().size(QStringLiteral("cardMinWidth"));
    const int columns = qMax(1, (m_scroll->viewport()->width() + gap) / (cardWidth + gap));
    if (columns == m_columns)
        return;
    m_columns = columns;
    while (QLayoutItem *item = m_gridLayout->takeAt(0))
        delete item;
    for (int c = 0; c < 8; ++c)
        m_gridLayout->setColumnStretch(c, c < columns ? 1 : 0);
    for (int i = 0; i < m_cards.size(); ++i)
        m_gridLayout->addWidget(m_cards.at(i), i / columns, i % columns);
    m_gridLayout->setRowStretch(m_cards.size() / columns + 1, 1);
}

void ServersPage::resizeEvent(QResizeEvent *event)
{
    QWidget::resizeEvent(event);
    relayout();
}

void ServersPage::select(int index)
{
    for (int i = 0; i < m_cards.size(); ++i)
        m_cards.at(i)->setSelected(i == index);
    if (index == m_current)
        return;
    m_current = index;
    emit currentServerChanged(index);
}

bool ServersPage::runDialog(ServerDialog &dialog, int index)
{
    while (dialog.exec() == QDialog::Accepted) {
        QString error;
        if (m_store->update(index, dialog.profile(), &error))
            return true;
        dialog.showError(error);
    }
    return false;
}

void ServersPage::addServer()
{
    core::ServerProfile initial;
    initial.keyPath = QDir::homePath() + QStringLiteral("/.ssh/id_ed25519");
    ServerDialog dialog(initial, true, this);
    if (runDialog(dialog, -1)) {
        select(m_store->profiles().size() - 1);
        emit statusMessage(tr("Server added"));
    }
}

void ServersPage::editServer(int index)
{
    if (index < 0 || index >= m_store->profiles().size())
        return;
    const QString oldName = m_store->profiles().at(index).name;
    ServerDialog dialog(m_store->profiles().at(index), false, this);
    if (runDialog(dialog, index)) {
        m_status.remove(oldName);
        rebuild();
        emit statusMessage(tr("Server saved"));
    }
}

void ServersPage::deleteServer(int index)
{
    if (index < 0 || index >= m_store->profiles().size())
        return;
    const QString name = m_store->profiles().at(index).name;

    QMessageBox box(this);
    box.setWindowTitle(tr("Delete server"));
    box.setIconPixmap(Icons::pixmap(QStringLiteral("alert-triangle"), QStringLiteral("danger"), T().space(6), devicePixelRatioF()));
    box.setText(tr("Delete \"%1\"?").arg(name));
    box.setInformativeText(tr("The saved profile will be removed. Files on the server are not affected."));
    auto *cancel = makeButton(tr("Cancel"));
    auto *confirm = makeButton(tr("Delete server"), "danger", QStringLiteral("trash"));
    box.addButton(cancel, QMessageBox::RejectRole);
    box.addButton(confirm, QMessageBox::DestructiveRole);
    box.setDefaultButton(cancel);
    box.setEscapeButton(cancel);
    box.exec();
    if (box.clickedButton() != confirm)
        return;

    QString error;
    if (!m_store->remove(index, &error)) {
        emit statusMessage(error);
        return;
    }
    m_status.remove(name);
    emit statusMessage(tr("Server deleted"));
}

void ServersPage::testCurrent()
{
    testServer(m_current);
}

void ServersPage::testServer(int index)
{
    if (index < 0 || index >= m_store->profiles().size())
        return;
    if (m_test->isRunning()) {
        emit statusMessage(tr("Another connection check is still running."));
        return;
    }
    const core::ServerProfile &profile = m_store->profiles().at(index);
    m_testingName = profile.name;
    m_status[profile.name] = {ConnectionState::Testing, {}};
    m_cards.at(index)->setConnectionState(ConnectionState::Testing);
    emit connectionStateChanged(profile.name);
    emit statusMessage(tr("Checking %1…").arg(profile.target()));
    m_test->start(profile);
}

} // namespace entro::ui
