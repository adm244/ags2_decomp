/*
 * cdrom32.h -- the MSCDEX (INT 2Fh) constants shared by cdrom32.cpp and ac.cpp.
 *
 * AGS 2.20.  Reference image: orig/ac.coff.
 *
 * One definition only: the values were duplicated in ac.cpp and cdrom32.cpp
 * in the upstream tree and could drift apart.  The function numbers are the
 * MSCDEX 2.10 multiplex interface (spec: Ralf Brown INT 2Fh AX=15xxh); the
 * status bits are the ones the engine tests in cd_isplayingaudio() and
 * cd_player_control().
 */
#ifndef __CDROM32_H
#define __CDROM32_H

// MSCDEX multiplex interrupt: INT 2Fh selects the API, AX the call.
#define MSCDEX_INTERRUPT            0x2f   // spec: INT 2Fh, MSCDEX multiplex
#define MSCDEX_GET_DRIVES           0x1500 // spec: AX=1500h, BX=number of drives
#define MSCDEX_GET_DRIVES_SIGNATURE 0x15ff // spec: AX=15ffh, the installed signature
#define MSCDEX_GET_VERSION          0x150C // spec: AX=150Ch, BX=version (0x020A = v2.10)
#define MSCDEX_GET_DRIVE_LETTERS    0x150D // spec: AX=150Dh, one byte per drive
#define MSCDEX_SEND_REQUEST         0x1510 // spec: AX=1510h, IOCTL request block

// minimum MSCDEX version the engine accepts (upstream header: "REQUIRES
// MSCDEX 2.10 OR HIGHER")
#define MSCDEX_MIN_VERSION          0x020A // spec: v2.10, tested in init_cd_player()
#define MSCDEX_VERSION_1_00         0x0100 // spec: the value cd_getversion() reports without MSCDEX

// flags returned with cd_getstatus
#define CDS_DRIVEOPEN    0x0001 // spec: status bit 0, tray is open
#define CDS_DRIVELOCKED  0x0002 // spec: status bit 1, tray locked shut by software
#define CDS_AUDIOSUPPORT 0x0010 // spec: status bit 4, supports audio CDs
#define CDS_DRIVEEMPTY   0x0800 // spec: status bit 11, no CD in drive
#define CDS_AUDIO_PLAYING 0x0200 // spec: status bit tested by cd_isplayingaudio()

#endif
