! Echelon logo for the credits (320x64, RGB565), JiBe's logo_ech.sci from
! the trainer menu, converted by sci2rgb565.py with its own palette.
! Longword aligned: it is copied with longword reads.
	.globl	_credits_logo
	.data
	.align	4
_credits_logo:
	.incbin	"logo_ech.raw"
	.align	4

	.end
