# Список из 3500 объектов остаётся жив до конца программы.
CONST 3500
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
JZ churn
JMP build
churn:
POP
CONST 350000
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
POP
LOAD 0
GET 0
PRINT
HALT
