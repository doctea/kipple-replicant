// Desktop sim: USBHost_t36, with USB MIDI devices the host can plug in.
//
// Each MIDIDevice is a slot, numbered in the order they're made (a project's midi01, midi02...).
// Nothing is plugged in at first. The host (eg the browser page, with a Web MIDI port) plugs a
// device into a slot with desktop_usb_plug(): the slot then reports that vendor and product ID,
// read() gives the messages the host feeds it, and what the project sends goes to the host's
// send callback. So the project's behaviour for that device (an APC40, say) works as on the
// Teensy. Hubs, keyboards and the USB host's diagnostics aren't there.
#pragma once

#include <Arduino.h>

#include <deque>
#include <vector>

#include "desktop_midi.h"

class USBHost {
	public:
	void begin() {}
	void Task() {}
	// the free pools, all plenty
	static void countFree(uint32_t &devices, uint32_t &pipes, uint32_t &transfers, uint32_t &strings) {
		devices = 32;
		pipes = 64;
		transfers = 64;
		strings = 32;
	}
	static bool hadSystemError() { return false; }
	static void clearDiagnosticInfo() {}
};

class USBDriver {
	public:
	virtual ~USBDriver() {}
	uint16_t idVendor() { return vendor_id; }
	uint16_t idProduct() { return product_id; }
	const uint8_t *manufacturer() { return (const uint8_t*)""; }
	const uint8_t *product() { return (const uint8_t*)product_name; }
	const uint8_t *serialNumber() { return (const uint8_t*)""; }
	operator bool() { return vendor_id != 0 || product_id != 0; }

	protected:
	uint16_t vendor_id = 0;
	uint16_t product_id = 0;
	char product_name[48] = "";
};

class MIDIDeviceBase : public DesktopMIDIPort, public USBDriver {
	public:
	using DesktopMIDIPort::read;
	using DesktopMIDIPort::send;

	// the Teensy fork's transmit queues: nothing queues here
	bool beginTransmitQueues() { return true; }
	bool hasTransmitQueueStorage() const { return true; }
	uint32_t getTransmitPendingCount() const { return 0; }
	uint32_t getRealtimeTransmitPendingCount() const { return 0; }
	uint32_t getTransmitDropCount() const { return 0; }
	uint32_t getRealtimeTransmitDropCount() const { return 0; }
	uint32_t getTransmitErrorCount() const { return 0; }
};

class MIDIDevice : public MIDIDeviceBase {
	public:
	MIDIDevice(USBHost &);

	bool read(uint8_t channel = 0) override;
	void send(uint8_t type, uint8_t data1, uint8_t data2, uint8_t channel, uint8_t cable = 0) override;
	void sendSysEx(uint32_t length, const uint8_t *data, bool has_term = false, uint8_t cable = 0) override;

	// the host's side: desktop_usb_plug() and the rest
	int slot = -1;
	void plug(uint16_t vendor, uint16_t product, const char *name);
	void unplug();
	void feed(const uint8_t *bytes, size_t length);

	private:
	std::deque<std::vector<uint8_t>> incoming;
	void send_bytes(const uint8_t *bytes, size_t length);
};
typedef MIDIDevice MIDIDevice_BigBuffer;
typedef MIDIDevice MIDIDevice_BiggerBuffer;

class USBHub : public USBDriver {
	public:
	USBHub(USBHost &) {}
	static const uint8_t MAXPORTS = 0;
};

// ─── the host's side

#ifndef DESKTOP_USB_SLOTS
	#define DESKTOP_USB_SLOTS 16
#endif
int desktop_usb_slot_count();		// how many MIDIDevices the project has
bool desktop_usb_slot_used(int slot);
// Plugs a device into a slot (from 0): false if there's no such slot or it's in use.
bool desktop_usb_plug(int slot, uint16_t vendor, uint16_t product, const char *name);
void desktop_usb_unplug(int slot);
// One whole message from the device (a SysEx message is one, F0 to F7), for read() to give
void desktop_usb_feed(int slot, const uint8_t *bytes, size_t length);
// Where what the project sends to a device goes: one whole message at a time
void desktop_usb_set_send_callback(void (*send)(int slot, const uint8_t *bytes, size_t length));
