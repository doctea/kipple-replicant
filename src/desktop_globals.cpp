// The hardware objects the stand-in headers declare.
#include <SPI.h>
#include <Wire.h>

#include "desktop_midi.h"

SPIClass SPI;
TwoWire Wire, Wire1, Wire2;
usb_midi_class usbMIDI;
