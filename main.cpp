
#include <cctype>
#include <cstdio>
#include <cstdlib>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <string>
#include <unordered_map>
#include <vector>

#include "headers/curses.h" // Use PDCurses
#include "headers/cursor.hpp"

bool is_printable(unsigned char c) { return std::isprint(c); }

std::unordered_map<std::string, int> api_risk = {{"VirtualAlloc", 10},
												 {"WriteProcessMemory", 15},
												 {"CreateRemoteThread", 20}};

void extract_strings(const std::vector<unsigned char> &buffer,
					 size_t min_len = 4) {
	std::string current;
	size_t start_offset = 0;
	int total_risk = 0;

	for (size_t i = 0; i <= buffer.size(); ++i) {
		if (i < buffer.size() && is_printable(buffer[i])) {
			if (current.empty())
				start_offset = i;
			current += buffer[i];
		} else {
			if (current.length() >= min_len) {
				printw("%08zx (%zu): ", start_offset, start_offset);
				auto it = api_risk.find(current);
				if (it != api_risk.end()) {
					total_risk += it->second;
					attron(COLOR_PAIR(1)); // RED
					printw("[SUSPICIOUS] ");
					attroff(COLOR_PAIR(1));
				}
				printw("%s\n", current.c_str());
			}
			current.clear();
		}
	}

	if (total_risk > 0) {
		attron(COLOR_PAIR(1));
		printw("[!] Total risk score: %d\n", total_risk);
		attroff(COLOR_PAIR(1));
	}
}

int main() {
	std::string filename;
	std::cout << "[enter filename]: ";
	std::cin >> filename;

	std::ifstream file(filename, std::ios::binary);
	if (!file.is_open()) {
		std::cout << "Failed to open file.\n";
		return 1;
	}

	std::vector<unsigned char> buffer((std::istreambuf_iterator<char>(file)),
									  std::istreambuf_iterator<char>());
	file.close();

	Cursor cursor(buffer.size(), 16);
	bool modified = false;

	// Initialize PDCurses
	initscr();
	cbreak();
	noecho();
	keypad(stdscr, TRUE);
	start_color();
	curs_set(0); // hide cursor

	// Define color pairs
	init_pair(1, COLOR_RED, COLOR_BLACK);
	init_pair(2, COLOR_GREEN, COLOR_BLACK);
	init_pair(3, COLOR_YELLOW, COLOR_BLACK);
	init_pair(4, COLOR_CYAN, COLOR_BLACK);
	init_pair(5, COLOR_MAGENTA, COLOR_BLACK);

	const int width = 16;

	while (true) {
		clear(); // clear screen

		size_t cursor_index = cursor.index();

		// Header
		attron(COLOR_PAIR(4));
		printw("Address   | Hex                                          | "
			   "ASCII\n");
		printw("---------------------------------------------------------------"
			   "\n");
		attroff(COLOR_PAIR(4));

		// Hex + ASCII
		for (size_t i = 0; i < buffer.size(); i += width) {
			attron(COLOR_PAIR(4));
			printw("%08zx  | ", i);
			attroff(COLOR_PAIR(4));

			// Hex bytes
			for (int j = 0; j < width; ++j) {
				size_t idx = i + j;
				if (idx < buffer.size()) {
					if (idx == cursor_index)
						attron(A_REVERSE);
					attron(COLOR_PAIR(2));
					printw("%02X", buffer[idx]);
					attroff(COLOR_PAIR(2));
					if (idx == cursor_index)
						attroff(A_REVERSE);
					printw(" ");
				} else {
					printw("   ");
				}
				if (j == 7)
					printw(" ");
			}

			printw("| ");

			// ASCII
			for (int j = 0; j < width; ++j) {
				size_t idx = i + j;
				if (idx < buffer.size()) {
					unsigned char c = buffer[idx];
					if (idx == cursor_index)
						attron(A_REVERSE);
					printw("%c", is_printable(c) ? c : '.');
					if (idx == cursor_index)
						attroff(A_REVERSE);
				}
			}

			printw("\n");
		}

		// Cursor info
		if (cursor_index < buffer.size()) {
			attron(COLOR_PAIR(5));
			printw("\n=== Cursor @ 0x%zx ===\n", cursor_index);
			attroff(COLOR_PAIR(5));
			printw("Value: %d\n", buffer[cursor_index]);
		}

		refresh();

		int key = getch(); // PDCurses input

		if (key == 'q') {
			if (modified) {
				printw("Bye gng ;)");
				printw("Warning: unsaved changes!\n");
				refresh();
				getch();
			}
			break;
		} else if (key == 'h' || key == KEY_LEFT)
			cursor.move_left();
		else if (key == 'l' || key == KEY_RIGHT)
			cursor.move_right();
		else if (key == 'k' || key == KEY_UP)
			cursor.move_up();
		else if (key == 'j' || key == KEY_DOWN)
			cursor.move_down();

		else if (key == 'e') {
			echo();
			curs_set(1);
			char offset_input[16], value_input[16];

			printw("\n[offset hex]: ");
			getstr(offset_input);
			printw("[value hex]: ");
			getstr(value_input);

			size_t offset = std::stoul(offset_input, nullptr, 16);
			unsigned int value = std::stoul(value_input, nullptr, 16);

			if (offset < buffer.size() && value <= 0xFF) {
				buffer[offset] = static_cast<unsigned char>(value);
				modified = true;
			}

			noecho();
			curs_set(0);
		}

		else if (key == 'w') {
			echo();
			curs_set(1);
			char out[256];
			printw("\n[output file]: ");
			getstr(out);
			std::ofstream f(out, std::ios::binary);
			f.write(reinterpret_cast<const char *>(buffer.data()),
					buffer.size());
			noecho();
			curs_set(0);
		}

		else if (key == 'x') {
			echo();
			curs_set(1);
			int len;
			printw("\n[min len]: ");
			scanw("%d", &len);
			extract_strings(buffer, len);
			printw("Press any key to continue...");
			getch();
			noecho();
			curs_set(0);
		}

		else if (key == 'f') {
			for (auto b : buffer)
				addch(is_printable(b) ? b : '.');
			addch('\n');
			printw("Press any key...");
			getch();
		}
	}

	endwin(); // End curses mode
	return 0;
}
