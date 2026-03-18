-- Testing; this line is skipped because of the -- prefix.
-- Lua block comments are not supported.

wb(0x06000200, 0x34) -- length deduced as 1 byte
ww(0x06000202, 0xCCDD) -- length deduced as 2 bytes
wd(0x06000205, 0xabcdefef) -- length deduced as 4 bytes
ww(0x0600020A, 0xe0e66) -- length deduced as 4 bytes (i.e. smallest containing power-of-2), writes 0x000E0E66
word(0x0600020F, 0x10) -- length specified as 4 bytes (word), writes 0x0010

wd(0x06FDB830, 0x8421EEEE) -- writes 0x8421EEEE at offset 0x007DB830 of rom file 20
w(0x06FDB831, 0x12) -- overwrites 0x84[21]EEEE to 0x84[12]EEEE
memory.writedword(0x06FDB834, 0x10101010)