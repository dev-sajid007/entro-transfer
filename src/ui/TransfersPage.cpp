#include "TransfersPage.hpp"

#include "Icons.hpp"
#include "Widgets.hpp"
#include "themes/ThemeManager.hpp"

#include <QFileInfo>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QLabel>
#include <QLocale>
#include <QPainter>
#include <QPushButton>
#include <QStackedWidget>
#include <QTabWidget>
#include <QTableView>
#include <QTreeWidget>
#include <QVBoxLayout>

namespace entro::ui {

using core::TransferJob;

namespace {

QString stateColorKey(TransferJob::State state)
{
    switch (state) {
    case TransferJob::State::Completed:
        return QStringLiteral("successText");
    case TransferJob::State::Failed:
        return QStringLiteral("danger");
    case TransferJob::State::Running:
        return QStringLiteral("text");
    case TransferJob::State::Queued:
    case TransferJob::State::Cancelled:
        break;
    }
    return QStringLiteral("textSecondary");
}

QString stateIcon(TransferJob::State state)
{
    switch (state) {
    case TransferJob::State::Completed:
        return QStringLiteral("check-circle");
    case TransferJob::State::Failed:
        return QStringLiteral("alert-triangle");
    case TransferJob::State::Running:
        return QStringLiteral("upload");
    case TransferJob::State::Cancelled:
        return QStringLiteral("stop");
    case TransferJob::State::Queued:
        break;
    }
    return QStringLiteral("clock");
}

} // namespace

// --------------------------------------------------------------- TransferModel

TransferModel::TransferModel(core::TransferQueue *queue, QObject *parent) : QAbstractTableModel(parent), m_queue(queue)
{
    connect(queue, &core::TransferQueue::jobAdded, this, [this](int row) {
        beginInsertRows({}, row, row);
        endInsertRows();
    });
    connect(queue, &core::TransferQueue::jobChanged, this,
            [this](int row) { emit dataChanged(index(row, 0), index(row, ColumnCount - 1)); });
    connect(queue, &core::TransferQueue::jobsReset, this, [this] {
        beginResetModel();
        endResetModel();
    });
    // Status colors come from the theme, so repaint the cells when it changes.
    connect(&ThemeManager::instance(), &ThemeManager::themeChanged, this, [this] {
        if (rowCount() > 0)
            emit dataChanged(index(0, 0), index(rowCount() - 1, ColumnCount - 1));
    });
}

int TransferModel::rowCount(const QModelIndex &parent) const
{
    return parent.isValid() ? 0 : m_queue->jobs().size();
}

int TransferModel::columnCount(const QModelIndex &parent) const
{
    return parent.isValid() ? 0 : ColumnCount;
}

QVariant TransferModel::data(const QModelIndex &index, int role) const
{
    if (!index.isValid() || index.row() >= m_queue->jobs().size())
        return {};
    const TransferJob &job = m_queue->jobs().at(index.row());

    if (role == StateRole)
        return static_cast<int>(job.state);
    if (role == PercentRole)
        return job.percent;

    if (role == Qt::DisplayRole) {
        switch (index.column()) {
        case Source:
            return QFileInfo(job.source).fileName().isEmpty() ? job.source : QFileInfo(job.source).fileName();
        case Server:
            return job.server.name;
        case Destination:
            return job.destination;
        case Progress:
            return QStringLiteral("%1%").arg(job.percent);
        case Status:
            if (job.state == TransferJob::State::Running && !job.speed.isEmpty())
                return tr("Uploading, %1").arg(job.speed);
            if (job.state == TransferJob::State::Failed)
                return tr("Failed");
            return core::History::statusText(job.state);
        }
    }
    if (role == Qt::ToolTipRole) {
        if (index.column() == Source)
            return job.source;
        if (index.column() == Status && !job.error.isEmpty())
            return job.error;
    }
    if (role == Qt::DecorationRole && index.column() == Status)
        return Icons::get(stateIcon(job.state), stateColorKey(job.state));
    if (role == Qt::ForegroundRole && index.column() == Status)
        return ThemeManager::instance().color(stateColorKey(job.state));
    if (role == Qt::ForegroundRole && (index.column() == Server || index.column() == Destination))
        return ThemeManager::instance().color(QStringLiteral("textSecondary"));
    return {};
}

QVariant TransferModel::headerData(int section, Qt::Orientation orientation, int role) const
{
    if (orientation != Qt::Horizontal || role != Qt::DisplayRole)
        return {};
    switch (section) {
    case Source:
        return tr("Name");
    case Server:
        return tr("Server");
    case Destination:
        return tr("Remote folder");
    case Progress:
        return tr("Progress");
    case Status:
        return tr("Status");
    }
    return {};
}

// ------------------------------------------------------------ ProgressDelegate

void ProgressDelegate::paint(QPainter *painter, const QStyleOptionViewItem &option, const QModelIndex &index) const
{
    // Let the style draw the row background (hover / selection tint) first.
    QStyleOptionViewItem background(option);
    initStyleOption(&background, index);
    background.text.clear();
    background.icon = QIcon();
    if (const QWidget *widget = option.widget)
        widget->style()->drawControl(QStyle::CE_ItemViewItem, &background, painter, widget);

    const ThemeManager &theme = ThemeManager::instance();
    const DesignTokens &t = theme.tokens();
    const auto state = static_cast<TransferJob::State>(index.data(TransferModel::StateRole).toInt());
    const int percent = index.data(TransferModel::PercentRole).toInt();

    const int pad = t.space(2);
    const int textWidth = option.fontMetrics.horizontalAdvance(QStringLiteral("100%")) + pad;
    const int barHeight = t.size(QStringLiteral("progress"));
    const QRect cell = option.rect.adjusted(pad, 0, -pad, 0);
    const QRectF track(cell.left(), cell.center().y() - barHeight / 2.0 + 0.5, qMax(0, cell.width() - textWidth), barHeight);
    const qreal radius = t.size(QStringLiteral("barRadius"));

    painter->save();
    painter->setRenderHint(QPainter::Antialiasing);
    painter->setPen(Qt::NoPen);
    painter->setBrush(theme.color(QStringLiteral("progressTrack")));
    painter->drawRoundedRect(track, radius, radius);
    if (percent > 0) {
        // Brand red while active; finished and stopped jobs step back to neutral or success.
        const QString key = state == TransferJob::State::Completed ? QStringLiteral("success")
                          : state == TransferJob::State::Cancelled ? QStringLiteral("textMuted")
                                                                    : QStringLiteral("accent");
        QRectF fill = track;
        fill.setWidth(qMax<qreal>(barHeight, track.width() * percent / 100.0));
        painter->setBrush(theme.color(key));
        painter->drawRoundedRect(fill, radius, radius);
    }
    painter->setPen(theme.color(QStringLiteral("textSecondary")));
    painter->drawText(cell, Qt::AlignRight | Qt::AlignVCenter, QStringLiteral("%1%").arg(percent));
    painter->restore();
}

// --------------------------------------------------------------- TransfersPage

TransfersPage::TransfersPage(core::TransferQueue *queue, core::History *history, QWidget *parent)
    : QWidget(parent), m_queue(queue), m_history(history), m_model(new TransferModel(queue, this))
{
    setObjectName(QStringLiteral("Page"));
    auto *root = new QVBoxLayout(this);
    root->setContentsMargins(T().space(5), T().space(5), T().space(5), T().space(5));
    root->setSpacing(T().space(3));

    auto *header = new QHBoxLayout;
    header->setSpacing(T().space(2));
    header->addWidget(makeLabel(tr("Transfers"), "title"), 1);
    m_cancel = makeButton(tr("Cancel transfer"), "", QStringLiteral("stop"));
    m_clear = makeButton(tr("Clear finished"), "ghost");
    header->addWidget(m_clear);
    header->addWidget(m_cancel);
    root->addLayout(header);

    m_tabs = new QTabWidget;
    m_tabs->setDocumentMode(true);

    // Queue tab
    m_table = new QTableView;
    m_table->setModel(m_model);
    m_table->setItemDelegateForColumn(TransferModel::Progress, new ProgressDelegate(m_table));
    m_table->setSelectionBehavior(QAbstractItemView::SelectRows);
    m_table->setSelectionMode(QAbstractItemView::SingleSelection);
    m_table->setShowGrid(false);
    m_table->setWordWrap(false);
    m_table->verticalHeader()->hide();
    m_table->verticalHeader()->setDefaultSectionSize(T().size(QStringLiteral("row")) + T().space(1));
    m_table->horizontalHeader()->setHighlightSections(false);
    m_table->horizontalHeader()->setDefaultAlignment(Qt::AlignLeft | Qt::AlignVCenter);
    m_table->horizontalHeader()->setSectionResizeMode(TransferModel::Source, QHeaderView::Stretch);
    m_table->horizontalHeader()->setSectionResizeMode(TransferModel::Destination, QHeaderView::Stretch);
    m_table->setColumnWidth(TransferModel::Server, T().size(QStringLiteral("sidebar")) - T().space(6));
    m_table->setColumnWidth(TransferModel::Progress, T().size(QStringLiteral("sidebar")));
    m_table->setColumnWidth(TransferModel::Status, T().size(QStringLiteral("sidebar")) - T().space(5));
    m_table->setIconSize(QSize(T().size(QStringLiteral("icon")), T().size(QStringLiteral("icon"))));
    m_table->setAccessibleName(tr("Transfer queue"));

    m_queueStack = new QStackedWidget;
    m_queueStack->addWidget(makeEmptyState(QStringLiteral("transfers"), tr("Nothing in the queue"),
                                           tr("Uploads you start from Files appear here.")));
    m_queueStack->addWidget(m_table);
    auto *queueTab = new QWidget;
    auto *queueLayout = new QVBoxLayout(queueTab);
    queueLayout->setContentsMargins(0, T().space(3), 0, 0);
    queueLayout->addWidget(m_queueStack);
    m_tabs->addTab(queueTab, tr("Queue"));

    // History tab
    m_historyView = new QTreeWidget;
    m_historyView->setRootIsDecorated(false);
    m_historyView->setUniformRowHeights(true);
    m_historyView->setHeaderLabels({tr("Finished"), tr("Status"), tr("Server"), tr("Source"), tr("Remote folder")});
    m_historyView->header()->setDefaultAlignment(Qt::AlignLeft | Qt::AlignVCenter);
    m_historyView->setIconSize(QSize(T().size(QStringLiteral("icon")), T().size(QStringLiteral("icon"))));
    m_historyView->setAccessibleName(tr("Transfer history"));
    m_historyStack = new QStackedWidget;
    m_historyStack->addWidget(makeEmptyState(QStringLiteral("clock"), tr("No history yet"),
                                             tr("Finished transfers are listed here.")));
    m_historyStack->addWidget(m_historyView);
    auto *historyTab = new QWidget;
    auto *historyLayout = new QVBoxLayout(historyTab);
    historyLayout->setContentsMargins(0, T().space(3), 0, 0);
    historyLayout->addWidget(m_historyStack);
    m_tabs->addTab(historyTab, tr("History"));
    root->addWidget(m_tabs, 1);

    connect(m_cancel, &QPushButton::clicked, this, [this] {
        const QModelIndex current = m_table->currentIndex();
        if (current.isValid())
            m_queue->cancel(m_queue->jobs().at(current.row()).id);
    });
    connect(m_clear, &QPushButton::clicked, m_queue, &core::TransferQueue::clearFinished);
    connect(m_table->selectionModel(), &QItemSelectionModel::currentRowChanged, this, &TransfersPage::updateState);
    connect(m_model, &QAbstractItemModel::rowsInserted, this, &TransfersPage::updateState);
    connect(m_model, &QAbstractItemModel::modelReset, this, &TransfersPage::updateState);
    connect(m_model, &QAbstractItemModel::dataChanged, this, &TransfersPage::updateState);
    connect(m_queue, &core::TransferQueue::jobFinished, this, &TransfersPage::reloadHistory, Qt::QueuedConnection);
    connect(&ThemeManager::instance(), &ThemeManager::themeChanged, this, &TransfersPage::reloadHistory);

    reloadHistory();
    updateState();
}

void TransfersPage::updateState()
{
    const auto &jobs = m_queue->jobs();
    m_queueStack->setCurrentIndex(jobs.isEmpty() ? 0 : 1);
    const QModelIndex current = m_table->currentIndex();
    m_cancel->setEnabled(current.isValid() && current.row() < jobs.size() && !jobs.at(current.row()).isFinished());
    bool anyFinished = false;
    for (const TransferJob &job : jobs)
        anyFinished = anyFinished || job.isFinished();
    m_clear->setEnabled(anyFinished);
    m_tabs->setTabText(0, m_queue->activeCount() > 0 ? tr("Queue (%1)").arg(m_queue->activeCount()) : tr("Queue"));
}

void TransfersPage::reloadHistory()
{
    m_historyView->clear();
    const QList<core::HistoryEntry> entries = m_history->read();
    const ThemeManager &theme = ThemeManager::instance();
    for (const core::HistoryEntry &entry : entries) {
        auto *item = new QTreeWidgetItem(m_historyView);
        item->setText(0, QLocale().toString(entry.time, QLocale::ShortFormat));
        item->setText(1, entry.status);
        item->setText(2, entry.server);
        item->setText(3, entry.source);
        item->setText(4, entry.destination);
        const bool ok = entry.status == QLatin1String("Completed");
        const bool failed = entry.status == QLatin1String("Failed");
        const QString key = ok ? QStringLiteral("successText") : failed ? QStringLiteral("danger") : QStringLiteral("textSecondary");
        item->setIcon(1, Icons::get(ok ? QStringLiteral("check-circle") : failed ? QStringLiteral("alert-triangle") : QStringLiteral("stop"), key));
        item->setForeground(1, theme.color(key));
    }
    for (int c = 0; c < 3; ++c)
        m_historyView->resizeColumnToContents(c);
    m_historyStack->setCurrentIndex(entries.isEmpty() ? 0 : 1);
}

} // namespace entro::ui
