# Ячейка 0 хранит множитель, ячейка 1 — накопленное произведение.
CONST 6
STORE 0
CONST 1
STORE 1
loop:
LOAD 0
CONST 1
GT
JZ done
LOAD 1
LOAD 0
MUL
STORE 1
LOAD 0
CONST 1
SUB
STORE 0
JMP loop
done:
LOAD 1
PRINT
HALT
