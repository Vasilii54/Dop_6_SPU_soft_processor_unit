push 1; необходимо иметь единицу в стеке до числа
push 6; считает факториал до 12

call factorial

out

call justf
push 888
out
pop cx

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


justf:
push 777
out
pop
ret