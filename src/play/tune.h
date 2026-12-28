/* The title tune. In bank play only. */
#ifndef TUNE_H
#define TUNE_H

#include <stdint.h>

#define TUNE_TICK 6             /* of the clock: the original does 50.9 ticks a second */

void tune_begin(void);
uint8_t tune_frame(void);
void tune_end(void);

#endif
