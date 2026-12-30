/* Tres Caidas - PS3 port scaffold (BUILD 0)
 * Verifies the PS3 toolchain (ps3dev/PSL1GHT) is wired for this project.
 * Replace this with the real port: renderer (RSX), input, audio, gameplay.
 */
#include <stdio.h>
#include <stdlib.h>
#include <sys/process.h>
#include <io/pad.h>
#include <rsx/rsx.h>

SYS_PROCESS_PARAM(1001, 0x100000);

int main(void) {
    printf("Tres Caidas PS3 port scaffold\n");
    padInfo padinfo;
    ioPadGetInfo(&padinfo);
    printf("pads connected: %d\n", padinfo.status[0]);
    /* TODO: init RSX, load assets, run game loop */
    return 0;
}
