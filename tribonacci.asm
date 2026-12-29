# ==============================================================================
# tribonacci.asm
# Recursive tribonacci: n is given at 0x100, the result is written to 0x101.
# ==============================================================================

	# TODO: your code here (with comments)

	halt $zero, $zero, $zero, 0		# halt

# ---- input (TODO: put n here) ----
	.word 0x100 0
