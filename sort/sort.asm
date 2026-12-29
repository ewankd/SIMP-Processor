# In-place signed bubble sort. $s0 points at the last unsorted element.
# Every pass moves the largest remaining number to that address.
        add $s0, $zero, $imm, 0x10F
        add $s1, $zero, $imm, 0x100
pass:
        add $t0, $s1, $zero, 0      # left address in the adjacent pair
        add $s2, $zero, $zero, 0    # zero until the first swap
pair:
        lw  $t1, $t0, $zero, 0
        lw  $t2, $t0, $imm, 1
        ble $imm, $t1, $t2, next
        sw  $t2, $t0, $zero, 0
        sw  $t1, $t0, $imm, 1
        add $s2, $zero, $imm, 1
next:
        add $t0, $t0, $imm, 1
        blt $imm, $t0, $s0, pair
        beq $imm, $s2, $zero, done  # no swaps means already sorted
        sub $s0, $s0, $imm, 1
        bgt $imm, $s0, $s1, pass
done:
        halt $zero, $zero, $zero, 0

# Include a duplicate, zero and the two signed 20-bit limits.
.word 0x100 42
.word 0x101 -7
.word 0x102 0
.word 0x103 18
.word 0x104 0x7FFFF
.word 0x105 3
.word 0x106 -42
.word 0x107 9
.word 0x108 3
.word 0x109 0x80000
.word 0x10A 71
.word 0x10B -1
.word 0x10C 5
.word 0x10D 24
.word 0x10E -13
.word 0x10F 11
