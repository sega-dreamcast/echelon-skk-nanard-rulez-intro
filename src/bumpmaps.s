! Height maps for the bump part (320x200, 8 bits), made by gfx2bump.py from
! jb_text.sci ("DC RulZ"), jibe-ps2.sci ("PS2 Sucks"), ass.sci and
! jibe-echelon2.png (Echelon logo).
! Longword aligned: they are copied with longword reads.
	.globl	_bump_dcrulz
	.globl	_bump_ps2
	.globl	_bump_ass
	.globl	_bump_echelon
	.data
	.align	4
_bump_dcrulz:
	.incbin	"bump_dcrulz.raw"
	.align	4
_bump_ps2:
	.incbin	"bump_ps2.raw"
	.align	4
_bump_ass:
	.incbin	"bump_ass.raw"
	.align	4
_bump_echelon:
	.incbin	"bump_echelon.raw"
	.align	4

	.end
