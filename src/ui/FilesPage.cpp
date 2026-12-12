#include "FilesPage.hpp"

#include "Icons.hpp"
#include "Widgets.hpp"

#include <QAbstractFileIconProvider>
#include <QClipboard>
#include <QComboBox>
#include <QDir>
#include <QFileSystemModel>
#include <QGuiApplication>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QLabel>
#include <QLineEdit>
#include <QMenu>
#include <QPushButton>
#include <QSignalBlocker>
#include <QToolButton>
#include <QTreeView>
#include <QVBoxLayout>

namespace entro::ui {

namespace {

/// Replaces platform file icons with the application's own SVG set.
class FileIconProvider final : public QAbstractFileIconProvider {
public:
    QIcon icon(IconType type) const override
    {
        return type == File ? m_file : m_folder;
    }
    QIcon icon(const QFileInfo &info) const override { return info.isDir() ? m_folder : m_file; }

private:
    QIcon m_folder = Icons::get(QStringLiteral("folder"), QStringLiteral("textSecondary"), QStringLiteral("text"));
    QIcon m_file = Icons::get(QStringLiteral("file"), QStringLiteral("textMuted"), QStringLiteral("text"));
};

} // namespace

FilesPage::FilesPage(core::ServerStore *store, QWidget *parent) : QWidget(parent), m_store(store)
{
    setObjectName(QStringLiteral("Page"));
    auto *root = new QVBoxLayout(this);
    root->setContentsMargins(T().space(5), T().space(5), T().space(5), T().space(4));
    root->setSpacing(T().space(3));

    root->addWidget(makeLabel(tr("Files"), "title"));

    // Path bar
    auto *pathBar = new QHBoxLayout;
    pathBar->setSpacing(T().space(1));
    auto *up = makeIconButton(QStringLiteral("arrow-up"), tr("Parent folder"));
    up->setShortcut(QKeySequence(Qt::ALT | Qt::Key_Up));
    auto *home = makeIconButton(QStringLiteral("home"), tr("Home folder"));
    auto *reload = makeIconButton(QStringLiteral("refresh"), tr("Refresh"));
    m_path = new QLineEdit;
    m_path->setProperty("role", QStringLiteral("path"));
    m_path->setAccessibleName(tr("Folder path"));
    pathBar->addWidget(up);
    pathBar->addWidget(home);
    pathBar->addWidget(reload);
    pathBar->addSpacing(T().space(1));
    pathBar->addWidget(m_path, 1);
    root->addLayout(pathBar);

    // Explorer
    m_model = new QFileSystemModel(this);
    static FileIconProvider iconProvider; // the model does not take ownership
    m_model->setIconProvider(&iconProvider);
    m_model->setFilter(QDir::AllEntries | QDir::NoDotAndDotDot);
    m_model->setRootPath(QDir::rootPath());
    m_view = new QTreeView;
    m_view->setModel(m_model);
    m_view->setSelectionMode(QAbstractItemView::ExtendedSelection);
    m_view->setSelectionBehavior(QAbstractItemView::SelectRows);
    m_view->setUniformRowHeights(true);
    m_view->setSortingEnabled(true);
    m_view->sortByColumn(0, Qt::AscendingOrder);
    m_view->setAnimated(false);
    m_view->setContextMenuPolicy(Qt::CustomContextMenu);
    m_view->setIconSize(QSize(T().size(QStringLiteral("icon")), T().size(QStringLiteral("icon"))));
    m_view->setAccessibleName(tr("Local files"));
    m_view->header()->setStretchLastSection(true);
    m_view->header()->setSectionResizeMode(0, QHeaderView::Interactive);
    m_view->setColumnWidth(0, T().size(QStringLiteral("cardMinWidth")) + T().space(6) * 2);
    root->addWidget(m_view, 1);

    // Upload bar
    auto *bar = makeCard();
    auto *barLayout = new QHBoxLayout(bar);
    barLayout->setContentsMargins(T().space(3), T().space(3), T().space(3), T().space(3));
    barLayout->setSpacing(T().space(2));
    m_selection = makeLabel({}, "secondary");
    barLayout->addWidget(m_selection);
    barLayout->addStretch();
    barLayout->addWidget(makeLabel(tr("Upload to"), "secondary"));
    m_server = new QComboBox;
    m_server->setMinimumWidth(T().size(QStringLiteral("sidebar")) - T().space(6));
    m_server->setAccessibleName(tr("Destination server"));
    barLayout->addWidget(m_server);
    m_destination = new QLineEdit;
    m_destination->setProperty("role", QStringLiteral("path"));
    m_destination->setPlaceholderText(tr("Remote folder"));
    m_destination->setAccessibleName(tr("Remote folder"));
    m_destination->setMinimumWidth(T().size(QStringLiteral("sidebar")));
    barLayout->addWidget(m_destination);
    m_upload = makeButton(tr("Upload"), "primary", QStringLiteral("upload"));
    barLayout->addWidget(m_upload);
    root->addWidget(bar);

    connect(up, &QToolButton::clicked, this, [this] {
        QDir dir(directory());
        if (dir.cdUp())
            setDirectory(dir.absolutePath());
    });
    connect(home, &QToolButton::clicked, this, [this] { setDirectory(QDir::homePath()); });
    connect(reload, &QToolButton::clicked, this, &FilesPage::refresh);
    connect(m_path, &QLineEdit::returnPressed, this, [this] {
        const QFileInfo info(m_path->text().trimmed());
        if (info.isDir()) {
            setDirectory(info.absoluteFilePath());
        } else {
            setStyleProperty(m_path, "invalid", true);
            emit statusMessage(tr("That folder doesn't exist."));
        }
    });
    connect(m_path, &QLineEdit::textEdited, this, [this] { setStyleProperty(m_path, "invalid", false); });
    connect(m_view, &QTreeView::activated, this, [this](const QModelIndex &index) {
        if (m_model->isDir(index))
            setDirectory(m_model->filePath(index));
    });
    connect(m_view, &QWidget::customContextMenuRequested, this, &FilesPage::showContextMenu);
    connect(m_view->selectionModel(), &QItemSelectionModel::selectionChanged, this, &FilesPage::updateUploadState);
    connect(m_upload, &QPushButton::clicked, this, &FilesPage::uploadSelection);
    connect(m_server, &QComboBox::currentIndexChanged, this, [this](int index) {
        if (index >= 0 && index < m_store->profiles().size())
            m_destination->setText(m_store->profiles().at(index).destination);
        updateUploadState();
        emit currentServerChanged(index);
    });
    connect(m_destination, &QLineEdit::textChanged, this, &FilesPage::updateUploadState);
    connect(m_store, &core::ServerStore::changed, this, &FilesPage::reloadServers);

    reloadServers();
    setDirectory(QDir::homePath());
}

QString FilesPage::directory() const
{
    return m_model->filePath(m_view->rootIndex());
}

void FilesPage::setDirectory(const QString &path)
{
    const QModelIndex index = m_model->index(path);
    if (!index.isValid())
        return;
    m_view->setRootIndex(index);
    m_view->clearSelection();
    m_path->setText(QDir::toNativeSeparators(path));
    setStyleProperty(m_path, "invalid", false);
    updateUploadState();
}

void FilesPage::refresh()
{
    const QString current = directory();
    m_model->setRootPath(QString());
    m_model->setRootPath(QDir::rootPath());
    setDirectory(current);
}

QStringList FilesPage::selectedPaths() const
{
    QStringList paths;
    for (const QModelIndex &index : m_view->selectionModel()->selectedRows())
        paths << m_model->filePath(index);
    return paths;
}

void FilesPage::setCurrentServer(int index)
{
    if (index >= 0 && index < m_server->count())
        m_server->setCurrentIndex(index);
}

void FilesPage::reloadServers()
{
    const QString previous = m_server->currentText();
    {
        const QSignalBlocker blocker(m_server);
        m_server->clear();
        for (const core::ServerProfile &profile : m_store->profiles())
            m_server->addItem(Icons::get(QStringLiteral("server"), QStringLiteral("textSecondary")), profile.name);
        m_server->setCurrentIndex(qMax(0, m_server->findText(previous)));
    }
    m_server->setEnabled(m_server->count() > 0);
    m_server->setPlaceholderText(tr("No servers"));
    const int index = m_server->currentIndex();
    if (index >= 0 && index < m_store->profiles().size())
        m_destination->setText(m_store->profiles().at(index).destination);
    else
        m_destination->clear();
    updateUploadState();
}

void FilesPage::updateUploadState()
{
    const int count = m_view->selectionModel() ? m_view->selectionModel()->selectedRows().size() : 0;
    m_selection->setText(count == 0 ? tr("Select files or folders to upload") : count == 1 ? tr("1 item selected") : tr("%1 items selected").arg(count));
    const bool hasServer = m_server->currentIndex() >= 0;
    m_upload->setEnabled(count > 0 && hasServer && !m_destination->text().trimmed().isEmpty());
    m_upload->setToolTip(hasServer ? QString() : tr("Add a server first"));
}

void FilesPage::uploadSelection()
{
    const int index = m_server->currentIndex();
    const QStringList sources = selectedPaths();
    if (index < 0 || index >= m_store->profiles().size() || sources.isEmpty())
        return;
    emit uploadRequested(m_store->profiles().at(index), sources, m_destination->text().trimmed());
}

void FilesPage::showContextMenu(const QPoint &pos)
{
    const QModelIndex index = m_view->indexAt(pos);
    QMenu menu(this);
    QAction *upload = menu.addAction(Icons::get(QStringLiteral("upload"), QStringLiteral("text")), tr("Upload"), this, &FilesPage::uploadSelection);
    upload->setEnabled(m_upload->isEnabled());
    if (index.isValid() && m_model->isDir(index)) {
        const QString path = m_model->filePath(index);
        menu.addAction(Icons::get(QStringLiteral("folder"), QStringLiteral("text")), tr("Open folder"), this, [this, path] { setDirectory(path); });
    }
    if (index.isValid()) {
        const QString path = QDir::toNativeSeparators(m_model->filePath(index));
        menu.addSeparator();
        menu.addAction(tr("Copy path"), this, [path] { QGuiApplication::clipboard()->setText(path); });
    }
    menu.addSeparator();
    menu.addAction(Icons::get(QStringLiteral("refresh"), QStringLiteral("text")), tr("Refresh"), this, &FilesPage::refresh);
    menu.exec(m_view->viewport()->mapToGlobal(pos));
}

} // namespace entro::ui
