// config.h - CPZ BASIC platform configuration for CardputerZero.
// Modeled on IchigoJam_P/src/config.h (Pico port), values adjusted
// for this platform. The IchigoJam_BASIC core includes this header
// from random.h, so it must not include anything platform-specific.
#ifndef __CONFIG_H__
#define __CONFIG_H__

#define ICHIGOJAM

#define PLATFORM_CARDPUTERZERO 11
#define VER_PLATFORM PLATFORM_CARDPUTERZERO

#define IJB_VER_STR 1.6.1

// Boot title (stage 16, user request 2026-12-09): this port's own
// name only, shown by ichigojam_init() in ijb.cpp. The version
// here is the port's own and provisional (1.0.0 for now); it is
// display-only. VER() does not use this string: it returns
// IJB_VER * 100 + IJB_BUILD (16100, from the core version defines
// in ijb.cpp), VER(1) returns VER_PLATFORM and VER(2) the
// keyboard ID, so the core's version identity is unchanged.
// Upstream attribution lives in the repository README and
// license notices, not in this title.
#define IJB_TITLE "CPZ BASIC 1.0.0\n"

#define ENABLE_I2C_BPS

// Number of SAVE/LOAD slots (microSD files CPZB00.TXT-CPZB99.TXT
// in the card's "CPZB" folder, see storage.h)
#define N_FLASH_STORAGE 100

#define VERSION15

// EXT_IOT is not defined: the IoT extension talks to an external
// module at I2C 0x4F, which is the M5IOE1 itself on this board.

#endif
