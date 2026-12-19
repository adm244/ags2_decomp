#include <stdio.h>
#include <stdlib.h>
#include <process.h>
#include <fcntl.h>
#include <unistd.h>
#include <errno.h>

int main(int argc, char **argv)
{
  int fd, rc, sav1, sav2;
  if (argc < 3) { fprintf(stderr, "usage: run2 logfile prog args...\n"); return 2; }
  fd = open(argv[1], O_WRONLY|O_CREAT|O_TRUNC, 0644);
  if (fd < 0) { perror("run2: open"); return 2; }
  fflush(stdout); fflush(stderr);
  sav1 = dup(1); sav2 = dup(2);
  dup2(fd, 1); dup2(fd, 2);
  rc = spawnvp(P_WAIT, argv[2], argv + 2);
  dup2(sav1, 1); dup2(sav2, 2);
  close(sav1); close(sav2); close(fd);
  printf("run2: status=%d errno=%d prog=%s\n", rc, errno, argv[2]);
  return 0;
}
