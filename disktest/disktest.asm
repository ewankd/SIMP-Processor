# Sum sectors 0..7 word by word into sector 8 (low 20 bits).
# Memory 0x200..0x27F receives the DMA reads.
# Memory 0x280..0x2FF holds the running sums and the final write buffer.
        add $s0, $zero, $imm, 0x200
        add $s1, $zero, $imm, 0x280
        add $s2, $zero, $zero, 0     # sector index
        add $a0, $zero, $imm, 8
        add $a1, $zero, $imm, 1      # read command
        add $a2, $zero, $imm, 2      # write command
        add $a3, $zero, $imm, 128
        add $t0, $zero, $zero, 0
clear:
        sw  $zero, $s1, $t0, 0
        add $t0, $t0, $imm, 1
        blt $imm, $t0, $a3, clear

        jal $ra, $imm, $zero, waitDisk
        out $s0, $zero, $imm, 16     # shared read buffer
sector:
        out $s2, $zero, $imm, 15
        out $a1, $zero, $imm, 14
        jal $ra, $imm, $zero, waitDisk
        add $t0, $zero, $zero, 0
accumulate:
        lw  $t1, $s0, $t0, 0
        lw  $t2, $s1, $t0, 0
        add $t2, $t2, $t1, 0
        sw  $t2, $s1, $t0, 0         # truncation preserves the low 20 bits
        add $t0, $t0, $imm, 1
        blt $imm, $t0, $a3, accumulate
        add $s2, $s2, $imm, 1
        blt $imm, $s2, $a0, sector

        out $s2, $zero, $imm, 15     # after eight reads, $s2 = 8
        out $s1, $zero, $imm, 16
        out $a2, $zero, $imm, 14
        jal $ra, $imm, $zero, waitDisk
        halt $zero, $zero, $zero, 0

# Poll diskstatus before using the buffer or issuing the next command.
waitDisk:
        in  $t1, $zero, $imm, 17
        bne $imm, $t1, $zero, waitDisk
        beq $ra, $zero, $zero, 0
