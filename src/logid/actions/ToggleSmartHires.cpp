/*
 * Copyright 2019-2023 PixlOne
 *
 * This program is free software: you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation, either version 3 of the License, or
 * (at your option) any later version.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with this program.  If not, see <http://www.gnu.org/licenses/>.
 *
 */
#include <actions/ToggleSmartHires.h>
#include <Device.h>
#include <backend/hidpp20/features/ReprogControls.h>
#include <util/task.h>
#include <util/log.h>

using namespace logid::actions;
using namespace logid::backend;

const char* ToggleSmartHires::interface_name = "ToggleSmartHires";

ToggleSmartHires::ToggleSmartHires(
        Device* dev,
        [[maybe_unused]] const std::shared_ptr<ipcgull::node>& parent) :
        Action(dev, interface_name) {
    _smartshift = _device->getFeature<features::SmartShift>("smartshift");
    if (!_smartshift)
        logPrintf(WARN, "%s:%d: SmartShift feature not found, cannot use "
                        "ToggleSmartHires action.",
                  _device->hidpp20().devicePath().c_str(),
                  _device->hidpp20().deviceIndex());

    _hires_scroll = _device->getFeature<features::HiresScroll>("hiresscroll");
    if (!_hires_scroll)
        logPrintf(WARN, "%s:%d: HiresScroll feature not found, cannot use "
                        "ToggleSmartHires action.",
                  _device->hidpp20().devicePath().c_str(),
                  _device->hidpp20().deviceIndex());
}

void ToggleSmartHires::press() {
    _pressed = true;
    if (_smartshift && _hires_scroll) {
        run_task([self_weak = self<ToggleSmartHires>()]() {
            if (auto self = self_weak.lock()) {
                auto ss_status = self->_smartshift->getStatus();
                bool ratchet = !ss_status.active;

                // Ratchet uses the native wheel; smooth mode uses hires and
                // routes wheel events through the configured axis gestures.
                self->_smartshift->setActive(ratchet);
                self->_hires_scroll->setHires(!ratchet);
                self->_hires_scroll->setTarget(!ratchet);
            }
        });
    }
}

void ToggleSmartHires::release() {
    _pressed = false;
}

uint8_t ToggleSmartHires::reprogFlags() const {
    return hidpp20::ReprogControls::TemporaryDiverted;
}
