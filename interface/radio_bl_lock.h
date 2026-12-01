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
#ifndef __RADIO_BL_LOCK_H__
#define __RADIO_BL_LOCK_H__

/**
 * Radio bootloader USB lock.
 *
 * When enabled by the STM32, a reboot to bootloader requested over the radio
 * (ESB or BLE) is refused unless the STM32 reports that USB is enumerated by
 * a host. Only the reboot to bootloader is gated, all the other bootloader
 * commands work as before.
 *
 * This module only holds the state and the policy. The caller mirrors the
 * lock enabled flag in GPREGRET (RADIO_BL_LOCK_GPREGRET_BIT) so that it
 * survives nRF soft resets.
 */

#include <stdbool.h>
#include <stdint.h>

// Flags of the SYSLINK_SYS_RADIO_BL_LOCK packet, in both directions
#define RADIO_BL_LOCK_FLAG_ENABLED   0x01
#define RADIO_BL_LOCK_FLAG_USB_HOST  0x02

// GPREGRET bit holding the lock enabled flag across nRF soft resets
#define RADIO_BL_LOCK_GPREGRET_BIT   0x08

// Status bit appended to the bootloader RESET_INIT reply
#define RADIO_BL_LOCK_STATUS_REFUSED 0x01

/**
 * Initialize the lock state.
 *
 * @param enabled  Lock enabled flag restored from GPREGRET.
 */
void radioBlLockInit(bool enabled);

/**
 * Handle the flags sent by the STM32.
 *
 * @param flags  RADIO_BL_LOCK_FLAG_* flags, other bits are ignored.
 * @return The resulting flags, to send back to the STM32 as an ack.
 */
uint8_t radioBlLockSetFlags(uint8_t flags);

/**
 * The STM32 is being stopped: the USB enumeration is lost.
 */
void radioBlLockStmPowerLost(void);

/**
 * Handle the payload of SYSLINK_RADIO_READY.
 *
 * A lock-aware STM32 firmware puts its flags in the first byte, they are
 * applied as with radioBlLockSetFlags(). An empty payload comes from a
 * lock-unaware STM32 firmware: it could only have been installed with
 * bootloader access, so the lock is disabled to not lock it out.
 *
 * If the STM32 is reflashed with a lock-unaware firmware without the nRF
 * seeing it stop (e.g. over SWD), the lock stays until its next restart.
 */
void radioBlLockRadioReady(const uint8_t *payload, uint8_t length);

bool radioBlLockIsEnabled(void);

/**
 * @param startupGateOpen  True when the radio startup gate has opened.
 * @return True if a reboot to bootloader requested over the radio is allowed.
 */
bool radioBlLockBootloaderAllowed(bool startupGateOpen);

/**
 * @param startupGateOpen  True when the radio startup gate has opened.
 * @return The status byte appended to the RESET_INIT reply.
 */
uint8_t radioBlLockStatus(bool startupGateOpen);

#endif
