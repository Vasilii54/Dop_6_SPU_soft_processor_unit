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

#include "./stack/stack.c"

void init_spu(struct SPU* spu);
void assembler(const char* file_in, const char* file_out, const char* file_bin, struct SPU* spu);
void disassembler(const char* file_in, const char* file_out);
int is_equal_files(const char* file1, const char* file2);
ssize_t do_input(char** buffer, const char* path);
ssize_t get_file_size(const char *path);
void VM(const char* f_bin, struct SPU* spu);
int get_num_of_label(char *str_value, char** names_labels);

enum commands {
    hlt = 0,
    add = 2,
    sub,
    mul,
    divi,
    out,
    jmp,
    ja,
    jae,
    jb,
    jbe,
    je,
    jne,
    call = 15,
    ret
    // продолжи потом, но убери отсюда push и pop
};

struct SPU {
    int n_coms;
    int labels[MX];
    stack_t stk;
    stack_t stk_calls;
    int err;
    int regs[5];
};

// TODO: STRUCT SPU
// регистры, код для вывода квадратов от 1 до 10, функции, рекурсию, бинарный формат
// комментарии после ;
// TODO: функции, рекурсия
// TODO: двупроходное ассемблирование для прыжков вперёд
// в конце добавить команду in

// TODO: в чём дело с функциями??

// TODO: можно разбить всё на разные файлы, сделать четвёртый с enum и include библиотек
int main(int argc, char* argv[]) {
    // const char input_file[] = "./asm codes/trivial.asm";
    // const char input_file[] = "./asm codes/squares.asm";
    // const char input_file[] = "./asm codes/jump_father.asm";
    const char input_file[] = "./asm codes/squares_with_functions.asm";
    // const char input_file[] = "./asm codes/factorial.asm";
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

void assembler(const char* file_in, const char* file_out, const char* file_bin, struct SPU* spu) {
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
    size_t label = 0;
    char** names_labels = (char**)calloc(MX, sizeof(char*));
    for(int i = 0; i < MX; ++i) {
        names_labels[i] = (char*)calloc(MX, sizeof(char));
    }
    assert(names_labels != NULL);
    
    for(int i = 0; i < lines; ++i) { // первый проход - инициализируем метки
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

        char* comment_start = strchr(curr, ';');
        if(comment_start != NULL) {
            *comment_start = '\0';
        }

        // После команды идёт число:
        // превращаем, например,
        // "push 123"
        // в команду "push" и число 123

        char* space = strchr(curr, ' ');
        char* str_value = NULL;
        if (space != NULL) {
            *space = '\0';
            str_value = space + 1;
        }

        int cmd = 0;

        char* label_label = strchr(curr, ':');
        if(label_label != NULL) { // встретило метку
            // char* p = curr + 1;
            *label_label = '\0';

            ON_DBG(("We met label, names_labels pointer is %p, label is %d \n", &names_labels, label);)
            
            strcpy(names_labels[label], curr); // обработка текстовых меток
            
            ON_DBG(("It is copied name of label: <%s>\n", names_labels[label]);)
            // int index = atoi(p);
            spu -> labels[label++] = n_com;
        }

        // M R K -- левые три байта команд push и pop, M - memory, R - register, K - const
        else if (strcmp(curr, "push") == 0) {
            if(*str_value - '0' >= 0 && *str_value - '0' <= 9) {
                cmd = 0x21; // enum
                value = atoi(str_value);
            } else {
                cmd = 0x41;
                value = *str_value - 'a' + 1;
            } 
            // fprintf(f_out, "%d %d\n", cmd, value);
            // coms[n_com++] = cmd;
            // coms[n_com++] = value;
            n_com += 2;
        }
        else if (strcmp(curr, "pop") == 0) {
            if(space == NULL) {
                cmd = 0xE;
                // fprintf(f_out, "%d\n", cmd);
                // coms[n_com++] = cmd;
                n_com++;
            } else {
                cmd = 0x4E;
                value = *str_value - 'a' + 1;

                // fprintf(f_out, "%d %d\n", cmd, value);
                // coms[n_com++] = cmd;
                // coms[n_com++] = value;
                n_com += 2;
            }
        }
        else if (strcmp(curr, "add") == 0) {
            // fprintf(f_out, "2\n");
            // coms[n_com++] = 2;
            n_com++;
        }
        else if (strcmp(curr, "sub") == 0) {
            // fprintf(f_out, "3\n");
            // coms[n_com++] = 3;
            n_com++;
        }
        else if (strcmp(curr, "mul") == 0) {
            // fprintf(f_out, "4\n");
            // coms[n_com++] = 4;
            n_com++;
        }
        else if (strcmp(curr, "div") == 0) {
            // fprintf(f_out, "5\n");
            // coms[n_com++] = 5;
            n_com++;
        }
        else if (strcmp(curr, "out") == 0) {
            // fprintf(f_out, "6\n");
            // coms[n_com++] = 6;
            n_com++;
        }
        else if (strcmp(curr, "jmp") == 0) {
            // value = get_num_of_label(str_value, names_labels);
            // fprintf(f_out, "7\n %d", value);
            // coms[n_com++] = 7;
            // coms[n_com++] = value;
            n_com += 2;
        }
        else if (strcmp(curr, "ja") == 0) {
            // value = get_num_of_label(str_value, names_labels);
            // fprintf(f_out, "8\n %d", value);
            // coms[n_com++] = 8;
            // coms[n_com++] = value;
            n_com += 2;
        }
        else if (strcmp(curr, "jae") == 0) {
            // value = get_num_of_label(str_value, names_labels);
            // fprintf(f_out, "9\n %d", value);
            // coms[n_com++] = 9;
            // coms[n_com++] = value;
            n_com += 2;
        }
        else if (strcmp(curr, "jb") == 0) {
            // value = get_num_of_label(str_value, names_labels);
            // fprintf(f_out, "10\n %d", value);
            // coms[n_com++] = 10;
            // coms[n_com++] = value;
            n_com += 2;
        }
        else if (strcmp(curr, "jbe") == 0) {
            // value = get_num_of_label(str_value, names_labels);
            // fprintf(f_out, "11\n %d", value);
            // coms[n_com++] = 11;
            // coms[n_com++] = value;
            n_com += 2;
        }
        else if (strcmp(curr, "je") == 0) {
            // value = get_num_of_label(str_value, names_labels);
            // fprintf(f_out, "12\n %d", value);
            // coms[n_com++] = 12;
            // coms[n_com++] = value;
            n_com += 2;
        }
        else if (strcmp(curr, "jne") == 0) {
            // fprintf(f_out, "13\n %d", value);
            // coms[n_com++] = 13;
            // coms[n_com++] = value;
            n_com += 2;
        }
        else if (strcmp(curr, "call") == 0) {
            n_com += 2;
        }
        else if (strcmp(curr, "ret") == 0) {
            n_com += 1;
        }
        else if (strcmp(curr, "hlt") == 0) {
            // fprintf(f_out, "0\n");
            // coms[n_com++] = 0;
            n_com++;
        }
        
        // Переходим на следующую строку
        if (pos < m && buffer[pos] == '\n')
            ++pos;

        ON_DBG(printf("current str is: <%s>, value = %d\n", curr, value);)
    }

    pos = 0;
    n_com = 0;
    for (int i = 0; i < lines; ++i) { // второй проход - основной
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

        char* comment_start = strchr(curr, ';');
        if(comment_start != NULL) {
            *comment_start = '\0';
        }

        // После команды идёт число:
        // превращаем, например,
        // "push 123"
        // в команду "push" и число 123

        char* space = strchr(curr, ' ');
        char* str_value = NULL;
        if (space != NULL) {
            *space = '\0';
            str_value = space + 1;
        }

        int cmd = 0;

        /* // Обработали все метки в первом проходе
        if(j > 0 && curr[j - 1] == ':') { // встретило метку
            // char* p = curr + 1;
            curr[j - 1] = '\0';

            ON_DBG(("We met label, names_labels pointer is %p, label is %d \n", &names_labels, label);)
            
            strcpy(names_labels[label], curr); // обработка текстовых меток
            
            ON_DBG(("It is copied name of label: <%s>\n", names_labels[label]);)
            // int index = atoi(p);
            spu -> labels[label++] = n_com;
        }
        */
        // M R K -- левые три байта команд push и pop, M - memory, R - register, K - const
        if (strcmp(curr, "push") == 0) {
            if(*str_value - '0' >= 0 && *str_value - '0' <= 9) {
                cmd = 0x21; // enum
                value = atoi(str_value);
            } else {
                cmd = 0x41;
                value = *str_value - 'a' + 1;
            } 
            fprintf(f_out, "%d %d\n", cmd, value);
            coms[n_com++] = cmd;
            coms[n_com++] = value;
        }
        else if (strcmp(curr, "pop") == 0) {
            if(space == NULL) {
                cmd = 0xE;
                fprintf(f_out, "%d\n", cmd);
                coms[n_com++] = cmd;
            } else {
                cmd = 0x4E;
                value = *str_value - 'a' + 1;

                fprintf(f_out, "%d %d\n", cmd, value);
                coms[n_com++] = cmd;
                coms[n_com++] = value;
            }
        }
        else if (strcmp(curr, "add") == 0) {
            fprintf(f_out, "2\n");
            coms[n_com++] = add;
        }
        else if (strcmp(curr, "sub") == 0) {
            fprintf(f_out, "3\n");
            coms[n_com++] = sub;
        }
        else if (strcmp(curr, "mul") == 0) {
            fprintf(f_out, "4\n");
            coms[n_com++] = mul;
        }
        else if (strcmp(curr, "divi") == 0) {
            fprintf(f_out, "5\n");
            coms[n_com++] = divi;
        }
        else if (strcmp(curr, "out") == 0) {
            fprintf(f_out, "6\n");
            coms[n_com++] = out;
        }
        else if (strcmp(curr, "jmp") == 0) {
            value = get_num_of_label(str_value, names_labels);
            fprintf(f_out, "7\n %d", value);
            coms[n_com++] = jmp;
            coms[n_com++] = value;
        }
        else if (strcmp(curr, "ja") == 0) {
            value = get_num_of_label(str_value, names_labels);
            fprintf(f_out, "8\n %d", value);
            coms[n_com++] = ja;
            coms[n_com++] = value;
        }
        else if (strcmp(curr, "jae") == 0) {
            value = get_num_of_label(str_value, names_labels);
            fprintf(f_out, "9\n %d", value);
            coms[n_com++] = jae;
            coms[n_com++] = value;
        }
        else if (strcmp(curr, "jb") == 0) {
            value = get_num_of_label(str_value, names_labels);
            fprintf(f_out, "10\n %d", value);
            coms[n_com++] = jb;
            coms[n_com++] = value;
        }
        else if (strcmp(curr, "jbe") == 0) {
            value = get_num_of_label(str_value, names_labels);
            fprintf(f_out, "11\n %d", value);
            coms[n_com++] = jbe;
            coms[n_com++] = value;
        }
        else if (strcmp(curr, "je") == 0) {
            value = get_num_of_label(str_value, names_labels);
            fprintf(f_out, "12\n %d", value);
            coms[n_com++] = je;
            coms[n_com++] = value;
        }
        else if (strcmp(curr, "jne") == 0) {
            value = get_num_of_label(str_value, names_labels);
            fprintf(f_out, "13\n %d", value);
            coms[n_com++] = jne;
            coms[n_com++] = value;
        }
        else if (strcmp(curr, "call") == 0) {
            value = get_num_of_label(str_value, names_labels);
            fprintf(f_out, "15\n %d", value);
            coms[n_com++] = call;
            coms[n_com++] = value;
        }
        else if (strcmp(curr, "ret") == 0) {
            fprintf(f_out, "16\n");
            coms[n_com++] = ret;
        }
        else if (strcmp(curr, "hlt") == 0) {
            fprintf(f_out, "0\n");
            coms[n_com++] = hlt;
        }
        
        // Переходим на следующую строку
        if (pos < m && buffer[pos] == '\n')
            ++pos;

        ON_DBG(printf("current str is: <%s>, value = %d\n", curr, value);)
    }

    spu -> n_coms = n_com;

    ON_DBG
    ( // распечатка массива команд для проверки
        printf("printing coms in assembler func\n");
        assert(coms != NULL);
        for(int i = 0; i < n_com; ++i) {
            printf("%d ", coms[i]);
        } putchar('\n');

        printf("It is names of labels array:\n");
        for(int i = 0; i < MX; ++i) {
            printf("%d %s\n", i, names_labels[i]);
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
}

void disassembler(const char* file_in, const char* file_out) {
    return; // сделай потом 
}

int is_equal_files(const char* file1, const char* file2) {
    return 1; // TMP, функция для проверки результата дизассемблера
}
// , int n, stack_t* stk, int* labels
void VM(const char* file_bin, struct SPU* spu) {

    ON_DBG(printf("lines in input bytecode: %d\n", spu -> n_coms);)

    FILE* f_bin = fopen(file_bin, "rb");
    assert(f_bin != NULL);

    int* coms = (int*)calloc(spu -> n_coms, sizeof(int));
    fread(coms, sizeof(int), spu -> n_coms, f_bin);

    fclose(f_bin);

    for (int ip = 0; ip < spu -> n_coms; ) {

        ON_DBG (
            printf("Current code: ");
            for(int j = 0; j < spu -> n_coms; ++j) {
                if(j == ip)
                    printf("\033[1;33;40m%d \033[0m", coms[j]);
                else
                    printf("%d ", coms[j]);
            }
            printf(" Top of stack is %d\n", Top(&(spu -> stk), &(spu -> err)));
            printf("Current registers: ");
            for(int j = 0; j < 5; ++j) {
                printf("%d ", (spu -> regs)[j]);
            } putchar('\n');            
        )

        int comm = coms[ip];
        int value = 0;
        if(comm == 33 || comm == 65 || comm == 129 || comm == 0x4E || comm == 0x8E || (comm >= 7 && comm <= 14)) {
            value = coms[++ip];
        }
        ++ip;

        ON_DBG(printf("current command is: <%d>, value = %d\n", comm, value);)

        if (comm == 0) {
            return;
        } // к одному виду
        else if (comm == 33 || comm == 65 || comm == 129) { // Push с разными типами аргументов
            if(comm == 33) {
                Push(&(spu -> stk), value, &(spu -> err));
            } else if(comm == 65) {
                Push(&(spu -> stk), (spu -> regs)[value], &(spu -> err));
            } // добавить команду для памяти а также блок если несколько единиц, т.е. [CX+67] и др
        }
        else if (comm == 0xE || comm == 0x4E || comm == 0x8E) { // Pop с разными типами аргументов
            if(comm == 0xE) {
                Pop(&(spu -> stk), &(spu -> err));
            } else if(comm == 0x4E) {
                (spu -> regs)[value] = Pop(&(spu -> stk), &(spu -> err));
            } // добавить pop в память
        }
        else if (comm == add) {
            MY_TYPE a = Pop(&(spu -> stk), &(spu -> err));
            MY_TYPE b = Pop(&(spu -> stk), &(spu -> err));
            Push(&(spu -> stk), a + b, &(spu -> err));
        }
        else if (comm == sub) {// из более глубокого вычитаем менее глубокое
            MY_TYPE a = Pop(&(spu -> stk), &(spu -> err));
            MY_TYPE b = Pop(&(spu -> stk), &(spu -> err));
            Push(&(spu -> stk), b - a, &(spu -> err));
        }
        else if (comm == mul) {
            MY_TYPE a = Pop(&(spu -> stk), &(spu -> err));
            MY_TYPE b = Pop(&(spu -> stk), &(spu -> err));
            Push(&(spu -> stk), a * b, &(spu -> err));
        }
        else if (comm == divi) {
            MY_TYPE a = Pop(&(spu -> stk), &(spu -> err));
            MY_TYPE b = Pop(&(spu -> stk), &(spu -> err));
            Push(&(spu -> stk), b / a, &(spu -> err));
        }
        else if (comm == out) {
            printf("%d\n", Top(&(spu -> stk), &(spu -> err)));
        }
        else if (comm == jmp) {
            ip = spu -> labels[value];
        }
        else if (comm == ja) {
            MY_TYPE a = Pop(&(spu -> stk), &(spu -> err));
            MY_TYPE b = Pop(&(spu -> stk), &(spu -> err));
            if(a > b) {
                ip = spu -> labels[value];
            }
        }
        else if (comm == jae) {
            MY_TYPE a = Pop(&(spu -> stk), &(spu -> err));
            MY_TYPE b = Pop(&(spu -> stk), &(spu -> err));
            if(a >= b) {
                ip = spu -> labels[value];
            }
        }
        else if (comm == jb) {
            MY_TYPE a = Pop(&(spu -> stk), &(spu -> err));
            MY_TYPE b = Pop(&(spu -> stk), &(spu -> err));
            if(a < b) {
                ip = spu -> labels[value];
            }
        }
        else if (comm == jbe) {
            MY_TYPE a = Pop(&(spu -> stk), &(spu -> err));
            MY_TYPE b = Pop(&(spu -> stk), &(spu -> err));
            if(a <= b) {
                ip = spu -> labels[value];
            }
        }
        else if (comm == je) {
            MY_TYPE a = Pop(&(spu -> stk), &(spu -> err));
            MY_TYPE b = Pop(&(spu -> stk), &(spu -> err));
            if(a == b) {
                ip = spu -> labels[value];
            }
        }
        else if (comm == jne) {
            MY_TYPE a = Pop(&(spu -> stk), &(spu -> err));
            MY_TYPE b = Pop(&(spu -> stk), &(spu -> err));
            if(a != b) {
                ip = spu -> labels[value];
            }
        }
        else if (comm == call) {
            Push(&(spu -> stk_calls), ip + 1, &(spu -> err)); // + 1 чтобы вернуться не на call а на следующее за ним
            ON_DBG(printf("Top of stk_calls is: %d\nPrevious ip is %d", Top(&(spu -> stk_calls), &(spu -> err)), ip);)
            ip = spu -> labels[value];
            ON_DBG(printf("Now ip is %d\n", ip);)
        }
        else if (comm == ret) {
            ip = Pop(&(spu -> stk_calls), &(spu -> err));
        }
    }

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
