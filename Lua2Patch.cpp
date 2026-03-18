#include <iostream>
#include <fstream>
#include <string>
#include <algorithm>

static const unsigned long 
    rom_file_size = 0x007FFFFF,
    rom_start = 0x06000000;

enum write_length : unsigned int {
    BYTE = 1,
    WORD = 2,
    DWORD = 4
};

static write_length deduce_length(const std::string line, const size_t value_start, const size_t end) {
    unsigned int value_length = end - value_start - 2; // Hex digits without prefix
    unsigned int byte_count = (value_length + 2 - 1) / 2; // Divide by 2, rounding up

    if (byte_count > 4) {
        std::cout << "   Length of value is over 4 bytes, truncating to DWORD!\n";
        return DWORD;
    }

    if (line.find("dword") != -1) {
        std::cout << "   Length specified in method call as DWORD\n";
        return DWORD;
    } else if (line.find("word") != -1) {
        if (byte_count > 2) {
            std::cout << "   Length specified in method call as WORD, but value was over 2 bytes!\n";
        } else {
            std::cout << "   Length specified in method call as WORD\n";
        }
        return WORD;
    } else {
        unsigned int length = 1;
        while (length < byte_count) {
            length <<= 1; // Find nearest containing power-of-2
        }
        std::cout << "   Length deduced by value length as " << length << " bytes\n";
        return (write_length)length;
    }
}

#define _REPORT_ERROR(x) std::cout << x; \
return;

static void try_patch(const std::string rom10, const std::string rom20, const std::string lua) {
    using namespace std;

    ifstream to_patch(lua);
    if (to_patch.is_open()) {
        ofstream out_10(rom10, ios::binary | ios::in | ios::out);
        if (!out_10.is_open()) {
            _REPORT_ERROR("Failed to open 10 file for reading.\n");
        }

        ofstream out_20(rom20, ios::binary | ios::in | ios::out);
        if (!out_20.is_open()) {
            _REPORT_ERROR("Failed to open 20 file for reading.\n");
        }

        string line;
        while (getline(to_patch, line)) {
            // If line is EMPTY
            // , or under the minimum size of line for a memory writer "w(0x06NNNNNN,0xN)"
            // , or is a LUA comment, skip.
            if (line.empty()
                || line.size() < 17
                || (line[0] == '-' && line[1] == '-')
                ) continue;

            transform(line.begin(), line.end(), line.begin(), ::tolower);

            cout << "Processing: " << line << '\n';

            // Looks for ( HEX_ADDRESS , 0xHEX_VALUE )

            const size_t start = line.find('(');
            const size_t separator = line.find(',');

            if (separator < start) {
                cout << "   Found comma at invalid position, skipping...\n";
                continue;
            }

            const size_t value_start = line.find("0x", separator);
            if (value_start == -1) {
                cout << "   Couldn't find second 0x skipping...\n";
                continue;
            }
            
            const size_t end = line.find(')');
            if (end == -1) {
                cout << "   Couldn't find ) skipping...\n";
                continue;
            }

            write_length length = deduce_length(line, value_start, end);
            // Modern systems store numbers as little endian. Therefore, we must write them backwards, as the target system stores numbers as big endian.
            const unsigned long address = stoul(line.substr(start + 1, 10), nullptr, 16);
            const unsigned long value = stoul(line.substr(value_start), nullptr, 16);

            unsigned long real_address = address - rom_start;
            if (real_address > rom_file_size) {
                cout << "RADR " << hex << real_address << endl;
                real_address -= rom_file_size + 1;
                cout << "RADR2 " << hex << real_address << endl;
                out_20.seekp(real_address);
                for (size_t i = length; i > 0; i--) {
                    out_20.put((value >> ((i - 1) * 8)) & 0xFF);
                }
            }
            else {
                out_10.seekp(real_address);
                for (size_t i = length; i > 0; i--) {
                    out_10.put((value >> ((i - 1) * 8)) & 0xFF);
                }
            }

            cout << "       Wrote " << hex << value << " to " << hex << address << '\n';
        }

        // Ensure all streams are closed
        out_10.close();
        out_20.close();
        to_patch.close();
    }
    else {
        _REPORT_ERROR("Failed to open LUA file for reading.\n");
    }
}

static void input_then_patch() {
    using namespace std;

    string rom10, rom20, lua;

    cin.clear();
    cout << "10 file path: ";
    getline(cin, rom10);
    cout << "\n20 file path: ";
    getline(cin, rom20);
    cout << "\nLUA file path: ";
    getline(cin, lua);

    try_patch(rom10, rom20, lua);
}

static void display_help() {
    std::cout <<
        "Usage: Lua2Patch.exe [10 file path] [20 file path] [LUA file path]\n" <<
        "This application takes the instructions to write memory from a LUA file, and applies them to the 10 and 20 ROM files.\n" <<
        "It is specialized for the CPS3 games.\n" <<
        "Instructions are seperated by newline, and must be in the format of (0xNNNNNNNN, 0x?); where N is any hex digit, and ? is any variable-length hex value.\n" <<
        "If executed with no arguments, the program will be in manual mode, where you must input the paths.\n\n";
}

// P:\Download\bad.txt

// P:\Download\bad.lua

int main(int argc, const char* argv[]) // argv[0] is the PROGRAM NAME
{
    if (argc == 2 && argv[1] == std::string("--help")) {
        display_help();
    } else if (argc == 4) {
        try_patch(argv[1], argv[2], argv[3]);
    } else {
        if (argc < 2) display_help();
        input_then_patch();
    }
}