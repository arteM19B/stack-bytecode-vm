# После двух сборок объект по-прежнему один и тот же.
NEW
DUP
STORE 0
NEW
DUP
STORE 1
SET 0
GC
LOAD 1
CONST 17
SET 1
GC
LOAD 0
GET 0
DUP
LOAD 1
EQ
PRINT
GET 1
PRINT
HALT
