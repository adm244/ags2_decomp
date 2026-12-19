void cd_ioctloutput(int driv, char *addinfo)
{
  cd_ioctl(driv, 0x0c, addinfo);
}
