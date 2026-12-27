// Writes an 8-bit BYTE value into the specified bit position of WORD
// STARTBIT: Starting bit position
// BYTE: 8-bit data to be written
// Clears the existing 8 bits before writing the new BYTE value
#define WRITEBYTE(WORD,STARTBIT,BYTE) \
        WORD = ((WORD & ~(0xFF << STARTBIT)) | \
                (BYTE << STARTBIT))


// Reads the value of a single bit from WORD
// BIT: Bit position to be read
// Returns either 0 or 1
#define READBIT(WORD,BIT) ((WORD >> BIT) & 1)


// Sets the specified bit position to 1
// BIT: Bit position to be set
#define SETBIT(WORD,BIT) WORD |= 1 << BIT


// Writes a 4-bit NIBBLE value into the specified bit position of WORD
// STARTBIT: Starting bit position
// NIBBLE: 4-bit data to be written
// Clears the existing 4 bits before writing the new NIBBLE value
#define WRITENIBBLE(WORD,STARTBIT,NIBBLE) \
        WORD = ((WORD & ~(0xF << STARTBIT)) | \
                (NIBBLE << STARTBIT))