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
// видеопамять, массивы и циклы
void init_spu(struct SPU* spu);
void assembler(const char* file_in, const char* file_out, const char* file_bin, struct SPU* spu);
void disassembler(const char* file_in, const char* file_out);
int is_equal_files(const char* file1, const char* file2);
ssize_t do_input(char** buffer, const char* path);
ssize_t get_file_size(const char *path);
void VM(const char* f_bin, struct SPU* spu);
int get_num_of_label(char *str_value, char** names_labels);
uint32_t get_num_comm(char* curr);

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
    ret,
    in,
    sqrtop
};

enum commands_keys {
    popk = 7368560,
    pushk = 1752397168,
    hltk = 7629928,
    addk = 6579297,
    subk = 6452595,
    mulk = 7107949,
    divik = 1769367908,
    outk = 7632239,
    jmpk = 7368042,
    jak = 1778409834, // почему это двубуквенное слово но ключ больше чем у трёхбуквенного??
    jaek = 6644074,
    jbk = 1778410090,
    jbek = 6644330,
    jek = 1694524778, // пришлось менять - проверь и остальные коды
    jnek = 6647402,
    callk = 1819042147,
    retk = 7628146,
    ink = 28265,
    sqrtk = 1953657203
};

struct SPU {
    int n_coms;
    int labels[MX];
    stack_t stk;
    stack_t stk_calls;
    int err;
    int regs[5];
};

// DONE: STRUCT SPU
// регистры, код для вывода квадратов от 1 до 10, функции, рекурсию, бинарный формат
// комментарии после ;
// функции, рекурсия
// двупроходное ассемблирование для прыжков вперёд

// TODO: в конце добавить команду in
// можно разбить всё на разные файлы, сделать четвёртый с enum и include библиотек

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

void assembler(const char* file_in, const char* file_out, const char* file_bin, struct SPU* spu) {
    char* buffer = NULL;
    ssize_t m = do_input(&buffer, file_in);

    int lines = 1;

    for (ssize_t i = 0; i < m; ++i) {
        if (buffer[i] == '\n')
            ++lines;
    }

    MY_TYPE* coms = (MY_TYPE*)calloc(lines * 2, sizeof(MY_TYPE)); // умножение на два т.к. в каждой строке не более двух чисел
    size_t n_com = 0;

    assert(coms != NULL);
    ON_DBG(
        printf("coms pointer in assembler func %p\n", coms);
        printf("coms in assembler func %p\n", *coms);
    )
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
    
    int commands_keys[MX] = {7368560, 1752397168, 7629928, 6579297,
    6452595, 7107949, 1769367908, 7632239, 7368042, 1778409834, 
    6644074, 1778410090, 1694524778, 6647402, 1819042147, 7628146,
    28265, 1953657203
    };

    for(int i = 0; i < lines; ++i) { // первый проход - инициализируем метки
        char curr[MX] = {};
        int value = 0;
        // массив имя + адрес метки, 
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

        MY_TYPE cmd = 0;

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

        // если это не метка определяем сдвиг n_com
        else if(*curr != '\0') { // условие нужно для пропуска пустых строк
            uint32_t num = get_num_comm(curr);
            switch (num)
            {   
                case popk: // команда pop может иметь ноль или один аргумент -> разный сдвиг
                    if(space == NULL) n_com++;
                    else n_com += 2;
                    break;
                case pushk: n_com += 2; break; // можно сделать массив с ключами и итерироваться по нему вместо switch
                case addk:  n_com += 1; break;
                case subk:  n_com += 1; break;
                case mulk:  n_com += 1; break;
                case divik: n_com += 1; break;
                case outk:  n_com += 1; break;
                case jmpk:  n_com += 2; break;
                case jak:   n_com += 2; break;
                case jaek:  n_com += 2; break;
                case jbk:   n_com += 2; break;
                case jbek:  n_com += 2; break;
                case jek:   n_com += 2; break;
                case jnek:  n_com += 2; break;
                case callk: n_com += 2; break;
                case retk:  n_com += 1; break;
                case hltk:  n_com += 1; break;
                case ink:   n_com += 1; break;
                case sqrtk: n_com += 1; break;

                default: printf("Error! Undefined command is assembler: <%s>\nIts key is: %d\n", curr, get_num_comm(curr));
            }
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
        MY_TYPE value = 0;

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
            *comment_start = '\0'; // отсекаем комментарии
        }

        char* space = strchr(curr, ' ');
        char* str_value = NULL;
        if (space != NULL) {
            *space = '\0'; // разбиваем строку по пробелу
            str_value = space + 1;
        }

        // M R K -- левые три бита команд push и pop, M - memory, R - register, K - const
        
        MY_TYPE cmd = 0;

        uint32_t num = get_num_comm(curr);

        if(strchr(curr, ':') != NULL || *curr == '\0') num = 67; // код команды для меток, обработанных ранее, и пустых строк (уникален т.к. нет команды "d")
        
        switch (num) {
            case 67:
                break;
            case pushk:
                if((*str_value == '-') || (*str_value - '0' >= 0 && *str_value - '0' <= 9)) {
                    cmd = 0x21; // enum
                    value = atoi(str_value); // atof / atoi
                    ON_DBG( if(*str_value == '-') {
                        printf("Current value must be negative: %d\n", value);
                    } )
                } else {
                    cmd = 0x41;
                    value = *str_value - 'a' + 1;
                } 
                fprintf(f_out, "%d %d\n", cmd, value);
                coms[n_com++] = cmd;
                coms[n_com++] = value;
                break;
            
            case popk:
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
                break;
            case addk:
                fprintf(f_out, "2\n");
                coms[n_com++] = add;
                break;
            case subk:
                fprintf(f_out, "3\n");
                coms[n_com++] = sub;
                break;
            case mulk:
                fprintf(f_out, "4\n");
                coms[n_com++] = mul;
                break;
            case divik:
                fprintf(f_out, "5\n");
                coms[n_com++] = divi;
                break;
            case outk:
                fprintf(f_out, "6\n");
                coms[n_com++] = out;
                break;
            case jmpk:
                value = get_num_of_label(str_value, names_labels);
                fprintf(f_out, "7\n %d", value);
                coms[n_com++] = jmp;
                coms[n_com++] = value;
                break;
            case jak:
                value = get_num_of_label(str_value, names_labels);
                fprintf(f_out, "8\n %d", value);
                coms[n_com++] = ja;
                coms[n_com++] = value;
                break;
            case jaek:
                value = get_num_of_label(str_value, names_labels);
                fprintf(f_out, "9\n %d", value);
                coms[n_com++] = jae;
                coms[n_com++] = value;
                break;
            case jbk:
                value = get_num_of_label(str_value, names_labels);
                fprintf(f_out, "10\n %d", value);
                coms[n_com++] = jb;
                coms[n_com++] = value;
                break;
            case jbek:
                value = get_num_of_label(str_value, names_labels);
                fprintf(f_out, "11\n %d", value);
                coms[n_com++] = jbe;
                coms[n_com++] = value;
                break;
            case jek:
                value = get_num_of_label(str_value, names_labels);
                fprintf(f_out, "12\n %d", value);
                coms[n_com++] = je;
                coms[n_com++] = value;
                break;
            case jnek:
                value = get_num_of_label(str_value, names_labels);
                fprintf(f_out, "13\n %d", value);
                coms[n_com++] = jne;
                coms[n_com++] = value;
                break;
            case callk:
                value = get_num_of_label(str_value, names_labels);
                fprintf(f_out, "15\n %d", value);
                coms[n_com++] = call;
                coms[n_com++] = value;
                break;
            case retk:
                fprintf(f_out, "16\n");
                coms[n_com++] = ret;
                break;
            case ink:
                fprintf(f_out, "17\n");
                coms[n_com++] = in;
                break;
            case sqrtk:
                fprintf(f_out, "18\n");
                coms[n_com++] = sqrtop;
                break;
            case hltk:
                fprintf(f_out, "0\n");
                coms[n_com++] = hlt;
                break;
            
            default:
                printf("Error! Undefined command <%s> in second cycle of assembling\nIts key is: %d\n", curr, get_num_comm(curr));
                break;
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
            printf("%d ", coms[i]); // %d / %f
        } putchar('\n');

        printf("It is names of labels array:\n");
        for(int i = 0; i < MX; ++i) {
            printf("%d %s\n", i, names_labels[i]);
        } putchar('\n');
    )
    

    // работа с бинарным файлом
    FILE* f_bin = fopen(file_bin, "wb");
    assert(f_bin != NULL);

    fwrite(coms, sizeof(MY_TYPE), n_com, f_bin);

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

        // M R K -- левые три бита команд push и pop, M - memory, R - register, K - const
        // тоже каким-то обрзаом в цилл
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
        else if (comm == in) {
            int tmp = 0;
            scanf(" %d", &tmp);
            Push(&(spu -> stk), tmp, &(spu -> err));
        }
        else if (comm == sqrtop) {
            continue;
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
