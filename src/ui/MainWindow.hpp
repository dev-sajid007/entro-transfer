#pragma once

#include "core/History.hpp"
#include "core/ServerProfile.hpp"
#include "core/Transfer.hpp"

#include <QMainWindow>

class QButtonGroup;
class QLabel;
class QStackedWidget;
class QToolButton;

namespace entro::ui {

class FilesPage;
class IconLabel;
class ServersPage;
class SettingsPage;
class TransfersPage;

class MainWindow : public QMainWindow {
    Q_OBJECT
public:
    enum Page { Servers, Files, Transfers, Settings, PageCount };

    MainWindow(core::ServerStore *store, core::TransferQueue *queue, core::History *history, QWidget *parent = nullptr);

    void showPage(Page page);
    void showAbout();
    FilesPage *filesPage() const { return m_files; }

protected:
    void closeEvent(QCloseEvent *event) override;

private:
    QWidget *buildSidebar();
    void buildToolbar();
    void buildStatusBar();
    void updateStatus();
    void startUpload(const core::ServerProfile &server, const QStringList &sources, const QString &destination);
    void cycleTheme();

    core::ServerStore *m_store;
    core::TransferQueue *m_queue;
    core::History *m_history;

    QStackedWidget *m_stack;
    QButtonGroup *m_nav;
    ServersPage *m_servers;
    FilesPage *m_files;
    TransfersPage *m_transfers;
    SettingsPage *m_settings;

    QToolButton *m_themeButton;
    IconLabel *m_connectionIcon;
    QLabel *m_connectionText;
    QLabel *m_transferText;
    QLabel *m_themeText;
};

} // namespace entro::ui
