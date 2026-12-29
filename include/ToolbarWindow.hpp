#pragma once

#include <QPoint>
#include <QWidget>

#include "ViscaClient.hpp"

class QPushButton;
class QLabel;
class QTimer;

// A thin, always-on-top horizontal bar (~1/2 inch tall) with 8 preset buttons
// 4 pan/tilt arrows, and zoom out/in buttons. Drag the grip on the left to move it; right-click
// anywhere for Settings / Quit.
class ToolbarWindow : public QWidget {
    Q_OBJECT
public:
    explicit ToolbarWindow(QWidget *parent = nullptr);

protected:
    void mousePressEvent(QMouseEvent *event) override;
    void mouseMoveEvent(QMouseEvent *event) override;
    void mouseReleaseEvent(QMouseEvent *event) override;
    void contextMenuEvent(QContextMenuEvent *event) override;
    void moveEvent(QMoveEvent *event) override;

private:
    QPushButton *makeArrow(const QString &glyph, ViscaClient::Direction dir, const QString &tip);
    QPushButton *makeZoom(const QString &glyph, bool in, const QString &tip);
    void applyPresetLabels();
    void openSettings();
    void flashStatus(const QString &text, bool error = false);

    ViscaClient m_visca;
    QPushButton *m_presetButtons[8];
    QLabel *m_status;
    QTimer *m_statusTimer;
    QPoint m_dragOffset;
    bool m_dragging = false;
};
