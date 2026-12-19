void draw_sprite(void *obj, void *spr, int x, int y)
{
    void *obj_field = *(void **)((char *)obj + 0x1c);
    void *spr_field = *(void **)((char *)spr + 0x1c);

    if (*(int *)((char *)spr_field + 0x4) == 8) {
        void (*func)(void *, void *, int, int) =
            *(void (**)(void *, void *, int, int))((char *)obj_field + 0x34);
        func(obj, spr, x, y);
    } else {
        void (*func)(void *, void *, int, int) =
            *(void (**)(void *, void *, int, int))((char *)obj_field + 0x30);
        func(obj, spr, x, y);
    }
}
