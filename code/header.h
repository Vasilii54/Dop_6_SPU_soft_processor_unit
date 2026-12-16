#ifndef HEADER_H
#define HEADER_H

// #include <TXlib.h>
#include <stdio.h>
#include <ctype.h>
#include <fcntl.h>
#include <errno.h>
#include <stdlib.h>
#include <assert.h>
#include <stdint.h>
#include <sys/stat.h>
#include <sys/types.h>
#include <string.h>
#include <stdarg.h>
#include <math.h>

// #define DEBUG_MODE

#ifdef DEBUG_MODE
#define ON_DBG(...) __VA_ARGS__
#else
#define ON_DBG(...)
#endif

typedef int MY_TYPE;
#define MX 30
#define N_COMMANDS 200

#include "./stack/stack.c"   // stack_t, Push,Pop,... — нужны для struct SPU
#include "commands.h"        // CmdDef — нужен для ParsedLine

// видеопамять, массивы и циклы
void init_spu(struct SPU* spu);
void assembler(const char *in, const char *dbg, const char *bin, struct SPU *spu);
void disassembler(const char* file_in, const char* file_out);
int is_equal_files(const char* file1, const char* file2);
ssize_t do_input(char** buffer, const char* path);
ssize_t get_file_size(const char *path);
void VM(const char* f_bin, struct SPU* spu);
int get_num_of_label(char *str_value, char** names_labels);
uint32_t get_num_comm(char* curr);
static void dir_of(const char *path, char *out, size_t outsz); // для записи бинарников

struct SPU {
    int n_coms;
    int labels[MX];
    stack_t stk;
    stack_t stk_calls;
    int err;
    int regs[5];
};

typedef struct {
    const CmdDef *cmd;    // NULL, если это метка или пустая строка
    const char   *arg;    // указатель внутрь curr, либо NULL
    int           is_label;
    char          label[64]; // имя метки, если is_label
    char          name[64];  // имя команды (для сообщений)
} ParsedLine;


static int command_size(const ParsedLine *pl);
static void parse_line(char *curr, ParsedLine *out);

struct LabelTable {
    char  names[MX][64];
    int   positions[MX];
    int   count;
};

static int find_label(const struct LabelTable *lt, const char *name);
static void emit(struct SPU *spu, struct LabelTable *lt,
                 FILE *dbg, int *coms, int *pos,
                 const ParsedLine *pl);

#endif // HEADER_H