in
pop ax
in
pop bx
in
pop cx
push bx
push bx
mul
push 4
push ax
push ac
mul
mul
sub
pop dx

push -1; считаем первый корень
push bx
mul
push dx
sqrt; ПОТОМ РЕАЛИЗОВАТЬ DOUBLE В MAIN И НАЧАТЬ РАБОТАТЬ С КОРНЯМИ
sub
push 2
push a
mul
divi
out

push -1; считаем второй корень
push bx
mul
push dx
sqrt
add
push 2
push a
mul
divi
out

hlt