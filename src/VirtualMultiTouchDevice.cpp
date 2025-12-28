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
#include <QLoggingCategory>
#include <chrono>
#include <fcntl.h>
#include <linux/uinput.h>

namespace ts2mtd
{

VirtualMultiTouchDevice::VirtualMultiTouchDevice(MultiTouchDeviceType type, QSizeF physicalSize)
    : m_type(type)
    , m_physicalSize(physicalSize)
{
}

void VirtualMultiTouchDevice::initialize(QSize virtualSize)
{
    m_slots = {};
    m_previousFrameSlots = {};

    m_uinput = open("/dev/uinput", O_WRONLY | O_NONBLOCK);
    fcntl(m_uinput, F_SETFD, FD_CLOEXEC);

    ioctl(m_uinput, UI_SET_EVBIT, EV_KEY);
    ioctl(m_uinput, UI_SET_KEYBIT, BTN_TOUCH);
    ioctl(m_uinput, UI_SET_KEYBIT, BTN_TOOL_FINGER);
    ioctl(m_uinput, UI_SET_KEYBIT, BTN_TOOL_DOUBLETAP);
    ioctl(m_uinput, UI_SET_KEYBIT, BTN_TOOL_TRIPLETAP);
    ioctl(m_uinput, UI_SET_KEYBIT, BTN_TOOL_QUADTAP);
    ioctl(m_uinput, UI_SET_KEYBIT, BTN_TOOL_QUINTTAP);

    ioctl(m_uinput, UI_SET_EVBIT, EV_ABS);
    ioctl(m_uinput, UI_SET_ABSBIT, ABS_X);
    ioctl(m_uinput, UI_SET_ABSBIT, ABS_Y);
    ioctl(m_uinput, UI_SET_ABSBIT, ABS_MT_SLOT);
    ioctl(m_uinput, UI_SET_ABSBIT, ABS_MT_POSITION_X);
    ioctl(m_uinput, UI_SET_ABSBIT, ABS_MT_POSITION_Y);
    ioctl(m_uinput, UI_SET_ABSBIT, ABS_MT_TRACKING_ID);

    uinput_user_dev uidev{};
    snprintf(uidev.name, UINPUT_MAX_NAME_SIZE, m_type == MultiTouchDeviceType::Touchpad ? "ts2mtd touchpad" : "ts2mtd touchscreen");
    uidev.id.bustype = BUS_USB;
    uidev.id.version = 1;
    uidev.id.vendor = 0x1;
    uidev.id.product = m_type == MultiTouchDeviceType::Touchpad ? 0x1 : 0x2;

    uidev.absmin[ABS_MT_SLOT] = 0;
    uidev.absmin[ABS_MT_TRACKING_ID] = 0;
    uidev.absmax[ABS_MT_SLOT] = MAX_SLOT_COUNT - 1;
    uidev.absmax[ABS_MT_TRACKING_ID] = MAX_SLOT_COUNT - 1;

    write(m_uinput, &uidev, sizeof(uidev));

    setupAbs(ABS_X, 0, virtualSize.width(), static_cast<int32_t>(std::round(virtualSize.width() / m_physicalSize.width())));
    setupAbs(ABS_Y, 0, virtualSize.height(), static_cast<int32_t>(std::round(virtualSize.height() / m_physicalSize.height())));
    setupAbs(ABS_MT_POSITION_X, 0, virtualSize.width(), static_cast<int32_t>(std::round(virtualSize.width() / m_physicalSize.width())));
    setupAbs(ABS_MT_POSITION_Y, 0, virtualSize.height(), static_cast<int32_t>(std::round(virtualSize.height() / m_physicalSize.height())));

    if (m_type == MultiTouchDeviceType::Touchpad) {
        ioctl(m_uinput, UI_SET_PROPBIT, INPUT_PROP_POINTER);
    } else if (m_type == MultiTouchDeviceType::Touchscreen) {
        ioctl(m_uinput, UI_SET_PROPBIT, INPUT_PROP_DIRECT);
    }

    ioctl(m_uinput, UI_DEV_CREATE);
}

void VirtualMultiTouchDevice::reset()
{
    ioctl(m_uinput, UI_DEV_DESTROY);
    close(m_uinput);
}

void VirtualMultiTouchDevice::touchDown(int32_t id, const QPoint &position)
{
    Slot *slot{};
    for (size_t i = 0; i < MAX_SLOT_COUNT; i++) {
        auto &s = m_slots[i];
        if (!s.active) {
            slot = &s;
            break;
        }
    }
    if (!slot) {
        qWarning("The maximum number of available slots (%d) has been reached. Ignoring touch down event.", MAX_SLOT_COUNT);
        return;
    }

    slot->active = true;
    slot->id = id;
    slot->position = position;
}

void VirtualMultiTouchDevice::touchMotion(int32_t id, const QPoint &position)
{
    Slot *slot{};
    for (size_t i = 0; i < MAX_SLOT_COUNT; i++) {
        auto &s = m_slots[i];
        if (s.id == id) {
            slot = &s;
            break;
        }
    }
    if (!slot) {
        qWarning("Received a touch motion event for a non-existent point.");
        return;
    }

    slot->position = position;
}

void VirtualMultiTouchDevice::touchUp(int32_t id)
{
    Slot *slot{};
    for (size_t i = 0; i < MAX_SLOT_COUNT; i++) {
        auto &s = m_slots[i];
        if (s.id == id) {
            slot = &s;
            break;
        }
    }
    if (!slot) {
        qWarning("Received a touch up event for a non-existent point.");
        return;
    }

    slot->active = false;
}

void VirtualMultiTouchDevice::touchFrame()
{
    for (size_t i = 0; i < MAX_SLOT_COUNT; i++) {
        const auto &slot = m_slots[i];
        const auto &previousFrameSlot = m_previousFrameSlots[i];

        if (slot.active && !previousFrameSlot.active) {
            writeEvent(EV_ABS, ABS_MT_SLOT, i);
            writeEvent(EV_ABS, ABS_MT_TRACKING_ID, i);
            writeEvent(EV_ABS, ABS_MT_POSITION_X, slot.position.x());
            writeEvent(EV_ABS, ABS_MT_POSITION_Y, slot.position.y());
        } else if (!slot.active && previousFrameSlot.active) {
            writeEvent(EV_ABS, ABS_MT_SLOT, i);
            writeEvent(EV_ABS, ABS_MT_TRACKING_ID, -1);
        } else if (slot.active && previousFrameSlot.active && slot.position != previousFrameSlot.position) {
            writeEvent(EV_ABS, ABS_MT_SLOT, i);
            writeEvent(EV_ABS, ABS_MT_POSITION_X, slot.position.x());
            writeEvent(EV_ABS, ABS_MT_POSITION_Y, slot.position.y());
        }
    }

    static const std::map<uint8_t, int16_t> TOOL_PROPERTIES = {
        {1, BTN_TOOL_FINGER},
        {2, BTN_TOOL_DOUBLETAP},
        {3, BTN_TOOL_TRIPLETAP},
        {4, BTN_TOOL_QUADTAP},
        {5, BTN_TOOL_QUINTTAP},
    };

    static const auto activeSlotPred = [](const Slot &slot) {
        return slot.active;
    };
    const auto activeSlotCount = std::ranges::count_if(m_slots, activeSlotPred);
    const auto previousFrameActiveSlotCount = std::ranges::count_if(m_previousFrameSlots, activeSlotPred);

    if (activeSlotCount != previousFrameActiveSlotCount) {
        if (TOOL_PROPERTIES.contains(previousFrameActiveSlotCount)) {
            writeEvent(EV_KEY, TOOL_PROPERTIES.at(previousFrameActiveSlotCount));
        }
        if (TOOL_PROPERTIES.contains(activeSlotCount)) {
            writeEvent(EV_KEY, TOOL_PROPERTIES.at(activeSlotCount), 1);
        }
    }

    if (!previousFrameActiveSlotCount && activeSlotCount) {
        writeEvent(EV_KEY, BTN_TOUCH, 1);
    } else if (previousFrameActiveSlotCount && !activeSlotCount) {
        writeEvent(EV_KEY, BTN_TOUCH);
    }

    writeEvent(EV_SYN, SYN_REPORT);

    m_previousFrameSlots = m_slots;
}

void VirtualMultiTouchDevice::setupAbs(uint16_t code, int32_t min, int32_t max, int32_t resolution)
{
    uinput_abs_setup setup;
    setup.code = code;
    setup.absinfo.value = 0;
    setup.absinfo.minimum = min;
    setup.absinfo.maximum = max;
    setup.absinfo.fuzz = 0;
    setup.absinfo.flat = 0;
    setup.absinfo.resolution = resolution;
    ioctl(m_uinput, UI_ABS_SETUP, &setup);
}

void VirtualMultiTouchDevice::writeEvent(uint16_t type, uint16_t code, int32_t value)
{
    input_event event{
        .time = {
            .tv_sec = 0,
            .tv_usec = 0,
        },
        .type = type,
        .code = code,
        .value = value,
    };
    write(m_uinput, &event, sizeof(event));
}

}