/*
   AGSScript / SCOM engine interface (2.20 and later).

   2.06 linked SeeR (deps/seer, seer.h).  2.20 replaced the whole script
   compiler and interpreter with Chris Jones' own CSCOMP/CSRUN (the binary
   carries the 'SCOM' container signature, version <= 0x51 = 81 in the 2.4b
   image; see re_knowledge_pack section 3).

   HOW MUCH OF THIS FILE IS MEASURED
   ----------------------------------
   * The SCOM container (signature 'SCOM' + version) and the 38 SCMD_*
     opcodes are measured on the 2.4b image, not on 2.20/2.50 separately
     (re_knowledge_pack 3.2/3.3: 2.50 shares the SCOM/SCMD VM).
   * The export registration routine is STILL called scAdd_External_Symbol
     in the 2.20 image (0x2d9e0) and the 2.50 image (0x45180) - the name is
     evidenced by the reports (work/ags220/DELTA.md, work/ags250/DELTA.md).
   * The 2.20/2.50 ccScript / ccInstance layouts are NOT measured by any of
     the three DELTA reports.  The members 'code' and 'data_stack' below are
     the 2.06 SeeR idioms that the NOT-YET-PORTED script glue in ac.cpp still
     touches (ToCodeINT / scVar / the data-stack save/restore).  They are a
     carry-over, not a 2.20/2.50 measurement.
   * The VM implementation (CSRUN) is not reconstructed in this tree: the
     deltas do not cover its bodies.  2.06 did not carry SeeR's implementation
     either - it was the external deps/seer library built as libseer.a.
*/
#ifndef __CSCOMP_H
#define __CSCOMP_H

#include <stdio.h>
#include <stdlib.h>

/* SCOM container format bound: fread_script rejects fileVer > 0x51 (2.4b). */
#define SCOM_VERSION 81
#define SCOM_VERSIONSTR "0.81"
#define ENDFILESIG 0xBEEFCAFEUL

struct ccScript;
struct ccInstance;
typedef struct ccScript ccScript;
typedef struct ccInstance ccInstance;

/* ccScript: header read by fread_script as 8 consecutive fget_long() calls
   (fileVer, globaldatasize, codesize, stringssize, numfixups, numimports,
   numexports, ENDFILESIG) - re_knowledge_pack 3.2.  The full 2.20/2.50
   layout is unmeasured; only the header fields are named here. */
struct ccScript {
  int   fileVer;
  int   globaldatasize;
  int   codesize;
  int   stringssize;
  int   numfixups;
  int   numimports;
  int   numexports;
  unsigned long endfilesig;
  /* body (code, strings, fixups, imports, exports) follows; not modelled */
};

/* ccInstance: only the members the 2.06-derived glue in ac.cpp touches are
   named (registers/data stack).  In 2.4b the registers are at +0x984 with
   registers[1]=SP, [2]=MAR, [3]=AX (6 registers, re_knowledge_pack 3.4);
   the 2.20/2.50 offsets were not measured. */
struct ccInstance {
  ccScript *code;        /* 2.06 SeeR idiom carried over (ToCodeINT)      */
  char     *data_stack;  /* 2.06 SeeR idiom carried over (scVar, save/restore) */
  int       registers[6]; /* SCOM VM registers (2.4b: SP=1, MAR=2, AX=3)  */
  int       pc;
  int       line_number;
};

/* 2.06 SeeR data-access macro, kept for the save/restore glue. */
#define scVar(inst,adr,typ) (*((typ*)((inst)->data_stack+256*4+(adr))))

/* SCOM / CSCOMP entry points used by the 2.20+ engine. */
extern void        scAdd_External_Symbol(char *name, void *addr);
extern ccInstance *ccCreateInstance(ccScript *sc);
extern void        ccFreeInstance(ccInstance *i);
extern int         ccCallInstance(ccInstance *i, int address, ...);
extern int         ccGetSymbolAddr(ccInstance *i, char *name);
extern int         ccError;
extern char       *ccErrorMsg;

/* SeeR-era spellings still used by the unported glue (2.06 -> SCOM aliases). */
typedef ccScript *scScript;
typedef ccInstance scInstance;
#define scCreate_Instance(sc, x) ccCreateInstance(sc)
#define scFree_Instance(i)       ccFreeInstance(i)
#define scCall_Instance          ccCallInstance
#define scGet_Symbol             ccGetSymbolAddr
#define scErrorNo                ccError
#define scErrorMsg               ccErrorMsg

#endif