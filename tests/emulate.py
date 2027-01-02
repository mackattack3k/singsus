#!/usr/bin/env python3
"""Runs build/pkg/Singsus.exe, the very file for the unit, in an ARM emulator. Windows CE, Qt and the unit's NEventWatcher.exe are
stand-ins, so this shows that the program does what it should with them, not that the unit behaves like them.
Needs unicorn. With "other" as its argument the unit has other software, and the app must refuse to read."""
import os
import re
import shutil
import struct
import sys
from unicorn import Uc, UC_ARCH_ARM, UC_HOOK_CODE, UC_MODE_THUMB
from unicorn.arm_const import *

HERE = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
PKG, UNIT = os.path.join(HERE, "build", "pkg"), os.path.join(HERE, "build", "emulate")
STICK = os.path.join(UNIT, "UH1", "Singsus")
APP = "\\HDD3\\Qt\\0x000000e9\\app\\"
STUBS, HEAP, STACKS, STACK, BACK, NEVER = 0x70000000, 0x20000000, 0x60000000, 0x40000, 0x700FFF00, float("inf")
R = [UC_ARM_REG_R0, UC_ARM_REG_R1, UC_ARM_REG_R2, UC_ARM_REG_R3]
OTHER = sys.argv[1:] == ["other"]


def code_for(wanted):
    """64 made-up bytes with this checksum (FNV-1a, src/playing.c), to stand for the unit's code: two from the front meet two from the back"""
    step, mask = 16777619, 0xFFFFFFFF; back = pow(step, -1, 1 << 32)
    for salt in range(256):
        h = 2166136261
        for b in bytes(59) + bytes([salt]): h = (h ^ b) * step & mask
        front = {(((h ^ a) * step & mask) ^ b) * step & mask: (a, b) for a in range(256) for b in range(256)}
        for d in range(256):
            g = wanted * back & mask ^ d
            for c in range(256):
                f = g * back & mask ^ c
                if f in front: return bytes(59) + bytes([salt, *front[f], c, d])


sums = dict(re.findall(r"#define (\w+_SUM) (0x\w+)u", open(os.path.join(HERE, "src", "playing.h")).read()))
watcher_code, auto_code, car_code = (bytes(64) if OTHER else code_for(int(sums[k], 16)) for k in ("CODE_SUM", "AUTO_SUM", "CAR_SUM"))
shutil.rmtree(UNIT, ignore_errors=True)
shutil.copytree(PKG, os.path.join(UNIT, "HDD3", "Qt", "0x000000e9", "app")); os.makedirs(os.path.join(STICK, "radio"))
SETTINGS = os.path.join(UNIT, "HDD3", "Qt", "0x000000e9", "data", "settings.txt")
os.makedirs(os.path.dirname(SETTINGS)); open(SETTINGS, "w").write("hide=1\npark=0\nsize=2\n")      # as a run before left it

uc = Uc(UC_ARCH_ARM, UC_MODE_THUMB)
uc.ctl_set_cpu_model(UC_CPU_ARM_CORTEX_A15)
uc.reg_write(UC_ARM_REG_C1_C0_2, uc.reg_read(UC_ARM_REG_C1_C0_2) | (0xF << 20)); uc.reg_write(UC_ARM_REG_FPEXC, 0x40000000)
for a, n in ((HEAP, 0x4000000), (STUBS, 0x100000), (STACKS, 64 * STACK)): uc.mem_map(a, n)
u32 = lambda a: struct.unpack("<I", uc.mem_read(a, 4))[0]
w32 = lambda a, *v: uc.mem_write(a, struct.pack("<%dI" % len(v), *[x & 0xFFFFFFFF for x in v]))
wput = lambda a, t: uc.mem_write(a, t.encode("utf-16le") + b"\0\0")
heap_at = HEAP


def alloc(n):
    global heap_at
    a, heap_at = heap_at, heap_at + (n + 23 & ~7)
    return a


def cstr(a):
    b = b""
    while b"\0" not in b: b += bytes(uc.mem_read(a + len(b), 1))
    return b[:-1].decode("latin-1")


def wstr(a, n=None):
    b = b""
    while (n is None or len(b) < 2 * n) and not (n is None and b[-2:] == b"\0\0" and b): b += bytes(uc.mem_read(a + len(b), 2))
    return (b if n is not None else b[:-2]).decode("utf-16le")


exe = open(os.path.join(PKG, "Singsus.exe"), "rb").read()
pe = struct.unpack_from("<I", exe, 0x3C)[0]; opt = pe + 24
entry, base = (struct.unpack_from("<I", exe, opt + o)[0] for o in (16, 28))
uc.mem_map(base, struct.unpack_from("<I", exe, opt + 56)[0] + 0xFFF & ~0xFFF)
for i in range(struct.unpack_from("<H", exe, pe + 6)[0]):
    vs, va, rs, ro = struct.unpack_from("<4I", exe, opt + struct.unpack_from("<H", exe, pe + 20)[0] + 40 * i + 8)
    uc.mem_write(base + va, exe[ro:ro + min(rs, vs)])
names, by_name = [], {}


def stub(name):
    if name not in by_name: by_name[name] = STUBS + 4 * len(names); uc.mem_write(by_name[name], b"\x70\x47\x00\xbf"); names.append(name)      # bx lr
    return by_name[name] | 1


o = base + struct.unpack_from("<I", exe, opt + 104)[0]
while u32(o + 12):
    ilt, iat, k = base + (u32(o) or u32(o + 16)), base + u32(o + 16), 0
    while u32(ilt + 4 * k):
        n = cstr(base + u32(ilt + 4 * k) + 2); w32(iat + 4 * k, alloc(32) if n.startswith("?staticMetaObject") else stub(n)); k += 1
    o += 20

now, threads, current, stop, born, in_call = 1000.0, [], None, None, [], False
files, events, props, links, timers, tiles, strange, last_error, full = {}, {}, {}, {}, {}, [], set(), 0, 0
layout = (10, 56, 748, 300, 10, 56, 3)


class Unit:                                              # NEventWatcher.exe
    code, state, texts, start, playing = watcher_code, bytearray(0x370), bytearray(0xEF6), 0, False
    programs, reads = ["NK.EXE", "NEventWatcher.exe", "HMIManager.exe", "AndroidAuto.exe", "Radio.exe"], 0

    @classmethod
    def song(cls, title, artist, length, elapsed):
        for i, t in ((1, title), (3, artist), (2, "Album")): b = t.encode() + b"\0"; cls.texts[i * 0x2FE:i * 0x2FE + len(b)] = b
        struct.pack_into("<III", cls.state, 0xC, length, elapsed, elapsed); struct.pack_into("<I", cls.state, 0x350, 1)


class Auto:                                              # AndroidAuto.exe
    on, memory = False, bytearray(4096)

    @classmethod
    def song(cls, state, *texts):                        # artist, title, album
        cls.on = True; struct.pack_into("<I", cls.memory, 4, state)
        for i, t in enumerate(texts): struct.pack_into("<I", cls.memory, 0x14 + 8 * i, 0x500100 + 0x200 * i); b = t.encode("utf-16le") + b"\0\0"; cls.memory[0x10C + 0x200 * i:0x10C + 0x200 * i + len(b)] = b


class Car:                                               # HMIManager.exe
    memory, reads = bytearray(8192), 0                    # at 0x37F2000
    put = classmethod(lambda c, at, v: struct.pack_into("<I", c.memory, at, v))

    @classmethod
    def text(cls, at, t): b = t.encode("utf-16le"); cls.memory[at:at + 200] = bytes(200); cls.memory[at + 12:at + 12 + len(b)] = b

    @classmethod
    def song(cls, *texts):                               # source, artist, album, title
        cls.put(0x16C, 0x203F5AC); cls.put(0x174, 0x37F2F00); cls.text(0xF00, "DIM_SoundArea"); cls.put(0x1B4, 0x37F2400)
        for i, t in enumerate(texts):
            for at, v in ((0x404 + 24 * i, 0x37F2418 + 24 * i), (0x410 + 24 * i, 0x37F2600 + 40 * i), (0x610 + 40 * i, 0x37F216C), (0x618 + 40 * i, 0x37F3000 + 256 * i)): cls.put(at, v)
            cls.text(0x1000 + 256 * i, t)


Car.song("", "", "", "")                                  # there from the start, as the unit makes it before it opens an app


class Net: names, rules = [], 0


class Thread:
    def __init__(self, fn, args):
        self.wake, self.on, self.then = now, None, None
        for r in R: uc.reg_write(r, 0)
        for r, a in zip(R, args): uc.reg_write(r, a)
        uc.reg_write(UC_ARM_REG_SP, STACKS + STACK * (len(all_threads) + 1) - 64); uc.reg_write(UC_ARM_REG_LR, BACK | 1); uc.reg_write(UC_ARM_REG_PC, fn)
        self.ctx, self.pc = uc.context_save(), fn; all_threads.append(self); threads.append(self)


all_threads = []


def run(t, result=None):
    global current, stop
    current, stop = t, None; uc.context_restore(t.ctx)
    if result is not None: uc.reg_write(R[0], result)
    uc.emu_start(t.pc, BACK)
    if stop is None: threads.remove(t); return
    t.pc = uc.reg_read(UC_ARM_REG_LR); t.ctx = uc.context_save()


def pause(until, on=None, then=None):
    global stop
    assert not in_call, "the window's thread waits"
    stop = 1; current.wake, current.on, current.then = until, on, then; uc.emu_stop()


def call(fn, *args):                                     # on the window's thread, which waits in exec()
    global in_call, current
    current = gui; uc.context_restore(gui.ctx)
    for r, v in zip(R, args): uc.reg_write(r, v)
    uc.reg_write(UC_ARM_REG_LR, BACK | 1); in_call = True; uc.emu_start(fn, BACK); in_call = False


def real(p): return os.path.join(UNIT, *[x for x in p.split("\\") if x])
def arg(i): return uc.reg_read(R[i]) if i < 4 else u32(uc.reg_read(UC_ARM_REG_SP) + 4 * (i - 4))
def handle(v): files[len(files) * 4 + 100] = v; return len(files) * 4 + 96


def program(a, i):
    if i >= len(Unit.programs): return 0
    assert u32(a) == 564, "PROCESSENTRY32 is %d bytes" % u32(a)
    w32(a + 8, 0x1000 + i); wput(a + 36, Unit.programs[i]); return 1


def on_call(_uc, at, _s, _):
    global last_error, full
    n, r = names[(at - STUBS) // 4], 0
    if n == "GetTickCount": r = int(now)
    elif n in ("EnterCriticalSection", "LeaveCriticalSection", "InitializeCriticalSection"): return
    elif n == "LocalAlloc": r = alloc(arg(1))
    elif n == "memcpy": uc.mem_write(arg(0), bytes(uc.mem_read(arg(1), arg(2)))); return
    elif n == "Sleep": return pause(now + max(1, arg(0)))
    elif n == "CreateEventW": r = handle(0); events[r] = False
    elif n == "EventModify": events[arg(0)] = arg(1) == 3; r = 1
    elif n == "WaitForSingleObject":
        h = arg(0)
        if h not in events: uc.reg_write(R[0], 0); return
        return pause(now + arg(1), lambda: events[h], lambda: 0 if events.__setitem__(h, False) else 258)
    elif n == "CreateMutexW": r = handle(0)
    elif n == "GetModuleFileNameW": wput(arg(1), APP + "Singsus.exe"); r = len(APP) + 11
    elif n in ("GetSystemTime", "GetLocalTime"): uc.mem_write(arg(0), struct.pack("<8H", 2026, 12, 3, 30, 9, 5, 7, 0))
    elif n == "GetLastError": r = last_error
    elif n == "CreateFileW":
        p, w, how = real(wstr(arg(0))), arg(1) & 0x40000000, arg(4)
        try: r = handle(open(p, "rb" if not w else "r+b" if how in (3, 4) and (os.path.exists(p) or how == 3) else "w+b"))
        except OSError: r, last_error = 0xFFFFFFFF, 2
    elif n == "ReadFile": d = files[arg(0)].read(arg(2)); uc.mem_write(arg(1), d); w32(arg(3), len(d)); r = 1
    elif n == "WriteFile": files[arg(0)].write(bytes(uc.mem_read(arg(1), arg(2)))); w32(arg(3), arg(2)); r = 1
    elif n == "SetFilePointer": r = files[arg(0)].seek(arg(1), arg(3))
    elif n == "GetFileSize": files[arg(0)].flush() if files[arg(0)].writable() else 0; r = os.fstat(files[arg(0)].fileno()).st_size
    elif n == "FlushFileBuffers": files[arg(0)].flush(); r = 1
    elif n == "CloseHandle": r = 1; f = files[arg(0)]; f.close() if hasattr(f, "close") else 0
    elif n in ("DeleteFileW", "MoveFileW"):
        p = real(wstr(arg(0))); r = int(os.path.exists(p))
        if r: os.remove(p) if n == "DeleteFileW" else os.rename(p, real(wstr(arg(1))))
    elif n == "CreateDirectoryW": os.makedirs(real(wstr(arg(0))), exist_ok=True); r = 1
    elif n == "GetFileAttributesW": p = real(wstr(arg(0))); r = 0xFFFFFFFF if not os.path.exists(p) else 0x10 if os.path.isdir(p) else 0x80
    elif n in ("FindFirstFileW", "FindNextFileW"):
        if n == "FindFirstFileW":
            d, _, pat = wstr(arg(0)).rpartition("\\"); d = real(d); got = [f for f in os.listdir(d) if f.startswith(pat.rstrip("*"))] if os.path.isdir(d) else []; r = handle((d, got)) if got else 0xFFFFFFFF
        else: d, got = files[arg(0)]; r = 1 if got else 0
        if got: f = os.path.join(d, got[0]); w32(arg(1), 0x10 if os.path.isdir(f) else 0x80); w32(arg(1) + 28, 0, os.path.getsize(f)); wput(arg(1) + 40, got.pop(0))
    elif n == "wsprintfW":
        f, k, out, i = wstr(arg(1)), 2, "", 0
        while i < len(f):
            if f[i] != "%": out += f[i]; i += 1; continue
            j = i + 1
            while f[j].isdigit(): j += 1
            out += wstr(arg(k)) if f[j] == "s" else ("%" + f[i + 1:j + 1]) % arg(k); k += 1; i = j + 1
        wput(arg(0), out); r = len(out)
    elif n == "CreateThread": born.append((arg(2), (arg(3),))); r = handle(0)
    elif n == "LoadLibraryW": r = handle(0)
    elif n == "GetProcAddressW": r = stub(wstr(arg(1)))
    # the network: there is none
    elif n == "gethostbyname": Net.names.append(cstr(arg(0))); r = 0
    elif n == "WSAGetLastError": r = 11001
    elif n == "FwpmFilterAdd0": Net.rules += 1
    elif n == "?GetInstance@QVICIFStreamCore@@SAPAV1@XZ": r = 0
    # whether the car moves
    elif n.startswith("?GetInstance@QVICIFHUInfo"): r = 0x7000F100
    elif n.startswith("?AddEventCallback@QVICIFHUInfo"): Unit.listener = arg(1); r = 1
    # toolhelp.dll
    elif n == "CreateToolhelp32Snapshot": assert (arg(0), arg(1)) == (0x40000002, 0); r = 0x5000
    elif n == "Process32First": Unit.at = 0; r = program(arg(1), 0)
    elif n == "Process32Next": Unit.at += 1; r = program(arg(1), Unit.at)
    elif n == "Toolhelp32ReadProcessMemory":
        who, at0, n0 = Unit.programs[arg(0) - 0x1000], arg(1), arg(3)
        if who == "Radio.exe": r = int(0x1F1000 <= at0 < 0x1F5000); uc.mem_write(arg(2), b"radio" * 800 + bytes(96)) if r else 0; w32(arg(4), n0 * r); uc.reg_write(R[0], r); return
        if who == "AndroidAuto.exe":
            for a0, b in ((0x3BFC0, auto_code), (0x1AB054, struct.pack("<I", 0x500000 if Auto.on else 0)), (0x500000, Auto.memory)):
                if a0 <= at0 and at0 + n0 <= a0 + len(b): uc.mem_write(arg(2), bytes(b[at0 - a0:at0 - a0 + n0])); w32(arg(4), n0); r = 1
            uc.reg_write(R[0], r); return
        if who == "HMIManager.exe":
            assert at0 == 0x203F5AC or 0x3000000 <= at0 < 0x4000000, "a place that is not known: %x" % at0
            for a0, b in ((0x203F5AC, car_code), (0x37F2000, Car.memory)):
                if a0 <= at0 and at0 + n0 <= a0 + len(b): uc.mem_write(arg(2), bytes(b[at0 - a0:at0 - a0 + n0])); w32(arg(4), n0); r = 1
            Car.reads += at0 != 0x203F5AC; uc.reg_write(R[0], r); return
        if who == "gone.exe": uc.reg_write(R[0], 0); return
        assert who == "NEventWatcher.exe", "another program is read"
        if Unit.playing: struct.pack_into("<I", Unit.state, 0x10, int(now - Unit.start) // 1000 * 1000)
        for at0, b in ((0x2BD87C, Unit.code), (0x7A95C0, Unit.state), (0x7A9960, Unit.texts)):
            if at0 <= arg(1) and arg(1) + arg(3) <= at0 + len(b): uc.mem_write(arg(2), bytes(b[arg(1) - at0:arg(1) - at0 + arg(3)])); w32(arg(4), arg(3)); r = 1
        assert r, "a place that is not known: %x" % arg(1)
        Unit.reads += arg(1) != 0x2BD87C
    # Qt
    elif n.startswith("?fromWCharArray@"): t = wstr(arg(1), arg(2)); a = alloc(2 * len(t) + 2); wput(a, t); w32(arg(0), a); r = arg(0)
    elif n.startswith("?fromLocalFile"): w32(arg(0), u32(arg(1))); r = arg(0)
    elif n.startswith("?setSource"): props["source"] = wstr(u32(arg(1)))
    elif n == "??0QVariant@@QAA@H@Z": w32(arg(0), 1, arg(1)); r = arg(0)
    elif n == "??0QVariant@@QAA@ABVQString@@@Z": w32(arg(0), 2, u32(arg(1))); r = arg(0)
    elif n.startswith("?setProperty"): k, v = u32(arg(2)), u32(arg(2) + 4); props[cstr(arg(1))] = v if k == 1 else wstr(v); r = 1
    elif n.startswith("?rootObject"): r = 0x7000F000
    elif n.startswith("?connect@"): links[cstr(arg(2))[1:]] = (arg(3), cstr(arg(4))[1:]); w32(arg(0), 1); r = arg(0)
    elif n.startswith("?startTimer"): timers[len(timers) + 1] = [arg(1), now + arg(1), arg(0)]; r = len(timers)
    elif n.startswith("?killTimer"): timers[arg(1)][1] = NEVER
    elif n.startswith("?timerId"): r = u32(arg(0))
    elif n.startswith("?exec@"): return pause(NEVER)
    elif n.startswith("?getWidgetAttribute"): w32(arg(1), *layout); r = arg(1)
    elif n.startswith("?requestGetStartUp"): w32(arg(1), 0, 0, 0, 0); r = arg(1)
    elif n.startswith("?requestFullScreenView"): full += 1
    elif n.startswith("?registerApp"): tiles.append(wstr(u32(arg(1))))
    elif n.startswith("??0") or n.startswith("?requestedFormat"): r = arg(0) if n.startswith("??0") else arg(1)
    else: strange.add(n)
    uc.reg_write(R[0], r & 0xFFFFFFFF)


uc.hook_add(UC_HOOK_CODE, on_call, begin=STUBS, end=STUBS + 0xFFF00)


def slot(signal):
    """as Qt does it: the number of the slot is looked up in the meta-object, by its name"""
    obj, name = links[signal]
    call(u32(u32(obj)), obj); meta = uc.reg_read(R[0]); strings, data, handler = u32(meta + 4), u32(meta + 8), u32(meta + 12)
    text = lambda i: cstr(strings + 16 * i + u32(strings + 16 * i + 12))
    for i in range(u32(data + 16)):
        if text(u32(data + 4 * (14 + 5 * i))) + "()" == name: args = alloc(16); call(handler, obj, 0, i, args); return
    raise SystemExit("FAIL  there is no slot " + name)


def go(ms):
    global now
    end = now + ms
    while now < end:
        while born: Thread(*born.pop(0))
        for t in list(threads):
            if t.wake <= now or (t.on and t.on()): run(t, (t.then or (lambda: None))())
        for i, t in list(timers.items()):
            if t[1] <= now: t[1] = now + t[0]; e = alloc(8); w32(e, i); call(u32(u32(t[2]) + 4 * TIMER), t[2], e)
        now += 5


TIMER = 6                                                # timerEvent in QObject's vtable
cmd = alloc(80); wput(cmd, "0x000000e9 0x00000007")
gui = Thread(base + entry, (1, 0, cmd))
wrong = 0


def check(what, ok):
    global wrong
    print("ok   " if ok else "FAIL ", what); wrong += not ok


go(2000)
check("the QML is loaded and the window is up", props.get("source", "").endswith("qml\\main.qml") and props.get("safeWidth") == 748)
check("nothing plays: it says what to do", props["message"].startswith("Play a song") and not props["title"] and not Net.names)
check("the settings of the last run are there", (props["hideSong"], props["textSize"]) == (1, 2))
slot("bigger()"); go(50); check("nothing is bigger than big", props["textSize"] == 2)
slot("hide()"); slot("smaller()"); slot("smaller()"); go(100)
check("changed on the screen and saved", (props["hideSong"], props["textSize"]) == (0, 0) and open(SETTINGS).read() == "hide=0\npark=0\nsize=0\n" and not os.path.exists(SETTINGS + ".new"))
slot("smaller()"); slot("bigger()"); go(100); check("and again", props["textSize"] == 1 and open(SETTINGS).read() == "hide=0\npark=0\nsize=1\n")
def drive(level): call(u32(u32(Unit.listener) + 8), Unit.listener, level, int(level > 0)); go(200)
Unit.song("Sång på svenska", "Någon", 200000, 0); Unit.start, Unit.playing = now, True; go(4500)
if OTHER:
    Auto.song(2, "Bilbandet", "Vägen hem", "Skivan"); Car.song("Senstream", "Bilbandet", "Skivan", "Vägen hem"); go(6000)
    check("other software in the unit: nothing is read, and the screen says so", Unit.reads == Car.reads == 0 and not props["title"] and props["details"].count("other software") == 3)
else:
    check("CarPlay: %s, %s" % (props["title"], props["artist"]), (props["title"], props["artist"]) == ("Sång på svenska", "Någon") and props["details"].count("ready") == 3)
    check("the time follows: " + props["time"], props["time"] in ("CarPlay  0:04 / 3:20", "CarPlay  0:05 / 3:20"))
    check("LRCLIB is asked for, after leave from the firewall: %s" % Net.names[:1], Net.names[:1] == ["lrclib.net"] and Net.rules == 2)
    check("no connection: it says so", "Trying again" in props["message"])
    drive(3); check("the car drives: nothing changes", "parked" not in props["message"]); slot("parked()"); go(200)
    check("only while parked is turned on: the lyrics go, the song stays", "only while parked" in props["message"] and props["title"] == "Sång på svenska" and "park=1" in open(SETTINGS).read())
    drive(0); check("parked: they are back", "parked" not in props["message"]); drive(2); slot("parked()"); go(200); check("turned off while driving", "parked" not in props["message"]); drive(0)
    Auto.song(3, "Bilbandet", "Vägen hem", "Skivan"); go(500); check("Android Auto is there but paused: CarPlay stays", props["title"] == "Sång på svenska")
    Unit.playing = False; struct.pack_into("<I", Unit.state, 0x350, 2); go(300); t = props["time"]; go(3000)
    check("a pause holds the time, and it stays with CarPlay: " + t, props["time"] == t and "paused" in t)
    Car.song("CarPlay", "Någon", "Album", "Sång på svenska"); go(2500); check("the car has the song that is paused: it stays paused", props["time"] == t)
    struct.pack_into("<I", Unit.state, 0x350, 3); go(300); check("and while the phone winds it", props["time"].startswith("CarPlay"))
    struct.pack_into("<I", Unit.state, 0x350, 0); go(300); check("but if it is stopped there, it plays from somewhere else", props["time"].startswith("Car  "))
    struct.pack_into("<I", Unit.state, 0x350, 2); go(300)
    Car.song("CarPlay", "Någon & En till", "Album", "Sång på svenska"); go(300); check("also if the car has more artists", props["time"] == t)
    Car.song("USB", "En annan", "Album", "Sång på svenska"); go(300); check("the same title by another artist is another song", (props["artist"], props["time"][:3]) == ("En annan", "Car"))
    Car.song("FM-radio", "", "", "87.5 MHz"); go(300); check("a radio station is no song", props["title"] == "Sång på svenska")
    Car.song("Senstream", "Bilbandet", "Skivan", "Från appen"); go(2300)
    check("another app plays: " + props["time"], (props["title"], props["artist"], props["time"]) == ("Från appen", "Bilbandet", "Car  0:02 since it began"))
    struct.pack_into("<I", Unit.state, 0x350, 1); go(300); check("CarPlay plays: it knows more than the car", props["title"] == "Sång på svenska")
    struct.pack_into("<I", Unit.state, 0x350, 2); Car.song("", "", "", ""); go(300); check("nothing plays: the song that is paused is back", props["title"] == "Sång på svenska" and "paused" in props["time"])
    slot("full()"); check("a tap asks for the full screen", full == 1)
    slot("notifyWillSetWidgetState()"); layout = (0, 0, 768, 1024, 0, 0, 4); slot("notifyDidSetWidgetState()"); go(300)
    check("the full screen is taken", (props["safeWidth"], props["safeHeight"], props["small"]) == (768, 1024, 0))
    Auto.song(2, "Bilbandet", "En ny", "Skivan"); go(2300)
    check("Android Auto plays: " + props["time"], (props["title"], props["artist"], props["time"]) == ("En ny", "Bilbandet", "Android Auto  0:02 since it began"))
    slot("back()"); slot("forth()")
    Auto.song(3, "Bilbandet", "En ny", "Skivan"); struct.pack_into("<I", Unit.state, 0x350, 1); go(500); check("CarPlay plays again: it goes back to it", props["title"] == "Sång på svenska")
    Unit.programs[1] = "gone.exe"; go(6000); check("the CarPlay program is gone: the song of Android Auto is shown", props["title"] == "En ny")
go(6000)
d = open(os.path.join(STICK, "radio", "radio1.bin"), "rb").read()
check("the radio's memory is on the stick: %d pieces" % (len(d) // 4100), len(d) == 4 * 4100 and d[:4] == struct.pack("<I", 0x1F1000) and d[4:9] == b"radio")
logs = [f for f in os.listdir(STICK) if f.endswith(".log")]; log = open(os.path.join(STICK, logs[0]), encoding="latin-1").read() if logs else ""
check("the log is on the stick", "[watcher]" in log)
check("no title is in it", "svenska" not in log and "Bandet" not in log and "Bilbandet" not in log and "gon" not in log.replace("Singsus", ""))
check("no error is in it", "ERROR" not in log and "FAILED" not in log)
check("the threads have room: %d" % len(all_threads), len(all_threads) < 64)
print("not answered by the stand-ins:", ", ".join(sorted(x.split("@")[0] for x in strange)))
sys.exit(wrong > 0)
