# Lua2Patch

A CLI utility designed to parse memory-writing instructions from Lua scripts and apply them as binary patches to ROM files.
Currently specialized for Capcom Play System 3 (CPS3), ROM files `10` and `20`.

Written in C++14.

## Instruction Format
The tool parses lines matching a standard memory write pattern:
`w(0xADDRESS, 0xVALUE)` or `write_dword(0xADDRESS, 0xVALUE)`

- **Addresses**: Must be within the range `0x06000000` - `0x06FFFFFF`.
- **Length Deduction**: Automatically determines if a write is a **Byte**, **Word**, or **DWord** based on the hex string length or explicit keywords (`word`/`dword`) in the line.

## Usage

### Command Line
Pass the file paths as arguments for automated scripts:
```bash
./Lua2Patch.exe <10_file> <20_file> <patch_lua>