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

// #define DEBUG // РАССКОММЕНТИТЬ ДЛЯ РЕЖИМА ДЕБАГА
// ИЛИ ИСПОЛЬЗОВАТЬ ФЛАГ -D DEBUG

#ifdef DEBUG_MODE
#define ON_DBG(...) __VA_ARGS__
#else
#define ON_DBG(...)
#endif

typedef int MY_TYPE;
#define MX 30
#define N_COMMANDS 200

#include "./code/stack/stack.c"
#include "./code/commands.h"
#include "./code/commands.c"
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


static void parse_line(char *curr, ParsedLine *out);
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

struct LabelTable {
    char  names[MX][64];
    int   positions[MX];
    int   count;
};

static int find_label(const struct LabelTable *lt, const char *name);
static int find_label(const struct LabelTable *lt, const char *name) {
    if (!name) return -1;
    for (int i = 0; i < lt->count; ++i) {
        if (strcmp(lt->names[i], name) == 0) return i;
    }
    return -1;
}

static void emit(struct SPU *spu, struct LabelTable *lt,
                 FILE *dbg, int *coms, int *pos,
                 const ParsedLine *pl);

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

// DONE: STRUCT SPU
// регистры, код для вывода квадратов от 1 до 10, функции, рекурсию, бинарный формат
// комментарии после ;
// функции, рекурсия
// двупроходное ассемблирование для прыжков вперёд

// TODO: в конце добавить команду in
// можно разбить всё на разные файлы, сделать четвёртый с enum и include библиотек

// TODO: continue debug, then do refactoring
// КАК ДОБАВИТЬ: Добавить строку в COMMANDS[] в commands.c, добавить case в VM.
int main(int argc, char* argv[]) {
    // const char input_file[] = "./asm codes/arithmetic.asm";

    const char input_file[] = "./asm codes/factorial.asm";
    // const char input_file[] = "./asm codes/test_neg.asm";
    // const char input_file[] = "./asm codes/qvadratka.asm";
    const char debug_file[] = "./bytecode/bytecode.txt";
    const char code_file[]  = "./bytecode/code.bin";
    
    struct SPU spu = {};
    init_spu(&spu);

    assembler(input_file, debug_file, code_file, &spu); // передаётся указатель на spu чтобы записывать метки

    // disassembler("code.txt", "copy.asm"); // TODO: MAKE LATER
    // if(!is_equal_files("copy.asm", "code.asm"))
    //    printf("My disassemble dont works!!!\n");

    ON_DBG (
        printf("This is labels array: ");
        for(int i = 0; i < MX; ++i) {
            printf("%d ", spu.labels[i]);
        } putchar('\n');
    )


    VM(code_file, &spu);

    return 0;
}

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

void VM(const char *bin, struct SPU *spu) {
    FILE *f = fopen(bin, "rb");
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


int get_num_of_label(char *str_value, char** names_labels) {
    for(int i = 0; i < MX; ++i) {
        if(strcmp(str_value, names_labels[i]) == 0) {
            return i;
        }
    }
    return -1;
}

uint32_t get_num_comm(char* curr) { // сопоставляет 4 буквенному слову число (уникальное)
    uint32_t res = 0;
    for(size_t i = 0; i < 4; ++i) { // 4 = кол-во байт в uint32_t
        res += (uint8_t)curr[i] << (i*8);
    }
    return res;
}

ssize_t do_input(char** buffer, const char* path) {

    int size = get_file_size(path);
    // printf("File size is: %d\n", size);

    *buffer = (char*)calloc(size+1, sizeof(char));
    assert(buffer != NULL);

    int file;

    file = open(path, O_RDONLY);

    ssize_t m = read(file, *buffer, size);
    (*buffer)[m] = '\0';

    close(file);
    return m;
}

ssize_t get_file_size(const char *path) {
    struct stat st;

    if(stat(path, &st) == -1) { // возвращает -1 если файл не найден
        printf("file by path: %s didnt found\n", path);
        perror("stat"); // выводит сообщение
        return -1;
    }

    return (ssize_t)st.st_size; // приведение типа тк по умолчанию тип off_t
}
