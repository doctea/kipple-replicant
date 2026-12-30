// usbMIDI where there are no MIDI ports yet (Linux, macOS, the browser): sends go to the host's
// desktop_midi_send() (the browser page plays them; the desktop program ignores them), nothing
// comes in, and there are no ports to list or open. Windows: desktop_midi_winmm.cpp.
#if !defined(_WIN32)

#include <cstdio>
#include <string>
#include <vector>

#include "desktop_host.h"
#include "desktop_midi.h"
#include "desktop_midi_ports.h"

// The cable is dropped: the host has one MIDI out.
void usb_midi_class::send(uint8_t type, uint8_t data1, uint8_t data2, uint8_t channel, uint8_t cable) {
	// channel messages carry the channel (1-16) in the status byte; system messages don't
	uint8_t status = type;
	if (type < SystemExclusive) {
		uint8_t channel_bits = 0;
		if (channel > 0)
			channel_bits = (channel - 1) & 0x0F;
		status = (type & 0xF0) | channel_bits;
	}
	desktop_midi_send(
		status,
		data1 & 0x7F,
		data2 & 0x7F
	);
}
void usb_midi_class::sendSysEx(uint32_t, const uint8_t *, bool, uint8_t) {}
bool usb_midi_class::read(uint8_t) {
	return false;
}

std::vector<std::string> desktop_midi_list_inputs() {
	return {};
}
std::vector<std::string> desktop_midi_list_outputs() {
	return {};
}
bool desktop_midi_open_input(const std::string &) {
	return false;
}
bool desktop_midi_open_output(const std::string &) {
	return false;
}
static const std::string no_port;
const std::string &desktop_midi_input_name() {
	return no_port;
}
const std::string &desktop_midi_output_name() {
	return no_port;
}
void desktop_midi_load_config(bool, bool) {}
void desktop_midi_save_config() {}
void desktop_midi_print_ports() {
	printf("No MIDI ports here yet (Windows only for now).\n");
}
void desktop_midi_close_all() {}

#endif
