typedef enum {
    AddA  = 0b0000,
    AddB  = 0b0101,
    MovA  = 0b0011,
    MovB  = 0b0111,
    MovAB = 0b0001,
    MovBA = 0b0100,
    Jmp   = 0b1111,
    Jmc   = 0b1110,
    InA   = 0b0010,
    InB   = 0b0110,
    OutB  = 0b1001,
    OutIm = 0b1011,
} OpCode;

typedef struct {
        unsigned a : 4;
        unsigned b : 4;
        unsigned pc: 5;
        unsigned fr: 1;
} Reg;

typedef struct {
        unsigned in : 4;
        unsigned out: 4;
} Port;

typedef struct {
        char memory[16];
} Rom;