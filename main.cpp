#include <cstdlib>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <string>
#include <vector>

int main() {
	std::string filename;

	std::cout << "[enter filename]: ";
	std::cin >> filename;

	// open in binary mode
	std::ifstream file(filename, std::ios::binary);
	if (file.is_open()) {

		// read entire file into buffer
		std::vector<unsigned char> buffer(
			(std::istreambuf_iterator<char>(file)),
			std::istreambuf_iterator<char>());

		std::string mode;
		while (true) {
			std::cout << "Commands: r[hex read], fr[file read], e[dit], "
						 "w[rite], q[uit]\n";

			std::cout << "[hex -> viewer]: ";
			std::cin >> mode;

			if (mode == "r") {
				const int width = 16;

				for (size_t i = 0; i < buffer.size(); i += width) {
					// print offset
					std::cout << std::setw(8) << std::setfill('0') << std::hex
							  << i << "  ";

					// print hex bytes
					for (int j = 0; j < width; ++j) {
						if (i + j < buffer.size()) {
							std::cout << std::setw(2) << std::setfill('0')
									  << (int)buffer[i + j] << " ";
						} else {
							std::cout << "   ";
						}

						// extra space in middle (after 8 bytes)
						if (j == 7)
							std::cout << " ";
					}

					std::cout << " |";

					// print ASCII view
					for (int j = 0; j < width; ++j) {
						if (i + j < buffer.size()) {
							unsigned char c = buffer[i + j];
							if (std::isprint(c)) {
								std::cout << c;
							} else {
								std::cout << '.';
							}
						}
					}

					std::cout << "|\n";
				}

				std::cout << std::dec; // reset
			} else if (mode == "fr") {
				// full file as text
				std::cout << std::string(buffer.begin(), buffer.end()) << '\n';
			} else if (mode == "q") {
				std::exit(0);
			} else if (mode == "e") {
				std::string offset_input;
				std::string value_input;

				std::cout << "[offset (hex)]: ";
				std::cin >> offset_input;

				std::cout << "[new byte (hex, e.g. FF)]: ";
				std::cin >> value_input;

				size_t offset = std::stoul(offset_input, nullptr, 16);
				unsigned int value = std::stoul(value_input, nullptr, 16);

				if (offset >= buffer.size()) {
					std::cout << "Invalid offset!\n";
					continue;
				}

				if (value > 0xFF) {
					std::cout << "Invalid byte value!\n";
					continue;
				}

				unsigned char old_byte = buffer[offset];
				unsigned char new_byte = static_cast<unsigned char>(value);

				buffer[offset] = new_byte;

				std::cout << "Changed at offset 0x" << std::hex << offset
						  << ": " << std::setw(2) << std::setfill('0')
						  << (int)old_byte << " -> " << std::setw(2)
						  << std::setfill('0') << (int)new_byte;

				// ASCII preview
				std::cout << "  ('"
						  << (std::isprint(old_byte) ? (char)old_byte : '.')
						  << "' -> '"
						  << (std::isprint(new_byte) ? (char)new_byte : '.')
						  << "')\n";

				std::cout << std::dec; // reset
			}
		}

		file.close();
	} else {
		std::cout << "Failed to open file.\n";
	}
}
