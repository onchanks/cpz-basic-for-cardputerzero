// talk.cpp - Stage 31: TALK command (speech synthesis).
//
// Engine: Koyori-TTS Nano (yossy), voice model
// Tsukuyomi-chan (non-official, (c) Rei Yumesaki), bundled
// under koyori/ with its license documents. The command
// surface follows TalkJam (tomos2027, MIT), which added
// TALK to IJM5Stack: TALK "KONNICHIWA" (romaji), half-width
// kana, bare TALK repeats the last utterance, TALK 1-7
// plays a built-in example, TALK 0 shows the voice terms
// (on screen here; TalkJam prints them to USB serial).
// Speech blocks BASIC until finished; ESC aborts (and, as
// with any ESC during a program, also stops the program).
//
// Audio path: the engine renders 24 kHz mono PCM into the
// ring in sound.h; snd_fill_pcm() upsamples to 48 kHz and
// mixes over the synth voice at the MML V master volume.
// Synthesis runs synchronously in the command, so the sink
// waits for ring room while pumping ijb_service() (which
// feeds the I2S queue and polls keys). Existing PLAY/BEEP
// tone is silenced at the start, as in TalkJam.
//
// Credit/terms: personal use and embedding need no credit
// on generated audio; publishing audio/video that contains
// the voice does. Redistribution of the software/model
// (including free) requires the terms and rights notices
// where users will see them - README and TALK 0 here, plus
// the bundled koyori/ license documents.

// Separate translation unit: the BASIC core TU (ijb.cpp)
// silences printf with a macro and pulls in headers that
// conflict with the C++ standard library, so the engine
// lives here and talks to ijb.cpp through the small bridge
// below (PCM ring in sound.h, ESC poll, screen output).
#include <cstring>
#include <cstdio>
extern "C" {
unsigned talk_ring_free(void);
unsigned talk_ring_level(void);
void talk_ring_push(short s);
void talk_ring_clear(void);
int talk_stop_execute(void);	// pumps service, 1 = ESC
void talk_screen_puts(const char* s);
void talk_silence_tone(void);	// stop PLAY/BEEP tone
}
#include "koyori/src/koyori.h"
#include "koyori/src/KoyoriVoice.h"
#include "koyori/talk_text.h"

namespace {

// Static storage only: Voice carries an ~8 KB feature
// buffer plus strings; nothing speech-sized goes on the
// stack (stage 25 lesson).
koyori::Voice talk_voice;
bool talk_abort;
int talk_last_kind;	// 0 none, 1 text, 2 example
int talk_last_example;
char talk_last_raw[talkjam::kMaxTextBytes + 1];

// Sink: push engine PCM into the sound ring, waiting for
// room (and watching ESC) while the I2S queue drains.
bool talk_sink(const int16_t* samples, int count) {
	for (int i = 0; i < count; i++) {
		while (talk_ring_free() == 0) {
			if (talk_stop_execute()) {
				talk_abort = true;
				return false;
			}
		}
		talk_ring_push(samples[i]);
		if ((i & 255) == 255 && talk_stop_execute()) {
			talk_abort = true;
			return false;
		}
	}
	return !talk_abort;
}

bool talk_silence(int samples) {
	for (int i = 0; i < samples; i++) {
		while (talk_ring_free() == 0) {
			if (talk_stop_execute()) {
				talk_abort = true;
				return false;
			}
		}
		talk_ring_push(0);
	}
	return !talk_abort;
}

// Wait until the ring has fully played out.
bool talk_drain() {
	while (talk_ring_level() > 0) {
		if (talk_stop_execute()) {
			talk_abort = true;
			talk_ring_clear();
			return false;
		}
	}
	return !talk_abort;
}

void talk_begin() {
	talk_abort = false;
	talk_silence_tone();
	talk_ring_clear();
}

bool talk_speak_text(const char* raw, bool remember) {
	if (strlen(raw) > (size_t)talkjam::kMaxTextBytes) {
		talk_screen_puts("TALK ERR: text exceeds 1024 bytes\n");
		return false;
	}
	std::string kat, err;
	if (!talkjam::convert(std::string(raw), kat, err)) {
		talk_screen_puts("TALK ERR: ");
		talk_screen_puts(err.c_str());
		talk_screen_puts("\n");
		return false;
	}
	std::vector<std::string> chunks;
	talkjam::split_chunks(kat, chunks);
	if (chunks.empty()) {
		talk_screen_puts("TALK ERR: empty text\n");
		return false;
	}
	talk_begin();
	bool ok = false;
	for (size_t ci = 0; ci < chunks.size() && !talk_abort; ci++) {
		if (!talk_voice.prepare(chunks[ci])) {
			talk_screen_puts("TALK ERR: ");
			talk_screen_puts(talk_voice.error().c_str());
			talk_screen_puts("\n");
			break;
		}
		if (talk_voice.phoneCount() <= 0)
			continue;
		if (!talk_voice.play(talk_sink))
			break;
		ok = true;
		if (ci + 1 < chunks.size() && !talk_silence(koyori::sampleRate / 10)) {
			ok = false;
			break;
		}
	}
	if (ok && !talk_drain())
		ok = false;
	if (talk_abort) {
		talk_ring_clear();
		ok = false;
	}
	if (ok && remember) {
		strncpy(talk_last_raw, raw, talkjam::kMaxTextBytes);
		talk_last_raw[talkjam::kMaxTextBytes] = 0;
		talk_last_kind = 1;
	}
	return ok;
}

bool talk_speak_example(int example, bool remember) {
	if (example < 1 || example > koyori::exampleCount)
		return false;
	talk_begin();
	bool ok = koyori::render(koyori::example(example - 1), talk_sink);
	if (ok && !talk_drain())
		ok = false;
	if (talk_abort) {
		talk_ring_clear();
		ok = false;
	}
	if (ok && remember) {
		talk_last_example = example;
		talk_last_kind = 2;
	}
	return ok;
}

void talk_print_terms() {
	// ASCII summary for the 32-column screen; the full
	// terms are in README and koyori/NOTICE.md.
	talk_screen_puts(
		"Voice: Koyori-TTS Nano / yossy\n"
		"(Tsukuyomi-chan, non-official)\n"
		"Personal use: no credit needed.\n"
		"Publishing audio/video with\n"
		"this voice: credit required.\n"
		"Prohibited: attacking people,\n"
		"political/religious advocacy,\n"
		"redistributing the voice as\n"
		"material for others to reuse.\n"
		"Full terms: koyori/NOTICE.md\n");
}

} // namespace

// BASIC side entry (declared in basic.h). text != NULL:
// speak it. text == NULL: example 0 = terms, -1 = repeat
// last, 1-7 = built-in example.
extern "C" void IJB_talk(const char* text, int example) {
	if (text) {
		talk_speak_text(text, true);
	} else if (example == 0) {
		talk_print_terms();
	} else if (example == -1) {
		if (talk_last_kind == 1)
			talk_speak_text(talk_last_raw, false);
		else if (talk_last_kind == 2)
			talk_speak_example(talk_last_example, false);
		else
			talk_screen_puts("TALK ERR: no previous speech\n");
	} else if (example >= 1 && example <= koyori::exampleCount) {
		talk_speak_example(example, true);
	} else {
		talk_screen_puts("TALK ERR: example 1-7\n");
	}
}


// ----------------------------------------------------------------
// Minimal libc stubs for libstdc++/engine references that
// Circle does not provide. Only what the link actually
// needs; ctype helpers are real (reading.cpp uses them),
// the rest serve libstdc++ error paths that should never
// run (allocation failure / terminate) - abort() halts.
extern "C" {
int isalpha(int c) { return (c >= 'A' && c <= 'Z') || (c >= 'a' && c <= 'z'); }
int tolower(int c) { return (c >= 'A' && c <= 'Z') ? c + 32 : c; }
int toupper(int c) { return (c >= 'a' && c <= 'z') ? c - 32 : c; }
void* memchr(const void* s, int c, size_t n) {
	const unsigned char* p = (const unsigned char*)s;
	for (size_t i = 0; i < n; i++)
		if (p[i] == (unsigned char)c)
			return (void*)(p + i);
	return 0;
}
void abort(void) { for (;;) { } }
char* getenv(const char*) { return 0; }
int sprintf(char* buf, const char*, ...) { buf[0] = 0; return 0; }
size_t fwrite(const void*, size_t, size_t n, FILE*) { return n; }
int fputs(const char*, FILE*) { return 0; }
int fputc(int c, FILE*) { return c; }
// newlib reentrancy pointer referenced by libstdc++
// terminate paths; never dereferenced in practice.
struct _reent* _impure_ptr;
}
