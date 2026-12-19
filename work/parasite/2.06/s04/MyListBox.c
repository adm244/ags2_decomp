/* unresolved external at 0xc2328 */
extern int *divisor_ptr;

typedef struct MyListBox {
  int type;          /* 0x00 */
  int width;         /* 0x04 */
  int height;        /* 0x08 */
  int something;     /* 0x0c */
  int pad10[4];      /* 0x10-0x1c */
  int vtable;        /* 0x20 */
  int field_24;      /* 0x24 */
  int field_28;      /* 0x28 */
  int field_2c;      /* 0x2c */
  int field_30;      /* 0x30 */
} MyListBox;

MyListBox *MyListBox (MyListBox *this, int type, int w, int h, int something)
{
  NewControl(this);
  this->vtable   = 0x1e1d4;
  this->type     = type;
  this->width    = w;
  this->height   = h;
  this->something = something;

  {
    int divisor = *divisor_ptr;               /* value at 0xc2328 */
    int rem = (this->something - 4) % divisor;/* signed remainder */
    this->something -= rem;                   /* align down */
    this->field_2c = (this->something - 4) / divisor;
  }

  this->field_24 = 0;
  this->field_28 = 0;
  this->field_30 = 0;
  return this;
}
