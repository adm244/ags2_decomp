/* LIBAMP.CPP

  Win32 compatability layer

  The DOS build links the real libamp (deps/libamp); build.mk does not compile
  this file.  These entry points exist so that the shared headers and the
  ac.cpp callers link on a platform that has no AMP: every body below is a
  stub and says so.
*/

extern "C" {

// stub: Win32 compatibility layer; the DOS build links the real libamp.
int install_amp(void)
{
  return 0;
}

// stub: Win32 compatibility layer; the DOS build links the real libamp.
int load_amp(char*filename,int loop)
{
  return 0;
}

#ifdef AMP_POLL
// stub: Win32 compatibility layer; the DOS build links the real libamp.
int poll_amp(void)
{
  return -1;
}

// stub: Win32 compatibility layer; the DOS build links the real libamp.
int run_amp(void)
{
  return -1;
}

#else
// stub: Win32 compatibility layer; the DOS build links the real libamp.
int amp_decode(void)
{
  return -1;
}

// stub: Win32 compatibility layer; the DOS build links the real libamp.
void amp_interrupt(void)
{
}

#endif
// stub: Win32 compatibility layer; the DOS build links the real libamp.
void amp_pause(void)
{
}

// stub: Win32 compatibility layer; the DOS build links the real libamp.
void amp_setvolume(int vol)
{
}

// stub: Win32 compatibility layer; the DOS build links the real libamp.
void amp_resume(void)
{
}

// stub: Win32 compatibility layer; the DOS build links the real libamp.
int replay_amp(void)
{
  return -1;
}

// stub: Win32 compatibility layer; the DOS build links the real libamp.
int seek_amp_abs(int frame)
{
  return -1;
}

// stub: Win32 compatibility layer; the DOS build links the real libamp.
int seek_amp_rel(int framecnt)
{
  return -1;
}

// NOTE: should return 'int', but then it won't match
// stub: Win32 compatibility layer; the DOS build links the real libamp.
void unload_amp(void)
{
}

// stub: Win32 compatibility layer; the DOS build links the real libamp.
int amp_downmix(int mix)
{
  return 0;
}

}
