// The program: runs the firmware's setup() once, then loop() over and over, as the Arduino
// core does. Define KIPPLE_REPLICANT_NO_MAIN to write your own main() instead (the browser build
// does; so does a firmware that needs more each loop, such as calling uClock.run()).
//
//   program [seconds] [actions] [options]
//
//   seconds              stop after this long (default: run until stopped)
//   actions              a list of inputs, one every 300 ms from half a second in, eg "f f b k1=512"
//   --port N             Serial over TCP on localhost:N, for the remote viewer and console
//                        (default 0: stdout only, or KIPPLE_REPLICANT_DEFAULT_PORT)
//   --sd DIR             the folder that stands in for the SD card (default sd_card)
//   --midi-in NAME       Windows MIDI port for usbMIDI input (else the saved choice)
//   --midi-out NAME      the same for output
//   --list-midi          print the MIDI ports and stop
//
// With a screen, a picture is saved after each action (step_01.ppm...) and at the end (screen.ppm).
//
// The actions are the remote viewer's letters, plus a few for the host's controls:
//   f / d      turn the encoder one click right / left
//   b          push the encoder
//   a          Back (A: hold it, for QuickJump)
//   n          Select
//   pot=N      set the pot (PIN_POT) to N, 0..1023
//   kN=V       turn knob N (from 1) to V, 0..1023
//   xN         run action N (from 1)
//   save/load  save or load the firmware's patch
// The pins are set with PIN_BUTTON_A/B/C and PIN_POT (defaults 4, 5, 6 and 26).
#if !defined(KIPPLE_REPLICANT_NO_MAIN)

#include <Arduino.h>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <sstream>
#include <string>
#include <vector>

#include "ILI9341_t3n.h"
#include "desktop_host.h"
#include "desktop_midi_ports.h"
#include "desktop_sd.h"
#include "desktop_serial.h"

#ifndef KIPPLE_REPLICANT_DEFAULT_PORT
	#define KIPPLE_REPLICANT_DEFAULT_PORT 0
#endif
#ifndef ENCODER_STEP_DIVISOR
	#define ENCODER_STEP_DIVISOR 4
#endif
#ifndef PIN_BUTTON_A
	#define PIN_BUTTON_A 4
#endif
#ifndef PIN_BUTTON_B
	#define PIN_BUTTON_B 5
#endif
#ifndef PIN_BUTTON_C
	#define PIN_BUTTON_C 6
#endif
#ifndef PIN_POT
	#define PIN_POT 26
#endif

void setup();
void loop();
void desktop_install_crash_handler();     // desktop_crash.cpp

// This program prints MIDI rather than playing it, in real time: the browser has its own.
void desktop_midi_send(uint8_t, uint8_t, uint8_t) {}
uint32_t desktop_lookahead_us() { return 0; }

static void loop_once() {
	desktop_serial_poll();
	loop();
}

// Run loop() for this many milliseconds.
static void run_for(uint32_t milliseconds) {
	const uint32_t start = millis();
	while (millis() - start < milliseconds)
		loop_once();
}

static void press(uint8_t pin, uint32_t milliseconds = 80) {
	desktop_set_pin(pin, LOW);
	run_for(milliseconds);
	desktop_set_pin(pin, HIGH);
}

// Returns false if the action wasn't recognised.
static bool do_action(const std::string &action) {
	if (action == "f") {
		desktop_encoder_position() += ENCODER_STEP_DIVISOR;
		return true;
	}
	if (action == "d") {
		desktop_encoder_position() -= ENCODER_STEP_DIVISOR;
		return true;
	}
	if (action == "b") {
		press(PIN_BUTTON_A);
		return true;
	}
	if (action == "a") {
		press(PIN_BUTTON_B);
		return true;
	}
	if (action == "A") {
		press(PIN_BUTTON_B, 700);
		return true;
	}
	if (action == "n") {
		press(PIN_BUTTON_C);
		return true;
	}
	if (action.rfind("pot=", 0) == 0) {
		desktop_set_analog(PIN_POT, atoi(action.c_str() + 4));
		return true;
	}
	if (action == "save")
		return desktop_patch_save();
	if (action == "load")
		return desktop_patch_load();
	if (
		action[0] == 'x'
		&& action.size() > 1
	) {
		const int index = atoi(action.c_str() + 1) - 1;
		desktop_run_action(index);
		return index >= 0 && index < desktop_action_count();
	}
	const size_t equals = action.find('=');
	if (
		action[0] == 'k'
		&& equals != std::string::npos
	) {
		const int knob = atoi(action.c_str() + 1) - 1;
		desktop_turn_knob(knob, atoi(action.c_str() + equals + 1) / 1023.0f);
		return knob >= 0 && knob < desktop_knob_count();
	}
	return false;
}

int main(int argc, char **argv) {
	float seconds = 0.0f;      // 0: until stopped
	std::vector<std::string> actions;
	uint16_t port = KIPPLE_REPLICANT_DEFAULT_PORT;
	const char *sd_folder = "sd_card";
	const char *midi_in = nullptr;
	const char *midi_out = nullptr;

	int positional = 0;
	for (int i = 1; i < argc; i++) {
		const bool has_value = i + 1 < argc;
		if (
			strcmp(argv[i], "--port") == 0
			&& has_value
		)
			port = (uint16_t)atoi(argv[++i]);
		else if (
			strcmp(argv[i], "--sd") == 0
			&& has_value
		)
			sd_folder = argv[++i];
		else if (
			strcmp(argv[i], "--midi-in") == 0
			&& has_value
		)
			midi_in = argv[++i];
		else if (
			strcmp(argv[i], "--midi-out") == 0
			&& has_value
		)
			midi_out = argv[++i];
		else if (strcmp(argv[i], "--list-midi") == 0) {
			desktop_midi_print_ports();
			return 0;
		}
		else if (strncmp(argv[i], "--", 2) == 0)
			fprintf(stderr, "[desktop] ignoring unknown option %s\n", argv[i]);
		else if (positional == 0) {
			seconds = (float)atof(argv[i]);
			positional++;
		}
		else {
			std::istringstream words(argv[i]);
			std::string word;
			while (words >> word)
				actions.push_back(word);
		}
	}

	setvbuf(stdout, nullptr, _IONBF, 0);     // no buffering surprises when piping the log
	desktop_install_crash_handler();
	desktop_sd_set_root(sd_folder);
	// ports from the command line win; the rest come from the saved choice
	if (midi_in)
		desktop_midi_open_input(midi_in);
	if (midi_out)
		desktop_midi_open_output(midi_out);
	desktop_midi_load_config(midi_in != nullptr, midi_out != nullptr);
	if (!desktop_serial_begin(port))
		return 1;

	const uint32_t start = millis();
	setup();
	run_for(500);
	int step = 0;
	for (const std::string &action : actions) {
		step++;
		if (!do_action(action))
			fprintf(stderr, "[desktop] unknown action '%s'\n", action.c_str());
		run_for(300);
		char name[32];
		snprintf(name, sizeof(name), "step_%02d.ppm", step);
		desktop_save_screen(name);     // does nothing without a screen
	}

	if (seconds <= 0.0f) {
		for (;;)
			loop_once();
	}
	const uint32_t total = (uint32_t)(seconds * 1000.0f);
	const uint32_t elapsed = millis() - start;
	if (elapsed < total)
		run_for(total - elapsed);
	desktop_save_screen("screen.ppm");
	fflush(stdout);
	return 0;
}

#endif
