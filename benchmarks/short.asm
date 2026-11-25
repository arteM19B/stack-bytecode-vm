# Один объект на итерацию, ни одного долгоживущего корня.
CONST 400000
loop:
NEW
POP
CONST 1
SUB
DUP
CONST 0
GT
JZ done
JMP loop
done:
PRINT
HALT
