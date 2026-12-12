#pragma once

#include "core/History.hpp"
#include "core/Transfer.hpp"

#include <QAbstractTableModel>
#include <QStyledItemDelegate>
#include <QWidget>

class QPushButton;
class QStackedWidget;
class QTableView;
class QTabWidget;
class QTreeWidget;

namespace entro::ui {

class TransferModel : public QAbstractTableModel {
    Q_OBJECT
public:
    enum Column { Source, Server, Destination, Progress, Status, ColumnCount };
    enum Role { StateRole = Qt::UserRole + 1, PercentRole };

    explicit TransferModel(core::TransferQueue *queue, QObject *parent = nullptr);
    int rowCount(const QModelIndex &parent = {}) const override;
    int columnCount(const QModelIndex &parent = {}) const override;
    QVariant data(const QModelIndex &index, int role) const override;
    QVariant headerData(int section, Qt::Orientation orientation, int role) const override;

private:
    core::TransferQueue *m_queue;
};

/// Paints the progress column as a brand-red bar with a percentage.
class ProgressDelegate : public QStyledItemDelegate {
    Q_OBJECT
public:
    using QStyledItemDelegate::QStyledItemDelegate;
    void paint(QPainter *painter, const QStyleOptionViewItem &option, const QModelIndex &index) const override;
};

class TransfersPage : public QWidget {
    Q_OBJECT
public:
    explicit TransfersPage(core::TransferQueue *queue, core::History *history, QWidget *parent = nullptr);

public slots:
    void reloadHistory();

private:
    void updateState();

    core::TransferQueue *m_queue;
    core::History *m_history;
    TransferModel *m_model;
    QTabWidget *m_tabs;
    QStackedWidget *m_queueStack;
    QStackedWidget *m_historyStack;
    QTableView *m_table;
    QTreeWidget *m_historyView;
    QPushButton *m_cancel;
    QPushButton *m_clear;
};

} // namespace entro::ui
