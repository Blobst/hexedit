#pragma once
#include <cstddef>

class Cursor {
  public:
	size_t x = 0;	   // column (0–15 in hex view)
	size_t y = 0;	   // row
	size_t width = 16; // bytes per row
	size_t buffer_size = 0;

	Cursor(size_t buf_size, size_t w = 16) : buffer_size(buf_size), width(w) {}

	size_t index() const { return y * width + x; }

	void clamp() {
		if (index() >= buffer_size) {
			size_t max = buffer_size - 1;
			y = max / width;
			x = max % width;
		}
	}

	void move_left() {
		if (x > 0)
			x--;
		else if (y > 0) {
			y--;
			x = width - 1;
		}
	}

	void move_right() {
		if (index() + 1 >= buffer_size)
			return;

		if (x < width - 1)
			x++;
		else {
			x = 0;
			y++;
		}
	}

	void move_up() {
		if (y > 0)
			y--;
	}

	void move_down() {
		if ((y + 1) * width < buffer_size)
			y++;
	}
};
