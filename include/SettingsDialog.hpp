#pragma once

#include <QDialog>
#include <functional>

class QLineEdit;
class QSpinBox;
class QCheckBox;
class QLabel;
class QPushButton;
class QWidget;
class ViscaClient;

class SettingsDialog : public QDialog {
    Q_OBJECT
public:
    SettingsDialog(ViscaClient *visca, QWidget *parent = nullptr);

private slots:
    void save();
    void setPreset(int preset);
    void goToPreset(int preset);

private:
    QLineEdit *m_ip;
    QSpinBox *m_port;
    QCheckBox *m_sonyHeader;
    QSpinBox *m_panSpeed;
    QSpinBox *m_tiltSpeed;
    QLineEdit *m_labels[8];
    QLabel *m_presetStatus;
    ViscaClient *m_visca;

    QWidget *makePtzPad();
    QPushButton *makeHoldButton(const QString &glyph, const QString &tip,
                                std::function<void()> onPress, std::function<void()> onRelease);
    void showPresetStatus(const QString &text, bool error);
};
