push 16
out
call sqr
out
push 11
out
hlt; комментарий

sqr:
pop ax
push ax
push ax
mul
ret