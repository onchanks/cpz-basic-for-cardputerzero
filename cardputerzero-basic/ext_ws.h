// ext_ws.h - WS2812 LED extension for CardputerZero.
// Stage 5: WS.LED drives a WS2812 strip through the PbHub's
// RGB LED registers (channel CH0), which generate the
// timing-critical waveform on the unit's own MCU; see
// pbhub_ws_out() in grove.h for the color conversion. With
// no PbHub connected the command does nothing.
#ifndef __EXT_WS_H__
#define __EXT_WS_H__

S_INLINE void ws_out(int port, int nled, int repeat) {
	(void)port;	// the core always passes 1; CH0 is implied
	pbhub_ws_out(nled, repeat);
}

#endif
