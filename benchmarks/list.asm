# 50 списков по 5000 узлов. Сброс головы запускает каскад RC.
CONST 50
outer:
CONST 5000
build:
NEW
DUP
LOAD 0
SET 0
STORE 0
CONST 1
SUB
DUP
CONST 0
GT
JZ release
JMP build
release:
POP
NIL
STORE 0
CONST 1
SUB
DUP
CONST 0
GT
JZ done
JMP outer
done:
PRINT
HALT
