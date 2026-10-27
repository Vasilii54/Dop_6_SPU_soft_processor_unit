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

uint32_t get_num_comm(char* curr);
uint32_t get_num_comm_const(const char* curr);

int main() {
    printf("\nJe key is: %u\n\n\n", get_num_comm_const("je"));


    printf("%u\n", get_num_comm_const("push"));
    printf("%u\n", get_num_comm_const("add"));
    printf("%u\n", get_num_comm_const("sub"));
    printf("%u\n", get_num_comm_const("mul"));
    printf("%u\n", get_num_comm_const("divi"));
    printf("%u\n", get_num_comm_const("out"));
    printf("%u\n", get_num_comm_const("jmp"));
    printf("%u\n", get_num_comm_const("ja"));
    printf("%u\n", get_num_comm_const("jae"));
    printf("%u\n", get_num_comm_const("jb"));
    printf("%u\n", get_num_comm_const("jbe"));
    printf("%u\n", get_num_comm_const("je"));
    printf("%u\n", get_num_comm_const("jne"));
    printf("%u\n", get_num_comm_const("call"));
    printf("%u\n", get_num_comm_const("ret"));
    printf("%u\n", get_num_comm_const("hlt"));
    printf("%u\n", get_num_comm_const("in"));

    printf("\nPop key is: %u\n", get_num_comm_const("pop"));
    return 0;
}

uint32_t get_num_comm(char* curr) { // сопоставляет 4 буквенному слову число (уникальное)
    uint32_t res = 0;
    for(size_t i = 0; i < 4 && curr[i] != '\0' && curr[i] != EOF; ++i) { // 4 = кол-во байт в uint32_t
        res += (uint8_t)curr[i] << (i*8);
    }
    return res;
}

uint32_t get_num_comm_const(const char* curr) { // сопоставляет 4 буквенной КОНСТАНТЕ число (уникальное)
    uint32_t res = 0;
    for(size_t i = 0; i < 4; ++i) { // 4 = кол-во байт в uint32_t
        res += (uint8_t)curr[i] << (i*8);
    }
    return res;
}