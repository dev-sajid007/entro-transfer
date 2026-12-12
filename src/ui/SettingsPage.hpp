#pragma once

#include "core/Transfer.hpp"

#include <QDialog>
#include <QWidget>

class QCheckBox;
class QRadioButton;

namespace entro::ui {

class AboutDialog : public QDialog {
    Q_OBJECT
public:
    explicit AboutDialog(QWidget *parent = nullptr);
};

class SettingsPage : public QWidget {
    Q_OBJECT
public:
    explicit SettingsPage(QWidget *parent = nullptr);

    /// Transfer options as saved in QSettings.
    static core::TransferOptions savedTransferOptions();

signals:
    void transferOptionsChanged(const entro::core::TransferOptions &options);
    void aboutRequested();

private:
    void syncThemeButtons();

    QRadioButton *m_light, *m_dark, *m_system;
    QCheckBox *m_compress, *m_partial;
};

} // namespace entro::ui
