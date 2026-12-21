/* Hop Merdes sur DC */
#include "dc.h"
#include "plasmaDC.h"
#include "fmath.h"

float atn(float x, int n) {
	float alpha = 0;
	int k;
	float signe = 1.0;
	float x2 = x*x;
	if(x==1.0) return (PI/4);
	if(x>1.0) return ( PI/2 - atn(1.0/x, n) );
	if(x<0.0) return ( 0.0 - atn(0.0-x, n) );
	for(k=0;k<n;k++) {
		alpha += signe*x/(2*k+1);	/* x^(2k+1) / (2k+1) */
		x *= x2;
		signe *= -1.0;
	}
	return alpha;
}

float angle(float x, float y) {
	if(x==0.0) return y>0.0 ? PI/2.0 : PI/(-2.0) ;
	if (x<0.0) {
	  return PI-atn(0.0-y/x, 35);
	}
	return atn(y/x, 35);
}

const unsigned short pal_stars[5] = { 0x7bef, 0x9cf3, 0xbdf7, 0xdefb, 0xffff};
/* Work area in free RAM far above the loaded image (memory map: see
   RAM_BUFFER below): the embedded height maps no longer fit under
   0x8c020000. */
float * sintab = (float *)0x8c700000;
unsigned short palette[256] ;

/* Genere une palette "rainbow" ripped :) */
void generepalettealacon() {
	int i = 0;
	int j = 0;
	while(j<31)
		palette[i++] = _565(31,2*(j++),0);
	palette[i++] = _565(31,63,0);
	while(j>0)
		palette[i++] = _565(j--,63,0);
	palette[i++] = _565(0,63,0);
	while(j<31)
		palette[i++] = _565(0,63,j++);
	palette[i++] = _565(0,63,31);
	while(j>0)
		palette[i++] = _565(0,2*(j--),31);
	palette[i++] = _565(0,0,31);
	while(j<31)
		palette[i++] = _565(j++,0,31);
	palette[i++] = _565(31,0,31);
	while(j>0)
		palette[i++] = _565(31,0,j--);
	palette[i++] = _565(31,0,0);

	while(i<256) palette[i++] = 0xffff;
}

/* Starfield a la noix */
void dc_stars(unsigned short * buffer, short * stars, int xsize, int ysize, unsigned int nstars) {
	unsigned int i, offset;
	for(i=0; i<nstars*2; i+=2) {
		offset = stars[i] + xsize*stars[i+1];
		buffer[offset] = 0;
		if ( (stars[i] += (i*5/(nstars*2)+1) ) > xsize)
			stars[i]=0;
		offset = stars[i] + xsize*stars[i+1];
		buffer[offset] = pal_stars[i*5/(nstars*2)];
	}
}

/* Precalc pour le bump */
void dc_envmap_precalc(unsigned char * envmap) {
	int x, y;
	float nx, ny, nz;
	for (y=0; y<256; y++)
	    for(x=0; x<256; x++) {
	    	nx = (x - 128.0)/128.0;
	    	ny = (y - 128.0)/128.0;
	    	nz = 1.0 - fsqrt(nx*nx + ny*ny);
	    	if(nz<0.0) nz = 0.0;
	    	if(nz>1.0) nz = 1.0;
	    	envmap[x + (y<<8)] = nz * 255;
	    }
}

/* The dump */
void dc_bump(unsigned short * buffer, unsigned char * envmap, unsigned char * bumpmap, int lightx, int lighty) {
	int x, y, nx, ny;
	int dx, dy;
	unsigned int offset;
	unsigned char pix;
	offset = 0;
	for(y=0; y<200; y++) {
	    dy = lighty - y + 128;
    	    dx = lightx + 128;
    	    for (x=0; x<320; x++) {
	    	nx = (bumpmap[offset+1] - bumpmap[offset-1] + dx);// & 0xff;
	    	ny = (bumpmap[offset+320] - bumpmap[offset-320] + dy);// & 0xff;
//	    	if ( ((nx & 0xffffff00)!=0) || ((ny & 0xffffff00)!=0) )
	    	if ( ((unsigned int)nx > 255) || ((unsigned int)ny > 255) )
	    		buffer[offset++] = 0x0000;
	    	else {
	    		pix = envmap[nx + (ny<<8)];
	    		buffer[offset++] = ((pix<<8) & 0xf800) + ((pix<<3) & 0x07e0) + ((pix>>3) & 0x001f);
	    	}
		dx--;
	    }
	}
}

/* Printage de caractere AMIGA a l'ecran */
extern unsigned char nndtabl[];
void writechar(char c, int x, int y, int xsize, unsigned short * screen) {
	int i, j;
	unsigned char * p;
	unsigned char tmp;
	p = nndtabl + 8*(c-32);
	screen += x + y*xsize;
	for(i=0; i<8; i++) {
		tmp = *(p++) ;
		for(j=0; j<8; j++) {
			if(tmp&0x80) *screen = palette[(x+j+y+i)%192]; //*screen = 0xffff;
			// else *screen = 0x001f;
			screen++;
			tmp = tmp << 1;
		}
		screen += xsize - 8 ;
	}
}

/* printage de chaines... */
void writestring(char *str, int x, int y, int xsize, unsigned short * screen) {
	char c;
	while( (c = *(str++)) ) {
	    if (c == 10) {
	    	x = 0;
	    	y += 8;
	    }
	    else {	
		writechar(c, x, y, xsize, screen);
		x += 8;
	    }	
	}
}

/* writestring() goes back to column 0 on '\n', so only the first line of a
   text drawn at x > 0 is indented. This one goes back to the starting x. */
static void writestring_at(char *str, int x, int y, int xsize, unsigned short * screen) {
	int x0 = x;
	char c;
	while ((c = *(str++))) {
		if (c == 10) {
			x = x0;
			y += 8;
		} else {
			writechar(c, x, y, xsize, screen);
			x += 8;
		}
	}
}

/* effet ducon */
void effet(int t, unsigned short *dest, unsigned short *src) {
	int x, y;
	int x2, y2;
	float dist, alpha;
	for(y=-120;y<120;y++) {
	  for(x=-160;x<160;x++) {
	    dist = fsqrt(x*x + y*y);
	    alpha = angle(x,y);
	    x2 = fcos(alpha)*(dist+3.0*fsin(dist/5.0));
	    y2 = fsin(alpha)*(dist+3.0*fsin(dist/5.0));
 	    dest[x+160+320*(y+120)] = src[x2+160+320*(y2+120)];
	  }
	}
}

/* ====================================================================== */
/* ====================================================================== */
/* ====================================================================== */
/* ====================================================================== */
char pof[] = "     ____   ___   __ ___   __\n    /    > |   | /  >   | /  >\n   <  ._/__|   |/  /|   |/  /\n    \\____  \\       \\|       \\\n   /     '  >  ,    \\   ,    \\\n  <________/___|\\____>__|\\____>\n                               nnd\n 'Fighting The Stressos Forever'";

/* ====================================================================== */
/* "Finished" version of main(), added in 2026:                          */
/*  - no more border colour CPU meter (red/black/blue band on the left)   */
/*  - double buffering in VRAM, so frames are flipped on vblank           */
/*  - the whole sequence loops forever instead of freezing at the end    */
/*  - each loop ends with the plasma of plasmaDC.s (unused in intro.c),   */
/*    finished in plasma_final.s with its green and blue components      */
/*  - the missing TEXTURE.RAW height map is replaced by the ASCII logo   */
/*    and, on the next loops, by Jibe's "DC RulZ", "PS2 Sucks", "ASS"     */
/*    and Echelon logo                                                   */
/*  - the last screen (effet() + math test curves) becomes an animated   */
/*    ripple of the last bump frame                                      */
/*  - each loop ends with nanard's snow (neige.s, finished in            */
/*    neige_final.c)                                                     */
/*  - 0.5 s fade through black between the parts; the bump part opens  */
/*    with its light coming in from off screen, bump -> ripple is a cut  */
/*  - START leaves the intro, A skips to the next part                 */
/*  - a 6th part, credits under JiBe's Echelon logo, after the snow     */
/* ====================================================================== */

#define USE_LOGO_BUMPMAP 1

#define VRAM_BASE	0xa5000000
#define FB_OFFSET_A	0x000000	/* first frame buffer, offset in VRAM */
#define FB_OFFSET_B	0x080000	/* second one, far enough from the first */
#define FB_R_SOF1	(*(volatile unsigned long *)0xa05f8050)
#define FB_R_SOF2	(*(volatile unsigned long *)0xa05f8054)
#define LINE_BYTES	(320*2)

#ifdef KEEP_CALLER_VIDEO_MODE
/* Built with -DKEEP_CALLER_VIDEO_MODE when the intro is started by a menu
   that has already set the video mode for the cable and the TV (make disc).
   dc_init_video320() writes NTSC 60 Hz timings whatever the region: a PAL
   TV loses the picture for a moment, at start and again on exit. Here the
   timings of the caller are kept and only the frame buffer read changes:
   320x240 RGB565 with pixel doubling (and line doubling on VGA), centred
   in the display area. On a PAL display the picture has black bands above
   and below, and the intro runs at 50 frames per second. */
#define FB_R_CTRL	(*(volatile unsigned long *)0xa05f8044)
#define FB_R_SIZE	(*(volatile unsigned long *)0xa05f805c)
#define SPG_CONTROL	(*(volatile unsigned long *)0xa05f80d0)
#define SPG_VBLANK	(*(volatile unsigned long *)0xa05f80dc)
#define VO_CONTROL	(*(volatile unsigned long *)0xa05f80e8)
#define VO_STARTY	(*(volatile unsigned long *)0xa05f80f0)

/* Both fields read the same lines when the caller's mode is interlaced */
#define SOF2_DELTA	0

static unsigned long caller_vo_starty, caller_vblank;

static void keep_video320(void) {
	unsigned long size = FB_R_SIZE;
	unsigned long lines = ((size >> 10) & 0x3ff) + 1;	/* per field */
	int interlaced = (SPG_CONTROL & 0x10) != 0;
	int vga = !interlaced && lines >= 400;
	unsigned long shown = vga ? 480 : 240;
	unsigned long off = lines > shown ? (lines - shown) / 2 : 0;

	caller_vo_starty = VO_STARTY;
	caller_vblank = SPG_VBLANK;
	dc_waitvbl();
	FB_R_SOF1 = 0;
	FB_R_SOF2 = 0;
	FB_R_SIZE = (1 << 20) | ((240 - 1) << 10) | (320*2/4 - 1);
	VO_CONTROL |= 0x100;				/* pixel double */
	if (off) {
		/* Move the picture down and the border with it */
		VO_STARTY = caller_vo_starty + ((off << 16) | off);
		SPG_VBLANK = caller_vblank + (off << 16) - off;
	}
	/* RGB565, display on, line double on VGA, other bits kept */
	FB_R_CTRL = (FB_R_CTRL & ~0x0eUL) | (1 << 2) | (vga ? 0x02 : 0) | 0x01;
}

/* Called by intro_exit() after dc_restore_video_regs(), which does not
   write VO_STARTY back */
void keep_video_restore(void) {
	VO_STARTY = caller_vo_starty;
	SPG_VBLANK = caller_vblank;
}
#else
#define SOF2_DELTA	LINE_BYTES
#endif

/* Memory map:
     0x8c010000  loaded image (code, data, music, height maps), below 0x8c100000
     0x8c100000  RAM_BUFFER, 320x240x2 (150 KB)
     0x8c200000  RIPPLE_FRAME, 320x240x2 (150 KB)
     0x8c400000  BUMPMAP, 320x200 + margins and blur scratch area
     0x8c500000  RIPPLE_TABLE, 900 KB
     0x8c600000  exit payload copy (exit.c)
     0x8c700000  sintab, 256 floats (1 KB)
     0x8c710000  STAR_TABLE / ENVMAP, 64 KB */
#define RAM_BUFFER	((unsigned short *)0x8c100000)
#define RIPPLE_FRAME	((unsigned short *)0x8c200000)	/* ripple output, 150 KB */
#define STAR_TABLE	((short *)0x8c710000)
#define ENVMAP		((unsigned char *)0x8c710000)
#define BUMPMAP		((unsigned char *)0x8c400000)

static unsigned long back_offset = FB_OFFSET_B;

static unsigned short *back_buffer(void) {
	return (unsigned short *)(VRAM_BASE + back_offset);
}

/* Show the back buffer on the next vblank and swap the buffers */
#define PAD_START	1	/* pad_buttons() bits, see pad.c */
#define PAD_A		2
unsigned int pad_buttons(void);
void intro_exit(void);

/* A: skip to the next part. Set on a new press of A only, so holding the
   button skips a single part; each part reads it with skip_part(). */
static int skip_request = 0;
static int a_held = 0;

/* Called once per frame: also the place where START and A are checked */
static void flip(void) {
	unsigned int buttons = pad_buttons();

	if (buttons & PAD_START)
		intro_exit();
	if ((buttons & PAD_A) && !a_held)
		skip_request = 1;
	a_held = (buttons & PAD_A) != 0;
	dc_waitvbl();
	FB_R_SOF1 = back_offset;
	FB_R_SOF2 = back_offset + SOF2_DELTA;
	back_offset = (back_offset == FB_OFFSET_A) ? FB_OFFSET_B : FB_OFFSET_A;
}

/* Fade through black between the parts: 0.5 s in at the start of each part,
   0.5 s out at its end, inside the part's own frames (durations unchanged).
   Brightness k goes from 0 (black) to 16 (unchanged). The fade in and the
   fade out can be left out (FADE_IN / FADE_OUT) for a direct cut: the
   ripple starts on the last bump frame, so bump -> ripple is not faded. */
#define FADE_FRAMES	30
#define FADE_IN		1
#define FADE_OUT	2
#define FADE_BOTH	(FADE_IN | FADE_OUT)

static int fade_level(unsigned int frame, unsigned int frames, int fades) {
	unsigned int k = 16;
	unsigned int in = frame * 16 / FADE_FRAMES;
	unsigned int out = (frames - 1 - frame) * 16 / FADE_FRAMES;
	if ((fades & FADE_IN) && in < k)
		k = in;
	if ((fades & FADE_OUT) && out < k)
		k = out;
	return (int)k;
}

/* Called after each frame of a part: on A, returns the frame to go on from
   so that the part ends now, through its own fade out when it has one (and
   from the current brightness when A comes during the fade in). */
static unsigned int skip_part(unsigned int frame, unsigned int frames, int fades) {
	unsigned int end;

	if (!skip_request)
		return frame;
	skip_request = 0;
	if (!(fades & FADE_OUT))
		end = frames - 1;			/* direct cut */
	else if ((fades & FADE_IN) && frame < FADE_FRAMES)
		end = frames - 1 - frame;		/* same brightness, going down */
	else
		end = frames - FADE_FRAMES;
	return frame < end ? end : frame;
}

/* Copies pixels RGB565 pixels from src to dst (they may be the same buffer)
   with brightness k/16, two pixels per longword. Plain copy when k is 16. */
static void copy_faded(unsigned short *dst, unsigned short *src, int pixels, int k) {
	unsigned long *d = (unsigned long *)dst;
	unsigned long *s = (unsigned long *)src;
	int i;

	if (k >= 16) {
		if (dst != src)
			dc_memcpy(dst, src, pixels/2);
		return;
	}
	for (i = 0; i < pixels/2; i++) {
		unsigned long p = *s++;
		unsigned long r = (((p >> 11) & 0x001f001f) * k) >> 4;
		unsigned long g = (((p >> 5) & 0x003f003f) * k) >> 4;
		unsigned long b = ((p & 0x001f001f) * k) >> 4;
		*d++ = ((r & 0x001f001f) << 11) | ((g & 0x003f003f) << 5) | (b & 0x001f001f);
	}
}

static void clear_long(void *dest, int bytes) {
	long *p = (long *)dest;
	int i;
	for (i = 0; i < bytes/4; i++)
		*p++ = 0;
}

/* Height map for the bump: the ASCII logo drawn with the Amiga font, then blurred */
static void build_bumpmap(unsigned char *map) {
	unsigned char *tmp = map + 320*204;	/* scratch area right after the map */
	const char *s = pof;
	int x = 24, y = 68;
	int i, j, pass;

	clear_long(map - 320*2, 320*206*2);
	while (*s) {
		char c = *s++;
		if (c == 10) {
			x = 24;
			y += 8;
			continue;
		}
		{
			unsigned char *glyph = nndtabl + 8*(c-32);
			for (i = 0; i < 8; i++)
				for (j = 0; j < 8; j++)
					if (glyph[i] & (0x80 >> j))
						map[(y+i)*320 + x+j] = 255;
		}
		x += 8;
	}
	/* Two 3x3 box blur passes give a smooth relief */
	for (pass = 0; pass < 2; pass++) {
		for (i = 1; i < 199; i++)
			for (j = 1; j < 319; j++) {
				unsigned char *p = map + i*320 + j;
				tmp[i*320 + j] = (p[-321] + p[-320] + p[-319] + p[-1] + p[0] + p[1]
						 + p[319] + p[320] + p[321]) / 9;
			}
		for (i = 1; i < 199; i++)
			for (j = 1; j < 319; j++)
				map[i*320 + j] = tmp[i*320 + j];
	}
}

/* Height maps converted from Jibe's graphics (bumpmaps.s, gfx2bump.py) */
extern unsigned char bump_dcrulz[], bump_ps2[], bump_ass[], bump_echelon[];

/* Copies a ready-made 320x200 height map, with the same cleared 2-line
   margins above and below as build_bumpmap() (dc_bump() reads them) */
static void load_bumpmap(unsigned char *map, unsigned char *src) {
	clear_long(map - 320*2, 320*2);
	clear_long(map + 320*200, 320*2);
	dc_memcpy(map, src, 320*200/4);
}

/* One height map per loop: logo, "DC RulZ", "PS2 Sucks", "ASS", Echelon, again */
static void select_bumpmap(unsigned char *map, unsigned int loop) {
	switch (loop % 5) {
	case 0:	build_bumpmap(map); break;
	case 1:	load_bumpmap(map, bump_dcrulz); break;
	case 2:	load_bumpmap(map, bump_ps2); break;
	case 3:	load_bumpmap(map, bump_ass); break;
	default: load_bumpmap(map, bump_echelon); break;
	}
}

/* Animated version of effet(): per pixel distance and direction are computed
   once (atn() is far too slow to run every frame), then each frame only the
   wave table depends on t. Source is the 320x200 bump frame. */
#define RIPPLE_TABLE	((float *)0x8c500000)	/* 3 floats per pixel, 900 KB */

static void ripple_precalc(void) {
	float *tbl = RIPPLE_TABLE;
	float alpha;
	int x, y;
	for (y=-120; y<120; y++)
		for (x=-160; x<160; x++) {
			alpha = angle(x, y);
			*tbl++ = fsqrt(x*x + y*y);
			*tbl++ = fcos(alpha);
			*tbl++ = fsin(alpha);
		}
}

static void ripple(int t, unsigned short *dest, unsigned short *src) {
	float wave[256];
	float *tbl = RIPPLE_TABLE;
	float r;
	int i, sx, sy;

	for (i=0; i<256; i++)
		wave[i] = 3.0*fsin(i/5.0 - t/8.0);
	for (i=0; i<320*240; i++) {
		r = tbl[0] + wave[(int)tbl[0] & 0xff];
		sx = (int)(tbl[1]*r) + 160;
		sy = (int)(tbl[2]*r) + 100;
		tbl += 3;
		if ((unsigned int)sx < 320 && (unsigned int)sy < 200)
			*dest++ = src[sx + 320*sy];
		else
			*dest++ = 0;
	}
}

/* Exit on START (pad.c, exit.c) */
void exit_payload_save(void);
extern char bss_start[] __asm__("__bss_start");	/* from dc.ld */
extern char bss_end[] __asm__("_end");
void pad_init(void);

/* Background music: menu14.s3m played by the AICA S3M player (spu.c, music.s) */
void run_s3m(void *s3m, unsigned long s3msize);
extern unsigned char music_s3m[];
extern unsigned long music_s3m_size;

/* Snow: neige.s finished in C (neige_final.c) */
void snow_init(void);
void snow_step(unsigned short *buffer);

/* Bump part entry: the light comes in from off screen over 1 second */
#define LIGHT_ENTRY_FRAMES	60
#define LIGHT_ENTRY_DIST	600	/* start 600 pixels left of its path */
/* ...and its end: glides to the centre over 1 s (0.33 s after A), then
   holds for 0.25 s */
#define LIGHT_CENTRE_FRAMES	60
#define LIGHT_SKIP_FRAMES	20
#define LIGHT_HOLD_FRAMES	15
#define LIGHT_CENTRE_START	(60*9 - LIGHT_HOLD_FRAMES - LIGHT_CENTRE_FRAMES)

/* ------------------------------------------------------------------------ */
/* Credits: JiBe's Echelon logo fixed on top, the text scrolls up below it */
/* in the Amiga font and the rainbow palette, like the rest of the intro    */
/* ------------------------------------------------------------------------ */
/* Under the SKK logo (pof, see credits_draw()) */
static char *credits_text[] = {
	"SKK / Nanard RuleZ!",
	"an Echelon test intro",
	"",
	"Code ........ nanard / Volk0r",
	"Graphics ............... JiBe",
	"Music ....... 4-mat / Anarchy",
	"S3M player ..... Megan Potter",
	"DC code .... HeroZero, Marcus",
	"",
	"Rebuilt in 2026 by DreamAgain",
	"from the published sources:",
	"every effect found in the",
	"original repository put",
	"together in one nice intro!",
	"",
	"***",
	"",
	"Press A to skip to the next part",
	"or START to exit.",
	"",
	"***",
	"",
	"Thanks for watching!",
	0
};

extern unsigned short credits_logo[];	/* 320x64 RGB565 (credits_logo.s) */
#define CREDITS_LOGO_H		64
#define CREDITS_TOP		76	/* scrolling area: lines CREDITS_TOP.. */
#define CREDITS_BOTTOM		208	/* ..CREDITS_BOTTOM-1 */
#define CREDITS_BAND_Y		216	/* band in the logo's colour, to the bottom */
#define CREDITS_LINE		12	/* line spacing */
#define CREDITS_SPEED		3	/* frames per scrolled pixel (20 px/s) */

/* The SKK logo (pof) opens the credits: lines 8 pixels apart as in the
   starfield part, drawn as one block centred on its widest line */
static int pof_lines(void) {
	int n = 1;
	char *s;
	for (s = pof; *s; s++)
		if (*s == 10)
			n++;
	return n;
}

static int pof_width(void) {
	int w = 0, len = 0;
	char *s;
	for (s = pof; ; s++) {
		if (*s == 10 || *s == 0) {
			if (len > w)
				w = len;
			len = 0;
			if (!*s)
				return w;
		} else
			len++;
	}
}

#define CREDITS_POF_GAP		16	/* between the SKK logo and the text */

/* Height of everything that scrolls: SKK logo, gap, text */
static int credits_height(void) {
	int n = 0;
	while (credits_text[n])
		n++;
	return pof_lines()*8 + CREDITS_POF_GAP + n*CREDITS_LINE;
}

/* One Amiga font character, scale times bigger, only the pixel rows
   between ymin and ymax-1 (writechar() has no clipping) */
static void writechar_clip(char c, int x, int y, int scale, int ymin, int ymax,
			   unsigned short *screen) {
	unsigned char *p = nndtabl + 8*(c-32);
	int i, j, sy, sx;

	for (i = 0; i < 8*scale; i++) {
		int py = y + i;
		unsigned char bits = p[i / scale];
		if (py < ymin || py >= ymax)
			continue;
		for (j = 0; j < 8*scale; j++) {
			sx = x + j;
			sy = py;
			if (bits & (0x80 >> (j / scale)))
				screen[sy*320 + sx] = palette[(sx + sy) % 192];
		}
	}
}

/* A line of text centred on the 320 pixel screen */
static void writeline_clip(char *s, int y, int scale, int ymin, int ymax,
			   unsigned short *screen) {
	int len = 0, x;
	while (s[len])
		len++;
	x = (320 - len*8*scale) / 2;
	while (*s) {
		if (*s != ' ')
			writechar_clip(*s, x, y, scale, ymin, ymax, screen);
		x += 8*scale;
		s++;
	}
}

/* Frame t of the credits: the text starts just below the scrolling area
   and moves up one pixel every CREDITS_SPEED frames */
static void credits_draw(unsigned int t, unsigned short *screen) {
	int i, y0 = CREDITS_BOTTOM - (int)(t / CREDITS_SPEED);

	dc_memcpy(screen, credits_logo, 320*CREDITS_LOGO_H*2/4);
	clear_long(screen + 320*CREDITS_LOGO_H, 320*(240 - CREDITS_LOGO_H)*2);
	/* the logo's background band again at the bottom, to frame the text */
	for (i = CREDITS_BAND_Y*320; i < 240*320; i++)
		screen[i] = credits_logo[0];
	/* SKK logo */
	{
		int x0 = (320 - pof_width()*8) / 2, x = x0, y = y0;
		char *s;
		for (s = pof; *s; s++) {
			if (*s == 10) {
				x = x0;
				y += 8;
				continue;
			}
			if (*s != ' ' && y + 8 > CREDITS_TOP && y < CREDITS_BOTTOM)
				writechar_clip(*s, x, y, 1, CREDITS_TOP, CREDITS_BOTTOM, screen);
			x += 8;
		}
	}
	y0 += pof_lines()*8 + CREDITS_POF_GAP;
	for (i = 0; credits_text[i]; i++) {
		int y = y0 + i*CREDITS_LINE;
		if (y + 8 > CREDITS_TOP && y < CREDITS_BOTTOM)
			writeline_clip(credits_text[i], y, 1, CREDITS_TOP, CREDITS_BOTTOM, screen);
	}
}

int main() {
	unsigned int j;
	unsigned int loop = 0;
	long * p1;

	/* First of all: move an appended exit payload out of .bss (exit.c) */
	exit_payload_save();
	/* crt0 does not clear .bss (the payload lies there until now): do it
	   here, or skip_request, a_held... start with whatever the loader or
	   the payload left in RAM (a non-zero skip_request skipped the
	   starfield on the first frame) */
	clear_long(bss_start, bss_end - bss_start);
	/* Video state to put back on exit, and the controller for START */
	dc_save_video_regs();
	pad_init();

	/* Start the music once: the ARM player then loops it on its own */
	run_s3m(music_s3m, music_s3m_size);

#ifdef KEEP_CALLER_VIDEO_MODE
	/* Black first frame buffer before it is shown */
	clear_long((void *)(VRAM_BASE + FB_OFFSET_A), 320*240*2);
	dc_set_border(0,0,0);
	keep_video320();
#else
	dc_init_video320(dc_check_cable(),1);
	dc_set_border(0,0,0);
#endif

	precalc_sincos(sintab);
	generepalettealacon();
	ripple_precalc();

	clear_long((void *)(VRAM_BASE + FB_OFFSET_A), 320*240*2);
	clear_long((void *)(VRAM_BASE + FB_OFFSET_B), 320*240*2);
	FB_R_SOF1 = FB_OFFSET_A;
	FB_R_SOF2 = FB_OFFSET_A + SOF2_DELTA;
	back_offset = FB_OFFSET_B;

	for (;;) {
		clear_long(RAM_BUFFER, 320*240*2);

		p1 = (long *)STAR_TABLE;
		for (j=0; j<1000; j++)
			*p1++ = (dc_nndrandom() & 0x00ff00ff);

		/* Starfield :=) */
		for (j=0; j<60*10; j++) {
			dc_stars(RAM_BUFFER, STAR_TABLE, 320, 240, 1000);
			writestring(pof, 0, 0, 320, RAM_BUFFER);
			copy_faded(back_buffer(), RAM_BUFFER, 320*240, fade_level(j, 60*10, FADE_BOTH));
			flip();
			j = skip_part(j, 60*10, FADE_BOTH);
		}

		dc_envmap_precalc(ENVMAP);
#if USE_LOGO_BUMPMAP
		select_bumpmap(BUMPMAP, loop++);
#endif
		/* BUMP: 200 lines centered, the 20 lines above and below stay black */
		clear_long((void *)(VRAM_BASE + FB_OFFSET_A), 320*240*2);
		clear_long((void *)(VRAM_BASE + FB_OFFSET_B), 320*240*2);
		/* No fade here: the light comes in from the left, from far enough
		   away that nothing is lit (the spot is 128 pixels wide and the
		   height map slope at most 255), and eases into its usual path
		   (quadratic ease out: no jump in position or speed). At the end
		   it glides to the centre of the picture and stays there, so the
		   last frame, which the ripple uses, is lit in the middle. The
		   change to the ripple stays a direct cut. */
		{
		unsigned int frames = 60*9;
		unsigned int cstart = LIGHT_CENTRE_START, cframes = LIGHT_CENTRE_FRAMES;
		for (j=0; j<frames; j++) {
			float lx = 160+160*sintab[(j/2)&0xff];
			float ly = 100+sintab[j&0xff]*100;
			if (j < LIGHT_ENTRY_FRAMES) {
				int e = LIGHT_ENTRY_FRAMES - j;
				lx -= LIGHT_ENTRY_DIST * e * e / (LIGHT_ENTRY_FRAMES * LIGHT_ENTRY_FRAMES);
			}
			if (j >= cstart) {
				/* smoothstep from the light's path to the centre, then hold */
				float t = (float)(j - cstart + 1) / cframes;
				float w;
				if (t > 1.0)
					t = 1.0;
				w = t*t*(3.0 - 2.0*t);
				lx += (160 - lx) * w;
				ly += (100 - ly) * w;
			}
			dc_bump(RAM_BUFFER, ENVMAP, BUMPMAP, (int)lx, (int)ly);
			dc_memcpy(back_buffer() + 320*20, RAM_BUFFER, 320*200*2/4);
			flip();
			/* A: a quick glide to the centre and the hold, then the ripple
			   (it ripples the last frame, so the light must be centred) */
			if (skip_request) {
				skip_request = 0;
				if (j + 1 < cstart) {
					cstart = j + 1;
					cframes = LIGHT_SKIP_FRAMES;
					frames = cstart + cframes + LIGHT_HOLD_FRAMES;
				}
			}
		}
		}

		/* Final part: the last bump frame ripples like water for 8 seconds.
		   This is effet() with its unused "t" parameter brought to life;
		   the math test curves of the original are left out. */
		for (j=0; j<60*8; j++) {
			ripple(j, RIPPLE_FRAME, RAM_BUFFER);
			writestring(pof, 0, 0, 320, RIPPLE_FRAME);
			writestring_at("Nanard RuleZ!\n/\\/\\/\\", 32, 200, 320, RIPPLE_FRAME);
			/* drawn in RAM, then one faded copy: fading in place in video
			   RAM (slow to read) dropped frames during the fade out */
			copy_faded(back_buffer(), RIPPLE_FRAME, 320*240, fade_level(j, 60*8, FADE_OUT));
			flip();
			j = skip_part(j, 60*8, FADE_OUT);
		}

		/* "plasma": plasmaDC.s, commented out in intro.c (it opened the
		   intro there), added here as the closing part, 6 seconds */
		for (j=0; j<60*6; j++) {
			dc_plasma(RAM_BUFFER, 320, 240);
			copy_faded(back_buffer(), RAM_BUFFER, 320*240, fade_level(j, 60*6, FADE_BOTH));
			flip();
			j = skip_part(j, 60*6, FADE_BOTH);
		}

		/* Snow: neige.s finished (neige_final.c), 25 seconds. The logo
		   and "Nanard RuleZ!" are the obstacles the snow piles up on. */
		clear_long(RAM_BUFFER, 320*240*2);
		writestring_at(pof, 24, 90, 320, RAM_BUFFER);
		writestring_at("Nanard RuleZ!", 100, 170, 320, RAM_BUFFER);
		/* Ground line in the rainbow palette, above the TV overscan, for the
		   snow to pile up on. No palette entry is black, SNOW_COLOR or
		   SNOW_FALL, so the snow always takes it as an obstacle. */
		for (j=0; j<320; j++) {
			RAM_BUFFER[226*320 + j] = palette[j % 192];
			RAM_BUFFER[227*320 + j] = palette[j % 192];
		}
		snow_init();
		for (j=0; j<60*25; j++) {
			snow_step(RAM_BUFFER);
			copy_faded(back_buffer(), RAM_BUFFER, 320*240, fade_level(j, 60*25, FADE_BOTH));
			flip();
			j = skip_part(j, 60*25, FADE_BOTH);
		}

		/* Credits: scroller, long enough for the whole text to go from
		   the bottom of the scrolling area to past its top (about 24 s) */
		{
			unsigned int frames = (CREDITS_BOTTOM - CREDITS_TOP
					       + credits_height()) * CREDITS_SPEED;
			for (j=0; j<frames; j++) {
				credits_draw(j, RAM_BUFFER);
				copy_faded(back_buffer(), RAM_BUFFER, 320*240, fade_level(j, frames, FADE_BOTH));
				flip();
				j = skip_part(j, frames, FADE_BOTH);
			}
		}
	}
	return 0;
}

/* ======================================================================== */
/* Workaround for GCC braindamage */
void atexit() { }
