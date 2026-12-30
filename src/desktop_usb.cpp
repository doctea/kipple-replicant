// USB MIDI devices the host can plug in: see include/USBHost_t36.h
#include "USBHost_t36.h"

static MIDIDevice *slots[DESKTOP_USB_SLOTS];
static int slot_count = 0;
static void (*send_callback)(int slot, const uint8_t *bytes, size_t length) = nullptr;

MIDIDevice::MIDIDevice(USBHost &) {
	if (slot_count >= DESKTOP_USB_SLOTS)
		return;
	this->slot = slot_count;
	slots[slot_count] = this;
	slot_count++;
}

void MIDIDevice::plug(uint16_t vendor, uint16_t product, const char *name) {
	this->vendor_id = vendor;
	this->product_id = product;
	snprintf(this->product_name, sizeof(this->product_name), "%s", name ? name : "");
	this->incoming.clear();
}

void MIDIDevice::unplug() {
	this->vendor_id = 0;
	this->product_id = 0;
	this->product_name[0] = '\0';
	this->incoming.clear();
}

void MIDIDevice::feed(const uint8_t *bytes, size_t length) {
	if (
		length == 0
		|| !(bool)*this
	)
		return;
	this->incoming.emplace_back(bytes, bytes + length);
}

// One message per call, as on the Teensy
bool MIDIDevice::read(uint8_t) {
	if (this->incoming.empty())
		return false;
	const std::vector<uint8_t> message = this->incoming.front();
	this->incoming.pop_front();

	const uint8_t status = message[0];
	if (status == SystemExclusive) {
		const size_t length = message.size() < SYSEX_MAX_LEN ? message.size() : SYSEX_MAX_LEN;
		memcpy(this->message_sysex, message.data(), length);
		this->message_sysex_length = length;
		this->message_type = SystemExclusive;
		if (this->handle_sysex_complete)
			this->handle_sysex_complete(this->message_sysex, length);
		if (this->handle_sysex_partial)
			this->handle_sysex_partial(this->message_sysex, length, true);
		return true;
	}

	uint8_t data1 = 0;
	uint8_t data2 = 0;
	if (message.size() > 1)
		data1 = message[1];
	if (message.size() > 2)
		data2 = message[2];
	if (status < SystemExclusive) {
		this->receive(status & 0xF0, data1, data2, (status & 0x0F) + 1);
		return true;
	}
	this->receive(status, data1, data2, 0);
	return true;
}

void MIDIDevice::send_bytes(const uint8_t *bytes, size_t length) {
	if (
		send_callback == nullptr
		|| !(bool)*this
	)
		return;
	send_callback(this->slot, bytes, length);
}

void MIDIDevice::send(uint8_t type, uint8_t data1, uint8_t data2, uint8_t channel, uint8_t) {
	uint8_t bytes[3] = { type, (uint8_t)(data1 & 0x7F), (uint8_t)(data2 & 0x7F) };
	size_t length = 3;
	if (type < SystemExclusive) {
		uint8_t channel_bits = 0;
		if (channel > 0)
			channel_bits = (channel - 1) & 0x0F;
		bytes[0] = (type & 0xF0) | channel_bits;
		if (
			type == ProgramChange
			|| type == AfterTouchChannel
		)
			length = 2;
	} else if (type >= TuneRequest) {
		length = 1;		// tune request, clock, start, stop...
	} else if (
		type == TimeCodeQuarterFrame
		|| type == SongSelect
	) {
		length = 2;
	}
	this->send_bytes(bytes, length);
}

// Without has_term, data is the message's inside, and F0 and F7 go around it (as on the Teensy)
void MIDIDevice::sendSysEx(uint32_t length, const uint8_t *data, bool has_term, uint8_t) {
	if (has_term) {
		this->send_bytes(data, length);
		return;
	}
	std::vector<uint8_t> message;
	message.reserve(length + 2);
	message.push_back(SystemExclusive);
	message.insert(message.end(), data, data + length);
	message.push_back(0xF7);
	this->send_bytes(message.data(), message.size());
}

int desktop_usb_slot_count() {
	return slot_count;
}

bool desktop_usb_slot_used(int slot) {
	if (
		slot < 0
		|| slot >= slot_count
	)
		return false;
	return (bool)*slots[slot];
}

bool desktop_usb_plug(int slot, uint16_t vendor, uint16_t product, const char *name) {
	if (
		slot < 0
		|| slot >= slot_count
		|| desktop_usb_slot_used(slot)
	)
		return false;
	slots[slot]->plug(vendor, product, name);
	return true;
}

void desktop_usb_unplug(int slot) {
	if (
		slot < 0
		|| slot >= slot_count
	)
		return;
	slots[slot]->unplug();
}

void desktop_usb_feed(int slot, const uint8_t *bytes, size_t length) {
	if (
		slot < 0
		|| slot >= slot_count
	)
		return;
	slots[slot]->feed(bytes, length);
}

void desktop_usb_set_send_callback(void (*send)(int slot, const uint8_t *bytes, size_t length)) {
	send_callback = send;
}
