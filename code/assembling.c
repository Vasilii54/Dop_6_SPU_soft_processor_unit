void init_spu(struct SPU* spu) {
    spu -> n_coms = 0;
    memset(&(spu -> labels), 0, MX*sizeof(int));
    memset(&(spu -> regs), 0, 5*sizeof(int));
    spu -> err = 0;
    spu -> stk = {};
    init_stk(&(spu -> stk), 10, &(spu -> err) ON_DBG(, GET_VAR_NAME(stk_in_spu), __FILE__, __LINE__, __FUNCTION__));
    init_stk(&(spu -> stk_calls), 10, &(spu -> err) ON_DBG(, GET_VAR_NAME(stk_calls_in_spu), __FILE__, __LINE__, __FUNCTION__));
}

void assembler(const char *in, const char *dbg, const char *bin, struct SPU *spu) {
    char *buf = NULL; ssize_t len = do_input(&buf, in);

    if (len < 0 || !buf) {printf("escaping func assembler"); return;}
    
    struct LabelTable lt = {0};
    int total = 0;

    // --- pass 1: подсчёт слов и регистрация меток ---
    char *p = buf;
    while (p < buf + len) {
        char line[MX] = {0};
        char *nl = strchr(p, '\n');
        size_t n = nl ? (size_t)(nl - p) : (size_t)(buf + len - p);
        if (n >= sizeof(line)) n = sizeof(line) - 1;
        memcpy(line, p, n);

        ParsedLine pl = {0};
        parse_line(line, &pl);

        if (pl.is_label) {
            strncpy(lt.names[lt.count], pl.label, 63);
            lt.positions[lt.count] = total;
            lt.count++;
        } else if (pl.cmd) {
            total += command_size(&pl);      // ← было: pl.cmd->words
        }
        p = nl ? nl + 1 : buf + len;
    }

    spu->n_coms = total;
    int *coms = (int*)calloc(total, sizeof(int));
    memcpy(spu->labels, lt.positions, lt.count * sizeof(int));

    // --- pass 2: эмиссия ---
    FILE *fdbg = dbg ? fopen(dbg, "w") : NULL;
    if (dbg && !fdbg) {
        fprintf(stderr, "WARN: cannot open debug file '%s' for writing\n", dbg);
    }
    p = buf; int pos = 0;
    while (p < buf + len) {
        char line[MX] = {0};
        char *nl = strchr(p, '\n');
        size_t n = nl ? (size_t)(nl - p) : (size_t)(buf + len - p);
        if (n >= sizeof(line)) n = sizeof(line) - 1;
        memcpy(line, p, n);

        ParsedLine pl = {0};
        parse_line(line, &pl);
        emit(spu, &lt, fdbg, coms, &pos, &pl);

        p = nl ? nl + 1 : buf + len;
    }

    FILE *fbin = fopen(bin, "wb");
    if (!fbin) {
        fprintf(stderr, "ERROR: cannot open '%s' for writing: %s\n", bin, strerror(errno));
        free(coms); free(buf);
        return;
    }
    fwrite(coms, sizeof(int), total, fbin);
    fclose(fbin);

    if (fdbg) fclose(fdbg);
    free(coms); free(buf);
}


void disassembler(const char* file_in, const char* file_out) {
    return; // сделай потом 
}

int is_equal_files(const char* file1, const char* file2) {
    return 1; // TMP, функция для проверки результата дизассемблера
}