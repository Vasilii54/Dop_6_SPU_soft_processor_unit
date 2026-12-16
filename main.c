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