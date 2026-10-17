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
#define sizearr(x) sizeof(x)/sizeof(x[0])

#include "./stack/stack.c"

void init_spu(struct SPU* spu);
size_t assembler(const char* file_in, const char* file_out, const char* file_bin, int* labels);
void disassembler(const char* file_in, const char* file_out);
int is_equal_files(const char* file1, const char* file2);
ssize_t do_input(char** buffer, const char* path);
ssize_t get_file_size(const char *path);
void VM(const char* f_bin, int n, stack_t* stk, int* labels);

struct SPU {
    int n_coms;
    int labels[MX];
    stack_t stk;
    int err;
};

// TODO: STRUCT SPU
// регистры, код для вывода квадратов от 1 до 10, функции, рекурсию, бинарный формат
int main(int argc, char* argv[]) {
    int labels[MX] = {};
    
    const char input_file[] = "./asm codes/arithmetic.asm";
    const char debug_file[] = "./bytecode/bytecode.txt";
    const char code_file[]  = "./bytecode/code.bin";

    size_t n_coms = assembler(input_file, debug_file, code_file, labels);

    // disassembler("code.txt", "copy.asm"); // TODO: MAKE LATER
    // if(!is_equal_files("copy.asm", "code.asm"))
    //    printf("My disassemble dont works!!!\n");

    ON_DBG (
        printf("This is labels array: ");
        for(int i = 0; i < MX; ++i) {
            printf("%d ", labels[i]);
        } putchar('\n');
    )

    stack_t stk = {};
    size_t len = 10;
    int err = 0;
    init_stk(&stk, len, &err ON_DBG(, GET_VAR_NAME(stk1), __FILE__, __LINE__, __FUNCTION__));

    VM(code_file, n_coms, &stk, labels);

    return 0;
}

void init_spu(struct SPU* spu) {
    spu -> n_coms = 0;
    memset(&(spu -> labels), 0, MX*sizeof(int));
    spu -> err = 0;
    spu -> stk = {};
    init_stk(&(spu -> stk), 10, &(spu -> err) ON_DBG(, GET_VAR_NAME(stk1), __FILE__, __LINE__, __FUNCTION__));
}

size_t assembler(const char* file_in, const char* file_out, const char* file_bin, int* labels) {
    char* buffer = NULL;
    ssize_t m = do_input(&buffer, file_in);

    int lines = 1;

    for (ssize_t i = 0; i < m; ++i) {
        if (buffer[i] == '\n')
            ++lines;
    }

    int* coms = (int*)calloc(lines * 2, sizeof(int)); // умножение на два т.к. в каждой строке не более двух чисел
    size_t n_com = 0;

    assert(coms != NULL);

    // printf("coms pointer in assembler func %p\n", coms);
    // printf("coms in assembler func %p\n", *coms);

    ON_DBG(printf("lines in input: %d\n", lines);)

    FILE* f_out = fopen(file_out, "w");
    assert(f_out != NULL);
    

    ssize_t pos = 0;

    for (int i = 0; i < lines; ++i) {
        char curr[MX] = {};
        int value = 0;

        int j = 0;

        // Читаем одну строку
        while (pos < m && buffer[pos] != '\n' && buffer[pos] != '\0') {
            if (j < MX - 1) {
                curr[j] = buffer[pos];
                ++j;
            }

            ++pos;
        }

        curr[j] = '\0';

        // После команды идёт число:
        // превращаем, например,
        // "push 123"
        // в команду "push" и число 123

        char* space = strchr(curr, ' ');

        if (space != NULL) {
            *space = '\0';

            char* str_value = space + 1;
            value = atoi(str_value);
        }

        ON_DBG(printf("current str is: <%s>, value = %d\n", curr, value);)
        if(curr[0] == ':') {
            char* p = curr + 1;
            int index = atoi(p);
            labels[index] = n_com;
        }
        else if (strcmp(curr, "push") == 0) {
            fprintf(f_out, "1 %d\n", value);
            (coms)[n_com++] = 1;
            (coms)[n_com++] = value;
        }
        else if (strcmp(curr, "add") == 0) {
            fprintf(f_out, "2\n");
            (coms)[n_com++] = 2;
        }
        else if (strcmp(curr, "sub") == 0) {
            fprintf(f_out, "3\n");
            (coms)[n_com++] = 3;
        }
        else if (strcmp(curr, "mul") == 0) {
            fprintf(f_out, "4\n");
            (coms)[n_com++] = 4;
        }
        else if (strcmp(curr, "div") == 0) {
            fprintf(f_out, "5\n");
            (coms)[n_com++] = 5;
        }
        else if (strcmp(curr, "out") == 0) {
            fprintf(f_out, "6\n");
            (coms)[n_com++] = 6;
        }
        else if (strcmp(curr, "jmp") == 0) {
            fprintf(f_out, "7\n %d", value);
            (coms)[n_com++] = 7;
            (coms)[n_com++] = value;
        }
        else if (strcmp(curr, "ja") == 0) {
            fprintf(f_out, "8\n %d", value);
            (coms)[n_com++] = 8;
            (coms)[n_com++] = value;
        }
        else if (strcmp(curr, "jae") == 0) {
            fprintf(f_out, "9\n %d", value);
            (coms)[n_com++] = 9;
            (coms)[n_com++] = value;
        }
        else if (strcmp(curr, "jb") == 0) {
            fprintf(f_out, "10\n %d", value);
            (coms)[n_com++] = 10;
            (coms)[n_com++] = value;
        }
        else if (strcmp(curr, "jbe") == 0) {
            fprintf(f_out, "11\n %d", value);
            (coms)[n_com++] = 11;
            (coms)[n_com++] = value;
        }
        else if (strcmp(curr, "je") == 0) {
            fprintf(f_out, "12\n %d", value);
            (coms)[n_com++] = 12;
            (coms)[n_com++] = value;
        }
        else if (strcmp(curr, "jne") == 0) {
            fprintf(f_out, "13\n %d", value);
            (coms)[n_com++] = 13;
            (coms)[n_com++] = value;
        }
        else if (strcmp(curr, "hlt") == 0) {
            fprintf(f_out, "0\n");
            (coms)[n_com++] = 0;
        }
        // Переходим на следующую строку
        if (pos < m && buffer[pos] == '\n')
            ++pos;
    }

    ON_DBG( // распечатка массива команд для проверки
    printf("printing coms in assembler func\n");
    assert(coms != NULL);
    for(int i = 0; i < n_com; ++i) {
        printf("%d ", (*coms)[i]);
    } putchar('\n');
    )

    // работа с бинарным файлом
    FILE* f_bin = fopen(file_bin, "wb");
    assert(f_bin != NULL);

    fwrite(coms, sizeof(int), n_com, f_bin);

    fclose(f_out);
    fclose(f_bin);

    free(buffer);
    free(coms);

    return n_com;
}

void disassembler(const char* file_in, const char* file_out) {
    return;
}

int is_equal_files(const char* file1, const char* file2) {
    return 1; // TMP, функция для проверки результата дизассемблера
}

void VM(const char* file_bin, int n, stack_t* stk, int* labels) {
    int err = 0; // код ошибки стека

    ON_DBG(printf("lines in input bytecode: %d\n", n);)

    FILE* f_bin = fopen(file_bin, "rb");
    assert(f_bin != NULL);

    int* coms = (int*)calloc(n, sizeof(int));
    fread(coms, sizeof(int), n, f_bin);

    fclose(f_bin);

    for (int ip = 0; ip < n; ) {
        int comm = coms[ip];
        int value = 0;
        if(comm == 1 || (comm >= 7 && comm <= 13)) {
            value = coms[++ip];
        }
        ++ip;

        // ON_DBG(printf("current command is: <%d>, value = %d\n", comm, value);)
        ON_DBG (
            for(int j = 0; j < n; ++j) {
                if(j == ip)
                    printf("\033[1;33;40m%d \033[0m", coms[j]);
                else
                    printf("%d ", coms[j]);
            }
        )
        
        if (comm == 0) {
            return;
        }
        else if (comm == 1) {
            Push(stk, value, &err);
        }
        else if (comm == 2) {
            MY_TYPE a = Pop(stk, &err);
            MY_TYPE b = Pop(stk, &err);
            Push(stk, a + b, &err);
        }
        else if (comm == 3) {// из более глубокого вычитаем менее глубокое
            MY_TYPE a = Pop(stk, &err);
            MY_TYPE b = Pop(stk, &err);
            Push(stk, b - a, &err);
        }
        else if (comm == 4) {
            MY_TYPE a = Pop(stk, &err);
            MY_TYPE b = Pop(stk, &err);
            Push(stk, a * b, &err);
        }
        else if (comm == 5) {
            MY_TYPE a = Pop(stk, &err);
            MY_TYPE b = Pop(stk, &err);
            Push(stk, b / a, &err);
        }
        else if (comm == 6) {
            printf("%d\n", Top(stk, &err));
        }
        else if (comm == 7) {
            ip = labels[value];
        }
        else if (comm == 8) {
            MY_TYPE a = Pop(stk, &err);
            MY_TYPE b = Pop(stk, &err);
            if(a > b) {
                ip = labels[value];
            }
        }
        else if (comm == 9) {
            MY_TYPE a = Pop(stk, &err);
            MY_TYPE b = Pop(stk, &err);
            if(a >= b) {
                ip = labels[value];
            }
        }
        else if (comm == 10) {
            MY_TYPE a = Pop(stk, &err);
            MY_TYPE b = Pop(stk, &err);
            if(a < b) {
                ip = labels[value];
            }
        }
        else if (comm == 11) {
            MY_TYPE a = Pop(stk, &err);
            MY_TYPE b = Pop(stk, &err);
            if(a <= b) {
                ip = labels[value];
            }
        }
        else if (comm == 12) {
            MY_TYPE a = Pop(stk, &err);
            MY_TYPE b = Pop(stk, &err);
            if(a == b) {
                ip = labels[value];
            }
        }
        else if (comm == 13) {
            MY_TYPE a = Pop(stk, &err);
            MY_TYPE b = Pop(stk, &err);
            if(a != b) {
                ip = labels[value];
            }
        }
    }

    free(coms);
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
