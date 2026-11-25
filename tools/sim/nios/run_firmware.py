"""Chạy firmware nios2_ucos2 (host, HAL giả) qua JTAG UART giả (pty): gõ lệnh CLI, đọc phản hồi."""
import os, pty, signal, subprocess, sys, time, tty

run_dir, temp, script = sys.argv[1], sys.argv[2], sys.argv[3:]
master, slave = pty.openpty()
tty.setraw(slave)
link = os.path.join(run_dir, "jtag_uart")
if os.path.lexists(link):
    os.unlink(link)
os.symlink(os.ttyname(slave), link)
env = dict(os.environ, NIOS_FAKE_FLASH=os.path.join(run_dir, "flash.bin"), NIOS_FAKE_TEMP=temp)
proc = subprocess.Popen([os.path.join(run_dir, "firmware")], env=env, stdin=subprocess.DEVNULL,
                        stdout=subprocess.PIPE, stderr=subprocess.PIPE)
os.set_blocking(master, False)
out = b""

def pump(sec):
    global out
    end = time.time() + sec
    while time.time() < end:
        try:
            out += os.read(master, 4096)
        except BlockingIOError:
            time.sleep(0.02)

pump(2.0)
for cmd in script:
    if cmd.startswith("sleep:"):
        pump(float(cmd[6:]))
        continue
    os.write(master, (cmd + "\r\n").encode())
    pump(1.0)
proc.send_signal(signal.SIGTERM)
o, e = proc.communicate(timeout=10)
text = out.decode(errors="replace").replace("\x1b", "")
if os.environ.get("FULL"):
    print(text)
for line in text.splitlines():
    if any(k in line for k in ("temperature", "level=", "alarm.high", "saved", "app ", "led ", "stats", "init ",
                               "console", "system started", "boot", "FATAL", "heap", "error", "unknown")):
        print("  |", line.strip()[:110])
print("  stderr:", e.decode(errors="replace").strip()[-300:])
