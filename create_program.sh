#!/bin/bash
echo -ne '\x20\x40\x05\x10\xE7\x90\xF8\xBF' > program.bin
echo "Created program.bin with instructions:"
echo "1. InA          (0x20) - Read input into register A"
echo "2. MovBA        (0x40) - Copy A to B (B now has original value)"
echo "3. AddB         (0x05) - Add B to A (doubles the value)"
echo "4. MovAB        (0x10) - Move result to B for output"
echo "5. Jmc 7        (0xE7) - If overflow, jump to instruction 7 (OutIm)"
echo "6. OutB         (0x90) - Output doubled value from B"
echo "7. Jmp 8        (0xF8) - Jump to end"
echo "8. OutIm 15     (0xBF) - Output maximum value (15) in case of overflow"

