push 1
pop ax
1:
push ax
push ax
mul
out
pop
push ax
push 1
add
pop ax
push 16
push ax
jbe 1

push 67
pop cx
push cx
out

hlt