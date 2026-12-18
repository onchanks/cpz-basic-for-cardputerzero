// io.h - GPIO / analog / PWM platform layer for CardputerZero.
// Stage 5: the board has no user GPIO/ADC of its own, so the
// digital/analog commands are backed by an M5Stack PbHub on
// the Grove connector (see grove.h): ports 1-12 are the
// PbHub's 6 channels x IO0/IO1, ANA(n) reads channel n's ADC.
// With no PbHub connected, outputs are dropped and inputs
// read 0, exactly the failure mode of the stage 1 stubs.
// Stage 24 adds ports 13-16: four EXT connector pins
// (13 = pin 1/GPIO26, 14 = pin 3/GPIO23, 15 = pin 5/GPIO22,
// 16 = pin 13/GPIO7), driven directly by the kernel through
// plat_ext_io_*(). They are the external LCD's RESET/
// backlight/DC/CS1 lines, so they are exclusive with it:
// while the external LCD is selected (SWITCH 2, including
// the boot-time auto-select), OUT to a port 13-16 (or an
// OUT bitmap with any of bits 12-15 set), PWM on 13-16 and
// ANA(13-16) raise a BASIC error (Illegal argument, with
// the usual message and line display, stopping the program)
// instead of silently doing nothing; IN() just reports the
// EXT bits as 0 then, and CLO leaves the panel alone.
// SWITCH 0/1 makes the ports usable again; SWITCH 2
// reclaims the pins and resets the EXT state. EXT inputs
// have the CM0 pull-up except port 16 (GPIO7 sits behind
// the TXB0104 level translator; see kernel.cpp).
// IJB_dac() is gone together with its command (DAC was
// removed from the command set in stage 5; see basic.h).
// IJB_led() came back in stage 7: at the user's suggestion
// the LED command drives the internal keyboard's SYM key
// LED (this board has no user LED of its own). The state is
// kept next to the matrix-keyboard code in ijb.cpp, which
// composes it with the SYM modifier indication: while SYM
// is held or latched the modifier display wins, and the LED
// command's state reappears when the modifier display
// clears. IJB_btn() is genuinely implemented
// from the USB keyboard state like the Pico port (cursor keys
// / space / X, and keycode checks).
#ifndef __IO_H__
#define __IO_H__

void io_init() {
	// Nothing to initialize: the Grove mode switch and the
	// PbHub are set up lazily (grove.h), the 5 V output is
	// enabled on the kernel side at boot.
}

// LED command (stage 7): on != 0 lights the SYM key LED.
// The composition with the SYM modifier indication lives in
// ijb.cpp, next to the modifier state it shares the LED with.
void ijb_led_command_set(int on);

S_INLINE void IJB_led(int on) {
	ijb_led_command_set(on);
}

// EXT ports 13-16 conflict with the external LCD (stage
// 24). The check runs before any output is touched, so a
// conflicting command changes nothing at all - not even
// the PbHub side of a bitmap OUT.
static int io_ext_conflict() {
	return plat_display_target() == 2;
}

void IJB_out(int port, int st) {
	if (port == 0) {
		// Bitmap form: bits 0-11 drive the PbHub,
		// bits 12-15 the EXT ports. A bitmap that
		// leaves the EXT bits at 0 does not touch
		// the EXT pins, so it stays legal (and
		// PbHub-only) while the LCD is selected.
		if ((st & 0xF000) != 0 && io_ext_conflict()) {
			command_error(ERR_ILLEGAL_ARGUMENT);
			return;
		}
		pbhub_out(0, st);
		if (!io_ext_conflict() && !plat_ext_io_out_all(st)) {
			command_error(ERR_ILLEGAL_ARGUMENT);
		}
	} else if (13 <= port && port <= 16) {
		if (io_ext_conflict() || !plat_ext_io_out(port, st)) {
			command_error(ERR_ILLEGAL_ARGUMENT);
		}
	} else {
		pbhub_out(port, st);
	}
}

int IJB_in() {
	// PbHub bits 0-11 plus EXT bits 12-15 (0 while the
	// external LCD is selected; never an error).
	return pbhub_in() | plat_ext_io_in();
}

S_INLINE int IJB_ana(int n) {
	// No ADC on the EXT pins: ANA(13-16) is an error,
	// whether or not the LCD is selected. ANA(1-6) is
	// the PbHub channel ADC as before.
	if (13 <= n && n <= 16) {
		command_error(ERR_ILLEGAL_ARGUMENT);
		return 0;
	}
	return pbhub_ana(n);
}

void IJB_pwm(int port, int plen, int len) {
	// No PWM on the EXT pins either (none of the four
	// GPIOs carries a hardware PWM channel here).
	if (13 <= port && port <= 16) {
		command_error(ERR_ILLEGAL_ARGUMENT);
		return;
	}
	pbhub_pwm(port, plen, len);
}

S_INLINE void IJB_clo() {
	pbhub_clo();
	plat_ext_io_reset();
}

// Same semantics as the Pico port, reading prev_report (the last
// USB keyboard report) instead of GPIO for n == 0 there is no
// physical button on this stage, so it returns 0.
int IJB_btn(int n) {
	if (n < 0) {
		int res = 0;
		for (uint8 i = 0; i < 6; i++) {
			uint8 keycode = prev_report.keycode[i];
			uint8 ascii = keycode < 128 ? keycode2ascii[keycode][0] : 0;
			switch (ascii) {
			case 28:	// LEFT
				res |= 1 << 0;
				break;
			case 29:	// RIGHT
				res |= 1 << 1;
				break;
			case 30:	// UP
				res |= 1 << 2;
				break;
			case 31:	// DOWN
				res |= 1 << 3;
				break;
			case ' ':
				res |= 1 << 4;
				break;
			case 'x':
				res |= 1 << 5;
				break;
			}
		}
		return res;
	} else if (n == 0) {
		return 0;	// no BTN button in stage 1
	} else {
		for (uint8 i = 0; i < 6; i++) {
			uint8 keycode = prev_report.keycode[i];
			if (0 < keycode && keycode < 128) {
				if (n == keycode2ascii[keycode][0] || n == keycode2ascii[keycode][1]) {
					return 1;
				}
			}
		}
		return 0;
	}
}

#endif
