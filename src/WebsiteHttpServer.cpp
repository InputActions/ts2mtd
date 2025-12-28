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

#include "WebsiteHttpServer.h"
#include <QFile>

namespace ts2mtd
{

WebsiteHttpServer::WebsiteHttpServer(uint16_t port, uint16_t websocketPort)
{
    m_httpServer.route("/", [](const QHttpServerRequest &request) {
        return QHttpServerResponse::fromFile(":/assets/website/index.html");
    });
    m_httpServer.route("/main.js", [websocketPort](const QHttpServerRequest &request) {
        QFile f(":/assets/website/main.js");
        if (!f.open(QIODevice::ReadOnly)) {
            qFatal("Failed to open main.js");
        }
        QTextStream stream(&f);

        const auto contents = stream.readAll().replace("$TS2MTD_WEBSOCKET_PORT", QString::number(websocketPort));
        return QHttpServerResponse(contents);
    });
    m_httpServer.route("/styles.css", [](const QHttpServerRequest &request) {
        return QHttpServerResponse::fromFile(":/assets/website/styles.css");
    });

    m_tcpServer.listen(QHostAddress("0.0.0.0"), port);
    m_httpServer.bind(&m_tcpServer);
    qInfo("Started HTTP server on port %d", port);
}

}
