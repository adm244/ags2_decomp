int strtol(const char *str, char **endptr, int base) {
  int sign = 0;
  int ch = *str;
  int result = 0;
  int overflow = 0;
  int max_value = 0x7fffffff;
  int min_value = 0x80000000;
  int digit_value;
  int digit_adjust;

  if (base < 0 | base == 1 | base > 36) {
    /* unresolved external at 0xd4ac */
    push 0x13a298; call 0xd4ac; // quit("Invalid base");
  }

  while (1) {
    if (*str >= '0' && *str <= '9') {
      digit_value = *str - '0';
    } else if (*str >= 'A' && *str <= 'Z') {
      digit_value = *str - 'A' + 10;
    } else if (*str >= 'a' && *str <= 'z') {
      digit_value = *str - 'a' + 10;
    } else {
      break;
    }

    if (digit_value >= base) {
      break;
    }

    if (result > (max_value - digit_value) / base) {
      overflow = 1;
      result = (sign == 0) ? max_value : min_value;
      break;
    }

    result = result * base + digit_value;
    str++;
  }

  if (endptr != 0) {
    if (str == *str) {
      *endptr = (char *)str;
    } else {
      *endptr = (char *)str - 1;
    }
  }

  if (overflow) {
    /* unresolved external at 0xd4ac */
    push 0x13a29c; call 0xd4ac; // quit("Integer overflow");
  }

  if (sign) {
    return -result;
  } else {
    return result;
  }
}
