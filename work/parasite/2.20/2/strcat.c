char *my_strcat(char *dest, const char *src) {
    char *orig_dest = dest;
    
    while (*dest != '\0') {
        dest++;
    }
    
    while ((*dest = *src) != '\0') {
        dest++;
        src++;
    }
    
    return orig_dest;
}
