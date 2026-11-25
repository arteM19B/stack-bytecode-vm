# 100 полных двоичных деревьев. При добавлении листа с номером i
# объединяем по два поддерева для каждого младшего нулевого бита i.
CONST 100
outer:
CONST 0
STORE 0
leaf:
NEW
LOAD 0
CONST 1
ADD
DUP
STORE 0
STORE 1
merge:
LOAD 1
CONST 2
MOD
CONST 0
EQ
JZ next
STORE 2
STORE 3
NEW
DUP
LOAD 3
SET 0
DUP
LOAD 2
SET 1
NIL
STORE 2
NIL
STORE 3
LOAD 1
CONST 2
DIV
STORE 1
JMP merge
next:
LOAD 0
CONST 1024
LT
JZ release
JMP leaf
release:
POP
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
