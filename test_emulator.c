#include <stdio.h>
#include <string.h>

#include "main.c"

// Helper function to initialize the emulator with test data
void load_rom(Emulator *emu, unsigned char *data, size_t len) {
    reset(emu);
    memcpy(emu->rom.memory, data, len);
}

// Test case: AddA instruction
void test_adda() {
    Emulator emu;
    unsigned char program[] = {0x01, 0x00}; // MovA 1, AddA 0
    load_rom(&emu, program, sizeof(program));

    exec(&emu, sizeof(program), DEBUG_OFF);

    if (emu.reg.a == 1) {
        printf("test_adda: PASS\n");
    } else {
        printf("test_adda: FAIL (A=%d)\n", emu.reg.a);
    }
}

// Test case: Jmp instruction
void test_jmp() {
    Emulator emu;
    unsigned char program[] = {
        0xF1,
        0x00
    }; // Jmp 1, (should skip next instruction)
    load_rom(&emu, program, sizeof(program));

    exec(&emu, sizeof(program), DEBUG_OFF);

    if (emu.reg.pc == 1) {
        printf("test_jmp: PASS\n");
    } else {
        printf("test_jmp: FAIL (PC=%d)\n", emu.reg.pc);
    }
}

// Test case: MovA and MovB instructions
void test_mov() {
    Emulator emu;
    unsigned char program[] = {0x31, 0x72}; // MovA 1, MovB 2
    load_rom(&emu, program, sizeof(program));

    exec(&emu, sizeof(program), DEBUG_OFF);

    if (emu.reg.a == 1 && emu.reg.b == 2) {
        printf("test_mov: PASS\n");
    } else {
        printf("test_mov: FAIL (A=%d, B=%d)\n", emu.reg.a, emu.reg.b);
    }
}

int main() {
    test_adda();
    test_jmp();
    test_mov();
    return 0;
}
