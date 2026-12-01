#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>

#include "radio_bl_lock.h"

#define CHECK(condition)                                                        \
  do {                                                                          \
    if (!(condition)) {                                                         \
      fprintf(stderr, "%s:%d: check failed: %s\n", __FILE__, __LINE__,         \
              #condition);                                                      \
      return 1;                                                                 \
    }                                                                           \
  } while (0)

static int testDisabledByDefaultAllowsBootloader(void)
{
  radioBlLockInit(false);

  CHECK(!radioBlLockIsEnabled());
  CHECK(radioBlLockBootloaderAllowed(true));
  CHECK(radioBlLockStatus(true) == 0);

  return 0;
}

static int testClosedStartupGateRefusesBootloader(void)
{
  radioBlLockInit(false);

  CHECK(!radioBlLockBootloaderAllowed(false));
  CHECK(radioBlLockStatus(false) == RADIO_BL_LOCK_STATUS_REFUSED);

  return 0;
}

static int testEnabledLockRequiresUsbHost(void)
{
  radioBlLockInit(false);

  CHECK(radioBlLockSetFlags(RADIO_BL_LOCK_FLAG_ENABLED) == RADIO_BL_LOCK_FLAG_ENABLED);
  CHECK(radioBlLockIsEnabled());
  CHECK(!radioBlLockBootloaderAllowed(true));
  CHECK(radioBlLockStatus(true) == RADIO_BL_LOCK_STATUS_REFUSED);

  CHECK(radioBlLockSetFlags(RADIO_BL_LOCK_FLAG_ENABLED | RADIO_BL_LOCK_FLAG_USB_HOST) ==
        (RADIO_BL_LOCK_FLAG_ENABLED | RADIO_BL_LOCK_FLAG_USB_HOST));
  CHECK(radioBlLockBootloaderAllowed(true));
  CHECK(radioBlLockStatus(true) == 0);

  return 0;
}

static int testLockRestoredFromRetentionRequiresUsbHost(void)
{
  radioBlLockInit(true);

  CHECK(radioBlLockIsEnabled());
  CHECK(!radioBlLockBootloaderAllowed(true));

  return 0;
}

static int testStmPowerLossClearsUsbHost(void)
{
  radioBlLockInit(false);
  radioBlLockSetFlags(RADIO_BL_LOCK_FLAG_ENABLED | RADIO_BL_LOCK_FLAG_USB_HOST);

  radioBlLockStmPowerLost();

  CHECK(radioBlLockIsEnabled());
  CHECK(!radioBlLockBootloaderAllowed(true));
  CHECK(radioBlLockSetFlags(RADIO_BL_LOCK_FLAG_ENABLED) == RADIO_BL_LOCK_FLAG_ENABLED);

  return 0;
}

static int testDisablingLockAllowsBootloader(void)
{
  radioBlLockInit(true);

  CHECK(radioBlLockSetFlags(0) == 0);
  CHECK(!radioBlLockIsEnabled());
  CHECK(radioBlLockBootloaderAllowed(true));

  return 0;
}

static int testUnknownFlagsAreIgnored(void)
{
  radioBlLockInit(false);

  CHECK(radioBlLockSetFlags(0xFC) == 0);
  CHECK(!radioBlLockIsEnabled());
  CHECK(radioBlLockSetFlags(0xFD) == RADIO_BL_LOCK_FLAG_ENABLED);

  return 0;
}

static int testEmptyRadioReadyDisablesLock(void)
{
  // Lock restored from GPREGRET, the STM32 firmware does not know about it
  radioBlLockInit(true);

  radioBlLockRadioReady(NULL, 0);

  CHECK(!radioBlLockIsEnabled());
  CHECK(radioBlLockBootloaderAllowed(true));

  return 0;
}

static int testEmptyRadioReadyDisablesLockAfterFlags(void)
{
  // A 0x31 packet received earlier does not make the STM32 lock-aware
  radioBlLockInit(false);
  radioBlLockSetFlags(RADIO_BL_LOCK_FLAG_ENABLED);

  radioBlLockRadioReady(NULL, 0);

  CHECK(!radioBlLockIsEnabled());

  return 0;
}

static int testRadioReadyFlagsEnableLock(void)
{
  const uint8_t payload[] = {RADIO_BL_LOCK_FLAG_ENABLED};

  // No 0x31 packet received, e.g. it was lost
  radioBlLockInit(false);

  radioBlLockRadioReady(payload, sizeof(payload));

  CHECK(radioBlLockIsEnabled());
  CHECK(!radioBlLockBootloaderAllowed(true));

  return 0;
}

static int testRadioReadyFlagsWithUsbHostAllowBootloader(void)
{
  const uint8_t payload[] = {RADIO_BL_LOCK_FLAG_ENABLED | RADIO_BL_LOCK_FLAG_USB_HOST};

  radioBlLockInit(true);

  radioBlLockRadioReady(payload, sizeof(payload));

  CHECK(radioBlLockIsEnabled());
  CHECK(radioBlLockBootloaderAllowed(true));

  return 0;
}

static int testRadioReadyFlagsDisableLock(void)
{
  const uint8_t payload[] = {0};

  radioBlLockInit(true);

  radioBlLockRadioReady(payload, sizeof(payload));

  CHECK(!radioBlLockIsEnabled());
  CHECK(radioBlLockBootloaderAllowed(true));

  return 0;
}

static int testLockKeptWithoutRadioReady(void)
{
  // The startup gate opening on its timeout does not report radio ready
  radioBlLockInit(true);

  CHECK(radioBlLockIsEnabled());
  CHECK(!radioBlLockBootloaderAllowed(true));

  return 0;
}

static int testStmRestartWithLockUnawareFirmware(void)
{
  const uint8_t payload[] = {RADIO_BL_LOCK_FLAG_ENABLED | RADIO_BL_LOCK_FLAG_USB_HOST};

  radioBlLockInit(false);
  radioBlLockRadioReady(payload, sizeof(payload));
  CHECK(radioBlLockIsEnabled());

  // The STM32 restarts with a lock-unaware firmware
  radioBlLockStmPowerLost();
  CHECK(!radioBlLockBootloaderAllowed(true));
  radioBlLockRadioReady(NULL, 0);

  CHECK(!radioBlLockIsEnabled());

  return 0;
}

int main(void)
{
  if (testDisabledByDefaultAllowsBootloader() != 0 ||
      testClosedStartupGateRefusesBootloader() != 0 ||
      testEnabledLockRequiresUsbHost() != 0 ||
      testLockRestoredFromRetentionRequiresUsbHost() != 0 ||
      testStmPowerLossClearsUsbHost() != 0 ||
      testDisablingLockAllowsBootloader() != 0 ||
      testUnknownFlagsAreIgnored() != 0 ||
      testEmptyRadioReadyDisablesLock() != 0 ||
      testEmptyRadioReadyDisablesLockAfterFlags() != 0 ||
      testRadioReadyFlagsEnableLock() != 0 ||
      testRadioReadyFlagsWithUsbHostAllowBootloader() != 0 ||
      testRadioReadyFlagsDisableLock() != 0 ||
      testLockKeptWithoutRadioReady() != 0 ||
      testStmRestartWithLockUnawareFirmware() != 0) {
    return 1;
  }

  printf("radio_bl_lock_test: all tests passed\n");
  return 0;
}
