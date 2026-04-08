
#include <cctype>
#include <cstdlib>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <string>
#include <vector>

constexpr auto RED = "\e[0;31m";
constexpr auto GREEN = "\e[32m";
constexpr auto YELLOW = "\e[33m";
constexpr auto CYAN = "\e[36m";
constexpr auto MAGENTA = "\e[35m";
constexpr auto RESET = "\e[0m";

bool is_printable(unsigned char c) { return std::isprint(c); }

// Extract strings from a buffer
void extract_strings(const std::vector<unsigned char> &buffer,
					 size_t min_len = 4) {
	std::string current;
	size_t start_offset = 0;

	for (size_t i = 0; i <= buffer.size(); ++i) {
		if (i < buffer.size() && is_printable(buffer[i])) {
			if (current.empty())
				start_offset = i;
			current += buffer[i];
		} else {
			if (current.length() >= min_len) {
				std::cout << std::hex << start_offset << " (" << std::dec
						  << start_offset << "): " << std::hex;

				// classify
				if (current.find("Nt") == 0)
					std::cout << RED << "[NT API] " << RESET;
				else if (current.find("Create") == 0)
					std::cout << GREEN << "[WinAPI] " << RESET;
				else if (current.find("std::") != std::string::npos)
					std::cout << CYAN << "[C++ STL] " << RESET;
				else if (current.find(".dll") != std::string::npos)
					std::cout << MAGENTA << "[DLL] " << RESET;
				else if (current.find(".pdb") != std::string::npos)
					std::cout << YELLOW << "[DEBUG] " << RESET;

				// suspicious API detection
				if (current.find("VirtualAlloc") != std::string::npos ||
					current.find("WriteProcessMemory") != std::string::npos ||
					current.find("CreateRemoteThread") != std::string::npos)
					std::cout << RED << "[SUSPICIOUS] " << RESET;

				std::cout << current << "\n";
			}
			current.clear();
		}
	}
}

int main() {
	std::string filename;
	std::cout << "[enter filename]: ";
	std::cin >> filename;

	std::cout << "MODES: r[hex read], fr[file read], e[dit], w[rite], q[uit], "
				 "ex[tract strings], jmp[offset]\n";

	// open in binary mode
	std::ifstream file(filename, std::ios::binary);
	if (!file.is_open()) {
		std::cout << "Failed to open file.\n";
		return 1;
	}

	std::vector<unsigned char> buffer((std::istreambuf_iterator<char>(file)),
									  std::istreambuf_iterator<char>());
	file.close();

	bool modified = false;
	std::string mode;
	size_t hex_offset = 0;

	while (true) {
		std::cout << "[hex -> viewer]: ";
		std::cin >> mode;

		if (mode == "r") {
			const int width = 16;
			for (size_t i = hex_offset; i < buffer.size(); i += width) {
				std::cout << std::setw(8) << std::setfill('0') << std::hex << i
						  << "  ";
				for (int j = 0; j < width; ++j) {
					if (i + j < buffer.size())
						std::cout << std::setw(2) << std::setfill('0')
								  << static_cast<int>(buffer[i + j]) << " ";
					else
						std::cout << "   ";
					if (j == 7)
						std::cout << " ";
				}
				std::cout << " |";
				for (int j = 0; j < width; ++j) {
					if (i + j < buffer.size()) {
						unsigned char c = buffer[i + j];
						std::cout << (std::isprint(c) ? c : '.');
					}
				}
				std::cout << "|\n";
			}
			hex_offset = 0; // reset after view
			std::cout << std::dec;
		} else if (mode == "fr") {
			std::cout << std::string(buffer.begin(), buffer.end()) << '\n';
		} else if (mode == "q") {
			if (modified)
				std::cout << "Warning: unsaved changes!\n";
			break;
		} else if (mode == "e") {
			std::string offset_input, value_input;
			std::cout << "[offset (hex)]: ";
			std::cin >> offset_input;
			std::cout << "[new byte (hex, e.g. FF)]: ";
			std::cin >> value_input;

			size_t offset = std::stoul(offset_input, nullptr, 16);
			unsigned int value = std::stoul(value_input, nullptr, 16);
			if (offset >= buffer.size() || value > 0xFF) {
				std::cout << "Invalid input!\n";
				continue;
			}

			unsigned char old_byte = buffer[offset];
			unsigned char new_byte = static_cast<unsigned char>(value);
			buffer[offset] = new_byte;
			modified = true;

			std::cout << "Changed 0x" << std::hex << offset << ": "
					  << static_cast<int>(old_byte) << " -> "
					  << static_cast<int>(new_byte) << " ('" << RED
					  << (std::isprint(old_byte) ? old_byte : '.') << RESET
					  << "' -> '" << GREEN
					  << (std::isprint(new_byte) ? new_byte : '.') << RESET
					  << "')\n";
			std::cout << std::dec;
		} else if (mode == "w") {
			std::string out_filename;
			std::cout << "[output filename]: ";
			std::cin >> out_filename;
			std::ofstream out(out_filename, std::ios::binary);
			if (!out) {
				std::cout << "Failed to open output file!\n";
				continue;
			}
			out.write(reinterpret_cast<const char *>(buffer.data()),
					  buffer.size());
			std::cout << (out ? "File written successfully!\n"
							  : "Write failed!\n");
		} else if (mode == "ex") {
			int min_len;
			std::cout << "[min string length]: ";
			std::cin >> min_len;
			extract_strings(buffer, min_len);
		} else if (mode.rfind("jmp", 0) == 0) { // jump to offset
			std::string offset_hex = mode.substr(3);
			hex_offset = std::stoul(offset_hex, nullptr, 16);
			if (hex_offset >= buffer.size())
				hex_offset = 0;
			std::cout << "Jumping to 0x" << std::hex << hex_offset << "\n";
		} else {
			std::cout << "Unknown mode!\n";
		}
	}
}
