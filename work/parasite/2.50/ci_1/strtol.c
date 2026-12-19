int strtol(const char *str, char **endptr, int base) {
    int sign = 0;
    int ch = *str;
    int result = 0;
    int overflow = 0;
    int max_value = 0x7fffffff;
    int min_value = 0x80000000;

    if ((base < 0) | (base > 36)) {
        push 0x12b618; call 0xd4ac;  // quit("Invalid base");
    }

    if (base == 0) {
        base = 10;
        if (ch == '0') {
            ch = *(str + 1);
            if ((ch == 'x') | (ch == 'X')) {
                base = 16;
                str += 2;
                ch = *str;
            } else if ((ch >= '0') & (ch <= '7')) {
                base = 8;
                str++;
                ch = *str;
            }
        }
    } else if (base == 16) {
        if ((ch == '0') & (*(str + 1) == 'x')) {
            str += 2;
            ch = *str;
        }
    }

    if (ch == '-') {
        sign = 1;
        str++;
        ch = *str;
    } else if (ch == '+') {
        str++;
        ch = *str;
    }

    if (base == 0) {
        base = 10;
    }

    if (base < 2) {
        base = 10;
    }

    max_value = sign ? 0x80000000 : 0x7fffffff;
    result = max_value / base;

    while (1) {
        int digit = 0;
        if ((ch >= '0') & (ch <= '9')) {
            digit = ch - '0';
        } else if ((ch >= 'A') & (ch <= 'Z')) {
            digit = ch - 'A' + 10;
        } else if ((ch >= 'a') & (ch <= 'z')) {
            digit = ch - 'a' + 10;
        }

        if ((digit < 0) | (digit >= base)) {
            break;
        }

        if (overflow | (result > (max_value - digit) / base)) {
            overflow = 1;
            result = sign ? min_value : max_value;
        } else {
            result = result * base + digit;
        }

        ch = *(++str);
    }

    if (endptr) {
        *endptr = (char *)(overflow ? str - 1 : str);
    }

    return sign ? -result : result;
}
