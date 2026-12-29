/*
 * SIMP assembler
 * Usage: asm.exe program.asm memin.txt
 *
 * TODO: describe your design here (data structures, the two passes, error handling).
 */
#include <stdio.h>
#include <stdlib.h>

int main(int argc, char *argv[])
{
    if (argc != 3) {
        fprintf(stderr, "usage: %s program.asm memin.txt\n", argv[0]);
        return 1;
    }

    /* TODO: pass 1 - find the address of every label */

    /* TODO: pass 2 - encode the instructions and the .word directives */

    /* TODO: write the memory image to argv[2] */

    return 0;
}
