#include "./code/header.h"
// #include "./code/stack/stack.c" закомментировано тк файл включён в header.h
#include "./code/commands.h"
#include "./code/commands.c"
#include "./code/assemble_support.c"
#include "./code/assembling.c"
#include "./code/support.c"
#include "./code/VM.c"

// DONE: STRUCT SPU
// регистры, код для вывода квадратов от 1 до 10, функции, рекурсию, бинарный формат
// комментарии после ;
// функции, рекурсия
// двупроходное ассемблирование для прыжков вперёд

// TODO: в конце добавить команду in
// можно разбить всё на разные файлы, сделать четвёртый с enum и include библиотек

// TODO: continue debug, then do refactoring
// КАК ДОБАВИТЬ: Добавить строку в COMMANDS[] в commands.c, добавить case в VM.

/* 
Как скомпилировать: g++ -o processor.exe main.c -lm
Как запустить:
./processor.exe path/to/program.asm
# или с явными выходными путями:
./processor.exe path/to/program.asm path/to/debug.txt path/to/code.bin
например: ./processor.exe ./asm_codes/factorial.asm (итак, файл .asm можно брать откуда угодно)
*/
int main(int argc, char* argv[]) {
    if (argc < 2) {
        printf("Usage: %s <input.asm> [debug.txt] [output.bin]\n", argv[0]);
        printf("  Default outputs: ./bytecode/bytecode.txt, ./bytecode/code.bin\n");
        return 1;
    }

    const char *input_file = argv[1];
    static char dbg_buf[1024], bin_buf[1024];
    const char *debug_file;
    const char *code_file;

    if (argc > 2) { // запишем бинарники рядом с .asm файлом
        debug_file = argv[2];
    } else {
        char dir[1024];
        dir_of(input_file, dir, sizeof(dir));
        snprintf(dbg_buf, sizeof(dbg_buf), "%s/bytecode.txt", dir);
        debug_file = dbg_buf;
    }
    if (argc > 3) {
        code_file = argv[3];
    } else {
        char dir[1024];
        dir_of(input_file, dir, sizeof(dir));
        snprintf(bin_buf, sizeof(bin_buf), "%s/code.bin", dir);
        code_file = bin_buf;
    }
    
    struct SPU spu = {};
    init_spu(&spu);

    assembler(input_file, debug_file, code_file, &spu); // передаётся указатель на spu чтобы записывать метки

    ON_DBG (
        printf("This is labels array: ");
        for(int i = 0; i < MX; ++i) {
            printf("%d ", spu.labels[i]);
        } putchar('\n');
    )

    VM(code_file, &spu);

    stk_destroy(&spu.stk);
    stk_destroy(&spu.stk_calls);
    return 0;
}