#pragma once

#include "core/ServerProfile.hpp"
#include "core/Transfer.hpp"

#include <QDialog>
#include <QFrame>
#include <QHash>
#include <QWidget>

class QGridLayout;
class QLabel;
class QLineEdit;
class QSpinBox;
class QStackedWidget;
class QScrollArea;

namespace entro::ui {

class IconLabel;

enum class ConnectionState { Unknown, Testing, Connected, Failed };

/// Add / edit dialog for one server profile.
class ServerDialog : public QDialog {
    Q_OBJECT
public:
    explicit ServerDialog(const core::ServerProfile &initial, bool isNew, QWidget *parent = nullptr);
    core::ServerProfile profile() const;
    /// Shows a validation or save error inline, next to an error icon.
    void showError(const QString &message);

private:
    QLineEdit *m_name, *m_host, *m_user, *m_key, *m_dest;
    QSpinBox *m_port;
    QWidget *m_errorRow;
    QLabel *m_errorText;
};

/// Card for one saved server.
class ServerCard : public QFrame {
    Q_OBJECT
public:
    explicit ServerCard(const core::ServerProfile &profile, QWidget *parent = nullptr);
    void setSelected(bool selected);
    void setConnectionState(ConnectionState state, const QString &message = QString());

signals:
    void selected();
    void testRequested();
    void editRequested();
    void deleteRequested();
    void uploadRequested();

protected:
    void mousePressEvent(QMouseEvent *event) override;
    void keyPressEvent(QKeyEvent *event) override;
    void contextMenuEvent(QContextMenuEvent *event) override;

private:
    IconLabel *m_statusIcon;
    QLabel *m_statusText;
};

class ServersPage : public QWidget {
    Q_OBJECT
public:
    explicit ServersPage(core::ServerStore *store, QWidget *parent = nullptr);

    int currentIndex() const { return m_current; }
    ConnectionState connectionState(const QString &serverName) const;

public slots:
    void addServer();
    void testCurrent();

signals:
    void currentServerChanged(int index);
    void connectionStateChanged(const QString &serverName);
    void uploadRequested(int index);
    void statusMessage(const QString &message);

protected:
    void resizeEvent(QResizeEvent *event) override;

private:
    void rebuild();
    void relayout();
    void select(int index);
    void editServer(int index);
    void deleteServer(int index);
    void testServer(int index);
    bool runDialog(ServerDialog &dialog, int index);

    struct Status {
        ConnectionState state = ConnectionState::Unknown;
        QString message;
    };

    core::ServerStore *m_store;
    core::ConnectionTest *m_test;
    QString m_testingName;
    QHash<QString, Status> m_status;
    QList<ServerCard *> m_cards;
    QStackedWidget *m_stack;
    QScrollArea *m_scroll;
    QWidget *m_grid;
    QGridLayout *m_gridLayout;
    QLabel *m_count;
    int m_current = -1;
    int m_columns = 0;
};

} // namespace entro::ui
