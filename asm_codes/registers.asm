push 10
push 20
push 30

pop ax
out
pop bx
out
pop cx

push bx
out
push cx
out
push ax
out

mul
out
hlt
