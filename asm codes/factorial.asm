push 1; необходимо иметь единицу в стеке до числа
push 12; считает факториал до 12

call factorial

out
hlt

factorial:
pop ax
push ax
push ax
push 2
je end

push ax
push 1
sub
call factorial
end:
mul
ret