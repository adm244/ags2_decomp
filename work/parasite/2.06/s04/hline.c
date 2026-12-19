typedef void (*hline_func_t)(void *, int, int, int, int);

void hline(void *obj, int a2, int a3, int a4, int a5)
{
    void *vptr = *(void **)((char *)obj + 0x1c);
    hline_func_t func = *(hline_func_t *)((char *)vptr + 0x20);
    func(obj, a2, a3, a4, a5);
}
