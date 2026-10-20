push 6; факториал равен 720

call factorial

out
hlt

factorial:
pop ax
push ax; потом доделаю
push 1
jb end
sub

end:
push 1
ret