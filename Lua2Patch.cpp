#include <iostream>
#include <fstream>
#include <string>
#include <algorithm>
#include <string.h>
#include <cctype>
#include <exception>

#define DO_PRINTING 1

#if DO_PRINTING
#define print(p) ::std::cout << p
#else
#define print(p) 
#endif

#define report_error(x) { ::std::cerr << x; return; }

enum {
    ROM_FILE_SIZE = 0x007FFFFF,
    ROM_START = 0x06000000
};

enum write_length : unsigned int {
    BYTE = 1,
    WORD = 2,
    DWORD = 4
};

static write_length deduce_length(const std::string& line, const size_t value_start, const size_t end) noexcept {
    const size_t value_length = end - value_start - 2; // Hex digits without prefix
    const size_t byte_count = (value_length + 2 - 1) / 2; // Divide by 2, rounding up

    if (byte_count > 4) {
        print("   Length of value is over 4 bytes, truncating to DWORD!\n");
        return DWORD;
    }

    if (line.find("dword") != -1)
    {
        print("   Length specified in function call as DWORD\n");
        return DWORD;
    }
    else if (line.find("word") != -1)
    {
        if (byte_count > 2) print("   Length specified in function call as WORD, but value was over 2 bytes!\n");
        else print("   Length specified in function call as WORD\n");

        return WORD;
    }
    else
    {
        unsigned int length = 1;

        while (length < byte_count) {
            length <<= 1; // Find nearest containing power-of-2
        }

        print("   Length deduced by value length as " << length << " bytes\n");
        return (write_length)length;
    }
}

static void try_patch(const char* rom10, const char* rom20, const char* lua) {
    using namespace std;

    ifstream to_patch(lua);
    if (!to_patch.is_open()) report_error("Failed to open LUA file for reading.\n");

    ofstream out_10(rom10, ios::binary | ios::in | ios::out);
    if (!out_10.is_open()) report_error("Failed to open 10 file for reading.\n");

    ofstream out_20(rom20, ios::binary | ios::in | ios::out);
    if (!out_20.is_open()) report_error("Failed to open 20 file for reading.\n");

    string line;
    while (getline(to_patch, line)) {
        // If line is EMPTY
        // , or under the minimum size of line for a memory writer "w(0x06NNNNNN,0xN)"
        // , or is a LUA comment, skip.
        if (line.empty()
            || line.size() < 17
            || (line[0] == '-' && line[1] == '-')
            ) continue;

        transform(line.begin(), line.end(), line.begin(), tolower);

        print("Processing: " << line << '\n');

        // Looks for ( HEX_ADDRESS , 0xHEX_VALUE )

        const size_t start = line.find('(');
        const size_t separator = line.find(',');

        if (separator < start) {
            print("   Found comma at invalid position, skipping...\n");
            continue;
        }

        const size_t value_start = line.find("0x", separator);
        if (value_start == -1) {
            print("   Couldn't find second '0x', skipping...\n");
            continue;
        }

        const size_t end = line.find(')');
        if (end == -1) {
            print("   Couldn't find ')', skipping...\n");
            continue;
        }

        const char* row = line.c_str();

        const size_t address = strtoul(row + start + 1, nullptr, 16);
        const size_t real_address = address - ROM_START;
        const size_t target_offset = (real_address > ROM_FILE_SIZE)
            ? (real_address - (ROM_FILE_SIZE + 1))
            : real_address;

        ostream& target_stream = (real_address > ROM_FILE_SIZE) ? out_20 : out_10;

        target_stream.seekp(target_offset);

        const size_t value = strtoul(row + value_start + 2, nullptr, 16);
        const write_length length = deduce_length(line, value_start, end);
        for (size_t i = length; i > 0; i--) {
            unsigned char byte = (value >> ((i - 1) * 8)) & 0xFF;
            target_stream.put(byte);
        }

        print("       Wrote " << hex << value << " to " << hex << address << '\n');
    }
}

static void input_then_patch()
{
    using namespace std;

    string rom10, rom20, lua;

    cin.clear();
    cout << "10 file path: ";
    getline(cin, rom10);
    cout << "\n20 file path: ";
    getline(cin, rom20);
    cout << "\nLUA file path: ";
    getline(cin, lua);

    try_patch(rom10.c_str(), rom20.c_str(), lua.c_str());
}

static void display_help() noexcept
{
    std::cout << R"(Usage: Lua2Patch.exe [10 file path] [20 file path] [LUA file path]
This application takes the instructions to write memory from a LUA file, and applies them to the 10 and 20 ROM files.
It is specialized for the CPS3 games.
Instructions are seperated by newline, and must be in the format of (0xNNNNNNNN, 0x?), where N is any hex digit, and ? is any variable-length hex value.
If executed with no arguments, the program will be in manual mode, where you must input the paths.

)";
}

static bool c_str_equal(const char* a, const char* b) noexcept
{
    return strcmp(a, b) == 0;
}

int main(int argc, const char* argv[]) // argv[0] is the PROGRAM NAME
{
    try {
        if (argc == 2 && c_str_equal(argv[1], "--help"))
        {
            display_help();
        }
        else if (argc == 4)
        {
            try_patch(argv[1], argv[2], argv[3]);
        }
        else
        {
            if (argc < 2) display_help();
            input_then_patch();
        }
    }
    catch (const std::exception& e) {
        print("Unhandled exception: " << e.what() << '\n');
    }
}

#undef report_error
#undef print