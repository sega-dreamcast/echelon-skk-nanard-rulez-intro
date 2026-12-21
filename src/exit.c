/* Exit of the intro (START).

   Same convention as volkor's Echelon trainer menu (gagaintro) and Jelly
   intro: the program to run next (for example a small loader that returns
   to a menu) is appended to the intro binary, and the exit copies it to
   0x8c010000 and jumps to it with reloc() (TR_reloc.s, unchanged).

   Appended payload, right after the loaded image (_image_end in dc.ld):
       "GINEXIT\0"   8 bytes
       size          4 bytes, little endian
       binary        size bytes
   It is written by append_exit.py (make disc).

   Without a payload (dcload, plain nanard.bin) the exit returns to
   the caller through crt0_exit() (dcload EXIT syscall under dcload). */
#include "dc.h"

#define PAYLOAD_MAGIC0	0x454e4947UL	/* "GINE" */
#define PAYLOAD_MAGIC1	0x00544958UL	/* "XIT\0" */
#define PAYLOAD_MAX	0x00700000UL	/* reloc() copies itself to 0xace00000 */
/* Safe place for the payload while the intro runs: above the ripple table
   (0x8c500000-0x8c5e2000), uncached (P2) address. */
#define PAYLOAD_SAFE	((unsigned long *)0xac600000)
#define PAYLOAD_DEST	((unsigned long *)0x8c010000)

extern char image_end[];		/* end of the loaded image, from dc.ld */
void reloc(unsigned long *dest, unsigned long *source, unsigned long count);
void snd_init(void);
void crt0_exit(void);

#define AICA_REG(x)	(*(volatile unsigned long *)(0xa0700000 + (x)))
#define G2_FIFO		(*(volatile unsigned long *)0xa05f688c)

static void g2_fifo_wait(void) {
	int i;
	for (i = 0; i < 0x1800; i++)
		if (!(G2_FIFO & 0x11))
			break;
}

/* Silences the AICA for good (same steps as KOS spu_reset_chans):
   master volume 0, every channel keyed off with the fastest release,
   then ARM stopped and sound RAM cleared (snd_init). snd_stop_arm()
   alone left the voices running, and louder. */
static void aica_silence(void) {
	int i;

	g2_fifo_wait();
	AICA_REG(0x2800) = 0;
	for (i = 0; i < 64; i++) {
		if (!(i % 4))
			g2_fifo_wait();
		AICA_REG(0x80*i + 0x00) = 0x8000;	/* KYONEX, key off */
		AICA_REG(0x80*i + 0x14) = 0x1f;		/* release rate max */
	}
	snd_init();
	g2_fifo_wait();
	AICA_REG(0x2800) = 0x000f;
}

/* In .data, not .bss: the .bss lies on top of the payload header. */
static unsigned long payload_size __attribute__((section(".data"))) = 0;

/* Must run first in main(): .bss starts where the payload lies, so the
   payload is moved out of the way before anything writes there. */
void exit_payload_save(void) {
	unsigned long *src = (unsigned long *)((unsigned long)image_end | 0xa0000000);
	unsigned long size, i;

	if (src[0] != PAYLOAD_MAGIC0 || src[1] != PAYLOAD_MAGIC1)
		return;
	size = src[2];
	if (size == 0 || size > PAYLOAD_MAX)
		return;
	src += 3;
	for (i = 0; i < (size + 3) / 4; i++)
		PAYLOAD_SAFE[i] = src[i];
	payload_size = size;
}

/* Leaves the intro: silences the AICA, puts the video back as it was at
   start, then runs the payload or returns to the caller. No return. */
#ifdef KEEP_CALLER_VIDEO_MODE
void keep_video_restore(void);
#endif

void intro_exit(void) {
	int i;

	/* Fade the music out over half a second (master volume 15 -> 0) */
	for (i = 15; i >= 0; i--) {
		g2_fifo_wait();
		AICA_REG(0x2800) = i;
		dc_waitvbl();
		dc_waitvbl();
	}
	/* Black picture before the mode change: border black, both of our
	   frame buffers and the first 640x480 screen cleared, so the old
	   320-wide frames are not shown again in the caller's video mode */
	dc_set_border(0, 0, 0);
	dc_memset((void *)0xa5000000, 0, 0x100000 / 4);
	dc_waitvbl();

	/* Video first: dc_restore_video_regs() also writes back 0xa0702c00,
	   which is the AICA ARM reset register too, and would restart the
	   player if it came after the silence. */
	dc_restore_video_regs();
#ifdef KEEP_CALLER_VIDEO_MODE
	keep_video_restore();		/* intro.c */
#endif
	aica_silence();
	if (payload_size)
		reloc(PAYLOAD_DEST, PAYLOAD_SAFE, (payload_size + 3) / 4);
	crt0_exit();
}
