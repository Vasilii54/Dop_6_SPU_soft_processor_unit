static int command_size(const ParsedLine *pl) {
    if (!pl->cmd) return 0;
    switch (pl->cmd->arg) {
        case ARG_NONE:     return 1;                     // только опкод
        case ARG_LABEL:    return 2;                     // опкод + метка
        case ARG_PUSH:     return 2;                     // опкод + конст/рег
        case ARG_REGISTER: return pl->arg ? 2 : 1;       // pop reg: 2, pop: 1
    }
    return 0;
}


static void parse_line(char *curr, ParsedLine *out) {
    // отсекаем комментарий
    char *semi = strchr(curr, ';');
    if (semi) *semi = '\0';

    // метка?
    char *colon = strchr(curr, ':');
    if (colon) {
        *colon = '\0';
        out->is_label = 1;
        strncpy(out->label, curr, sizeof(out->label) - 1);
        return;
    }

    // пустая строка
    if (*curr == '\0') { out->is_label = 0; return; }

    // команда [аргумент]
    char *space = strchr(curr, ' ');
    if (space) { *space = '\0'; out->arg = space + 1; }
    strncpy(out->name, curr, sizeof(out->name) - 1);
    out->cmd = find_command(curr);
}


static int find_label(const struct LabelTable *lt, const char *name) {
    if (!name) return -1;
    for (int i = 0; i < lt->count; ++i) {
        if (strcmp(lt->names[i], name) == 0) return i;
    }
    return -1;
}



static void emit(struct SPU *spu, struct LabelTable *lt,
                 FILE *dbg, int *coms, int *pos,
                 const ParsedLine *pl)
{
    if (!pl->cmd) return;

    int op = pl->cmd->opcode;
    int arg = 0;

    switch (pl->cmd->arg) {
        case ARG_NONE:
            break;
        case ARG_LABEL:
            arg = find_label(lt, pl->arg);
            if (arg < 0) { fprintf(stderr, "Unknown label %s\n", pl->arg); return; }
            break;
        case ARG_PUSH:
            if (isalpha((unsigned char)*pl->arg)) {
                op  = pl->cmd->opcode_reg;
                arg = *pl->arg - 'a';
            } else {
                arg = atoi(pl->arg);
            }
            break;
        case ARG_REGISTER:
            if (pl->arg) {
                op  = pl->cmd->opcode_reg;
                arg = *pl->arg - 'a';
            }
            break;
    }

    int size = command_size(pl);
    coms[(*pos)++] = op;
    if (size == 2) coms[(*pos)++] = arg;

    if (dbg) {
        if (size == 2) fprintf(dbg, "%d %d\n", op, arg);
        else           fprintf(dbg, "%d\n", op);
    }
}
