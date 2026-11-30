/**
 *    ||          ____  _ __
 * +------+      / __ )(_) /_______________ _____  ___
 * | 0xBC |     / __  / / __/ ___/ ___/ __ `/_  / / _ \
 * +------+    / /_/ / / /_/ /__/ /  / /_/ / / /_/  __/
 *  ||  ||    /_____/_/\__/\___/_/   \__,_/ /___/\___/
 *
 * Crazyflie 2.0 NRF Firmware
 * Copyright (c) 2026, Bitcraze AB, All rights reserved.
 *
 * This library is free software; you can redistribute it and/or
 * modify it under the terms of the GNU Lesser General Public
 * License as published by the Free Software Foundation; either
 * version 3.0 of the License, or (at your option) any later version.
 *
 * This library is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the GNU
 * Lesser General Public License for more details.
 *
 * You should have received a copy of the GNU Lesser General Public
 * License along with this library.
 */
#include "radio_bl_lock.h"

static bool lockEnabled = false;
static bool usbHostPresent = false;

void radioBlLockInit(bool enabled)
{
  lockEnabled = enabled;
  usbHostPresent = false;
}

static uint8_t currentFlags(void)
{
  return (lockEnabled ? RADIO_BL_LOCK_FLAG_ENABLED : 0) |
         (usbHostPresent ? RADIO_BL_LOCK_FLAG_USB_HOST : 0);
}

uint8_t radioBlLockSetFlags(uint8_t flags)
{
  lockEnabled = (flags & RADIO_BL_LOCK_FLAG_ENABLED) != 0;
  usbHostPresent = (flags & RADIO_BL_LOCK_FLAG_USB_HOST) != 0;

  return currentFlags();
}

void radioBlLockStmPowerLost(void)
{
  usbHostPresent = false;
}

void radioBlLockRadioReady(const uint8_t *payload, uint8_t length)
{
  if (length >= 1) {
    radioBlLockSetFlags(payload[0]);
  } else {
    lockEnabled = false;
  }
}

bool radioBlLockIsEnabled(void)
{
  return lockEnabled;
}

bool radioBlLockBootloaderAllowed(bool startupGateOpen)
{
  return startupGateOpen && (!lockEnabled || usbHostPresent);
}

uint8_t radioBlLockStatus(bool startupGateOpen)
{
  return radioBlLockBootloaderAllowed(startupGateOpen) ? 0 : RADIO_BL_LOCK_STATUS_REFUSED;
}
