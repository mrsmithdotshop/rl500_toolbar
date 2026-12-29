#include "ToolbarWindow.hpp"
#include "SettingsDialog.hpp"

#include <QApplication>
#include <QContextMenuEvent>
#include <QFrame>
#include <QHBoxLayout>
#include <QLabel>
#include <QMenu>
#include <QMouseEvent>
#include <QPushButton>
#include <QScreen>
#include <QSettings>
#include <QTimer>

namespace {
constexpr int kBarHeight = 40;     // ~1/2 inch on a typical Mac display
constexpr int kButtonHeight = 30;

const char *kStyle = R"(
    ToolbarWindow { background: #ECECEC; border: 1px solid #A0A0A0; border-radius: 6px; }
    QPushButton {
        background: #FFFFFF; border: 1px solid #A8A8A8; border-radius: 5px;
        font-size: 13px; font-weight: 600; color: #202020; padding: 0 6px;
    }
    QPushButton:hover   { background: #F4F8FF; border-color: #6A9BE0; }
    QPushButton:pressed { background: #3B7DDD; color: #FFFFFF; border-color: #2B65BB; }
    QPushButton#arrow   { font-size: 14px; }
    QPushButton#zoom    { font-size: 18px; font-weight: 700; padding: 0; }
    QPushButton#gear    { border: none; background: transparent; font-size: 16px; color: #606060; }
    QPushButton#gear:hover { color: #202020; }
    QPushButton#close   { border: none; background: transparent; font-size: 14px; color: #707070; padding: 0; }
    QPushButton#close:hover   { color: #FFFFFF; background: #E0443E; border-radius: 9px; }
    QPushButton#close:pressed { color: #FFFFFF; background: #B8322D; border-radius: 9px; }
    QLabel#grip   { color: #909090; font-size: 14px; }
    QLabel#status { color: #505050; font-size: 11px; }
)";
}

ToolbarWindow::ToolbarWindow(QWidget *parent)
    : QWidget(parent, Qt::Window | Qt::FramelessWindowHint | Qt::WindowStaysOnTopHint) {
    setObjectName("ToolbarWindow");
    setAttribute(Qt::WA_StyledBackground);
    setStyleSheet(kStyle);
    setWindowTitle("RL500 Toolbar");
    setFixedHeight(kBarHeight);

    auto *layout = new QHBoxLayout(this);
    layout->setContentsMargins(6, 4, 6, 4);
    layout->setSpacing(4);

    auto *closeBtn = new QPushButton("✕");
    closeBtn->setObjectName("close");
    closeBtn->setFixedSize(18, 18);
    closeBtn->setFocusPolicy(Qt::NoFocus);
    closeBtn->setToolTip("Quit RL500 Toolbar");
    connect(closeBtn, &QPushButton::clicked, qApp, &QApplication::quit);
    layout->addWidget(closeBtn);

    auto *grip = new QLabel("⋮⋮");
    grip->setObjectName("grip");
    grip->setToolTip("Drag to move · Right-click for settings");
    grip->setCursor(Qt::OpenHandCursor);
    grip->setAttribute(Qt::WA_TransparentForMouseEvents);  // let the window handle dragging
    layout->addWidget(grip);

    for (int i = 0; i < 8; ++i) {
        auto *btn = new QPushButton;
        btn->setFixedHeight(kButtonHeight);
        btn->setMinimumWidth(kButtonHeight);
        btn->setFocusPolicy(Qt::NoFocus);
        btn->setToolTip(QString("Recall preset %1").arg(i));
        connect(btn, &QPushButton::clicked, this, [this, i] { m_visca.recallPreset(i); });
        m_presetButtons[i] = btn;
        layout->addWidget(btn);
    }
    applyPresetLabels();

    auto *sep = new QFrame;
    sep->setFrameShape(QFrame::VLine);
    sep->setStyleSheet("color: #B0B0B0;");
    layout->addSpacing(4);
    layout->addWidget(sep);
    layout->addSpacing(4);

    layout->addWidget(makeArrow("◀", ViscaClient::Direction::Left, "Pan left (hold)"));
    layout->addWidget(makeArrow("▲", ViscaClient::Direction::Up, "Tilt up (hold)"));
    layout->addWidget(makeArrow("▼", ViscaClient::Direction::Down, "Tilt down (hold)"));
    layout->addWidget(makeArrow("▶", ViscaClient::Direction::Right, "Pan right (hold)"));

    layout->addSpacing(4);
    layout->addWidget(makeZoom("−", false, "Zoom out (hold)"));
    layout->addWidget(makeZoom("+", true, "Zoom in (hold)"));

    m_status = new QLabel;
    m_status->setObjectName("status");
    m_status->setFixedWidth(70);
    m_status->setAlignment(Qt::AlignCenter);
    layout->addWidget(m_status);

    m_statusTimer = new QTimer(this);
    m_statusTimer->setSingleShot(true);
    connect(m_statusTimer, &QTimer::timeout, m_status, &QLabel::clear);

    auto *gear = new QPushButton("⚙");
    gear->setObjectName("gear");
    gear->setFixedSize(24, kButtonHeight);
    gear->setFocusPolicy(Qt::NoFocus);
    gear->setToolTip("Settings");
    connect(gear, &QPushButton::clicked, this, &ToolbarWindow::openSettings);
    layout->addWidget(gear);

    connect(&m_visca, &ViscaClient::commandSent, this, [this](const QString &d) { flashStatus(d); });
    connect(&m_visca, &ViscaClient::errorOccurred, this, [this](const QString &e) { flashStatus(e, true); });

    adjustSize();

    // Restore last position, or center near the top of the primary screen.
    QSettings s;
    if (s.contains("window/pos")) {
        move(s.value("window/pos").toPoint());
    } else if (QScreen *scr = QGuiApplication::primaryScreen()) {
        QRect g = scr->availableGeometry();
        move(g.center().x() - width() / 2, g.top() + 40);
    }
}

QPushButton *ToolbarWindow::makeArrow(const QString &glyph, ViscaClient::Direction dir, const QString &tip) {
    auto *btn = new QPushButton(glyph);
    btn->setObjectName("arrow");
    btn->setFixedSize(kButtonHeight + 4, kButtonHeight);
    btn->setFocusPolicy(Qt::NoFocus);
    btn->setToolTip(tip);
    // Move while the button is held down; a quick click gives a short nudge.
    connect(btn, &QPushButton::pressed, this, [this, dir] { m_visca.startPan(dir); });
    connect(btn, &QPushButton::released, this, [this] { m_visca.stopPan(); });
    return btn;
}

QPushButton *ToolbarWindow::makeZoom(const QString &glyph, bool in, const QString &tip) {
    auto *btn = new QPushButton(glyph);
    btn->setObjectName("zoom");
    btn->setFixedSize(kButtonHeight + 4, kButtonHeight);
    btn->setFocusPolicy(Qt::NoFocus);
    btn->setToolTip(tip);
    // Zoom while the button is held down, stop on release.
    connect(btn, &QPushButton::pressed, this, [this, in] { m_visca.startZoom(in); });
    connect(btn, &QPushButton::released, this, [this] { m_visca.stopZoom(); });
    return btn;
}

void ToolbarWindow::applyPresetLabels() {
    QSettings s;
    for (int i = 0; i < 8; ++i)
        m_presetButtons[i]->setText(s.value(QString("presets/label%1").arg(i), QString::number(i)).toString());
    adjustSize();
}

void ToolbarWindow::openSettings() {
    SettingsDialog dlg(&m_visca, this);
    if (dlg.exec() == QDialog::Accepted) {
        m_visca.loadSettings();
        applyPresetLabels();
    }
}

void ToolbarWindow::flashStatus(const QString &text, bool error) {
    m_status->setText(text);
    m_status->setStyleSheet(error ? "color: #C0392B;" : "");
    m_status->setToolTip(text);
    m_statusTimer->start(error ? 5000 : 1500);
}

void ToolbarWindow::mousePressEvent(QMouseEvent *event) {
    if (event->button() == Qt::LeftButton) {
        m_dragging = true;
        m_dragOffset = event->globalPosition().toPoint() - frameGeometry().topLeft();
        setCursor(Qt::ClosedHandCursor);
    }
}

void ToolbarWindow::mouseMoveEvent(QMouseEvent *event) {
    if (m_dragging)
        move(event->globalPosition().toPoint() - m_dragOffset);
}

void ToolbarWindow::mouseReleaseEvent(QMouseEvent *) {
    m_dragging = false;
    unsetCursor();
}

void ToolbarWindow::moveEvent(QMoveEvent *event) {
    QWidget::moveEvent(event);
    QSettings().setValue("window/pos", pos());
}

void ToolbarWindow::contextMenuEvent(QContextMenuEvent *event) {
    QMenu menu(this);
    menu.addAction("Settings…", this, &ToolbarWindow::openSettings);
    menu.addSeparator();
    menu.addAction("Quit RL500 Toolbar", qApp, &QApplication::quit);
    menu.exec(event->globalPos());
}
