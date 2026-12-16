void VM(const char *bin, struct SPU *spu) {
    FILE *f = fopen(bin, "rb");
    assert(f);
    int *coms = (int*)calloc(spu->n_coms, sizeof(int));
    fread(coms, sizeof(int), spu->n_coms, f);
    fclose(f);

    for (int ip = 0; ip < spu->n_coms; ) {
        int op   = coms[ip];
        int arg  = 0;
        if (has_arg_slot(op)) arg = coms[ip + 1];
        ip += has_arg_slot(op) ? 2 : 1;

        switch (op) {
            case 0: goto done;                                   // hlt
            case 0x21: Push(&spu->stk, arg, &spu->err); break;   // push const
            case 0x41: Push(&spu->stk, spu->regs[arg], &spu->err); break; // push reg
            case 0x0E: Pop(&spu->stk, &spu->err); break;
            case 0x4E: spu->regs[arg] = Pop(&spu->stk, &spu->err); break;
            case 2: /* add */ { int a=Pop(&spu->stk,&spu->err), b=Pop(&spu->stk,&spu->err);
                    Push(&spu->stk, a+b, &spu->err); } break;
            case 3: /* sub */ { int a=Pop(&spu->stk,&spu->err), b=Pop(&spu->stk,&spu->err);
                                Push(&spu->stk, b-a, &spu->err); } break;   // ← b - a, как в оригинале
            case 4: /* mul */ { int a=Pop(&spu->stk,&spu->err), b=Pop(&spu->stk,&spu->err);
                                Push(&spu->stk, a*b, &spu->err); } break;
            case 5: /* divi */ { int a=Pop(&spu->stk,&spu->err), b=Pop(&spu->stk,&spu->err);
                                Push(&spu->stk, b/a, &spu->err); } break;   // ← b / a, как в оригинале
            case 6: /* out */
                printf("%d\n", Top(&spu->stk, &spu->err));
                break;
            case 17: /* in */ {
                int tmp = 0;
                scanf(" %d", &tmp);
                Push(&spu->stk, tmp, &spu->err);
                break;
            }
            case 18: /* sqrt */ {
                int a = Pop(&spu->stk, &spu->err);
                Push(&spu->stk, (int)sqrt((double)a), &spu->err);
                break;
            }
            case 15:                                          // call
                if (arg >= 0 && arg < MX) {
                    Push(&spu->stk_calls, ip, &spu->err);     // ip уже следующий
                    ip = spu->labels[arg];
                }
                break;
            case 16: ip = Pop(&spu->stk_calls, &spu->err); break;
            case 7:  if (arg >= 0 && arg < MX) ip = spu->labels[arg]; break;
            /* остальные jump:
              Pop() сначала возвращает top (a), потом second (b).
              Условие перехода: a OP b, т.е. "top OP second".
              Ассемблер: push x ; push y ; jXX  →  сравнивает y (top) с x (second),
                         переход если y OP x. 
            */
            case 8:  { // ja — jump if second > top  (первый push больше второго)
                int a = Pop(&spu->stk, &spu->err);   // top
                int b = Pop(&spu->stk, &spu->err);   // second
                if (b >  a && arg >= 0 && arg < MX) ip = spu->labels[arg];
                break;
            }
            case 9:  { // jae — jump if second >= top
                int a = Pop(&spu->stk, &spu->err);
                int b = Pop(&spu->stk, &spu->err);
                if (b >= a && arg >= 0 && arg < MX) ip = spu->labels[arg];
                break;
            }
            case 10: { // jb — jump if second < top
                int a = Pop(&spu->stk, &spu->err);
                int b = Pop(&spu->stk, &spu->err);
                if (b <  a && arg >= 0 && arg < MX) ip = spu->labels[arg];
                break;
            }
            case 11: { // jbe — jump if second <= top
                int a = Pop(&spu->stk, &spu->err);
                int b = Pop(&spu->stk, &spu->err);
                if (b <= a && arg >= 0 && arg < MX) ip = spu->labels[arg];
                break;
            }
            case 12: { // je  — jump equal          (top == second)
                int a = Pop(&spu->stk, &spu->err);
                int b = Pop(&spu->stk, &spu->err);
                if (a == b && arg >= 0 && arg < MX) ip = spu->labels[arg];
                break;
            }
            case 13: { // jne — jump not equal      (top != second)
                int a = Pop(&spu->stk, &spu->err);
                int b = Pop(&spu->stk, &spu->err);
                if (a != b && arg >= 0 && arg < MX) ip = spu->labels[arg];
                break;
            }
        }
    }
done:
    free(coms);
}