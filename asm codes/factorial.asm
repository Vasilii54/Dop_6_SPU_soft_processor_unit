push 6; факториал равен 720

call factorial

out
hlt

factorial:
pop ax
push ax; потом доделаю
push 1
je end
push ax
push ax
push 1
sub
call factorial
mul
ret

end:

ret