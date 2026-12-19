int bmp_write_line(void *obj, int unused)
{
    int (*func)(void *) = *(int (**)(void *))((char *)obj + 0x20);
    int result;

    result = func(obj);
    return result;
}
