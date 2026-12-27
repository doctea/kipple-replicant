// The screen the host saves (desktop_main.cpp's step_NN.ppm) or shows (the browser page).
#include <cstdio>

#include "ILI9341_t3n.h"

static ILI9341_t3n *current_screen = nullptr;

void desktop_set_screen(ILI9341_t3n *screen) {
	current_screen = screen;
}

ILI9341_t3n *desktop_get_screen() {
	return current_screen;
}

bool desktop_save_screen(const char *path) {
	if (current_screen == nullptr)
		return false;
	const uint16_t *frame = current_screen->getFrameBuffer();
	const int width = current_screen->width();
	const int height = current_screen->height();
	FILE *file = fopen(path, "wb");
	if (!file)
		return false;
	fprintf(file, "P6\n%d %d\n255\n", width, height);
	for (int i = 0; i < width * height; i++) {
		const uint16_t c = frame[i];
		const unsigned char rgb[3] = {
			(unsigned char)(((c >> 11) & 31) * 255 / 31),
			(unsigned char)(((c >> 5) & 63) * 255 / 63),
			(unsigned char)((c & 31) * 255 / 31)
		};
		fwrite(rgb, 1, 3, file);
	}
	fclose(file);
	return true;
}
