#include "ViscaClient.hpp"

#include <QSettings>
#include <QtEndian>

ViscaClient::ViscaClient(QObject *parent) : QObject(parent) {
    loadSettings();
}

void ViscaClient::loadSettings() {
    QSettings s;
    m_address = QHostAddress(s.value("camera/ip", "192.168.14.14").toString());
    m_port = static_cast<quint16>(s.value("camera/port", 1259).toUInt());
    m_useSonyHeader = s.value("camera/sonyHeader", false).toBool();
    m_panSpeed = qBound(0x01, s.value("camera/panSpeed", 0x0C).toInt(), 0x18);
    m_tiltSpeed = qBound(0x01, s.value("camera/tiltSpeed", 0x0C).toInt(), 0x14);
    m_zoomSpeed = qBound(0, s.value("camera/zoomSpeed", 4).toInt(), 7);
}

void ViscaClient::recallPreset(int preset) {
    QByteArray p;
    p.append(char(0x81)).append(char(0x01)).append(char(0x04)).append(char(0x3F))
     .append(char(0x02)).append(char(preset & 0xFF)).append(char(0xFF));
    send(p, QString("Preset %1").arg(preset));
}

void ViscaClient::setPreset(int preset) {
    QByteArray p;
    p.append(char(0x81)).append(char(0x01)).append(char(0x04)).append(char(0x3F))
     .append(char(0x01)).append(char(preset & 0xFF)).append(char(0xFF));
    send(p, QString("Set preset %1").arg(preset));
}

void ViscaClient::startPan(Direction dir) {
    char x = 0x03, y = 0x03;  // 03 = stop on that axis
    QString name;
    switch (dir) {
    case Direction::Up:    y = 0x01; name = "Up";    break;
    case Direction::Down:  y = 0x02; name = "Down";  break;
    case Direction::Left:  x = 0x01; name = "Left";  break;
    case Direction::Right: x = 0x02; name = "Right"; break;
    }
    QByteArray p;
    p.append(char(0x81)).append(char(0x01)).append(char(0x06)).append(char(0x01))
     .append(char(m_panSpeed)).append(char(m_tiltSpeed))
     .append(x).append(y).append(char(0xFF));
    send(p, "Pan " + name);
}

void ViscaClient::stopPan() {
    QByteArray p;
    p.append(char(0x81)).append(char(0x01)).append(char(0x06)).append(char(0x01))
     .append(char(m_panSpeed)).append(char(m_tiltSpeed))
     .append(char(0x03)).append(char(0x03)).append(char(0xFF));
    send(p, "Stop");
}

void ViscaClient::startZoom(bool in) {
    QByteArray p;
    p.append(char(0x81)).append(char(0x01)).append(char(0x04)).append(char(0x07))
     .append(char((in ? 0x20 : 0x30) | m_zoomSpeed)).append(char(0xFF));
    send(p, in ? "Zoom in" : "Zoom out");
}

void ViscaClient::stopZoom() {
    QByteArray p;
    p.append(char(0x81)).append(char(0x01)).append(char(0x04)).append(char(0x07))
     .append(char(0x00)).append(char(0xFF));
    send(p, "Stop");
}

void ViscaClient::send(const QByteArray &payload, const QString &description) {
    if (m_address.isNull()) {
        emit errorOccurred("Invalid camera IP address");
        return;
    }

    QByteArray packet;
    if (m_useSonyHeader) {
        // Sony VISCA-over-IP header: type 0x0100, payload length, sequence number (big-endian)
        char header[8];
        qToBigEndian<quint16>(0x0100, header);
        qToBigEndian<quint16>(static_cast<quint16>(payload.size()), header + 2);
        qToBigEndian<quint32>(m_sequence++, header + 4);
        packet.append(header, 8);
    }
    packet.append(payload);

    if (m_socket.writeDatagram(packet, m_address, m_port) < 0)
        emit errorOccurred(m_socket.errorString());
    else
        emit commandSent(description);
}
