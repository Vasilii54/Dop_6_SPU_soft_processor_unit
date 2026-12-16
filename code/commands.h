#ifndef COMMANDS_H
#define COMMANDS_H

#include <stddef.h>
extern const size_t COMMANDS_COUNT;

typedef enum {
    ARG_NONE,      // hlt, add, out, ret, in, sqrt
    ARG_LABEL,     // jmp, j*, call — имя метки
    ARG_PUSH,      // push: число или регистр
    ARG_REGISTER,  // pop: необязательный регистр
} ArgType;

typedef struct {
    const char *name;
    ArgType     arg;
    int         opcode;      // основной опкод
    int         opcode_reg;  // опкод для регистрового варианта (0 если нет)
    int         words;       // фиксированный размер, 0 = зависит от аргумента
} CmdDef;

extern const CmdDef COMMANDS[];

const CmdDef *find_command(const char *name);
int has_arg_slot(int opcode);       // читать ли следующий word в VM
int is_label_opcode(int opcode);    // jmp..jne, call

#endif