/*
 * SIMP simulator
 * Usage:
 *   sim.exe memin.txt diskin.txt irq2in.txt memout.txt regout.txt trace.txt hwregtrace.txt
 *           cycles.txt leds.txt display7seg.txt diskout.txt monitor.txt monitor.yuv
 *
 * TODO: describe your design here.
 */
#include <stdio.h>
#include <stdlib.h>

int main(int argc, char *argv[])
{
    if (argc != 14) {
        fprintf(stderr, "usage: %s memin.txt diskin.txt irq2in.txt memout.txt regout.txt trace.txt "
                        "hwregtrace.txt cycles.txt leds.txt display7seg.txt diskout.txt monitor.txt monitor.yuv\n", argv[0]);
        return 1;
    }

    /* TODO: read memin.txt, diskin.txt and irq2in.txt */

    /* TODO: fetch - decode - execute loop until halt
     *       (interrupts, timer, disk, leds, 7-segment display and monitor) */

    /* TODO: write all the output files */

    return 0;
}
