python3 - <<'PY'
import os, shutil
root = os.environ['GITHUB_WORKSPACE']
ver = os.environ['AGS_VER']
work = os.path.join(root, 'doswork')
tree = os.path.join(work, 'ags')
os.makedirs(os.path.join(work, 'tmp'), exist_ok=True)
if os.path.isdir(tree):
    shutil.rmtree(tree)
shutil.copytree(os.path.join(root, 'repo', ver), tree)
def w(rel, text):
    p = os.path.join(work, rel)
    with open(p, 'w', newline='') as fh:
        fh.write(text.replace('\r\n', '\n').replace('\n', '\r\n'))
RUN2 = """#include <stdio.h>
#include <stdlib.h>
#include <process.h>
#include <fcntl.h>
#include <unistd.h>
#include <errno.h>

int main(int argc, char **argv)
{
  int fd, rc, sav1, sav2;
  if (argc < 3) { fprintf(stderr, "usage: run2 logfile prog args...\\n"); return 2; }
  fd = open(argv[1], O_WRONLY|O_CREAT|O_TRUNC, 0644);
  if (fd < 0) { perror("run2: open"); return 2; }
  fflush(stdout); fflush(stderr);
  sav1 = dup(1); sav2 = dup(2);
  dup2(fd, 1); dup2(fd, 2);
  rc = spawnvp(P_WAIT, argv[2], argv + 2);
  dup2(sav1, 1); dup2(sav2, 2);
  close(sav1); close(sav2); close(fd);
  printf("run2: status=%d errno=%d prog=%s\\n", rc, errno, argv[2]);
  return 0;
}
"""
BUILD_MK = """CXX = g++
CC = gcc
INC = -I. -I../deps/allegro -I../deps/libamp/src -I../deps/jgmod/src -I../deps/seer
OBJS = ac.o acdialog.o aclang.o acsetup.o cdrom32.o clib32.o lzw.o mouse32.o routefnd.o scriptrt.o

all: $(OBJS)

%.o: %.cpp
\t$(CXX) -c $(INC) -o $@ $<
"""
BOOT_BAT = """@echo off
set PATH=d:\\;c:\\djgpp\\bin;%PATH%
set DJGPP=c:\\djgpp\\djgpp.env
set TMPDIR=d:\\tmp
d:
cd d:\\
gcc -o d:\\run2.exe d:\\run2.c
echo boot_attempted > d:\\bootdone.txt
exit
"""
ENG_BAT = """@echo off
set PATH=d:\\;c:\\djgpp\\bin;%PATH%
set DJGPP=c:\\djgpp\\djgpp.env
set TMPDIR=d:\\tmp
d:
cd d:\\ags\\src
run2 d:\\m_eng.log make -f ..\\build.mk
echo done > d:\\engdone.txt
exit
"""
w('run2.c', RUN2)
w('build.mk', BUILD_MK)
w('boot.bat', BOOT_BAT)
w('eng.bat', ENG_BAT)
print('copied', os.path.join(root, 'repo', ver), '->', tree)
print('src files:', len(os.listdir(os.path.join(tree, 'src'))))
PY
