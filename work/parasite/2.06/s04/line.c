void line(void *obj, int p2, int p3, int p4, int p5, int p6)
{
    void *v1 = *(void **)((char *)obj + 0x1c);
    void (*fn)(void *, int, int, int, int, int) =
        *(void (**)(void *, int, int, int, int, int))((char *)v1 + 0x24);
    fn(obj, p2, p3, p4, p5, p6);
}
