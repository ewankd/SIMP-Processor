# ==============================================================================
# triangle.asm
# Draws a filled white right triangle. The vertex addresses (relative to the
# frame buffer) are given at 0x100 (A), 0x101 (B), 0x102 (C).
# ==============================================================================

	# TODO: your code here (with comments)

	halt $zero, $zero, $zero, 0		# halt

# ---- input (TODO: put the three vertices here) ----
	.word 0x100 0
	.word 0x101 0
	.word 0x102 0
