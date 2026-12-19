void *MyTextBox(void *c, int a2, int a3, int a4, const char *txt)
{
    /* call NewControl(c) */
    NewControl(c);

    /* c->field_20 = 0x1e194; */
    *(int *)((char *)c + 0x20) = 0x1e194;

    /* c->field_0  = a2; */
    *(int *)c = a2;
    /* c->field_4  = a3; */
    *(int *)((char *)c + 4) = a3;
    /* c->field_8  = a4; */
    *(int *)((char *)c + 8) = a4;

    if (txt != 0) {
        /* strcpy(c+0x24, txt); */
        strcpy((char *)c + 0x24, txt);
    } else {
        /* c->field_24 = 0; */
        *((char *)c + 0x24) = 0;
    }

    /* ++*(int *)0xc2328; */
    ++*(int *)0xc2328;
    /* c->field_c = *(int *)0xc2328; */
    *(int *)((char *)c + 0xc) = *(int *)0xc2328;

    return c;
}
