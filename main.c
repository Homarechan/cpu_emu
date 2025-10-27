#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "data.h"

// Define constants for maximum memory size and debug flags
#define MAX_ROM_SIZE 16
#define DEBUG_OFF    0
#define DEBUG_BASIC  1
#define DEBUG_TRACE  2

typedef struct {
        Reg reg;
        Port port;
        Rom rom;
} Emulator;

// Function prototypes
void check_and_set_overflow(Emulator *e, unsigned int value);
unsigned int mask_to_4bits(unsigned int value);
unsigned char fetch(Emulator e);
OpCode decode(unsigned char code, bool *valid);
const char *get_opcode_name(OpCode op);
void print_state(Emulator *e);
void exec(Emulator *e, size_t len, int debug_level);
void reset(Emulator *e);
void print_usage(const char *program_name);

// Helper function to detect and set overflow in 4-bit registers
void check_and_set_overflow(Emulator *e, unsigned int value) {
    // Check if the result overflows a 4-bit register (0-15)
    e->reg.fr = (value > 0xF) ? 1 : 0;
}

// Helper function to mask a value to 4 bits
unsigned int mask_to_4bits(unsigned int value) {
    return value & 0xF;
}
unsigned char fetch(Emulator e) {
    return (unsigned char)e.rom.memory[e.reg.pc];
}
// Decode the instruction and validate the opcode
OpCode decode(unsigned char code, bool *valid) {
    // Extract the high nibble (opcode) using bitwise AND to ensure it's unsigned
    unsigned char op = (code >> 4) & 0xF;

    // Debug print to see actual opcode value
    if (op == 0xB || op == 0xE || op == 0xF || op == 0x9) {
        printf(
            "DEBUG: Decoding instruction 0x%02X, extracted opcode: 0x%X\n",
            code,
            op
        );
    }

    // Check if opcode is valid (0-7, 9, B, E, F are valid)
    switch (op) {
    case 0x0: // AddA
    case 0x1: // MovAB
    case 0x2: // InA
    case 0x3: // MovA
    case 0x4: // MovBA
    case 0x5: // AddB
    case 0x6: // InB
    case 0x7: // MovB
    case 0x9: // OutB
    case 0xB: // OutIm
    case 0xE: // Jmc
    case 0xF: // Jmp
        *valid = true;
        break;
    default:
        printf(
            "DEBUG: Invalid opcode: 0x%X from instruction 0x%02X\n",
            op,
            code
        );
        *valid = false;
        break;
    }

    return (OpCode)op;
}

// Get string representation of opcode for debugging
const char *get_opcode_name(OpCode op) {
    switch (op) {
    case AddA: return "AddA";
    case AddB: return "AddB";
    case MovA: return "MovA";
    case MovB: return "MovB";
    case MovAB: return "MovAB";
    case MovBA: return "MovBA";
    case Jmp: return "Jmp";
    case Jmc: return "Jmc";
    case InA: return "InA";
    case InB: return "InB";
    case OutB: return "OutB";
    case OutIm: return "OutIm";
    default: return "Unknown";
    }
}
// Execute the program with debug capabilities
void exec(Emulator *e, size_t len, int debug_level) {
    int instruction_count = 0;
    bool valid_opcode;

    // Ensure len doesn't exceed MAX_ROM_SIZE
    if (len > MAX_ROM_SIZE) {
        fprintf(
            stderr,
            "ERROR: Program length (%zu) exceeds maximum ROM size (%d)\n",
            len,
            MAX_ROM_SIZE
        );
        return;
    }

    while (e->reg.pc < len) {
        // Bounds check for PC
        if (e->reg.pc >= MAX_ROM_SIZE) {
            fprintf(
                stderr,
                "ERROR: Program counter (%d) exceeds ROM bounds (%d)\n",
                e->reg.pc,
                MAX_ROM_SIZE
            );
            return;
        }

        unsigned char data = fetch(*e);
        OpCode op          = decode(data, &valid_opcode);
        unsigned char im   = data & 0x0f;
        // Print trace if debug is enabled
        if (debug_level >= DEBUG_TRACE) {
            printf(
                "TRACE [%02d]: PC=%d, Instruction=0x%02X, ",
                instruction_count++,
                e->reg.pc,
                data & 0xFF
            );
            if (valid_opcode) {
                printf("OpCode=%s, Immediate=%d\n", get_opcode_name(op), im);
            } else {
                printf("OpCode=INVALID (0x%X)\n", op);
            }
        }

        // Check if opcode is valid
        if (!valid_opcode) {
            fprintf(
                stderr,
                "ERROR: Invalid opcode 0x%X at address %d\n",
                op,
                e->reg.pc
            );
            return;
        }

        // Validate immediate value (im) to ensure it's within 4-bit range
        if (im > 0xF) {
            fprintf(
                stderr,
                "ERROR: Immediate value 0x%X exceeds 4-bit range at address "
                "%d\n",
                im,
                e->reg.pc
            );
            return;
        }

        // Execute the instruction based on the opcode
        switch (op) {
        case AddA:
            {
                unsigned int result = e->reg.a + im;
                check_and_set_overflow(e, result);
                e->reg.a = mask_to_4bits(result);
            }
            break;
        case AddB:
            {
                unsigned int result = e->reg.b + im;
                check_and_set_overflow(e, result);
                e->reg.b = mask_to_4bits(result);
            }
            break;
        case MovA: e->reg.a = im; break;
        case MovB: e->reg.b = im; break;
        case MovAB: e->reg.a = e->reg.b; break;
        case MovBA: e->reg.b = e->reg.a; break;
        case Jmp: e->reg.pc = im; continue; // Skip PC increment for Jmp
        case Jmc:
            // Jump if carry flag is set (overflow occurred)
            if (e->reg.fr) {
                e->reg.pc = im;
                continue; // Skip PC increment for Jmc if condition is met
            }
            break;
        case InA: e->reg.a = e->port.in; break;
        case InB:
            e->reg.b = e->port.in;
            break; // Fixed: Should read from input port, not output
        case OutB: e->port.out = e->reg.b; break;
        case OutIm: e->port.out = im; break;
        default:
            // Should never reach here because we already checked validity
            break;
        }

        // Only increment PC if we didn't perform a jump
        if (op != Jmp && !(op == Jmc && e->reg.fr)) { ++e->reg.pc; }
        // Display state after execution if debug is enabled
        if (debug_level >= DEBUG_BASIC) {
            print_state(e);
            printf("-------------------------------------\n");
        }
    }

    if (debug_level >= DEBUG_BASIC) {
        printf(
            "Program execution completed after %d instructions\n",
            instruction_count
        );
    }

    return;
}
void reset(Emulator *e) {
    e->reg.a    = 0;
    e->reg.b    = 0;
    e->reg.fr   = 0;
    e->reg.pc   = 0;
    e->port.in  = 0;
    e->port.out = 0;
    // Fix: Use MAX_ROM_SIZE instead of hard-coded value
    memset(e->rom.memory, 0x00, MAX_ROM_SIZE);

    return;
}

// Debug function to print the current state of the emulator
void print_state(Emulator *e) {
    printf(
        "Registers: A=0x%X (%d), B=0x%X (%d), PC=%d, FR=%d\n",
        e->reg.a,
        e->reg.a,
        e->reg.b,
        e->reg.b,
        e->reg.pc,
        e->reg.fr
    );
    printf(
        "Ports: IN=0x%X (%d), OUT=0x%X (%d)\n",
        e->port.in,
        e->port.in,
        e->port.out,
        e->port.out
    );
}

// Print usage information
void print_usage(const char *program_name) {
    fprintf(
        stderr,
        "Usage: %s [-d | -t] [-i input_value] <binary_file>\n",
        program_name
    );
    fprintf(stderr, "Options:\n");
    fprintf(
        stderr,
        "  -d            Enable basic debugging (register state after each "
        "instruction)\n"
    );
    fprintf(
        stderr,
        "  -t            Enable trace debugging (instruction tracing plus "
        "register state)\n"
    );
    fprintf(
        stderr,
        "  -i input_value Set initial value for input port (0-15)\n"
    );
}

int main(int argc, char **argv) {
    int debug_level   = DEBUG_OFF;
    int initial_input = 0;
    char *binary_file = NULL;

    // Parse command line arguments
    for (int i = 1; i < argc; i++) {
        if (strcmp(argv[i], "-d") == 0) {
            debug_level = DEBUG_BASIC;
        } else if (strcmp(argv[i], "-t") == 0) {
            debug_level = DEBUG_TRACE;
        } else if (strcmp(argv[i], "-i") == 0) {
            if (i + 1 < argc) {
                initial_input = atoi(argv[++i]);
                if (initial_input < 0 || initial_input > 15) {
                    fprintf(
                        stderr,
                        "Error: Input value must be between 0 and 15\n"
                    );
                    print_usage(argv[0]);
                    return 1;
                }
            } else {
                fprintf(stderr, "Error: -i option requires an argument\n");
                print_usage(argv[0]);
                return 1;
            }
        } else if (binary_file == NULL) {
            binary_file = argv[i];
        } else {
            fprintf(stderr, "Unexpected argument: %s\n", argv[i]);
            print_usage(argv[0]);
            return 1;
        }
    }

    if (binary_file == NULL) {
        fprintf(stderr, "Error: No binary file specified\n");
        print_usage(argv[0]);
        return 1;
    }

    FILE *fp;
    if (NULL == (fp = fopen(binary_file, "rb"))) {
        fprintf(stderr, "Error: File %s not found\n", binary_file);
        return 1;
    }

    Emulator emu;
    reset(&emu);

    // Set initial input port value from command line
    emu.port.in = initial_input;

    // Get file size to validate ROM size
    fseek(fp, 0, SEEK_END);
    long file_size = ftell(fp);
    fseek(fp, 0, SEEK_SET);

    if (file_size > MAX_ROM_SIZE) {
        fprintf(
            stderr,
            "Error: ROM file size (%ld bytes) exceeds maximum allowed size (%d "
            "bytes)\n",
            file_size,
            MAX_ROM_SIZE
        );
        fclose(fp);
        return 1;
    }

    // Read ROM data
    // Read at most MAX_ROM_SIZE bytes to prevent buffer overflow
    size_t bytes_read = fread(emu.rom.memory, 1, MAX_ROM_SIZE, fp);
    fclose(fp);
    if (bytes_read == 0) {
        fprintf(stderr, "Error: Failed to read ROM data or file is empty\n");
        return 1;
    }

    if (debug_level >= DEBUG_BASIC) {
        printf("CPU Emulator starting with:\n");
        printf("- ROM size: %zu bytes\n", bytes_read);
        printf("- Initial input port value: %d\n", initial_input);
        printf(
            "- Debug level: %s\n",
            debug_level == DEBUG_OFF     ? "Off"
            : debug_level == DEBUG_BASIC ? "Basic"
                                         : "Trace"
        );
        printf("-------------------------------------\n");
        print_state(&emu);
        printf("-------------------------------------\n");
    }

    // Execute the program with bounds checking
    exec(&emu, bytes_read, debug_level);
    // Print final state
    printf("===== EXECUTION COMPLETED =====\n");
    printf("Final register A value: 0x%X (%d)\n", emu.reg.a, emu.reg.a);
    printf("Final register B value: 0x%X (%d)\n", emu.reg.b, emu.reg.b);
    printf("Final output port value: 0x%X (%d)\n", emu.port.out, emu.port.out);
    printf("Flag register: %d\n", emu.reg.fr);

    return 0;
}