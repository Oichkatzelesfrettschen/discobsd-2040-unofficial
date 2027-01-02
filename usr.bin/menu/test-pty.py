"""Drive the host menu through a pseudo-terminal, exercising configured
shell commands and literal file and directory arguments. The target
sgtty ioctls remain separate from the host termios implementation.
"""
import fcntl
import os
import pty
import struct
import sys
import tempfile
import termios
import time

MENU = os.path.abspath(sys.argv[1] if len(sys.argv) > 1 else "./menu.host")
DOWN = "\x1b[B"
ENTER = "\r"
QUIT = "q"


def set_winsize(fd, rows=24, cols=80):
    fcntl.ioctl(fd, termios.TIOCSWINSZ, struct.pack("HHHH", rows, cols, 0, 0))


def read_available(fd, timeout=0.4, until=None):
    import select
    out = b""
    end = time.monotonic() + timeout
    while time.monotonic() < end:
        r, _, _ = select.select([fd], [], [], 0.05)
        if fd in r:
            try:
                chunk = os.read(fd, 65536)
            except OSError:
                break
            if not chunk:
                break
            out += chunk
            if until and until in out:
                break
    return out


def send(fd, s):
    os.write(fd, s.encode("latin-1"))


def exercise(directory):
    config = os.path.join(directory, "menu.conf")
    with open(config, "w") as f:
        f.write("# test menu\n")
        f.write("Skip: " + "a" * 130 + "\n")
        f.write("Say hi: echo hi-from-menu | cat\n")

    folder = "-one directory"
    os.mkdir(os.path.join(directory, folder))
    with open(os.path.join(directory, folder, "inside-directory"), "w"):
        pass
    filename = "+file with spaces"
    with open(os.path.join(directory, filename), "w") as f:
        f.write("inside-file\n")

    pid, master = pty.fork()
    if pid == 0:
        os.chdir(directory)
        os.environ["TERM"] = "dumb"
        os.environ.pop("MORE", None)
        os.execv(MENU, [MENU, config])
        os._exit(127)

    def see(marker, keys="", *, command=False):
        if keys:
            send(master, keys)
        until = b"[command finished -- press any key]" if command else marker
        screen = read_available(master, timeout=4, until=until)
        if marker not in screen or until not in screen:
            raise SystemExit(f"menu: expected {marker!r} in {screen!r}")

    try:
        set_winsize(master)
        see(b"GizmoBSD menu")
        see(b"Say hi", DOWN * 3)
        see(b"hi-from-menu", ENTER, command=True)
        see(b"GizmoBSD menu", " ")
        see(b"Directory: ", "k" + ENTER)
        see(b"inside-directory", "\x7f" + folder + ENTER, command=True)
        see(b"GizmoBSD menu", " ")
        see(b"File: ", "k" + ENTER)
        see(b"inside-file", "\x7f" * len("/etc/motd") + filename + ENTER, command=True)
        see(b"GizmoBSD menu", " ")
        see(b"Command: ", "k" + ENTER)
        see(b"prompt-42", "echo prompt-$((6*7))" + ENTER, command=True)
        see(b"GizmoBSD menu", " ")
        send(master, QUIT)
        read_available(master)
    finally:
        os.close(master)
        _, status = os.waitpid(pid, 0)
    if status:
        raise SystemExit(f"menu: unexpected wait status {status}")
    print("PASS: configured pipeline and literal file and directory operands")


if __name__ == "__main__":
    with tempfile.TemporaryDirectory() as directory:
        exercise(directory)
