static void dir_of(const char *path, char *out, size_t outsz) {
    const char *s1 = strrchr(path, '/');
    const char *s2 = strrchr(path, '\\');
    const char *slash = (s1 > s2) ? s1 : s2;
    if (!slash) { snprintf(out, outsz, "."); return; }
    size_t n = (size_t)(slash - path);
    if (n >= outsz) n = outsz - 1;
    memcpy(out, path, n);
    out[n] = '\0';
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

    int file = open(path, O_RDONLY);
    if (file < 0) {
        fprintf(stderr, "ERROR: cannot open '%s': %s\n", path, strerror(errno));
        *buffer = NULL;
        return -1;
    }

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
