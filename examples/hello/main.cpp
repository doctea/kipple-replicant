// The smallest firmware that uses most of the stand-ins: Serial, time, a button, the SD card
// and the screen. Build and run it with tools/build_example.sh (or see the README).
#include <Arduino.h>
#include <SD.h>
#include <ILI9341_t3n.h>

ILI9341_t3n screen(10, 9);
const uint8_t PIN_BUTTON = 4;
uint32_t last_second = 0;
int presses = 0;
bool was_down = false;

void setup() {
	Serial.begin(115200);
	pinMode(PIN_BUTTON, INPUT_PULLUP);
	screen.begin();
	screen.fillScreen(ILI9341_BLACK);
	screen.setTextColor(ILI9341_WHITE);
	screen.setCursor(10, 10);
	screen.print("Hello from the firmware");

	SD.begin(BUILTIN_SDCARD);
	File file = SD.open("/hello.txt", FILE_WRITE);
	if (file) {
		file.println("written by the firmware");
		file.close();
	}
	Serial.println("setup done");
}

void loop() {
	const bool down = digitalRead(PIN_BUTTON) == LOW;
	if (down && !was_down) {
		presses++;
		Serial.printf("button pressed (%i)\n", presses);
		screen.fillRect(10, 40, 200, 20, ILI9341_BLUE);
		screen.setCursor(14, 46);
		screen.printf("presses: %i", presses);
	}
	was_down = down;

	if (millis() - last_second >= 1000) {
		last_second = millis();
		Serial.printf("%lu seconds\n", (unsigned long)(millis() / 1000));
	}
}
