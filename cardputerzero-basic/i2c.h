// i2c.h - I2C platform layer for CardputerZero (BASIC commands).
// Stage 5: I2CR()/I2CW() talk to the Grove connector's I2C1
// bus (the mode switch is flipped to I2C automatically, see
// grove.h). The bus is shared with the internal devices
// (M5IOE1 0x4F, TCA8418 0x34, ES8389 0x10, BMI270 0x68,
// RTC 0x32), so user devices must not reuse those addresses.
// The transfer shape mirrors the Pico port: write the first
// buffer, then write or read the second buffer as separate
// transactions. The M5IOE1 READY write at boot is separate and
// lives in kernel.cpp.
#ifndef __I2C_H__
#define __I2C_H__

#define I2C_DEFAULT_BPS 400000

static int i2c_baudrate = I2C_DEFAULT_BPS;

/* Initialize I2C module  0:ok 1:_g.err */
int i2c0_init() {
	return 0;
}

// 0:success 1:io error 2:parm error
// writemode follows the core's naming: 1 = I2CR (read),
// 0 = I2CW (write). param[] is (address, addr1, len1, addr2,
// len2) with addr1/addr2 in BASIC virtual addresses.
S_INLINE int IJB_i2c(uint8 writemode, uint16* param) {
	int addr = param[0];
	uint8* src1 = (uint8*)((char*)ram + (param[1] - OFFSET_RAMROM));
	int len1 = param[2];
	uint8* src2 = (uint8*)((char*)ram + (param[3] - OFFSET_RAMROM));
	int len2 = param[4];
	if (addr < 0 || addr > 0x7F
	    || len1 < 0 || len1 > 1024 || len2 < 0 || len2 > 1024) {
		return 2;	// parm error
	}

	grove_use_i2c();

	if (len1 > 0 && plat_i2c_write(addr, src1, len1) != len1) {
		return 1;	// io error
	}
	if (writemode) {
		if (len2 > 0 && plat_i2c_read(addr, src2, len2) != len2) {
			return 1;
		}
	} else {
		if (len2 > 0 && plat_i2c_write(addr, src2, len2) != len2) {
			return 1;
		}
	}
	return 0;
}

void i2c0_bps(int n) {
	if (n <= 0) {
		// BPS without an I2C argument passes 0; keep the
		// current rate instead of programming a 0 Hz clock.
		return;
	}
	i2c_baudrate = n * 1000;
	plat_i2c_set_clock((unsigned)i2c_baudrate);
}

#endif
