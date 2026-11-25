# На каждый узел списка приходится одно временное выделение
# и одна замена поля постоянного объекта. Сброс каждые 256 узлов.
NEW
STORE 1
CONST 1000
outer:
CONST 256
inner:
NEW
DUP
LOAD 0
SET 0
STORE 0
LOAD 1
LOAD 0
SET 1
NEW
POP
CONST 1
SUB
DUP
CONST 0
GT
JZ release
JMP inner
release:
POP
NIL
STORE 0
LOAD 1
NIL
SET 1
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
