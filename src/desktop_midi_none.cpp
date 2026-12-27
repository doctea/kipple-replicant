// usbMIDI where there are no MIDI ports yet (Linux, macOS, the browser): sends go nowhere,
// nothing comes in, and there are no ports to list or open. Windows: desktop_midi_winmm.cpp.
#if !defined(_WIN32)

#include <cstdio>
#include <string>
#include <vector>

#include "desktop_midi.h"
#include "desktop_midi_ports.h"

void usb_midi_class::send(uint8_t, uint8_t, uint8_t, uint8_t, uint8_t) {}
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
