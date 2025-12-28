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

#include "VirtualMultiTouchDevice.h"
#include "WebSocketServer.h"
#include "WebsiteHttpServer.h"
#include <CLI/CLI.hpp>
#include <QCoreApplication>

using namespace ts2mtd;

int main(int argc, char **argv)
{
    CLI::App app;

    MultiTouchDeviceType type;
    qreal width;
    qreal height;
    uint16_t httpPort;
    uint16_t webSocketPort;

    app.set_help_flag("--help");

    std::map<std::string, MultiTouchDeviceType> types{
        {"touchpad", MultiTouchDeviceType::Touchpad},
        {"touchscreen", MultiTouchDeviceType::Touchscreen},
    };
    app.add_option("-m,--mode", type, "")->required()->transform(CLI::CheckedTransformer(types, CLI::ignore_case));
    app.add_option("-h,--height", height, "Approximate height of the physical touch area in millimeters")->required();
    app.add_option("-w,--width", width, "Approximate width of the physical touch area in millimeters")->required();
    app.add_option("--http-port", httpPort, "")->default_val(1801);
    app.add_option("--websocket-port", webSocketPort, "")->default_val(1802);

    CLI11_PARSE(app, argc, argv);

    QCoreApplication qtApp(argc, argv);
    VirtualMultiTouchDevice device(type, {width, height});
    WebsiteHttpServer httpServer(httpPort, webSocketPort);
    WebSocketServer webSocketServer(webSocketPort, &device);
    return qtApp.exec();
}
