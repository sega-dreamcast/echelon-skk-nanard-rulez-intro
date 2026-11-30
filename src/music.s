! menu14.s3m ("anarchymenu14") embedded as data for the AICA S3M player.
! Longword aligned: snd_load() copies it with longword reads.
	.globl	_music_s3m
	.globl	_music_s3m_size
	.data
	.align	4
_music_s3m:
	.incbin	"menu14.s3m"
_music_s3m_end:
	.align	4
_music_s3m_size:
	.long	_music_s3m_end - _music_s3m

	.end
