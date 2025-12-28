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

#include "WebSocketServer.h"
#include "VirtualMultiTouchDevice.h"
#include <QJsonObject>
#include <QWebSocket>
#include <netinet/ip.h>
#include <netinet/tcp.h>

namespace ts2mtd
{

WebSocketServer::WebSocketServer(uint16_t port, VirtualMultiTouchDevice *device)
    : m_server("Server", QWebSocketServer::NonSecureMode, this)
    , m_device(device)
{
    connect(&m_server, &QWebSocketServer::newConnection, this, &WebSocketServer::onNewConnection);

    m_server.listen(QHostAddress("0.0.0.0"), port);
    // not sure if this even does anything
    const int yes = 1;
    setsockopt(m_server.socketDescriptor(), SOL_TCP, TCP_NODELAY, &yes, sizeof(int));
}

void WebSocketServer::onNewConnection()
{
    if (m_client) {
        return;
    }

    m_client = m_server.nextPendingConnection();

    connect(m_client, &QWebSocket::disconnected, this, &WebSocketServer::onClientDisconnected);
    connect(m_client, &QWebSocket::textMessageReceived, this, &WebSocketServer::onClientTextMessageReceived);
}

void WebSocketServer::onClientDisconnected()
{
    m_device->reset();
    m_client = {};
}

void WebSocketServer::onClientTextMessageReceived(QString message)
{
    QJsonParseError error;
    const auto document = QJsonDocument::fromJson(message.toUtf8(), &error);
    if (error.error != QJsonParseError::NoError) {
        qWarning("Received malformed message: \"%s\"", message.toStdString().c_str());
        return;
    }
    const auto jsonObject = document.object();

    const auto type = static_cast<MessageType>(jsonObject["type"].toInt());
    switch (type) {
        case MessageType::Init: {
            const auto width = jsonObject["width"].toInt();
            const auto height = jsonObject["height"].toInt();

            m_device->initialize({width, height});
            break;
        }
        case MessageType::TouchDown: {
            const auto id = jsonObject["id"].toInt();
            const auto x = jsonObject["x"].toInt();
            const auto y = jsonObject["y"].toInt();

            m_device->touchDown(id, {x, y});
            break;
        }
        case MessageType::TouchMotion: {
            const auto id = jsonObject["id"].toInt();
            const auto x = jsonObject["x"].toInt();
            const auto y = jsonObject["y"].toInt();

            m_device->touchMotion(id, {x, y});
            break;
        }
        case MessageType::TouchUp: {
            const auto id = jsonObject["id"].toInt();

            m_device->touchUp(id);
            break;
        }
        case MessageType::TouchFrame: {
            m_device->touchFrame();
            break;
        }
    }
}

}