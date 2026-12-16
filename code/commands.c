#include "commands.h"
#include <string.h>

const CmdDef COMMANDS[] = {
    {"hlt",   ARG_NONE,     0,      0,          1},
    {"add",   ARG_NONE,     2,      0,          1},
    {"sub",   ARG_NONE,     3,      0,          1},
    {"mul",   ARG_NONE,     4,      0,          1},
    {"divi",  ARG_NONE,     5,      0,          1},
    {"out",   ARG_NONE,     6,      0,          1},
    {"jmp",   ARG_LABEL,    7,      0,          2},
    {"ja",    ARG_LABEL,    8,      0,          2},
    {"jae",   ARG_LABEL,    9,      0,          2},
    {"jb",    ARG_LABEL,    10,     0,          2},
    {"jbe",   ARG_LABEL,    11,     0,          2},
    {"je",    ARG_LABEL,    12,     0,          2},
    {"jne",   ARG_LABEL,    13,     0,          2},
    {"call",  ARG_LABEL,    15,     0,          2},
    {"ret",   ARG_NONE,     16,     0,          1},
    {"in",    ARG_NONE,     17,     0,          1},
    {"sqrt",  ARG_NONE,     18,     0,          1},
    {"push",  ARG_PUSH,     0x21,   0x41,       2},
    {"pop",   ARG_REGISTER, 0x0E,   0x4E,       0},
    // терминатор не нужен — используем размер массива ниже
};

const size_t COMMANDS_COUNT = sizeof(COMMANDS) / sizeof(COMMANDS[0]);

const CmdDef *find_command(const char *name) {
    for (size_t i = 0; i < COMMANDS_COUNT; ++i)
        if (strcmp(name, COMMANDS[i].name) == 0) return &COMMANDS[i];
    return NULL;
}

int is_label_opcode(int op) {
    return op >= 7 && op <= 15 && op != 14;
}

int has_arg_slot(int op) {
    return op == 0x21 || op == 0x41 || op == 0x4E || op == 0x8E || is_label_opcode(op);
}