/*
 * The game check: the program runs only on the player's own copy of the
 * supported Murakumo: Renegade Mech Pursuit release (North American, title
 * 55530016, version 1).
 * The recompiled code is tied to that exact program, and the download holds
 * no game files, so a release build checks default.xbe before it starts.
 */
#ifndef KSN_GAME_CHECK_H
#define KSN_GAME_CHECK_H

#include <stddef.h>

/* The project's name: windows, messages, the saves folder. The ini and the
 * window title come from RECOMP_APP_NAME in CMakeLists.txt. */
#define KSN_APP "Kusanagi"

/* SHA-1 of the supported default.xbe. build.bat checks the same value. */
#define KSN_XBE_SHA1 "3ed48540d9947bdec73859d60fecdd04ca275d68"

/* 1 if `xbe` (the whole default.xbe, `size` bytes) is the supported release.
 * `found` receives its SHA-1 as 40 lower-case hex digits (empty if it could
 * not be computed); it must hold 41 characters. */
int ksn_game_check(const void *xbe, size_t size, char found[41]);

#endif /* KSN_GAME_CHECK_H */
