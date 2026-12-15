#define WRITEBYTE(WORD,STARTBIT,BYTE) \
        WORD=((WORD&~(0xFF<<STARTBIT))| \
				      (BYTE<<STARTBIT))


#define READBIT(WORD,BIT) ((WORD>>BIT)&1)


#define SETBIT(WORD,BIT) WORD|=1<<BIT


#define WRITENIBBLE(WORD,STARTBIT,NIBBLE) \
        WORD=((WORD&~(0xf<<STARTBIT))| \
				      (NIBBLE<<STARTBIT))



