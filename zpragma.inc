// The stack is at the top of main memory, below the banks at 0xC000.
#pragma output REGISTER_SP = 0xBFE0
#pragma output CLIB_MALLOC_HEAP_SIZE = 0
#pragma output CLIB_STDIO_HEAP_SIZE = 0
#pragma output CLIB_EXIT_STACK_SIZE = 1
// WORKAROUND(z88dk #3217): the plain form is no origin. With the page number in
// bits 16-23 of a bank's origin, an array in it makes z80asm warn "integer range".
#pragma output CRT_ORG_BANK_16 = 0xC000
#pragma output CRT_ORG_BANK_17 = 0xC000
