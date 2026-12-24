"""run_exit.py <log> <exe> [args...]: run the game with stderr+stdout in <log>,
then write its full Windows exit code to <log>.exit (0xC0000409 = fast fail,
0xC00000FD = stack overflow, 0xC0000374 = heap corruption, 1 = taskkill)."""
import subprocess, sys
log = sys.argv[1]
with open(log, "wb") as f:
    rc = subprocess.call(sys.argv[2:], stdout=f, stderr=subprocess.STDOUT)
open(log + ".exit", "w").write("exit code 0x%08X\n" % (rc & 0xFFFFFFFF))
