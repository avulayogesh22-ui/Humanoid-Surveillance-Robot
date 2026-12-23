// Educational reference logic. Adapt inputs and outputs to your board.
#include <stdint.h>
#include <stdbool.h>

// Motion watchdog for a remote-control demonstration.
int16_t drive(int16_t command, uint32_t elapsed_ms, bool enabled) {
    if (!enabled || elapsed_ms >= 250) return 0;
    if (command > 100) return 100;
    if (command < -100) return -100;
    return command;
}

#ifdef TEST
#include <assert.h>
int main(void) {
    assert(drive(120,10,1)==100 && drive(80,250,1)==0 && drive(-30,10,0)==0);
    return 0;
}
#endif