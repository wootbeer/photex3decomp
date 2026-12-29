#!/usr/bin/env python3
"""Does with Hellbender what hellrun.py and netrun.py do not: clicks, messages to its windows, every line of the menu, the buttons of the
other dialogs, keys as messages, files that are missing, a joystick and a CD. And calls functions that nothing calls. Once with the original,
once with ours, and compares them.

    python decomp/tools/betweennumbers.py --with linkwin hellbender --all OURS.EXE      (it writes OURS.EXE.map too)
    python decomp/tools/windowrun.py OURS.EXE FOLDER [--first o|u] [--second o|u] [--called FILE] [--shots] [--words] [--display N]
                                     [--wrong NAME[+PLACE]] SCRIPT ...

SCRIPT is one of SCRIPTS below. Each starts both programs anew. FOLDER, Wine, Xvfb, the clock and the held timers are as in
netrun.py, but there are two programs only, each on a display of its own. "--second o" is the test of the test; --wrong adds 1 to a variable of
the second when the title has come, which must be seen. --display takes other displays, so that two of these can run at once in two
folders. --shots writes a picture of each display compared to FOLDER/shots, --words prints what the program asked Windows for and what the functions called returned.

A program that waits is only known after a second and a half, so scripts with many looks take long: stick95 a quarter of an hour. The stages are
printed as they come. When a program does not come to rest for LONGEST seconds, the two are not at the same place or one does not close at
the end, that is said and the tool returns an error. SIGTERM ends it with all that it started.

What Windows would do outside of the game is caught in HOOKS: the program's import leads to a place where it stops, what it wants is
noted and compared, and it gets an answer from here. So there is a joystick (joyGetNumDevs, joyGetDevCaps, joyGetPos, joyGetPosEx), a CD with
twelve tracks (mciSendCommand), help and a web browser that open nothing (WinHelp, ShellExecute), and with a "95" at the end of the script's name
a Windows 95 (GetVersion), where the game goes other ways than under Windows NT.

A function that nothing calls is called like this: the message 2029, for which the program has an empty function, stops it there. Then
it goes through a few bytes written beside the clock, which call the function with the numbers wanted, and back to that empty function.
What it returns is compared, and what it wrote to the page for numbers and texts (Hand.page), and all that is compared at any time: the
variables, the enemies, the picture, when it waits every point of the display, and at the end the files.
"""
import functools
import os
import re
import shutil
import signal
import struct
import subprocess
import sys
import threading
import time

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import hellrun  # noqa: E402
import netrun  # noqa: E402
import pe  # noqa: E402
import photex  # noqa: E402
from hellrun import ENEMY, KIND, Comparison, Program  # noqa: E402
from netrun import go, screen, waits, write_png  # noqa: E402

DISPLAY = 94                                         # and the one after it
LONGEST = 300                                        # seconds from one stop to the next
EMPTY, WINDOWS95 = '?message2029@CTRIApp@@UAEXXZ', 0xc0000004
DIALOGS = {**netrun.DIALOGS, **{'?OnInitDialog@C%sDialog@@UAEHXZ' % n: n for n in ('Mission', 'Difficulty', 'Credits', 'Joystick', 'Key')}}
TRACKS = 12
SHADOW, STATE, POINT, PATH, COURSE = 56, 100, 320, 580, 1812       # sizes and places in the game's own structures
LETTERS = 'typedKey', 'getKey', 'getKeyScan'            # these return one byte


@functools.lru_cache(None)
def nothing_returned():
    """The functions that are void in our source: what they leave in the register says nothing"""
    folder = os.path.join(photex.ROOT, 'src', 'hellbender')
    return {n for f in os.listdir(folder) if f.endswith(('.c', '.cpp'))
            for n in re.findall(r'^(?:static )?void (?:\w+ )*(\w+(?:::\w+)?)\(', open(os.path.join(folder, f), encoding='latin1').read(), re.M)}


class Hand(netrun.Seat):
    """One program with what is done with it"""

    def __init__(self, program, steps, windows95):
        self.said, self.hooks, self.calls, self.wanted, self.result, self.windows95, self.used = [], {}, [], False, None, windows95, 0
        self.stick, self.caught, self.cd_errors = [32768, 32768, 32768, 32768, 0, 0xffff], {}, []
        self.level_name, self.goes_on = None, False
        self.late, self.last = False, None
        self.silent = nothing_returned()
        super().__init__(program, 0, None, steps)

    # what Windows is asked for
    def hook(self, name, count, answer, exe=None):
        """The import, or with exe None the function whose address name is. answer(*numbers) gives what it returns, or None: the real one"""
        p, k = self.p, len(self.hooks)
        at = p.clock + 0x400 + 32 * k
        code = b'\x90\xb8\0\0\0\0\xc2' + struct.pack('<H', 4 * count)
        if exe:
            slot = next(a for a, x in pe.PE(exe).imports.items() if x == name)
            real = p.value(slot)
            p.write(at, code)
            p.set_value(slot, at)
        else:
            real = 0
            p.write(at, code)
            p.write(name, b'\xe9' + struct.pack('<i', at - name - 5))
        p.send('b %x' % at)
        self.hooks[at] = name, count, answer, real

    def caught_at(self, at, esp):
        name, count, answer, real = self.hooks[at]
        got = answer(*struct.unpack('<%dI' % count, self.p.read(esp + 4, 4 * count)))
        if got is None:
            self.p.write(at + 1, b'\xb8' + struct.pack('<I', real) + b'\xff\xe0')
        else:
            self.p.write(at + 1, b'\xb8' + struct.pack('<I', got & 0xffffffff) + b'\xc2' + struct.pack('<H', 4 * count))

    def text_at(self, at):
        return self.p.read(at, 200).split(b'\0')[0].decode('latin1') if at > 65535 else at

    def begin(self, exe):
        p = self.p
        p.send('a')
        self.page = int(p.answer()[0], 16)
        # the library for films gets the same clock, or a film's pictures would come by the real time
        at = p.value(next(a for a, x in self.imports.items() if x.startswith('smackw32#'))) & ~0xffff
        while p.read(at, 2) != b'MZ':
            at -= 0x10000
        library = pe.PE(os.path.join(self.folder, 'SMACKW32.DLL'))
        p.set_value(at + next(a for a, x in library.imports.items() if x == 'timeGetTime') - library.image, p.clock + 16)
        if self.windows95:
            self.hook('GetVersion', 0, lambda: WINDOWS95, exe)
        # none in the palette, as when the display has none: Windows refuses, Wine 9 frees the entries and goes on using them
        self.hook('ResizePalette', 2, lambda palette, count: None if count else 0, exe)
        self.hook('WinHelpA', 4, self.help, exe)
        self.hook('ShellExecuteA', 6, lambda *n: self.said.append(('ShellExecute', *map(self.text_at, n[1:5]), n[5])) or 33, exe)
        self.hook('GetProcAddress', 2, self.address, exe)
        self.hook('mciSendCommandA', 4, self.cd, exe)
        self.hook('joyGetNumDevs', 0, lambda: int(self.stick[-1] != 0xffff), exe)
        self.hook('joyGetDevCapsA', 3, self.stick_kind, exe)
        self.hook('joyGetPos', 2, self.stick_place, exe)

    def help(self, window, name, what, data):
        self.said.append(('WinHelp', self.text_at(name), what, self.p.read(data, 16) if data > 65535 else data))
        return 1

    def address(self, library, name):
        name = self.text_at(name)
        if name == 'ShowJoyCPL':                        # no such DLL here has it
            return self.p.clock + 0x3f0
        return None

    def stick_kind(self, number, to, size):
        self.said.append(('joyGetDevCaps', number, size))
        if self.stick[-1] == 0xffff:
            return 167
        low, high, throttle, rudder, buttons = self.kind
        head = struct.pack('<2H32s', 1, 2, b'A stick')
        ranges = low, high, low, high, *((0, 65535) if throttle else (0, 0)), buttons, 10, 1000, *((0, 65535) if rudder else (0, 0)), 0, 0, 0, 0, 0, 6, 4, buttons
        self.p.write(to, (head + struct.pack('<19I', *ranges[:19]) + b'\0' * 292)[:size])
        return 0

    def stick_place(self, number, to):
        self.said.append(('joyGetPos', number))
        x, y, z, r, buttons, pov = self.stick
        self.p.write(to, struct.pack('<4I', x, y, z, buttons))
        return 0

    def stick_more(self, number, to):
        size, flags = struct.unpack('<2I', self.p.read(to, 8))
        self.said.append(('joyGetPosEx', number, size, flags))
        x, y, z, r, buttons, pov = self.stick
        self.p.write(to + 8, struct.pack('<9I', x, y, z, r, 0, 0, buttons, 1, pov))
        return 0

    def cd(self, device, message, flags, to):
        size = {0x803: 20, 0x814: 16, 0x80d: 12, 0x806: 12}.get(message, 0)      # open, status, set, play
        data = self.p.read(to, size) if to else b''
        known = {0x803: '', 0x814: data[8:12], 0x80d: data[4:8], 0x806: data[4:12] if flags & 8 else data[4:8]}.get(message)
        self.said.append(('mciSendCommand', device, hex(message), hex(flags), known))
        if self.cd_errors and self.cd_errors[0] == message:
            self.cd_errors.pop(0)
            return 263
        if message == 0x803:
            self.p.set_value(to + 4, 7)
        elif message == 0x814:
            self.p.set_value(to + 4, TRACKS)
        return 0

    # calls
    def run(self):
        """On to the next picture, the end of a call or until it waits for a message. When that takes LONGEST it is ended"""
        watch = threading.Timer(LONGEST, self.too_late)
        watch.start()
        try:
            return self.on()
        finally:
            watch.cancel()

    def too_late(self):
        self.late = True
        self.p.process.kill()

    def on(self):
        p = self.p
        empty = p.names[EMPTY]
        while True:
            what = p.go()
            if self.late:
                sys.exit('%s did not come to rest in %d seconds, stage %s, last at %s' % (p.title, LONGEST, self.stage, self.last))
            if what[0] in ('end', 'quiet'):
                self.ended = what[0] == 'end'
                return what[0]
            if what[0] == 'error':
                p.errors.append((what[1], what[2], self.stage, self.n))
                if len(p.errors) > 20:
                    p.send('k')
                continue
            at, esp = int(what[1], 16), int(what[2], 16)
            name = p.at_name.get(at)
            p.stopped.add(name)
            self.last = self.hooks[at][0] if at in self.hooks else name
            if at in self.hooks:
                self.caught_at(at, esp)
            elif at == empty:
                if self.wanted:                         # the message for a call
                    self.wanted = False
                elif self.calls:                        # one comes back: the last, as they can lie in each other
                    self.result = p.value(p.clock + 0x3e0)
                    name = self.calls.pop()
                    self.said.append(('returned', name, ('value', None if name in self.silent else self.result & (255 if name in LETTERS else -1))))
                else:
                    continue
                return 'call'
            elif name in hellrun.PICTURE:
                return 'picture'
            elif name in DIALOGS:
                self.dialog = DIALOGS[name]
            elif name == 'playLevel':
                if self.level_name:
                    p.write(p.value(esp + 4), self.level_name.encode() + b'.lvl\0')
                self.level += 1
                self.n = 0
                p.set_value(p.clock, 1000000 * self.level)
            elif name == 'error':
                words = self.text_at(p.value(esp + 4))
                if self.goes_on:                        # as if it came back, to see more of what the function does
                    self.said.append(('error', words))
                    p.send('j %x 4' % p.value(esp))
                else:
                    p.errors.append((words, self.stage, self.n))

    def enter(self, name, *numbers, this=0):
        """At the stop: into the function"""
        p = self.p
        at = p.names[name] if isinstance(name, str) else name
        code = b'\x60\x89\xe5' + b''.join(b'\x68' + struct.pack('<I', n & 0xffffffff) for n in reversed(numbers))
        code += b'\xb9' + struct.pack('<I', this) + b'\xb8' + struct.pack('<I', at) + b'\xff\xd0\x89\xec\xa3' + struct.pack('<I', p.clock + 0x3e0)
        code += b'\x61\x68' + struct.pack('<I', p.names[EMPTY]) + b'\xc3'
        at = p.clock + 0x200 + 0x78 * len(self.calls)
        assert len(code) <= 0x78 and len(self.calls) < 4
        p.write(at, code)
        p.send('j %x 0' % at)

    def data(self, content):
        """A place for it on the page"""
        at, self.used = self.page + self.used, self.used + (len(content) + 7 & ~3)
        assert self.used <= 4096
        self.p.write(at, content + bytes(self.used - (at - self.page) - len(content)))
        return at

    def imported(self, name):
        if name not in self.caught:
            self.caught[name] = self.p.value(next(a for a, x in self.imports.items() if x == name))
        return self.caught[name]

    def act(self, what):
        if what != 'call':
            return super().act(what)
        try:
            self.steps.send(what)
        except StopIteration:
            self.stage = 'closing'

    def close(self):
        self.p.put('levelRunning', 0)
        self.p.put('quitFlag', 1)
        self.p.send('m 10 0 0')
        for _ in range(20):
            if self.run() == 'end':
                return
        self.p.errors.append('does not end')
        self.p.send('k')
        self.ended = True


def method(p, text):
    """The name in symbols.txt of CLASS::NAME"""
    kind, name = text.split('::')
    head = '??0' + kind if name == kind else '??1' + kind if name[0] == '~' else '?%s@%s' % (name, kind)
    found = [n for n in p.names if n.startswith(head + '@@')]
    assert len(found) == 1, (text, found)
    return found[0]


# The parts of the scripts, as in netrun.py
def start_call(s, name, *numbers, this=0):
    """The call has begun when this ends; what it shows and asks comes then. ended() waits for its end"""
    s.p.send('m 7ed 0 0')
    s.wanted = True
    for _ in range(40):
        if (yield) == 'call':
            break
    else:
        sys.exit('no call of ' + str(name))
    numbers = [n(s) if callable(n) else n for n in numbers]
    this = this(s) if callable(this) else this
    s.calls.append(name if isinstance(name, str) else 'an import')
    s.enter(method(s.p, name) if isinstance(name, str) and '::' in name else name(s) if callable(name) else name, *numbers, this=this)


def ended(s, keys=()):
    keys = list(keys)
    for n in range(3000):
        if (yield) == 'call':
            return
        if keys and n % 3 == 2:                         # it waits for a key
            k = keys.pop(0)
            (s.letter if k < 256 else s.key)(k & 255)
    sys.exit('%s does not come back' % s.calls)


def call(s, name, *numbers, this=0, keys=()):
    yield from start_call(s, name, *numbers, this=this)
    yield from ended(s, keys)


def var(name, k=0):
    return lambda s: s.p.get(name, k)


def place(name, k=0):
    return lambda s: s.p.names[name] + k


def text(t):
    return lambda s: s.data(t.encode('latin1') + b'\0')


def numbers(*v):
    return lambda s: s.data(struct.pack('<%dI' % len(v), *(x & 0xffffffff for x in v)))


def windows(name):
    return lambda s: s.imported(name)


def tell(s, window, message, w=0, l=0):
    """SendMessage"""
    yield from call(s, windows('SendMessageA'), window, message, w, l)
    s.used = 0
    yield from waits(s)


def front(s):
    """The handle of the dialog in front"""
    yield from call(s, windows('GetActiveWindow'))
    return s.result


def control(s, number):
    dialog = yield from front(s)
    yield from call(s, windows('GetDlgItem'), dialog, number)
    return s.result


def pressed(s, button, dialog=None):
    """A button of whatever box is in front, and then till it waits again"""
    yield from go(s, button, dialog)


def begin(s, button=1240, dialog=None):
    yield from waits(s, 'Title')
    s.stage = 'title'
    s.p.put('appActive', 1)
    s.p.put('showDemoFlag', 0)                          # or it comes when nobody does anything for a while
    if button:
        yield from go(s, button, dialog)


def line(s, command, dialog=None):
    """Of the menu"""
    s.dialog = None
    s.p.put('appActive', 1)
    s.p.send('m 111 %x 0' % command)
    yield from waits(s, dialog)


def new_game(s):
    """From the menu, by the dialog about the difficulty, to the level's third picture"""
    yield from line(s, 32771, 'Difficulty')
    s.press(6102)
    yield from pictures(s, 3)


def pictures(s, count, keys=None):
    s.stage = 'level'
    done = quiet = 0
    for _ in range(count * 20):
        what = yield
        quiet += what == 'quiet'
        if what == 'quiet' and quiet % 2 == 0:          # "Unable to switch to full screen mode."
            s.press(1)
        if what == 'picture':
            done += 1
            s.p.put('shield', 65535)
            if keys:
                keys(s, done)
            if done >= count:
                return
    sys.exit('%s: no level' % s.p.title)


# The scripts
def title_enter(times):
    """Enter with the focus on another control each time"""
    def run(s):
        yield from begin(s, 0)
        for _ in range(times):
            s.p.send('s 0 28 0 0')
        yield from waits(s)
        s.p.send('s 0 111 1 0')
        yield
        yield from after_title(s)
    return run


def after_title(s):
    """A demo, a dialog for a file, a level or only the menu may come"""
    s.stage = 'after'
    for n in range(40):
        what = yield
        if what == 'quiet':
            s.press(2)                                  # if a box is open
            yield
            break
    s.key(1)
    for n in range(12):
        what = yield
        s.key(1)
        s.letter(ord('Y'))
        s.press(1)
    s.stage = 'closing'
    yield


def title_button(button):
    def run(s):
        yield from begin(s, 0)
        s.p.send('s %x 14e 2 0' % 6004)                 # another difficulty
        s.click(6005)                                   # and full screen, and not again
        s.click(6005)
        yield from waits(s)
        s.press(button)
        yield
        yield from after_title(s)
    return run


def in_menu(s):
    yield from begin(s)
    s.stage = 'menu'
    for command in 32774, 32780, 32780, 57668, 32835, 32834, 32773:
        yield from line(s, command)
        yield from pressed(s, 2)                        # High scores: a box; back into a game: the dialog for files
    s.stage = 'closing'
    yield


def game(s):
    return s.p.names['?theHellbender@@3VCHellbenderApp@@A']


def frame(s):
    return s.p.value(game(s) + 0x1c)


def struct_of(form, *values):
    return lambda s: s.data(struct.pack(form, *(v(s) if callable(v) else v for v in values)))


def remember(s, name, at, size):
    """An object that a function has filled: each number of it is compared"""
    data = s.p.read(at, size)
    for k in range(0, size, 4):
        s.said.append(('returned', '%s+%x' % (name, k), ('value', *struct.unpack_from('<i', data, k))))


MENU = 32774, 32780, 32780, 57668, 32835, 32834, 32773
MOUSE = 0x201, 0x204, 0x207


def in_windows(s):
    """Messages to the main window and to the view, and the methods of theirs that nobody calls"""
    yield from begin(s)
    s.stage = 'windows'
    for m in MOUSE:                                     # posted, so that the application sees them first
        s.p.send('m %x 0 0' % m)
        yield from waits(s)
    for window in 'mainWindow', 'window':
        for m in MOUSE:
            yield from tell(s, var(window), m, 1, 0x200020)
        yield from tell(s, var(window), 0x21, var('mainWindow'), 0x2010001)      # the mouse makes it active
        yield from tell(s, var(window), 0x311, var('mainWindow'))
        yield from tell(s, var(window), 0x311, var('window'))
        yield from tell(s, var(window), 0x30f)
        yield from tell(s, var(window), 0x14, 0)
        yield from tell(s, var(window), 0x0f)
    size = struct_of('<10i', *range(10))
    yield from call(s, windows('SendMessageA'), var('mainWindow'), 0x24, 0, size)
    remember(s, 'sizes', s.page, 40)
    s.used = 0
    child = yield from parent(s, var('window'))
    yield from call(s, windows('SendMessageA'), child, 0x24, 0, size)
    remember(s, 'sizes', s.page, 40)
    s.used = 0
    yield from tell(s, var('mainWindow'), 0x120, 0x61, 0)                       # a letter in the menu
    yield from tell(s, var('mainWindow'), 0x53, 0, struct_of('<7i', 28, 1, 5, var('mainWindow'), 0, 100, 100))
    yield from tell(s, var('mainWindow'), 0x2c, 0, struct_of('<6I', 1, 0, 57665, 5, 6, 0))
    yield from tell(s, var('mainWindow'), 0x230, 0, 0)
    for w in 1, 2:                                      # a piece of music has ended: well, or not
        yield from tell(s, var('mainWindow'), 0x3b9, w, 1)
    for on in 0, 1, 1, 0, 0, 1:                         # another program comes to the front, and goes again
        yield from tell(s, var('mainWindow'), 0x1c, on, 0)
    for w in 0xf140, 0xf170, 0xf100:                    # screen saver, power, the menu by a key
        s.p.send('m 112 %x 0' % w)
        yield from waits(s)
    for name in 'v66', 'v67', 'v75', 'hideEdge', 'showEdge', 'hideEdge', 'forgetFullScreen', 'isFullScreen', 'leaveScreen', 'showAgain':
        yield from call(s, 'CMainFrame::' + name, this=frame)
        yield from waits(s)
    for name in 'v71', 'v76':
        yield from call(s, 'CMainFrame::' + name, 1, this=frame)
    for name in 'isFullScreen', 'beforeClose', 'soundOn', 'soundOff', 'getViewWindow', 'isWindowHidden', 'OnMute', 'OnMute':
        yield from call(s, 'CTRIApp::' + name, this=game)
    yield from call(s, 'CTRIApp::getDocument', this=game)
    document = s.result
    yield from call(s, 'CTRIDoc::OnNewDocument', this=document)
    yield from call(s, 'CTRIDoc::Serialize', 0, this=document)
    yield from call(s, 'CTRIDoc::setName', text('saved.hel'), this=document)
    yield from call(s, 'CTRIDoc::getName', numbers(*[0] * 5), this=document)
    remember(s, 'name', s.page, 32)
    s.used = 0
    yield from call(s, 'CTRIDoc::clearName', this=document)
    yield from call(s, 'CTRIDoc::CanCloseFrame', 0, this=document)
    yield from call(s, 'CTRIView::getDisplay', this=var('viewWindow'))
    yield from call(s, 'CTRIView::OnEndPrinting', 0, 0, this=var('viewWindow'))
    for k in 1, 2, 0:
        yield from call(s, 'setDisplay', k)
        yield from waits(s)
    yield from call(s, 'toggleFullScreenMode')
    yield from waits(s)
    yield from call(s, 'showCursorAgain')
    yield from waits(s)
    for k in 1, 0:
        yield from line(s, 32787)                       # full screen
    s.dialog = None
    s.p.send('m 7e 8 3000400')                          # the screen has another size: the window goes away
    yield from waits(s)
    yield from tell(s, var('mainWindow'), 0x112, 0xf120, 0)                     # and comes back
    yield from line(s, 57648)                           # a second window for the document
    yield from line(s, 0xe146)                          # help
    for c in 0xe142, 0xe143, 0xe144, 0xe145, 0xe147:
        yield from line(s, c)
        s.p.send('m 100 1b 10001')                      # "What's this?" waits for a click or Escape
        yield from waits(s)
        yield from pressed(s, 2)
    yield from call(s, 'CTRIApp::viewClosed', 0, this=game)
    s.stage = 'closing'
    yield


def parent(s, window):
    yield from call(s, windows('GetParent'), window)
    return s.result


KEYS = [*range(8, 14), 27, 32, *range(48, 58), *range(65, 91), 0x25, 0x70, *range(0xba, 0xc1), *range(0xdb, 0xdf)]


def in_keys(s):
    """Keys as messages; the functions for them"""
    yield from begin(s)
    s.stage = 'keys'
    for k, code in enumerate(KEYS):
        s.p.send('m 100 %x %x' % (code, (k + 2) << 16 | 1))
        if k % 3:
            s.p.send('m 101 %x %x' % (code, 3 << 30 | (k + 2) << 16 | 1))
        if k % 5 == 4:
            yield from waits(s)
    yield from call(s, 'getKeyScan')
    for k in range(0xb8, 0x100):
        yield from call(s, 'typedKey', k)
    for k in range(25):                                 # more than the queue has room for
        yield from call(s, 'bufferKey', 65 + k)
    yield from call(s, 'getKey')
    yield from call(s, 'initKeyBuffer')
    keys = [72, 97, 8, 108, 200, 108, 111, 13]
    yield from call(s, 'getString', numbers(*[0] * 5), 4, 10, 20, text('Who: '), keys=keys)
    remember(s, 'answer', s.page, 20)
    s.used = 0
    yield from call(s, 'getString', numbers(*[0] * 5), 4, 10, 20, text('Who: '), keys=[8, 65, 66, 27])
    remember(s, 'answer', s.page, 20)
    s.used = 0
    yield from call(s, 'screenShot')
    yield from call(s, 'emptyTool')
    s.stage = 'closing'
    yield


def in_dialogs(s):
    """The dialogs that no way of the others opens, and what is not pressed in them"""
    yield from begin(s)
    s.stage = 'dialogs'
    yield from line(s, 32774)                           # High scores: only a box
    yield from pressed(s, 2)
    yield from line(s, 57664)                           # About, and its credits
    yield from pressed(s, 1000)
    yield from pressed(s, 1)
    yield from pressed(s, 1)
    for button in 6103, 6102:
        yield from start_call(s, 'askDifficulty')
        yield from waits(s, 'Difficulty')
        s.p.send('s %x 14e %x 0' % (6101, button & 2))
        yield from waits(s)
        s.press(button)
        yield from ended(s)
    for count in 0, 3:
        s.p.put('missionCount', count)
        for k in range(count):
            s.p.set_value(s.p.names['missionChoices'] + 4 * k, text('Mission %d' % k)(s))
        for button in 2, 1:
            yield from start_call(s, 'mission')
            yield from waits(s, 'Mission')
            s.line(1017, count - 1 & 3)
            yield from waits(s)
            s.press(button)
            yield from ended(s)
    s.p.put('missionCount', 1)
    s.used = 0
    for kind in 'CLogoDialog', 'CCreditsDialog':
        for button in 1, 2:
            yield from call(s, '??2@YAPAXI@Z', 1024)
            it = s.result
            yield from call(s, '%s::%s' % (kind, kind), 0, this=it)
            remember(s, kind, it, 0x60)
            yield from start_call(s, 'CDialog::DoModal', this=it)
            yield from waits(s)
            s.press(button)
            yield from ended(s)
    # help in a dialog
    yield from start_call(s, 'askDifficulty')
    yield from waits(s, 'Difficulty')
    for m, l in (0x7b, 0x500050), (0x53, struct_of('<7i', 28, 1, 6101, 0, 77, 0, 0)), (0x53, struct_of('<7i', 28, 2, 6101, 0, 77, 0, 0)):
        yield from nested(s, m, 6101, l)
    s.press(6103)
    yield from ended(s)
    s.stage = 'closing'
    yield


def nested(s, message, number, l):
    """A message to the dialog in front, about one of its controls, while the call that has opened it still runs"""
    own = yield from control(s, number)
    dialog = yield from front(s)
    yield from call(s, windows('SendMessageA'), dialog, message, own, l)
    s.used = 0
    yield from waits(s)


def in_controls(s):
    """What the title's controls can do as well, but none does: the plain picture button, the plain picture, the shaped one, the field for
    a text. Each is made anew and gets the window of the button that closes the title"""
    yield from begin(s, 0)
    s.stage = 'controls'
    own = yield from control(s, 1238)
    dialog = yield from front(s)
    yield from call(s, 'CWnd::FromHandle', dialog)
    dialog = s.result                                   # the address of the CTitleDialog
    colors = s.p.get('formColors')
    behind, timers = colors + 12, colors + 176          # what follows the palette in a CUIDialog
    for kind, more in ('CUIPictureButton', ()), ('CUIPicture', ()), ('CUIShapedPicture', (behind,)):
        for title in 'Quit', 'Quit#40,50', 'Quit#40':
            for picture in 'qclosbtn.bmp', 'bchekbtn.bmp':
                yield from call(s, windows('SetWindowTextA'), own, text(title))
                yield from call(s, '??2@YAPAXI@Z', 256)
                it = s.result
                yield from call(s, '%s::%s' % (kind, kind), this=it)
                s.p.set_value(it + 0x1c, own)
                yield from call(s, kind + '::load', text(picture), *more, colors, this=it)
                remember(s, kind, it, 0x48)
                yield from call(s, windows('InvalidateRect'), own, 0, 1)
                yield from waits(s)
                yield from call(s, windows('GetDC'), own)
                dc = s.result
                for state in 0, 1, 4, 16:
                    s.used = 0
                    yield from call(s, kind.replace('Shaped', '') + '::DrawItem', struct_of('<12I', 4, 1238, 0, 1, state, own, dc, 0, 0, 80, 30, 0), this=it)
                yield from call(s, windows('ReleaseDC'), own, dc)
                yield from waits(s)
                s.p.set_value(it + 0x1c, 0)
                s.used = 0
    yield from call(s, 'CUIDialog::stopTimers', this=dialog)
    for k in 1, 3:
        s.p.set_value(timers + 4 * k, 77 + k)
    yield from call(s, 'CUIDialog::stopTimers', this=dialog)
    remember(s, 'timers', timers, 20)
    yield from call(s, '??2@YAPAXI@Z', 256)
    it = s.result
    yield from call(s, 'CUIEdit::CUIEdit', this=it)
    s.p.set_value(it + 0x1c, own)
    yield from call(s, windows('GetDC'), own)
    dc = s.result
    yield from call(s, '?FromHandle@CDC@@SGPAV1@PAUHDC__@@@Z', dc)
    drawn = s.result
    yield from call(s, 'CWnd::FromHandle', own)
    window = s.result
    for number in 0, 1:
        if number:
            yield from call(s, 'CUIDialog::getFont', 1, this=dialog)
            yield from call(s, 'CUIEdit::set', s.result, 0x112233, 0x445566, 0x778899, this=it)
            remember(s, 'CUIEdit', it, 0x4c)
        for kind in 1, 3, 5:
            yield from call(s, 'CUIEdit::OnCtlColor', drawn, window, kind, this=it)
            for what in 'GetTextColor', 'GetBkColor', 'GetBkMode':
                yield from call(s, windows(what), dc)
    s.p.set_value(it + 0x1c, 0)
    s.stage = 'closing'
    yield


def options(s, page):
    """The options from the menu, at one of the four pages"""
    s.stage = 'options'
    yield from line(s, 32776)
    s.p.send('s 0 465 %x 0' % page)
    yield from waits(s)


def in_options(s):
    yield from begin(s)
    for page in range(4):
        yield from options(s, page)
        sheet = yield from front(s)
        s.p.send('s 0 7b %x %x' % (sheet, 300 << 16 | 400))
        yield from waits(s)
        s.p.send('s 0 7b %x %x' % (sheet, 5 << 16 | 5))
        yield from waits(s)
        for l in struct_of('<7i', 28, 1, 6801, sheet, 77, 0, 0), struct_of('<7i', 28, 2, 6801, 0, 77, 0, 0):
            yield from tell(s, sheet, 0x53, 0, l)
        s.press(12321)                                  # Default
        yield from waits(s)
        s.p.send('s 0 465 %x 0' % ((page + 1) % 4))
        yield from waits(s)
        s.p.send('s 0 465 %x 0' % page)
        yield from waits(s)
        yield from pressed(s, 2)
    yield from options(s, 3)
    s.dialog = None
    s.click(6902)
    yield from waits(s, 'Key')
    s.click(7001)                                       # no line of the list is chosen, or the first
    yield from waits(s)
    yield from pressed(s, 7305)
    for item, key, button in (3, 5, 7304), (50, 83, 7304), (20, 0, 7304), (3, 7, 7305), (4, 9, 2):
        s.line(7005, item)
        s.click(7001)
        yield from waits(s)
        s.p.send('s %x 14e %x 0' % (7303, key))
        yield from waits(s)
        yield from pressed(s, button)
    s.click(7002)                                       # the default keys: no, yes
    yield from waits(s)
    yield from pressed(s, 2)
    s.click(7002)
    yield from waits(s)
    yield from pressed(s, 1)
    s.click(7004)                                       # Cancel
    yield from waits(s)
    yield from pressed(s, 2)
    s.stage = 'closing'
    yield


STICKS = [(0, 65535, 0, 0, 2), (0, 65535, 1, 0, 4), (100, 60000, 1, 1, 9), (0, 0, 0, 0, 2), (0, 65535, 0, 0, 6)]


def moved(s, n):
    """The joystick at the n-th look"""
    roll = s.dice
    s.stick = [roll() * 2, roll() * 2, roll() * 2, roll() * 2, 0 if n % 3 else 1 << roll() % 8, (0, 9000, 18000, 27000, 65535, 4500)[n % 6]]
    if n % 11 == 5:
        s.stick[4] = roll() & 255


def in_stick(s):
    """With a joystick: the title, the options, Windows' panel for it, the buttons, a flight, and the program's own measuring"""
    s.kind, s.stick[4:] = STICKS[2], (0, 65534)
    yield from waits(s, 'Title')
    s.stage = 'stick'
    s.p.put('appActive', 1)
    s.p.put('showDemoFlag', 0)
    if s.p.get('joyGetPosition'):
        s.hook(s.p.get('joyGetPosition'), 2, s.stick_more)
    s.p.send('s %x 14e 4 0' % 6002)
    yield from waits(s)
    yield from go(s, 1240)
    for n, kind in enumerate(STICKS):
        s.kind = kind
        yield from options(s, 3)
        for chosen in 0, 1, 2, 3, 4:
            s.p.send('s %x 14e %x 0' % (6900, chosen))
            s.click(6904)                               # any button makes it look at the choice
            yield from waits(s)
        page = yield from control(s, 6900)
        page = yield from parent(s, page)
        yield from tell(s, page, 0x111, 5 << 16 | 6900, 0)                      # another text in the box: OnChooseJoystick
        s.click(6901)                                   # Calibrate
        yield from waits(s)
        s.click(6905)
        s.click(6906)
        yield from waits(s)
        s.p.send('s %x 14e %x 0' % (6900, n % 4 + 1))
        s.click(6904)
        yield from waits(s)
        s.dialog = None
        s.click(6903)
        yield
        yield
        if s.dialog == 'Joystick':
            yield from buttons(s, n)
        for button in (2, 1)[n % 2], 1, 1, 2:          # the sheet, and what the page has to say about the joystick
            yield from pressed(s, button)
    yield from new_game(s)
    s.p.put('joystickActive', 3)
    s.p.put('rudderActive', 1)
    for rudder, x in ('rudderMin', 'xStickMin'), ('rudderMax', 'xStickMax'), ('rcenter', 'xcenter'), ('throttleMin', 'xStickMin'), \
            ('throttleMax', 'xStickMax'):    # as measured, or it divides by 0
        s.p.put(rudder, s.p.get(x))

    def fly(s, n):
        if n == 150:
            s.p.put('joyGetPosition', 0)                # as with Windows 3.1
        if n % 60 == 0:
            s.p.put('useJoystickDeadZone', n // 60 % 2)
            s.p.put('joystickActive', n // 60 % 4 + 1)
        moved(s, n)
    yield from pictures(s, 300, fly)
    s.stage = 'measure'
    for active, end in (4, 0), (3, 0), (2, 0), (4, 5), (4, 25), (4, 45), (4, 60):
        s.p.put('joystickActive', active)
        yield from start_call(s, 'joystickCalibrate')
        for n in range(1000):
            moved(s, n)
            s.stick[4] = int(n % 9 > 6)
            if end and n > end:
                s.key(1)
            if (yield) == 'call':
                break
        s.key(1, 0)
    for name in 'centerDialog', 'rangeDialog', 'throttleMinDialog', 'throttleMaxDialog':
        for button in 0, 1, 2:
            s.stick[4] = 0
            yield from start_call(s, windows('DialogBoxParamA'), var('instance'), 7200, var('window'), place(name), 0)
            yield from waits(s)
            for n in range(3):
                moved(s, 3 * n + 1)
                s.stick[4] = 0
                s.p.send('s 0 113 1 0')
                yield from waits(s)
            if button:
                s.press(button)
            else:
                s.stick[4] = 1
                s.p.send('s 0 113 1 0')
            yield from ended(s)
    s.stage = 'closing'
    yield


def buttons(s, n):
    """The dialog for what they do"""
    for k in range(9):
        s.stick[4] = 1 << k >> 1
        s.p.send('s 0 113 %x 0' % int.from_bytes(b'joys', 'big'))
        yield from waits(s)
    s.stick[4] = 0
    for item, use, button in (0, 5, 7204), (1, 50, 1), (2, 3, 7205), (3, 3, 2), (1, -1, 7204):
        s.line(7105, item)
        s.click(7101)
        yield from waits(s)
        s.p.send('s %x 14e %x 0' % (7203, use & 0xffffffff))
        yield from waits(s)
        yield from pressed(s, button)
    for button in 2, 1:                                 # the default ones: no, yes
        s.click(7102)
        yield from waits(s)
        yield from pressed(s, button)
    yield from pressed(s, 7103 if n % 2 else 7104)


def in_cd(s):
    """With a CD in the drive"""
    yield from begin(s)
    s.stage = 'cd'
    s.p.put('redbookFlag', 1)
    s.p.put('musicFlag', 1)
    yield from call(s, 'openCdAudio')
    names = 'countCdTracks', 'pauseCd', 'pauseCd', 'resumeCd', 'resumeCd', 'playNextCdTrack', 'playPreviousCdTrack', 'restartCdTrack', 'stopCd', 'restartCdTrack'
    for track in 0, 1, 2, 5, 12, 13:
        yield from call(s, 'isCdTrack', track)
        yield from call(s, 'playCdTrack', track)
        yield from call(s, 'startCdTrack', track)
        for name in names:
            yield from call(s, name)
    for w in 1, 2:                                      # the track has ended, or was stopped
        yield from tell(s, var('mainWindow'), 0x3b9, w, 7)
    for wrong in [0x80d], [0x806], [0x806, 0x806], [0x814], [0x80d, 0x806], [0x855], [0x855, 0x80d], [0x808]:
        yield from call(s, 'openCdAudio')
        yield from call(s, 'startCdTrack', 12)
        for name in names[:7]:
            s.cd_errors = list(wrong)
            yield from call(s, name)
    s.cd_errors = [0x803]
    yield from call(s, 'openCdAudio')
    for name in names:
        yield from call(s, name)
    s.cd_errors = []
    yield from call(s, 'openCdAudio')
    yield from new_game(s)
    yield from pictures(s, 30)
    s.stage = 'closing'
    yield


def in_film(s):
    """A film, and what ends it"""
    yield from begin(s)
    s.stage = 'film'
    for way in 0x201, 0x204, 'key', 'enter', 'away', 'menu', 'close':
        yield from start_call(s, 'playVideo', text(''), text('mslogo.smk'))
        for _ in range(3):
            yield
        if way == 'key':
            s.key(1)
        elif way == 'enter':
            s.key(28)
        elif way == 'away':
            for on in 0, 1:
                yield from call(s, windows('SendMessageA'), var('mainWindow'), 0x1c, on, 0)
                yield
            s.key(1)
        elif way == 'menu':
            s.p.send('m 104 12 0')
        elif way == 'close':
            yield from call(s, 'playMovie', var('window'), 0)
        else:
            yield from call(s, windows('SendMessageA'), var('window'), way, 0, 0)
        yield from ended(s)
        s.used = 0
    yield from call(s, 'playVideo', text(''), text('nofilm.smk'))
    s.stage = 'closing'
    yield


def in_missing(s):
    """Files that are not there, and little memory"""
    yield from begin(s)
    s.stage = 'missing'
    for name in 'fog', 'Data', 'demo':
        os.makedirs(os.path.join(s.folder, name), exist_ok=True)
    yield from new_game(s)
    s.stage = 'missing'
    for color in 0, 17, 255:
        yield from call(s, 'createFogTable', color)
        yield from call(s, 'createLightTable', color)
    yield from call(s, 'loadFogTable', text('none.fog'))
    yield from call(s, 'loadLightTable', text('none.lte'))
    yield from call(s, 'writeGroundTypes')
    for resolution in 0, 1, 2:
        s.p.put('textureResolution', resolution)
        yield from call(s, 'forgetTextures')
    s.p.put('textureResolution', 1)
    for music in 0, 1:
        s.p.put('musicFlag', music)
        yield from call(s, 'lowMemoryNoMusic', keys=[32, 32])
    for number, length in (2002, 255), (2002, 10), (900, 255), (1, 20):
        s.used = 0
        yield from call(s, 'loadText', number, numbers(*[0] * 64), length)
        remember(s, 'text', s.page, 256)
    s.used = 0
    yield from start_call(s, 'noPodFile')               # tells it and ends the program
    for _ in range(6):
        yield
        s.press(1)
        s.press(2)
    s.stage = 'closing'
    yield


def enemy_of(s, k):
    """(the k-th enemy, its type)"""
    e = s.p.get('enemies') + ENEMY * k
    return e, s.p.get('enemyTypes') + KIND * s.p.value(e + 24)


def in_calls(level):
    """In a level: every function that nothing calls, or only what no level has, with that level's enemies, squares and boxes"""
    def run(s):
        yield from begin(s)
        s.level_name = level
        yield from new_game(s)
        yield from pictures(s, 12)
        p, s.goes_on = s.p, True
        s.stage = 'calls'
        kept = {n: p.read(at, size) for n, at, size in (('enemies', p.get('enemies'), ENEMY * p.get('enemyCount')),
                                                        ('types', p.get('enemyTypes'), KIND * p.get('enemyTypeCount')))}
        s.said.append(('level', p.get('enemyCount'), p.get('enemyTypeCount'), p.get('courseCount'), p.get('objectCount'), p.get('boxQuakeCount')))
        vector = [s.dice() * 3072 - 0x3000000 for _ in range(300)]
        ship = struct.unpack('<3i', p.read(p.names['ship'], 12))

        def point(k, far=0x400000):
            return numbers(*(ship[i] + vector[3 * k + i] % far - far // 2 for i in range(3)))
        for k in range(8):
            for size in 0, 0x20000, 0x200000:
                yield from call(s, 'keepBelowCeiling', point(k), size, size, -size)
            remember(s, 'point', s.page, 12)
            s.used = 0
            yield from call(s, 'wallBetween', point(k), point(k + 1, 0x1000000), 0x20000 << k % 4)
            yield from call(s, 'timeWallSearch', point(k), point(k + 1))
            s.used = 0
        x, z = ship[0] >> 20 & 127, ship[2] >> 20 & 127
        for dx in range(-12, 13, 4):
            for dz in range(-12, 13, 6):
                yield from call(s, 'lineIsOpen', z, x, z + dz & 127, x + dx & 127)
                yield from call(s, 'roomiestCorner', numbers(x + dx, z + dz), lambda s: s.page + 4)
                remember(s, 'corner', s.page, 8)
                s.used = 0
                for order in range(4):
                    yield from call(s, 'findWay', x + dx & 127, z + dz & 127, order)
                for name in 'groundObjectsAbove', 'cavernObjectsBelow':
                    yield from call(s, name, x + dx, z + dz, 0)
                if max(abs(dx), abs(dz)) < 10:          # farther away they read behind the table of the corners
                    yield from call(s, 'drawSquareObjects', x + dx, z + dz, x, z)
                    yield from call(s, 'drawAllLayers', x + dx, z + dz, x, z)
        for square in range(0, p.get('objectCount'), 7):
            at = struct.unpack('<2i', p.read(p.names['objectSquares'] + 8 * square, 8))
            for name, more in ('groundObjectsAbove', (-0x7fffffff,)), ('cavernObjectsBelow', (0x7fffffff,)), ('drawSquareObjects', (x, z)):
                yield from call(s, name, *at, *more)
        yield from call(s, 'pushMatrixToward', 3000, -2000, 5000)
        yield from call(s, 'popMatrix')
        yield from call(s, 'shadeGround')
        yield from call(s, 'writeGroundTypes')
        for k in range(64):
            if not p.value(p.names['shadows'] + SHADOW * k + 48) or k > 6 and k % 5:            # nothing that draws it
                continue
            for flag in 0, 1, 2:
                p.put('airShadowFlag', flag)
                yield from call(s, 'drawObjectShadow', p.names['shadows'] + SHADOW * k)
        yield from call(s, 'drawMessages')
        for weapon in range(14):
            p.put('currentWeapon', weapon)
            yield from call(s, 'selectPrevWeapon')
        for k in range(3):
            yield from call(s, 'stepToLastGoal')
        # the enemies, some of every kind
        seen, chosen = set(), []
        for k in range(p.get('enemyCount')):
            kind = p.value(p.get('enemies') + ENEMY * k + 24)
            if kind not in seen and len(chosen) < 9:
                seen.add(kind)
                chosen.append(k)
        for k in 18, 19:                                # two more ways, one that goes round and one that goes back
            p.write(p.names['courses'] + COURSE * k, struct.pack('<30i', 0, 9, 19 - k, *(ship[i % 3] + vector[i] % 0x2000000 for i in range(27))))
        courses = [p.names['courses'] + COURSE * k for k in [*range(min(3, p.get('courseCount'))), 18, 19]]
        courses = [c for c in courses if p.value(c + 4) > 1]
        for k in chosen:
            e, kind = enemy_of(s, k)
            for turn in range(3):
                for name in 'enemyGunShoots', 'volcanoLogic', 'logicCNome', 'logicAnubis', 'logicFactory':
                    if name == 'logicAnubis' and not (p.value(kind + 4) and p.value(p.value(kind + 4) + 12)):
                        continue                        # it divides by a number of its model
                    if name in ('logicFactory', 'volcanoLogic'):
                        p.set_value(e + STATE + 4, 0x7ffffff if turn == 1 else 0)
                    speed = p.value(kind + 100)
                    if name == 'logicFactory':          # there the speed is the kind of enemy that comes out
                        p.set_value(kind + 100, p.value(e + 24))
                    yield from call(s, name, e, kind)
                    p.set_value(kind + 100, speed)
                    remember(s, name, e, 100)
                yield from call(s, 'flyEnemyTo', e, kind, point(turn))
                yield from call(s, 'flyInFormation', e, kind, 0x4000, 0x30000)
                yield from call(s, 'findTrail', e, 0x7000000 if turn else 0)
                for course in courses:
                    p.set_value(e + POINT, turn)
                    p.set_value(e + POINT + 4, 1 - 2 * (turn & 1))
                    for name in 'nearestCoursePoint', 'distanceToCourse':
                        yield from call(s, name, e, course)
                    yield from call(s, 'followCourseAttitude', e, kind, course)
                    yield from call(s, 'nextCoursePoint', e, course, numbers(0, 0, 0))
                    yield from call(s, 'fitCurve', e, course, 0x30000, 0x8000)
                p.set_value(kind + PATH, 18 + turn % 2)
                for state in 0, 2, 2, 3, 4:
                    p.set_value(e + STATE, state)
                    yield from call(s, 'logicFollowPath', e, kind)
                s.used = 0
                remember(s, 'enemy', e, ENEMY)
        p.write(p.get('enemies'), kept['enemies'])
        p.write(p.get('enemyTypes'), kept['types'])
        yield from call(s, 'loadEnemyModels')
        for k in range(p.get('enemyTypeCount')):        # the one that splits needs a kind of this name
            if k == 1:
                p.write(p.get('enemyTypes') + KIND * k + 68, b'half.bin\0')
        yield from call(s, 'splitEnemy', enemy_of(s, chosen[0])[0])
        p.write(p.get('enemies'), kept['enemies'][:ENEMY * 4])
        p.write(p.get('enemyTypes'), kept['types'])
        s.stage = 'briefing'
        for k in chosen[:4]:
            yield from call(s, 'briefEnemy', enemy_of(s, k)[0], keys=[32, 13, 256 + 28, 27, 256 + 1])
        p.write(p.names['currentLevel'] + 4, b'morbos.txt\0')
        for name in 'missionBriefing', 'levelDebriefing':
            for keys in [27, 256 + 1], [32, 13, 256 + 28, 27, 256 + 1]:
                yield from call(s, name, keys=keys)
        s.stage = 'closing'
        yield
    return run


CHEATS = [2, *range(9, 17)]


def in_level(s):
    """Clicks and the menu while a level runs, the lines for the codes that end it, and all sizes of the picture"""
    yield from begin(s)
    yield from new_game(s)
    yield from pictures(s, 5)
    for m in MOUSE:
        for full in 0, 1:
            if full:
                s.p.send('m 111 %x 0' % 32787)
                yield from pictures(s, 3)
            s.p.send('m %x 0 0' % m)
            yield from pictures(s, 3)
    for preferred in 0, 1, 2:
        s.p.put('preferredDisplay', preferred)
        for _ in range(2):
            s.p.send('m 111 %x 0' % 32787)
            yield from pictures(s, 4)
            for m, w, l in (0x112, 0xf140, 0), (0x104, 0x12, 0x380001), (0x11f, 0, 0), (0x112, 0xf170, 0):
                s.p.send('m %x %x %x' % (m, w, l))
                yield from pictures(s, 2)
        s.p.send('m 111 %x 0' % 32817)
        yield from pictures(s, 2)
    for on in 0, 1:                                     # away and back
        yield from call(s, windows('SendMessageA'), var('mainWindow'), 0x1c, on, 0)
        for _ in range(3):
            yield
    s.key(25, 0)
    yield from pictures(s, 3)

    def goals(s, n):
        s.key(42, n // 4 % 2)                           # Shift
        if n % 2:
            s.key('keyNavChoose')
    yield from pictures(s, 24, goals)
    s.p.send('m 100 57 110001')                         # a key typed
    yield from pictures(s, 3)
    for code in CHEATS:
        s.p.send('m 111 %x 0' % (32788 + code))
        quiet = 0
        for n in range(60):                             # the last ones end the game: no pictures come any more
            quiet += (yield) == 'quiet'
            s.p.put('shield', 65535)
            if n % 8 == 7:
                s.key(28)
            if quiet > 5:
                break
            if quiet % 3 == 2:
                s.press(1)
    s.p.send('m 111 %x 0' % 32772)                      # the end of the game: no, yes, if it asks
    s.stage = 'leaving'
    for answer in 'NY':
        for n in range(12):
            what = yield
            if n == 4:
                s.press(2 if answer == 'N' else 1)
            if n == 5:
                s.letter(ord(answer))
            if what == 'quiet' and n > 5:
                break
        s.p.send('m 111 %x 0' % 32772)
    s.stage = 'closing'
    yield


SCRIPTS = {'menu': in_menu, 'windows': in_windows, 'keys': in_keys, 'dialogs': in_dialogs, 'controls': in_controls,
           'options': in_options, 'stick': in_stick, 'cd': in_cd, 'film': in_film, 'missing': in_missing,
           'level': in_level, **{'calls-' + n: in_calls(n) for n in hellrun.LEVELS}, **{'enter%d' % k: title_enter(k) for k in range(7)},
           **{n: title_button(k) for n, k in (('demo', 6009), ('restore', 6008), ('quit', 1238), ('start', 6006))}}


class Run:
    def __init__(self, ours, folder, given):
        self.ours, self.folder, self.given = ours, folder, given
        self.symbols, self.theirs, self.functions, self.variables, self.sizes = netrun.names_of(ours)
        self.called, self.wronged, self.wrong_end = set(), False, []

    def prepare(self):
        folder = self.folder
        os.makedirs(os.path.join(folder, 'shots'), exist_ok=True)
        os.environ.update(WINEPREFIX=os.path.join(folder, 'wine1'), DISPLAY=':%d' % DISPLAY)
        for n in '12':
            d = os.path.join(folder, n)
            if not os.path.exists(d):
                shutil.copytree(os.path.join(folder, 'game'), d)
        hellrun.debugger(folder)

    def play(self, script):
        name, windows95 = script.removesuffix('95'), script.endswith('95')
        self.script, self.hands, self.screens, self.other, self.count = script, [], 0, 0, {}
        others = [n for n, a in self.symbols.items() if 0x401000 <= a < 0x4aba10 and n not in self.theirs]
        for k, who in enumerate((self.given['first'], self.given['second'])):
            exe, names = (photex.exe_path(), self.symbols) if who == 'o' else (self.ours, self.theirs)
            where = os.path.join(self.folder, '12'[k])
            for old in 'fog', 'Data', 'demo':           # of the script before
                shutil.rmtree(os.path.join(where, old), ignore_errors=True)
            os.makedirs(os.path.join(where, 'Data'))
            hellrun.prepare(where, exe)
            p = Program(('first', 'second')[k], where, exe, names, {'WINEPREFIX': os.path.join(self.folder, 'wine%d' % (k + 1)), 'DISPLAY': ':%d' % (DISPLAY + k)})
            s = Hand(p, SCRIPTS[name], windows95)
            self.hands.append(s)
            s.imports, s.folder = pe.PE(exe).imports, where
            p.begin(self.functions + (others if who == 'o' else []), hellrun.PICTURE + ['playLevel', 'error', EMPTY, *DIALOGS])
            p.write(p.names['feedWaveOut'], b'\xc3')
            p.write(p.clock + 32, b'\x8b\x44\x24\x08\xc2\x10\x00')          # mov eax,[esp+8]; ret 16
            p.write(p.clock + 0x3f0, b'\xc2\x04\x00')
            p.set_value(next(a for a, x in s.imports.items() if x == 'SetTimer'), p.clock + 32)
            if windows95:                               # it wants the VGA's ports, which Wine does not give
                p.write(p.names['copyTall'], b'\xc3')
            s.begin(exe)
        self.comparison = Comparison(self.hands[0].p, self.hands[1].p, self.variables, self.sizes)
        stage = None
        while self.step():
            if self.hands[0].stage != stage:            # some scripts take a quarter of an hour
                stage = self.hands[0].stage
                print('   -> %s, step %d' % (stage, self.hands[0].step), flush=True)

    def step(self):
        a, b = self.hands
        if a.stage == 'closing' == b.stage:
            for s in a, b:                              # it goes on closing until it is gone: how often is a matter of time
                s.close()
                s.said[:] = sorted(set(s.said), key=repr)
            return self.words()
        what = [s.run() for s in (a, b)]
        for _ in range(20):                             # one may only be slower: Wine takes its time for another screen
            if what[0] == what[1] or 'quiet' not in what:
                break
            k = what.index('quiet')
            what[k] = self.hands[k].run()
        where = a.stage, a.level, a.n, a.step
        self.words()
        if what[0] != what[1] or a.stage != b.stage or a.n != b.n:
            print('NOT AT THE SAME PLACE:', what, [(s.stage, s.level, s.n, s.step) for s in (a, b)], a.p.errors[-2:], b.p.errors[-2:])
            return False
        self.count[a.stage, what[0]] = self.count.get((a.stage, what[0]), 0) + 1
        if 'end' in what:
            return False
        if what[0] == 'quiet' and a.stage != 'start':
            self.look_at_displays(where)
        if self.given['wrong'] and a.stage != 'start' and not self.wronged:
            name, _, k = self.given['wrong'].partition('+')
            k = b.p.names[name] + int(k or '0', 16)
            b.p.set_value(k, b.p.value(k) + 1)
            self.wronged = True
        self.comparison.picture(where)
        for s in (a, b):
            s.act(what[0])
        return True

    def words(self):
        """What both have asked Windows for, and what the called functions have returned"""
        a, b = self.hands
        for x, y in zip(a.said, b.said):
            same = x == y or x[:2] == y[:2] and x[0] == 'returned' and self.comparison.same(x[2][1], y[2][1])
            if not same:
                print('   OTHER WORDS, step %d:' % a.step, x, y, flush=True)
            elif self.given['words']:
                print('   ', x)
        if len(a.said) != len(b.said):
            print('   OTHER WORDS, step %d:' % a.step, a.said[len(b.said):], b.said[len(a.said):])
        a.said.clear(), b.said.clear()

    def look_at_displays(self, where):
        for _ in range(25):
            u, v = (screen(os.path.join(self.folder, 'fb%d' % (k + 1), 'Xvfb_screen0')) for k in range(2))
            if u == v:
                break
            time.sleep(0.1)
        self.screens += 1
        name = os.path.join(self.folder, 'shots', '%s-%03d-%s' % (self.script, where[3], where[0]))
        if u != v:
            self.other += 1
            print('   %d points of the display differ, %s' % (sum(u[2][k:k + 4] != v[2][k:k + 4] for k in range(0, len(u[2]), 4)), where), flush=True)
            write_png(name + '-second.png', *v)
        if self.given['shots'] or u != v:
            write_png(name + '.png', *u)

    def tell(self):
        a, b = self.hands
        for s in a, b:
            if s.p.result[0] != 'end' or 'does not end' in s.p.errors or s.late:
                self.wrong_end.append('%s: the %s program did not close, stage %s' % (self.script, s.p.title, s.stage))
        print(self.script + ':', ', '.join('%s %s %d' % (*k, v) for k, v in self.count.items()) + '; displays %d, not the same %d' % (self.screens, self.other))
        for s in self.hands:
            print('  ', s.p.title, s.p.result, s.stage, 'functions %d' % len(s.p.seen), 'errors', s.p.errors[:6])
        for n, (where, times, what, _) in self.comparison.found.items():
            print('   differs', n, 'from', where, 'in', times, what)
        print('   only called in one:', sorted((a.p.seen ^ b.p.seen) & {*self.functions}))
        hellrun.files(os.path.join(self.folder, '1'), os.path.join(self.folder, '2'))
        self.called |= a.p.seen | {n for n in a.p.stopped if n}
        path = self.given['called']
        if path:
            old = set(open(path).read().split()) if os.path.exists(path) else set()
            with open(path, 'w') as f:
                f.write('\n'.join(sorted(old | self.called)) + '\n')
        sys.stdout.flush()


def main():
    global DISPLAY
    args = sys.argv[1:]
    DISPLAY = int(netrun.option(args, '--display', DISPLAY))
    given = {n: netrun.option(args, '--' + n, d) for n, d in (('first', 'o'), ('second', 'u'), ('wrong', None), ('called', None))}
    for n in 'shots', 'words':
        given[n] = '--' + n in args
    args = [a for a in args if a not in ('--shots', '--words')]
    photex.game = 'hellbender'
    run = Run(args[0], os.path.abspath(args[1]), given)
    signal.signal(signal.SIGTERM, signal.default_int_handler)               # no script goes on after that
    displays = netrun.start_displays(run.folder, DISPLAY, 2)
    try:
        run.prepare()
        for script in args[2:]:
            before = len(run.wrong_end)
            for _ in range(3):                          # Wine 9 sometimes dies at its start
                del run.wrong_end[before:]
                try:
                    run.play(script)
                except SystemExit as e:
                    print('   STOPPED:', e)
                    run.wrong_end.append('%s: %s' % (script, e))
                run.tell()
                for s in run.hands:
                    try:
                        s.p.send('k'), s.p.process.stdin.close()
                    except (OSError, ValueError):
                        pass
                time.sleep(1)
                if any(s.stage != 'start' for s in run.hands):
                    break
    finally:
        for k in 1, 2:                                  # Wine's own processes of these two folders, dispdib's too
            if os.name != 'nt':
                subprocess.run(['wineserver', '-k'], env={**os.environ, 'WINEPREFIX': os.path.join(run.folder, 'wine%d' % k)}, stderr=subprocess.DEVNULL)
        for d in displays:
            d.terminate()
    if run.wrong_end:
        sys.exit('\n'.join(run.wrong_end))


if __name__ == '__main__':
    main()
