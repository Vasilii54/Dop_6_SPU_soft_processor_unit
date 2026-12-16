push 1
pop ax
beginning_cycle:
push ax
push ax; first comment
mul
out
pop; second comment
push ax
push 1
add; комментарий на русском
pop ax
push 16
push ax
jbe beginning_cycle

push 67
pop cx
push cx
out

hlt