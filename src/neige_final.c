/* neige_final.c - snow effect for the intro.
 *
 * C rewrite of nanard's unfinished neige.s ("faire l'effet de la neige ki
 * tombe"), following its own design notes:
 *  - each flake is { x, y, count, pad } (4 shorts)
 *  - it falls in a zigzag driven by count mod 4: down, right, down, left
 *    (the "|  +-+  | +-+" drawing at the end of neige.s)
 *  - when the pixel below it is not black, it hits an obstacle: like sand,
 *    it first slides down a free diagonal, else it stays there (the snow
 *    piles up) and a new flake starts at the top.
 * Falling flakes are drawn in a near-white colour (SNOW_FALL) that is not an
 * obstacle: without that, flakes stuck to each other in mid-air and the
 * snow grew upward like coral instead of piling up.
 * neige.s stopped at "obstacle:	! attention !!!!" and never assembled
 * ("add #-??,r15"); the original file is left untouched.
 */

#include "dc.h"

#define SNOW_W		320
#define SNOW_H		240
#define SNOW_COLOR	0xffff	/* piled snow */
#define SNOW_FALL	0xffdf	/* falling flake: also white, but not an obstacle */
#define SOLID(v)	((v) != 0 && (v) != SNOW_FALL)
#ifndef SNOW_FLAKES
#define SNOW_FLAKES	800
#endif

typedef struct {
	unsigned short x, y, count, pad;	/* pad = frames to wait before falling */
} flake_t;

static flake_t flakes[SNOW_FLAKES];

static void flake_respawn(flake_t *f, int max_delay) {
	f->x = (unsigned int)dc_nndrandom() % SNOW_W;
	f->y = 0;
	f->count = (unsigned int)dc_nndrandom() & 3;
	f->pad = max_delay ? (unsigned int)dc_nndrandom() % max_delay : 0;
}

void snow_init(void) {
	int i;
	for (i = 0; i < SNOW_FLAKES; i++)
		flake_respawn(&flakes[i], 600);	/* start over 10 seconds */
}

/* One frame: move every flake inside buffer (320x240 RGB565) */
void snow_step(unsigned short *buffer) {
	int i;
	for (i = 0; i < SNOW_FLAKES; i++) {
		flake_t *f = &flakes[i];
		unsigned short *p, *below;
		int nx;

		if (f->pad) {
			f->pad--;
			continue;
		}
		p = buffer + f->y * SNOW_W + f->x;
		below = p + SNOW_W;

		/* obstacle: bottom line, or piled snow / text under the flake.
		   Like sand, it first slides down a free diagonal. */
		if (f->y >= SNOW_H - 1 || SOLID(below[0])) {
			int l = f->x > 0 && !SOLID(below[-1]);
			int r = f->x < SNOW_W - 1 && !SOLID(below[1]);
			if (f->y < SNOW_H - 1 && (l || r)) {
				if (*p == SNOW_FALL) *p = 0;
				f->x += (l && (!r || (f->count & 1))) ? -1 : 1;
				f->y++;
				if (buffer[f->y * SNOW_W + f->x] == 0)
					buffer[f->y * SNOW_W + f->x] = SNOW_FALL;
				continue;
			}
			*p = SNOW_COLOR;		/* it stays: the snow piles up */
			flake_respawn(f, 60);
			continue;
		}

		if (*p == SNOW_FALL)
			*p = 0;				/* erase the previous position */

		nx = f->x;
		switch (f->count) {
		case 1:		/* right */
			nx++;
			break;
		case 3:		/* left */
			nx--;
			break;
		default:	/* 0 and 2: down */
			f->y++;
			break;
		}
		/* a sideways step into something (or off screen) falls instead */
		if (nx != f->x) {
			if (nx < 0 || nx >= SNOW_W || SOLID(buffer[f->y * SNOW_W + nx]))
				f->y++;
			else
				f->x = nx;
		}
		if (buffer[f->y * SNOW_W + f->x] == 0)
			buffer[f->y * SNOW_W + f->x] = SNOW_FALL;
		f->count = (f->count + 1) & 3;
	}
}
