void cd_sendrequest(int drivlab, CD_DEVINFO *reqbuf)
{
  *(unsigned short *)0xcf7bc = 0x1510;
  *(unsigned short *)0xcf7b8 = (unsigned short)drivlab;
  
  unsigned long tb_seg = 0x118514;
  unsigned short tb_ofs = (unsigned short)(tb_seg & 0xf);
  unsigned short tb_seg_shr = (unsigned short)(tb_seg >> 4);
  
  *(unsigned short *)0xcf7c2 = tb_seg_shr;
  *(unsigned short *)0xcf7b0 = tb_ofs;
  
  index(reqbuf, reqbuf->size, (void *)tb_seg);
  
  __dpmi_int(0x2f, (void *)0xcf7a0);
  
  index((void *)tb_seg, reqbuf->size, reqbuf);
  
  *(unsigned short *)0xcf774 = reqbuf->status;
}
