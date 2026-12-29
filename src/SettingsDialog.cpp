#include "SettingsDialog.hpp"
#include "ViscaClient.hpp"

#include <QCheckBox>
#include <QDialogButtonBox>
#include <QFormLayout>
#include <QGridLayout>
#include <QGroupBox>
#include <QHBoxLayout>
#include <QHostAddress>
#include <QLabel>
#include <QPushButton>
#include <QLineEdit>
#include <QMessageBox>
#include <QSettings>
#include <QSpinBox>
#include <QVBoxLayout>

SettingsDialog::SettingsDialog(ViscaClient *visca, QWidget *parent)
    : QDialog(parent), m_visca(visca) {
    setWindowTitle("RL500 Toolbar Settings");
    QSettings s;

    auto *camBox = new QGroupBox("Camera");
    auto *camForm = new QFormLayout(camBox);

    m_ip = new QLineEdit(s.value("camera/ip", "192.168.14.14").toString());
    camForm->addRow("IP address:", m_ip);

    m_port = new QSpinBox;
    m_port->setRange(1, 65535);
    m_port->setValue(s.value("camera/port", 1259).toInt());
    camForm->addRow("UDP port:", m_port);

    m_sonyHeader = new QCheckBox("Sony VISCA-over-IP header (port 52381)");
    m_sonyHeader->setChecked(s.value("camera/sonyHeader", false).toBool());
    camForm->addRow("", m_sonyHeader);

    m_panSpeed = new QSpinBox;
    m_panSpeed->setRange(1, 24);
    m_panSpeed->setValue(s.value("camera/panSpeed", 12).toInt());
    camForm->addRow("Pan speed (1–24):", m_panSpeed);

    m_tiltSpeed = new QSpinBox;
    m_tiltSpeed->setRange(1, 20);
    m_tiltSpeed->setValue(s.value("camera/tiltSpeed", 12).toInt());
    camForm->addRow("Tilt speed (1–20):", m_tiltSpeed);

    auto *labelBox = new QGroupBox("Presets");
    auto *labelForm = new QFormLayout(labelBox);
    auto *hint = new QLabel("GO moves the camera to a preset. Adjust with the controls on the right, "
                            "then click SET to store the current position as that preset.");
    hint->setWordWrap(true);
    hint->setStyleSheet("color: #606060; font-size: 11px;");
    labelForm->addRow(hint);
    for (int i = 0; i < 8; ++i) {
        m_labels[i] = new QLineEdit(s.value(QString("presets/label%1").arg(i), QString::number(i)).toString());
        auto *goBtn = new QPushButton("GO");
        goBtn->setAutoDefault(false);
        goBtn->setToolTip(QString("Move the camera to preset %1").arg(i));
        connect(goBtn, &QPushButton::clicked, this, [this, i] { goToPreset(i); });
        auto *setBtn = new QPushButton("SET");
        setBtn->setAutoDefault(false);
        setBtn->setToolTip(QString("Store the camera's current position as preset %1").arg(i));
        connect(setBtn, &QPushButton::clicked, this, [this, i] { setPreset(i); });
        auto *row = new QHBoxLayout;
        row->addWidget(m_labels[i], 1);
        row->addWidget(goBtn);
        row->addWidget(setBtn);
        labelForm->addRow(QString("Preset %1:").arg(i), row);
    }
    m_presetStatus = new QLabel;
    m_presetStatus->setStyleSheet("font-size: 11px;");
    labelForm->addRow(m_presetStatus);

    auto *buttons = new QDialogButtonBox(QDialogButtonBox::Save | QDialogButtonBox::Cancel);
    connect(buttons, &QDialogButtonBox::accepted, this, &SettingsDialog::save);
    connect(buttons, &QDialogButtonBox::rejected, this, &QDialog::reject);

    auto *layout = new QVBoxLayout(this);
    layout->addWidget(camBox);
    auto *ptzBox = new QGroupBox("Camera control");
    auto *ptzLayout = new QVBoxLayout(ptzBox);
    ptzLayout->addWidget(makePtzPad());
    ptzLayout->addStretch();

    auto *presetRow = new QHBoxLayout;
    presetRow->addWidget(labelBox, 1);
    presetRow->addWidget(ptzBox);
    layout->addLayout(presetRow);
    layout->addWidget(buttons);
}

void SettingsDialog::setPreset(int preset) {
    const QString name = m_labels[preset]->text().trimmed();
    const QString which = name.isEmpty() || name == QString::number(preset)
        ? QString("preset %1").arg(preset)
        : QString("preset %1 (\u201c%2\u201d)").arg(preset).arg(name);
    if (QMessageBox::question(this, "Set preset",
            QString("Store the camera's current position as %1?\n\n"
                    "This overwrites whatever is saved in that preset on the camera.").arg(which))
        != QMessageBox::Yes)
        return;

    bool failed = false;
    auto conn = connect(m_visca, &ViscaClient::errorOccurred, this, [&failed] { failed = true; });
    m_visca->setPreset(preset);
    disconnect(conn);
    if (!failed)
        showPresetStatus(QString("Sent: set %1.").arg(which), false);
}

void SettingsDialog::goToPreset(int preset) {
    bool failed = false;
    auto conn = connect(m_visca, &ViscaClient::errorOccurred, this, [&failed] { failed = true; });
    m_visca->recallPreset(preset);
    disconnect(conn);
    if (!failed)
        showPresetStatus(QString("Moving to preset %1\u2026").arg(preset), false);
}

void SettingsDialog::showPresetStatus(const QString &text, bool error) {
    m_presetStatus->setStyleSheet(error ? "font-size: 11px; color: #C0392B;"
                                        : "font-size: 11px; color: #2E7D32;");
    m_presetStatus->setText(text);
}

QPushButton *SettingsDialog::makeHoldButton(const QString &glyph, const QString &tip,
                                            std::function<void()> onPress,
                                            std::function<void()> onRelease) {
    auto *btn = new QPushButton(glyph);
    btn->setAutoDefault(false);
    btn->setFocusPolicy(Qt::NoFocus);
    btn->setFixedSize(40, 34);
    btn->setStyleSheet("font-size: 15px; font-weight: 600;");
    btn->setToolTip(tip);
    connect(btn, &QPushButton::pressed, this, std::move(onPress));
    connect(btn, &QPushButton::released, this, std::move(onRelease));
    return btn;
}

QWidget *SettingsDialog::makePtzPad() {
    using D = ViscaClient::Direction;
    auto pan = [this](D d) { return [this, d] { m_visca->startPan(d); }; };
    auto stopPan = [this] { m_visca->stopPan(); };
    auto stopZoom = [this] { m_visca->stopZoom(); };

    auto *pad = new QWidget;
    auto *grid = new QGridLayout(pad);
    grid->setContentsMargins(0, 0, 0, 0);
    grid->setSpacing(4);
    grid->addWidget(makeHoldButton("\u25B2", "Tilt up (hold)", pan(D::Up), stopPan), 0, 1);
    grid->addWidget(makeHoldButton("\u25C0", "Pan left (hold)", pan(D::Left), stopPan), 1, 0);
    grid->addWidget(makeHoldButton("\u25B6", "Pan right (hold)", pan(D::Right), stopPan), 1, 2);
    grid->addWidget(makeHoldButton("\u25BC", "Tilt down (hold)", pan(D::Down), stopPan), 2, 1);

    auto *zoomLabel = new QLabel("Zoom");
    zoomLabel->setAlignment(Qt::AlignCenter);
    zoomLabel->setStyleSheet("color: #606060; font-size: 11px;");
    grid->addWidget(zoomLabel, 3, 0, 1, 3);
    grid->addWidget(makeHoldButton("\u2212", "Zoom out (hold)",
                                   [this] { m_visca->startZoom(false); }, stopZoom), 4, 0);
    grid->addWidget(makeHoldButton("+", "Zoom in (hold)",
                                   [this] { m_visca->startZoom(true); }, stopZoom), 4, 2);

    // Any send error (e.g. bad IP) shows under the preset list.
    connect(m_visca, &ViscaClient::errorOccurred, this,
            [this](const QString &e) { showPresetStatus("Could not send: " + e, true); });
    return pad;
}

void SettingsDialog::save() {
    const QString ip = m_ip->text().trimmed();
    if (QHostAddress(ip).isNull()) {
        QMessageBox::warning(this, "Invalid IP", "Please enter a valid IP address.");
        return;
    }
    QSettings s;
    s.setValue("camera/ip", ip);
    s.setValue("camera/port", m_port->value());
    s.setValue("camera/sonyHeader", m_sonyHeader->isChecked());
    s.setValue("camera/panSpeed", m_panSpeed->value());
    s.setValue("camera/tiltSpeed", m_tiltSpeed->value());
    for (int i = 0; i < 8; ++i) {
        QString text = m_labels[i]->text().trimmed();
        s.setValue(QString("presets/label%1").arg(i), text.isEmpty() ? QString::number(i) : text);
    }
    accept();
}
