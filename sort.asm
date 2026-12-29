# ==============================================================================
# sort.asm
# Bubble sort of 16 numbers at addresses 0x100-0x10F, ascending, in place.
# ==============================================================================

	# TODO: your code here (with comments)

	halt $zero, $zero, $zero, 0		# halt

# ---- input (TODO: put the 16 input numbers here) ----
	.word 0x100 0
	.word 0x101 0
	.word 0x102 0
	.word 0x103 0
	.word 0x104 0
	.word 0x105 0
	.word 0x106 0
	.word 0x107 0
	.word 0x108 0
	.word 0x109 0
	.word 0x10A 0
	.word 0x10B 0
	.word 0x10C 0
	.word 0x10D 0
	.word 0x10E 0
	.word 0x10F 0
