#pragma once

#include <QObject>
#include <QHostAddress>
#include <QUdpSocket>

// Sends VISCA commands to a ClearView RL500 (or any VISCA-over-IP camera) via UDP.
// Port 1259 = raw VISCA payload. Port 52381 = Sony VISCA-over-IP (8-byte header).
class ViscaClient : public QObject {
    Q_OBJECT
public:
    enum class Direction { Up, Down, Left, Right };

    explicit ViscaClient(QObject *parent = nullptr);

    void loadSettings();

    void recallPreset(int preset);           // 81 01 04 3F 02 pp FF
    void setPreset(int preset);              // 81 01 04 3F 01 pp FF
    void startPan(Direction dir);            // 81 01 06 01 VV WW XX YY FF
    void stopPan();                          // 81 01 06 01 VV WW 03 03 FF
    void startZoom(bool in);                 // 81 01 04 07 2p FF (tele) / 3p FF (wide)
    void stopZoom();                         // 81 01 04 07 00 FF

signals:
    void commandSent(const QString &description);
    void errorOccurred(const QString &message);

private:
    void send(const QByteArray &payload, const QString &description);

    QUdpSocket m_socket;
    QHostAddress m_address;
    quint16 m_port = 1259;
    bool m_useSonyHeader = false;
    int m_panSpeed = 0x0C;   // 0x01..0x18
    int m_tiltSpeed = 0x0C;  // 0x01..0x14
    int m_zoomSpeed = 4;     // 0..7
    quint32 m_sequence = 1;
};
