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

#include <QPoint>
#include <QSizeF>

namespace ts2mtd
{

static const int8_t MAX_SLOT_COUNT = 16;

enum class MultiTouchDeviceType
{
    Touchpad,
    Touchscreen
};

struct Slot
{
    int32_t id{};
    bool active{};
    QPoint position;
};

class VirtualMultiTouchDevice
{
public:
    VirtualMultiTouchDevice(MultiTouchDeviceType type, QSizeF physicalSize);

    void initialize(QSize virtualSize);
    void reset();

    void touchDown(int32_t id, const QPoint &position);
    void touchMotion(int32_t id, const QPoint &position);
    void touchUp(int32_t id);
    void touchFrame();

private:
    void setupAbs(uint16_t code, int32_t min, int32_t max, int32_t resolution);
    void writeEvent(uint16_t type, uint16_t code, int32_t value = 0);

    MultiTouchDeviceType m_type;
    QSizeF m_physicalSize;
    int m_uinput{};

    std::array<Slot, MAX_SLOT_COUNT> m_slots;
    std::array<Slot, MAX_SLOT_COUNT> m_previousFrameSlots;
};

}