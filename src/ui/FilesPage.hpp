#pragma once

#include "core/ServerProfile.hpp"

#include <QWidget>

class QComboBox;
class QFileSystemModel;
class QLineEdit;
class QPushButton;
class QTreeView;
class QLabel;

namespace entro::ui {

/// Local file explorer with an upload bar for the selected server.
class FilesPage : public QWidget {
    Q_OBJECT
public:
    explicit FilesPage(core::ServerStore *store, QWidget *parent = nullptr);

    void setCurrentServer(int index);
    void setDirectory(const QString &path);
    QString directory() const;
    QStringList selectedPaths() const;

public slots:
    void uploadSelection();
    void refresh();

signals:
    void uploadRequested(const entro::core::ServerProfile &server, const QStringList &sources, const QString &destination);
    void currentServerChanged(int index);
    void statusMessage(const QString &message);

private:
    void reloadServers();
    void updateUploadState();
    void showContextMenu(const QPoint &pos);

    core::ServerStore *m_store;
    QFileSystemModel *m_model;
    QTreeView *m_view;
    QLineEdit *m_path;
    QComboBox *m_server;
    QLineEdit *m_destination;
    QPushButton *m_upload;
    QLabel *m_selection;
};

} // namespace entro::ui
