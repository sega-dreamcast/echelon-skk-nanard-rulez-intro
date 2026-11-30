/* Controller polling for the intro, on top of Nanard's bare-metal maple
   code (maple.s / maple.h from gagaintro; maple.s has one fix for modern
   gas in maple_set_timeout). */
#include "dc.h"
#include "maple.h"

static uint8 controller;

/* Scans the maple bus once and remembers the first controller. */
void pad_init(void) {
	maple_init();
	controller = maple_controller_addr();
}

/* Buttons held on the first controller, active high: PAD_START, PAD_A
   (the maple buttons are active low). 0 without a controller. */
#define PAD_START	1
#define PAD_A		2

unsigned int pad_buttons(void) {
	cont_cond_t cond;
	unsigned int held = 0;

	if (!controller)
		return 0;
	if (cont_get_cond(controller, &cond))
		return 0;
	if (!(cond.buttons & CONT_START))
		held |= PAD_START;
	if (!(cond.buttons & CONT_A))
		held |= PAD_A;
	return held;
}
