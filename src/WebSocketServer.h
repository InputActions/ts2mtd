/*
    ts2mtd - Control a virtual touchpad/touchscreen using a touchscreen device with a web browser
    Copyright (C) 2025 Marcin Woźniak

    This program is free software: you can redistribute it and/or modify
    it under the terms of the GNU General Public License as published by
    the Free Software Foundation, either version 3 of the License, or
    (at your option) any later version.

    This program is distributed in the hope that it will be useful,
    but WITHOUT ANY WARRANTY; without even the implied warranty of
    MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
    GNU General Public License for more details.

    You should have received a copy of the GNU General Public License
    along with this program.  If not, see <https://www.gnu.org/licenses/>.
*/

#pragma once

#include <QObject>
#include <QWebSocketServer>

namespace ts2mtd
{

class VirtualMultiTouchDevice;

enum class MessageType
{
    Init = 0,
    TouchDown = 1,
    TouchMotion = 2,
    TouchUp = 3,
    TouchFrame = 4
};

class WebSocketServer : public QObject
{
    Q_OBJECT

public:
    WebSocketServer(uint16_t port, VirtualMultiTouchDevice *device);

private slots:
    void onNewConnection();

    void onClientDisconnected();
    void onClientTextMessageReceived(QString message);

private:
    QWebSocketServer m_server;
    QWebSocket *m_client{};
    VirtualMultiTouchDevice *m_device;
};

}