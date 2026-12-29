# T(n) = 0 for n < 2, T(2) = 1, otherwise sum the previous three.
        add $sp, $zero, $imm, 0x1000  # one word above the top of memory
        lw  $a0, $zero, $imm, 0x100
        jal $ra, $imm, $zero, trib
        sw  $v0, $zero, $imm, 0x101
        halt $zero, $zero, $zero, 0

# Argument $a0, result $v0. Leaf cases make no calls and need no frame.
trib:
        add $t0, $zero, $imm, 2
        blt $imm, $a0, $t0, baseZero
        beq $imm, $a0, $t0, baseOne

# Frame at $sp: original n, caller's partial sum, caller's return PC.
        sub $sp, $sp, $imm, 3
        sw  $a0, $sp, $zero, 0
        sw  $s0, $sp, $imm, 1
        sw  $ra, $sp, $imm, 2

        sub $a0, $a0, $imm, 1
        jal $ra, $imm, $zero, trib
        add $s0, $v0, $zero, 0        # T(n-1)

        lw  $a0, $sp, $zero, 0
        sub $a0, $a0, $imm, 2
        jal $ra, $imm, $zero, trib
        add $s0, $s0, $v0, 0          # T(n-1) + T(n-2)

        lw  $a0, $sp, $zero, 0
        sub $a0, $a0, $imm, 3
        jal $ra, $imm, $zero, trib
        add $v0, $s0, $v0, 0          # include T(n-3)

        lw  $a0, $sp, $zero, 0
        lw  $s0, $sp, $imm, 1
        lw  $ra, $sp, $imm, 2
        add $sp, $sp, $imm, 3
        beq $ra, $zero, $zero, 0
baseZero:
        add $v0, $zero, $zero, 0
        beq $ra, $zero, $zero, 0
baseOne:
        add $v0, $zero, $imm, 1
        beq $ra, $zero, $zero, 0

.word 0x100 9
