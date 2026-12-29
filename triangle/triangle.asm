# A and B share x, B and C share y. Pixel offsets are y*256+x.
# Relative to A, include each pixel with dx*height <= dy*width.
# Increment both products by addition, keeping the comparison exact.
        lw  $s0, $zero, $imm, 0x100  # start of the current scanline, initially A
        lw  $s1, $zero, $imm, 0x101  # B, the last scanline start
        lw  $s2, $zero, $imm, 0x102  # C
        sub $a0, $s1, $s0, 0
        srl $a0, $a0, $imm, 8        # height in rows
        sub $a1, $s2, $s1, 0         # width in columns
        add $a2, $zero, $imm, 1      # monitor write strobe
        add $t0, $zero, $imm, 255
        out $t0, $zero, $imm, 21     # white, set once
        add $t0, $zero, $zero, 0     # dy*width
row:
        add $t1, $s0, $zero, 0       # pixel address
        add $t2, $zero, $zero, 0     # dx*height
        add $a3, $s0, $a1, 0         # last possible column, even if height=0
pixel:
        out $t1, $zero, $imm, 20
        out $a2, $zero, $imm, 22
        beq $imm, $t1, $a3, endRow
        add $t1, $t1, $imm, 1
        add $t2, $t2, $a0, 0
        ble $imm, $t2, $t0, pixel
endRow:
        beq $imm, $s0, $s1, done
        add $s0, $s0, $imm, 256
        add $t0, $t0, $a1, 0
        beq $imm, $zero, $zero, row
done:
        halt $zero, $zero, $zero, 0

.word 0x100 0x4848   # A = (72, 72)
.word 0x101 0x9048   # B = (72, 144)
.word 0x102 0x90A8   # C = (168, 144)
