// grove.h - Grove connector mode management and the M5Stack
// PbHub backend for the hardware commands (stage 5).
//
// The Grove connector's two signal pins carry either the
// PL011 UART0 (power-on default) or I2C1, selected by CM0
// GPIO4 (GROVE_FUNC_SW); the two are exclusive. The mode is
// switched automatically by whichever side is used first:
// I2C commands and all PbHub commands select I2C, UART output
// selects UART. The 5 V output is enabled once at boot on the
// kernel side and stays on.
//
// PbHub (I2C 0x61) expands the connector to 6 channels of
// HY2.0-4P with two signals (IO0/IO1) each. BASIC port numbers
// 1-12 map to them as port = channel * 2 + IO + 1 (CH0 IO0 = 1,
// CH0 IO1 = 2, ..., CH5 IO1 = 12). Register map (official
// protocol, docs.m5stack.com/en/protocol/U041/I2C): channel
// bases 0x40, 0x50, 0x60, 0x70, 0x80, 0xA0 plus offsets
// +0x00/+0x01 digital out, +0x02/+0x03 PWM out (duty 0-255),
// +0x04/+0x05 digital in, +0x06 ADC (IO0 only, 2 bytes LE),
// +0x08 RGB LED count, +0x09 one LED color, +0x0A multi LED
// color, +0x0B brightness.
//
// Version handling: v1.0 (U041, MEGA328) has a 10-bit ADC,
// v1.1 (U041-B, STM32F030) a 12-bit ADC and a firmware
// version register at 0xFE. Detection reads 0xFE twice; a
// stable plausible value means v1.1, otherwise a successful
// plain register read means a v1.0 unit. ANA() always returns
// the BASIC-conventional 0-1023 (v1.1 values are >>2).
// All PbHub access fails soft: with no unit connected the
// I2C calls simply error out and inputs read as 0.
#ifndef __GROVE_H__
#define __GROVE_H__

// ---- mode management ----

static int grove_mode_i2c = 0;	// 0 = UART (boot default)

static void grove_use_i2c(void) {
	if (!grove_mode_i2c) {
		plat_grove_set_mode(1);
		grove_mode_i2c = 1;
	}
}

static void grove_use_uart(void) {
	if (grove_mode_i2c) {
		plat_grove_set_mode(0);
		grove_mode_i2c = 0;
	}
}

static int grove_is_i2c(void) {
	return grove_mode_i2c;
}

// ---- PbHub ----

#define PBHUB_ADDR 0x61

static const uint8 pbhub_ch_base[6] = { 0x40, 0x50, 0x60, 0x70, 0x80, 0xA0 };

// -1 = not probed yet, 1 = v1.0 (10-bit ADC), 2 = v1.1 (12-bit ADC)
static int pbhub_version = -1;

static int pbhub_write_reg(uint8 reg, const uint8* data, int len) {
	uint8 buf[9];
	if (len < 0 || len > 8)
		return -1;
	buf[0] = reg;
	for (int i = 0; i < len; i++)
		buf[i + 1] = data[i];
	return plat_i2c_write(PBHUB_ADDR, buf, (unsigned)(len + 1)) == len + 1
		? 0 : -1;
}

static int pbhub_read_reg(uint8 reg, uint8* data, int len) {
	return plat_i2c_write_read(PBHUB_ADDR, &reg, 1, data,
				   (unsigned)len);
}

// 1 when a PbHub answers on the Grove I2C bus. The version is
// probed once and cached; absence is re-probed on every call,
// so a unit plugged in later still gets picked up.
static int pbhub_present(void) {
	// Every PbHub command must re-select I2C mode first:
	// any PRINT in between flips the Grove pins back to
	// UART (uart_putc, DEFAULT_UARTMODE_TXD), and a cached
	// version must not skip the switch (stage28 fix; on
	// hardware the first command worked and every later
	// one silently went out on UART pins).
	grove_use_i2c();
	if (pbhub_version > 0)
		return 1;

	// v1.1 firmware version register (0xFE). A v1.0 unit has
	// no such register; only trust the value when two reads
	// agree on a plausible version byte.
	uint8 v1 = 0, v2 = 0;
	if (pbhub_read_reg(0xFE, &v1, 1) == 0
	    && pbhub_read_reg(0xFE, &v2, 1) == 0
	    && v1 == v2 && v1 >= 1 && v1 <= 0x7F) {
		pbhub_version = 2;
		return 1;
	}

	// Fall back to any plain register read (CH0 IO0 input).
	uint8 dummy;
	if (pbhub_read_reg(pbhub_ch_base[0] + 0x04, &dummy, 1) == 0) {
		pbhub_version = 1;
		return 1;
	}
	return 0;
}

// Port 1-12 -> (channel 0-5, io 0-1). Callers range-check.
static void pbhub_port_split(int port, int* ch, int* io) {
	*ch = (port - 1) / 2;
	*io = (port - 1) % 2;
}

static void pbhub_out_port(int port, int st) {
	int ch, io;
	pbhub_port_split(port, &ch, &io);
	uint8 v = st ? 1 : 0;
	pbhub_write_reg(pbhub_ch_base[ch] + (io ? 0x01 : 0x00), &v, 1);
}

// OUT (bitmap form): bit (port-1) of bits drives port 1-12.
static void pbhub_out_all(int bits) {
	if (!pbhub_present())
		return;
	for (int port = 1; port <= 12; port++)
		pbhub_out_port(port, (bits >> (port - 1)) & 1);
}

static void pbhub_out(int port, int st) {
	if (!pbhub_present())
		return;
	if (port == 0) {
		pbhub_out_all(st);
	} else if (1 <= port && port <= 12) {
		pbhub_out_port(port, st);
	}
}

// IN(): bitmap of all 12 digital inputs, bit (port-1) = port.
static int pbhub_in(void) {
	if (!pbhub_present())
		return 0;
	int res = 0;
	for (int ch = 0; ch < 6; ch++) {
		for (int io = 0; io < 2; io++) {
			uint8 v = 0;
			if (pbhub_read_reg(pbhub_ch_base[ch]
					   + (io ? 0x05 : 0x04), &v, 1) == 0
			    && v) {
				res |= 1 << (ch * 2 + io);
			}
		}
	}
	return res;
}

// ANA(n): ADC of channel n (1-6), IO0 only, scaled to 0-1023.
static int pbhub_ana(int n) {
	if (n < 1 || n > 6 || !pbhub_present())
		return 0;
	uint8 buf[2] = { 0, 0 };
	if (pbhub_read_reg(pbhub_ch_base[n - 1] + 0x06, buf, 2) != 0)
		return 0;
	int v = buf[0] | (buf[1] << 8);
	if (pbhub_version == 2)
		v >>= 2;	// 12-bit -> 10-bit range
	if (v > 1023)
		v = 1023;
	return v;
}

// PWM: official form is PWM port, pulse width, period (both
// in 0.01 ms units; a negative period selects a finer unit on
// the original, which does not change the ratio). The PbHub
// output is fixed-frequency, so only the duty ratio is used:
// duty = plen / len * 255, clamped to 0-255. When the period
// is omitted the core passes len = 0; the default period is
// then 2000 (20 ms), matching IchigoJam-P, where plen alone
// (0-2000) is the duty. (stage23: plen/len were swapped
// before, duty = len / plen.)
static void pbhub_pwm(int port, int plen, int len) {
	if (port < 1 || port > 12 || !pbhub_present())
		return;
	int period = len < 0 ? -len : len;
	if (period == 0)
		period = 2000;
	int duty = 0;
	if (plen > 0) {
		duty = (int)((long)plen * 255 / period);
		if (duty > 255)
			duty = 255;
	}
	int ch, io;
	pbhub_port_split(port, &ch, &io);
	uint8 v = (uint8)duty;
	pbhub_write_reg(pbhub_ch_base[ch] + (io ? 0x03 : 0x02), &v, 1);
}

// CLO: all digital outputs and PWM duties back to 0. The RGB
// LED channels are left alone (no core equivalent of a
// per-channel LED clear in CLO's original meaning here).
static void pbhub_clo(void) {
	if (!pbhub_present())
		return;
	uint8 zero = 0;
	for (int ch = 0; ch < 6; ch++) {
		for (int ofs = 0x00; ofs <= 0x03; ofs++)
			pbhub_write_reg(pbhub_ch_base[ch] + ofs, &zero, 1);
	}
}

// Busy-wait on the platform microsecond clock. Only used
// for the short PbHub RGB pacing below; BASIC's WAIT (1/60 s
// units) is far too coarse for it.
static void pbhub_delay_us(unsigned us) {
	unsigned long t0 = plat_time_us();
	while (plat_time_us() - t0 < us)
		;
}

// WS.LED: drives the strip on PbHub channel CH0. The core's
// color source is the BASIC array, three elements per LED in
// wire order (G, R, B), exactly as the Pico port sends them;
// the PbHub register wants (index, R, G, B), so the order is
// swapped back here. Brightness is left at the unit's
// power-on default.
//
// The array holds 102 elements = 34 LEDs of color data, but
// the PbHub v1.1 drives up to 74 LEDs, so the total count
// (nled * repeat, the core's repeat argument) may reach 74;
// colors beyond the 34 in the array wrap around to the start
// of the array. That makes e.g. a 37-LED NeoHEX fully
// lightable from a uniform 34-LED fill (WS.LED 37), or from
// one color repeated (WS.LED 1,37).
//
// Pacing (stage27, hardware-diagnosed 2026-12-18): each
// single-LED register write makes the PbHub regenerate the
// whole WS2812 waveform (about 30 us per LED plus reset),
// and writes issued back-to-back during that time fail and
// leave the unit unresponsive for a while, which also broke
// subsequent input reads. So every write is followed by a
// wait of total * 50 us + 2 ms (generous over the waveform
// time), failures are retried up to 5 times instead of
// aborting the whole strip, and a final wait after the last
// write lets the unit settle before the next command. The
// official tutorial also drops the I2C clock to 100 kHz for
// RGB, but bulk writes and paced writes both worked at
// 400 kHz on hardware, so the clock is left alone.
static void pbhub_ws_out(int nled, int repeat) {
	if (nled <= 0 || repeat <= 0 || !pbhub_present())
		return;
	int data_leds = nled > 34 ? 34 : nled;
	int total;
	if (nled > 74 || repeat > 74)
		total = 74;
	else {
		total = nled * repeat;
		if (total > 74)
			total = 74;
	}
	unsigned wait_us = (unsigned)total * 50 + 2000;
	uint8 base = pbhub_ch_base[0];
	uint8 cnt[2] = { (uint8)(total & 0xFF),
			 (uint8)((total >> 8) & 0xFF) };
	int ok = 0;
	for (int attempt = 0; attempt < 5 && !ok; attempt++) {
		ok = pbhub_write_reg(base + 0x08, cnt, 2) == 0;
		pbhub_delay_us(wait_us);
	}
	if (!ok)
		return;
	for (int i = 0; i < total; i++) {
		int src = (i % data_leds) * 3;
		int g = var[src];
		int r = var[src + 1];
		int b = var[src + 2];
		uint8 data[5];
		data[0] = (uint8)(i & 0xFF);
		data[1] = (uint8)((i >> 8) & 0xFF);
		data[2] = (uint8)(r < 0 ? 0 : r > 255 ? 255 : r);
		data[3] = (uint8)(g < 0 ? 0 : g > 255 ? 255 : g);
		data[4] = (uint8)(b < 0 ? 0 : b > 255 ? 255 : b);
		for (int attempt = 0; attempt < 5; attempt++) {
			int done = pbhub_write_reg(base + 0x09, data, 5) == 0;
			pbhub_delay_us(wait_us);
			if (done)
				break;
		}
	}
}

#endif
