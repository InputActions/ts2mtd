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

const touchArea = document.querySelector("#touch-area");
const touchAreaRect = touchArea.getBoundingClientRect();

const MessageType = Object.freeze({
    Init: 0,
    TouchDown: 1,
    TouchMotion: 2,
    TouchUp: 3,
    TouchFrame: 4
});

const socket = new WebSocket(`ws://${location.hostname}:$TS2MTD_WEBSOCKET_PORT`);
socket.addEventListener("open", () => {
    send(MessageType.Init, {
        height: Math.ceil(document.documentElement.clientHeight),
        width: Math.ceil(document.documentElement.clientWidth)
    });
});

function send(type, message) {
    if (!message) {
        message = {};
    }

    message.type = type;
    socket.send(JSON.stringify(message));
}

touchArea.addEventListener("touchstart", e => {
    e.preventDefault();

    for (const point of e.changedTouches) {
        send(MessageType.TouchDown, {
            id: point.identifier,
            x: Math.round(point.clientX),
            y: Math.round(point.clientY)
        });
    }
    send(MessageType.TouchFrame);
});

touchArea.addEventListener("touchmove", e => {
    e.preventDefault();

    for (const point of e.changedTouches) {
        send(MessageType.TouchMotion, {
            id: point.identifier,
            x: Math.round(point.clientX),
            y: Math.round(point.clientY)
        });
    }
    send(MessageType.TouchFrame);
});

touchArea.addEventListener("touchend", e => {
    e.preventDefault();

    for (const point of e.changedTouches) {
        send(MessageType.TouchUp, {
            id: point.identifier
        });
    }
    send(MessageType.TouchFrame);
});