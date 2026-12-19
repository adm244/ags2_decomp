void cd_driverclose(int driver)
{
  *((unsigned char *)0xcf77a) = 0xe;
  cd_sendrequest(driver, 0xcf778);
}
