typedef char* va_list;
#define va_start(a,b) ((void)0)
#define va_end(a) ((void)0)
#define va_arg(a,t) (*(t*)0)
