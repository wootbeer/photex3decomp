#!/usr/bin/env python3
"""Runs the original HELLBEND.EXE and ours side by side in the same way, and compares them at every picture.

    python decomp/tools/betweennumbers.py --with linkwin hellbender --all OURS.EXE      (it writes OURS.EXE.map too)
    python decomp/tools/hellrun.py OURS.EXE FOLDER [--pictures N] [--again] [--digits] [--sound] [--films]
                                    [--wrong NAME[+PLACE]] [--set NAME=VALUE] [--put NAME=VALUE] [--called LIST] [WAY:LEVEL ...]

FOLDER is one outside the repository. In its folders 1 and 2 there must be a copy of your game each: SMACKW32.DLL and
System with GAME.POD and STARTUP.POD of the CD. The program and the settings are put there: drawn in software, 320 by 200,
in a window, no sound, no films (but see below). Under Linux it needs Wine and a display (Xvfb will do). Best is a prefix and a display for
each, as the game stands still between levels while another window is in front: WINEPREFIX, DISPLAY and for the second
WINEPREFIX2, DISPLAY2, with names of the same length, or the addresses that Windows gives differ.

--again runs the original as both, a test of the test; --wrong adds 1 to a variable of ours, which must be seen.
--digits gives ours the original's results of the functions in DIGITS, which add floating point numbers in another order
(docs/HELLBENDER.md), as long as only their last digits differ: what then still differs has another reason.

samerun.py does the same for Fury3, one after the other. Here ours has its variables at other addresses, so both run at
once: hellrun.c, a small debugger, holds each at every picture, and this program reads all variables from both and compares
them by their names in the link's map. Statics are not in it; theirs come from the code of functions that are the same in
both. An address of a variable in ours counts as the same as that variable's in the original.
Instead of timeGetTime both have a clock that counts one more at each call and some 25 to 85 more at each picture; rand
starts from it at each level. The keys and all else that the player does are written into the game's memory:

    f   flown by keys from a list of random numbers that is the same each time, with all weapons; every 90 pictures before
        another enemy, every 350 into the next tunnel (no level has one) and, 90 later, to the current task. The shield stays full
    x   without the full shield, until the ship is lost
    b   at its end the level is won, with what comes after that
    m   f, and lines of the menu, with the options' dialog
    c   f, and the codes for cheating, and in the second half the keys that only the makers had
    l   f, and every kind of enemy gets another of the ways to act every 100 pictures
    d   nobody touches anything
    s   with the story: films, texts, the flight down to the ship, and the level is won. Enter ends each, but on every third
        level all is seen to its end. No level has a text, so morbos.txt stands in
    v   the game is kept in Data/savedN.hel after 60 of each 200 pictures, and 100 later gone back to
    e   the menu's lines for saving and going back, the mission's film and full screen, one after the other
    g   g:-, a game that e has saved is gone back to from the title
    o   every 60 pictures the options, page after page, with other settings, the default ones and Cancel
    r   the flight is recorded as the demo test.dmo
    p   p:test, p:demo1: that demo is played, from the title. The way before it goes back to the title

A level is one's name with or without .lvl, or - for the one that the game itself has next. At the end the program is closed, so
that it writes its settings, and all files of the two folders are compared.
--sound: with music and sounds (and a device; under Linux ALSA's null will do: pcm.!default { type null } in .asoundrc). The blocks
are then not mixed when Windows has played one, but one at each picture, so that the mixed sound can be compared too. --set gives
another setting of HELLBEND.INI, as preferredDisplay=2 for 640 by 480 or autoFullScreen=1, --put another value to a variable of both
at every level's second picture, as useZFlag=0. --films plays the films, 1.5 seconds of each. --called adds the functions that were called to a list in a file.

Differences that are none of the source (docs/HELLBENDER.md): where the folder is, windows' numbers and addresses of Windows;
shownFaces and shipMatrix+4, which hold what was on the stack (for logicBoomAndZoom, logicChamberGuard2 and steerEnemy, which fly by it,
both get zeros there); filterFlag+1c and wayOffsetZ+5f8, where another variable without a name follows. The original's drawCavernMap reads before its map: those points of the picture are left out.
With --sound, waveHeaders, waveBuffers and soundBuffer are addresses of Windows. A saved game's head has six numbers in it that were
on the stack: behind the ends of its three texts, up to +5c.
Sometimes Wine 9 dies before the first picture, with the original too: then again.
"""
import bisect
import os
import re
import shutil
import struct
import subprocess
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import linkhell  # noqa: E402
import linkwin  # noqa: E402
import pe  # noqa: E402
import photex  # noqa: E402

SETTINGS = {'musicFlag': '0', 'soundFlag': '0', 'autoFullScreen': '0', 'preferredDisplay': '0', 'useDirect3D': '0',
            'CDROMPath': 'System\\Story', 'startupPodName': 'System\\Startup.POD', 'gamePodName': 'System\\Game.POD',
            'showQuickHelpFlag': '0', 'cinemaFlag': '0', 'helpFileName': 'HELLBEND.HLP'}
PICTURE = ['flipFrame', 'showFrame']         # the second has the first in itself, not as a call
DIGITS = 'vectorToEnemy', 'vectorFromEnemy', 'vectorFromBody'      # each fills a vector of three floats
# These steer by what is left on the stack, an address too: the first two in one of their states, the last to look ahead
LEFTOVERS = 'logicBoomAndZoom', 'logicChamberGuard2', 'steerEnemy'
NO_TITLE = '?deleteTitle@CTRIApp@@UAEXXZ'     # after a game: Wine 9 dies when the title's colors are deleted, so it stays
SCENES = 'typeText', 'finishMission', 'sinkToPlayer', 'playVideo'      # what is shown between the levels, till processDemo is called again
NAMES_FOR = {'saveDemo': 'test.dmo', 'loadDemo': None}                  # they get these names; None: what stands behind the way
LEVELS = 'morbos morbos2 morbos3 float float2 iowah iowah2 iowah3 kreash kreash2 kreash3 jurasic jurasic2 jurasic3 ' \
         'roid roid2 roid3 roid4 hoth hoth2 hoth3 ship ship2 netlvl1 netlvl2 netlvl3'.split()
STORIES = {'typeMissionStory': 800, 'typeEndStory': 840}   # where the text's name is in the level; all levels have null, so one is given
NAME = 40
ENEMY, KIND = struct.calcsize('8i2i3i3i3i3i3i9i9i2i3i32i2ifiiii3i3ii3i3ii'), 664
TUNNEL, GOAL = 48 + 24 + 64 + 10 * 584 + 12, 256         # the sizes of the game's own structures
MENU = [32825, 32826, 32824, 32827, 32828, 32829, 32780, 32817, 57664, 32775, 32775, 32776]     # lines that open no file
WINE = [] if os.name == 'nt' else ['wine']


def map_names(path):
    """{name as symbols.txt has it: address} of a link's map, and all addresses in it"""
    out, twice, places = {}, set(), set()
    for line in open(path):
        m = re.match(r' 000\d:[0-9a-f]{8}\s+(\S+)\s+([0-9a-f]{8})\s', line)
        if m:
            at = int(m[2], 16)
            places.add(at)
            for n in {linkhell.plain(m[1]), m[1]}:
                if out.setdefault(n, at) != at:
                    twice.add(n)
    return {n: a for n, a in out.items() if n not in twice}, places


class Program:
    """One of the two, held by hellrun.c"""

    def __init__(self, title, folder, exe, names, wine):
        self.title, self.names, self.seen, self.stopped, self.errors = title, names, set(), set(), []
        image = pe.PE(exe)
        self.clock_slot = next(a for a, n in image.imports.items() if n == 'timeGetTime')
        self.at_name = {}
        for n, a in names.items():
            self.at_name.setdefault(a, n)
        env = dict(os.environ)
        if os.name != 'nt':
            env = {k: os.environ[k] for k in ('HOME', 'PATH', 'WINEPREFIX', 'DISPLAY') if k in os.environ}
            env.update(WINEDEBUG='-all', WINEDLLOVERRIDES='mscoree,mshtml=', **wine)
        self.process = subprocess.Popen(WINE + ['hellrun.exe', 'HELLBEND.EXE'], cwd=folder, env=env, stdin=subprocess.PIPE,
                                        stdout=subprocess.PIPE, stderr=subprocess.DEVNULL)
        self.result = self.answer()

    def send(self, text):
        self.process.stdin.write(text.encode() + b'\n')

    def answer(self):
        self.process.stdin.flush()
        while True:
            line = self.process.stdout.readline().split()
            if not line:
                return ['end', 'nothing']
            line = [x.decode() for x in line]
            if line[0] != 'once':
                return line
            self.seen.add(self.at_name[int(line[1], 16)])

    def go(self):
        self.send('c')
        self.result = self.answer()
        return self.result

    def read(self, at, size):
        self.send('r %x %x' % (at, size))
        self.process.stdin.flush()
        return self.process.stdout.read(size)

    def write(self, at, data):
        for i in range(0, len(data), 0x4000):
            self.send('w %x %s' % (at + i, data[i:i + 0x4000].hex()))

    def get(self, name, k=0):
        return self.value(self.names[name] + 4 * k)

    def value(self, at):
        return struct.unpack('<i', self.read(at, 4))[0]

    def put(self, name, *values, at=0):
        self.write(self.names[name] + at, struct.pack('<%dI' % len(values), *(v & 0xffffffff for v in values)))

    def set_value(self, at, v):
        self.write(at, struct.pack('<I', v & 0xffffffff))

    def begin(self, functions, stops):
        """Instead of timeGetTime: one more at each call. And the stops"""
        self.send('a')
        self.clock = int(self.answer()[0], 16)
        place = struct.pack('<I', self.clock)
        self.write(self.clock + 16, b'\xff\x05' + place + b'\xa1' + place + b'\xc3')     # inc [clock]; mov eax,[clock]; ret
        self.set_value(self.clock, 1000)
        self.set_value(self.clock_slot, self.clock + 16)
        for n in stops:
            self.send('b %x' % self.names[n])
        for n in functions:
            if n not in stops:
                self.send('o %x' % self.names[n])


class Dice:
    def __init__(self, n):
        self.n = n

    def __call__(self):
        self.n = (self.n * 1103515245 + 12345) & 0xffffffff
        return self.n >> 16 & 0x7fff


class Digits:
    """The results of DIGITS, from the original to ours"""

    def __init__(self):
        self.waiting, self.results, self.ends, self.count, self.other, self.calls = {}, [], {}, 0, 0, 0

    def stop(self, p, at, esp):
        name = p.at_name.get(at)
        if name in DIGITS:
            back, to = struct.unpack('<2I', p.read(esp, 8))
            self.waiting[p.title] = name, to, back
            if (p.title, back) not in self.ends:
                self.ends[p.title, back] = 1
                p.send('b %x' % back)
        elif self.waiting.get(p.title, (0, 0, 0))[2] == at:
            name, to, _ = self.waiting.pop(p.title)
            got = p.read(to, 12)
            if p.title == 'original':
                self.results.append((name, got))
                return
            self.calls += 1
            first, right = self.results.pop(0) if self.results else ('nothing', got)
            if first != name:
                print('other calls:', first, name)
            elif got != right:
                u, v = struct.unpack('<3f', right), struct.unpack('<3f', got)
                most = max(map(abs, u + v))
                if all(abs(x - y) <= most * 1e-6 for x, y in zip(u, v)):
                    self.count += 1
                    p.write(to, right)
                else:
                    self.other += 1
                    if self.other < 10:
                        print('more than the last digits:', name, u, v)


def file_dialog():
    """The name kept.hel into the field for it, and OK; Yes to overwriting it"""
    return [['s 480 102 %x 0' % c for c in b'kept.hel'], ['d 1'], ['d 6']]


def options(turn):
    """What is done with the options' pages, one list each time the program waits. Pages 0 to 3: game, picture, sound, control"""
    def tick(n):
        return 's %x f5 0 0' % n

    def pick(n, v):                                 # a line of a combo box
        return 's %x 14e %x 0' % (n, v)
    page = ['s 0 465 %x 0' % k for k in range(4)]
    return [
        [[page[0], tick(6600), tick(6601)], ['d 1']],
        [[page[1]], [pick(6701, 0), pick(6703, 0), pick(6707, 1), pick(6709, 2), tick(6712)], ['d 1']],
        [[page[2]], [tick(6807), tick(6802), pick(6804, 0)], ['d 1']],
        [[page[3]], [tick(6904), tick(6906)], ['d 1']],
        [[page[1]], ['d 3021'], [page[3]], ['d 3021'], [page[0]], ['d 3021'], ['d 1']],      # the default values
        [[page[1]], [tick(6713), pick(6701, 2), pick(6703, 1)], [page[0], tick(6600)], ['d 2']],      # Cancel
        [[page[2]], [tick(6815), tick(6814)], [tick(6807)], [tick(6815), tick(6814)], ['d 1']],      # one of them shows the buttons
        # the keys: the default ones, and another for the fourth
        [[page[3]], [tick(6902)], [tick(7002)], ['s %x 186 3 0' % 7005, tick(7001)], [pick(7303, 5), 'd 1'], [tick(7003)], ['d 1']]][turn % 8]


class Player:
    """What the player does. Both programs get one that is the same"""
    digits, films, sound, wrong, values = None, False, False, None, []

    def __init__(self, program, levels, limit):
        self.p, self.levels, self.limit, self.level, self.n, self.pictures = program, levels, limit, -1, 0, 0
        self.scene, self.scene_n, self.script, self.closing, self.scenes, self.mixed, self.sounds = None, 0, [], 0, {}, False, []

    def way(self, k=0):
        return self.levels[self.level + k].split(':')[0] if self.level + k < len(self.levels) else ''

    def stop(self):
        """After an answer of the program; True at a picture"""
        p, what = self.p, self.p.result
        if what[0] == 'quiet' and self.closing:
            self.closing += 1
            p.send('k' if self.closing > 8 else 'm 10 0 0')
        elif what[0] == 'quiet' and self.scene == 'playVideo':      # a film has no pictures of the game's: Escape after a while
            p.write(p.names['keys'] + 1, b'\1')
        elif what[0] == 'quiet' and self.level >= len(self.levels) - 1 and p.get('levelRunning') == 0:
            self.close()                            # the last was the game's last level, and the title is there again
        elif what[0] == 'quiet':                    # the title waits, or some box
            if self.script:
                for one in self.script.pop(0):
                    p.send(one)
            elif self.level < 0 or self.way(1) in ('p', 'g') and p.get('levelRunning') == 0:
                p.put('appActive', 1)
                if self.way(1) == 'g':
                    p.put('attractMode', 0)         # or the line of the menu is grey
                    p.send('m 111 8005 0')
                    self.script = file_dialog()
                else:
                    p.send('d 1779' if self.way(1) == 'p' else 'd 1776')      # Demo: 6009; New Game: 6006
            else:                                   # between levels it waits until its window is the one in front
                p.put('appActive', 1)
                p.send('d 1')                       # and a dialog of the menu for OK
                p.send('m 111 8003 0')              # or it is the title after a game: a new one
        elif what[0] == 'error':
            p.errors.append((what[1], what[2], self.pictures))
            if len(p.errors) > 40:
                p.send('k')
        elif what[0] == 'stop':
            at = int(what[1], 16)
            name = p.at_name.get(at)
            p.stopped.add(name)
            if self.digits:
                self.digits.stop(p, at, int(what[2], 16))
            if name in LEFTOVERS:
                p.write(int(what[2], 16) - 512, bytes(512))
            if name in STORIES and self.way() == 's':
                p.write(p.names['currentLevel'] + STORIES[name], b'morbos.txt\0')
            if name in SCENES:
                self.scene, self.scene_n = name, 0
                self.scenes[name] = self.scenes.get(name, 0) + 1
                if name == 'playVideo' and not self.films:
                    p.send('j %x 4' % p.value(int(what[2], 16)))
            elif name == 'processDemo':
                self.scene = None
                self.mixed = not self.mixed
                if self.mixed:
                    self.mix(at)
            elif name in NAMES_FOR:
                p.write(p.clock + 256, (NAMES_FOR[name] or (self.levels[self.level + 1].split(':')[1] if self.way(1) == 'p' else 'demo1') + '.dmo').encode() + b'\0')
                p.set_value(int(what[2], 16) + 4, p.clock + 256)
            elif name == 'playSFXPan':
                esp = int(what[2], 16)
                name_at, channel, at_place = struct.unpack('<3I', p.read(esp + 4, 12))
                self.sounds.append((p.read(name_at, 20).split(b'\0')[0], channel, p.read(at_place, 12), p.get('soundVolume')))
            if name == 'playLevel':
                self.next_level(int(what[2], 16))
            elif name == 'error':
                text = p.read(p.value(int(what[2], 16) + 4), 80).split(b'\0')[0].decode('latin1')
                p.errors.append((text, self.level, self.n))
            elif name == NO_TITLE and self.level >= 0:
                p.put('titleShown', 0)
                p.put('pictureShown', 0)
                p.send('j %x 4' % p.value(int(what[2], 16)))
            elif name in PICTURE:
                return True
        return False

    def mix(self, back):
        """fillBuffer(waveBuffers[0]), and then again to where the program stands"""
        p = self.p
        if p.get('waveOutOpened') and p.get('waveBuffers') and p.get('soundPhase'):
            code = p.clock + 512
            p.write(code, b'\x60\x68' + struct.pack('<I', p.get('waveBuffers')) + b'\xb8' + struct.pack('<I', p.names['fillBuffer']) +
                    b'\xff\xd0\x83\xc4\x04\x61\x68' + struct.pack('<I', back) + b'\xc3')
            p.send('j %x 0' % code)
        else:
            self.mixed = False

    def close(self):
        self.closing, self.level = 1, len(self.levels)
        self.p.put('quitFlag', 1)
        self.p.send('m 10 0 0')

    def next_level(self, esp):
        self.level += 1
        self.n = 0
        self.dice = Dice(777 + self.level)
        if self.level >= len(self.levels):          # the end: the settings are written then
            self.close()
            return
        if self.level == 0 and self.wrong:          # a number that the level does not set again
            name, _, k = self.wrong.partition('+')
            at = self.p.names[name] + int(k or '0', 16)
            self.p.set_value(at, self.p.value(at) + 1)
        way, name = self.levels[self.level].split(':')
        self.p.set_value(self.p.clock, 1000000 * (self.level + 1))
        if way in 'pg':
            return
        names = self.p.names['levelNames']
        known = [self.p.read(names + NAME * k, NAME).split(b'\0')[0].lower() for k in range(self.p.get('levelCount'))]
        if way in 've' and name.encode() + b'.lvl' in known:        # going back loads the level that has this number
            k = known.index(name.encode() + b'.lvl')
            self.p.put('levelNumber', k)
            self.p.set_value(esp + 4, names + NAME * k)
        elif name != '-':
            self.p.write(self.p.value(esp + 4), name.encode() + b'.lvl\0')
            self.p.put('levelNumber', 0)
        for n in ('attractMode', 'demoPlaying', 'resumeFlag'):
            self.p.put(n, 0)
        self.p.put('cinemaFlag', int(way == 's'))
        self.p.put('demoRecording', int(way == 'r'))
        if way == 'r':                              # nothing in the game sets it for a new one
            self.p.write(self.p.names['demoLevel'], name.encode() + b'.lvl\0')

    def picture(self):
        """After the comparison"""
        p = self.p
        self.pictures += 1
        p.set_value(p.clock, p.value(p.clock) + 25 + self.pictures * 7919 % 60)
        if self.closing or self.level < 0 or p.get('levelRunning') != 1:
            return
        way = self.way()
        if self.scene:                              # Enter ends it after a while; every third is seen to its end
            self.scene_n += 1
            if self.scene_n == 200 and self.level % 3:
                p.write(p.names['keys'] + 28, b'\1')
            return
        self.n += 1
        if self.n == 2:
            for name, value in self.values:
                p.put(name, int(value, 0))
        if way not in 'dp':
            self.play(way)
        elif self.n >= self.limit:
            p.write(p.names['keys'] + 1, b'\1')
            p.put('demoPlaying', 0)

    def play(self, way):
        p, n, roll = self.p, self.n, self.dice
        keys = bytearray(256)
        if n == 1:
            self.enemy = self.tunnel = self.goal = self.tunnel_time = 0
        if n >= self.limit:
            p.write(p.names['keys'], bytes(keys))
            p.put('developerFlag', 0)
            if way in 'bs' and n < self.limit + 300:
                p.put('levelFinished', 1)
            elif way != 'x' or n >= self.limit + 1500:
                p.put('attractMode', 1)
                # the key F1: on to the next level; Escape: back to the title, where the demo is
                p.write(p.names['keys'] + (1 if self.way(1) in ('p', 'g') else 0x3b), b'\1')
            return
        if way != 'x':
            p.put('shield', 65535)
        if n % 300 == 2:                            # some of every weapon
            guns = list(struct.unpack('<64i', p.read(p.names['weapons'], 256)))
            for i in range(0, 32, 2):
                guns[i:i + 2] = max(guns[i], 40), max(guns[i + 1], 1 + self.level % 3)
            p.put('weapons', *guns)
        if n % 25 == 1:
            self.held = roll() % 3, roll() % 5, roll() % 4, roll() % 13
        a, b, c, d = self.held
        if a:
            keys[75 if a == 1 else 77] = 1
        if b in (1, 2):
            keys[72 if b == 1 else 80] = 1
        if c:
            keys[57] = 1
        if n % 25 == 3:
            keys[41 if d == 0 else d + 1] = 1       # each weapon, and the ones before and after
        if n % 3 == 0 and c != 3:
            keys[45] = 1
        if n % 200 in range(120, 130):
            keys[33] = 1                            # the afterburner
        if n % 40 == 7:                             # some key, but none that asks something or stops the game
            k = roll() % 86 + 2
            if k not in (0x19, 0x1c, 0x3b, 0x3c, 0x3d, 0x3e):
                keys[k] = 1
        p.write(p.names['keys'], bytes(keys))
        if way == 'm' and n % 40 == 30:
            p.send('m 111 %x 0' % MENU[n // 40 % len(MENU)])
        if way == 'o' and n % 60 == 30:
            p.send('m 111 8008 0')                  # the options
            self.script = options(n // 60)
        if way == 'e' and n % 60 == 30:             # the menu: save as, save, go back, the mission's film, labels, full screen and back
            k = n // 60 % 7
            p.send('m 111 %x 0' % (32832, 32831, 32773, 32834, 57668, 32787, 32787)[k])
            self.script = file_dialog() if k in (0, 2) else []
        if way == 'v' and n % 200 == 60:            # F2 keeps the game, F3 goes back to it
            p.write(p.names['saveFileName'], b'data\\saved%d.hel\0' % self.level)
            p.write(p.names['resumeFileName'], b'data\\saved%d.hel\0' % self.level)
            p.write(p.names['keys'] + 60, b'\x63')
        if way == 'v' and n % 200 == 160:
            p.write(p.names['keys'] + 61, b'\x63')
        if way == 'c' and n % 9 < 7:
            code = n // 9 % 31                      # the codes for cheating, without those that end the level
            if code != 2 and not 9 <= code <= 16:
                k = p.get('keysIn')
                p.put('keyQueue', p.read(p.value(p.names['cheatCodes'] + 4 * code) + n % 9, 1)[0], at=4 * k)
                p.put('keysIn', (k + 1) % 20)
        if way == 'c' and n % 40 == 20 and not 9 <= n // 40 % 28 <= 16 and n // 40 % 28 != 2:      # they have lines in a menu, too
            p.send('m 111 %x 0' % (32788 + n // 40 % 28))
        if way == 'c' and n == self.limit // 2:
            p.put('developerFlag', 1)
        count = p.get('enemyCount')
        if way == 'l' and n % 100 == 50:
            self.change_enemies(n // 100)
        if p.get('levelKind') == 1:
            self.tunnel_time += 1
            if self.tunnel_time == 200:             # to its end
                p.put('ship', (p.get('tunnelLength') - 4) << 20, 0, 0, 0, at=8)
        elif n % 350 == 200 and p.get('tunnelCount') and way != 'x':
            at = p.names['tunnelFiles'] + self.tunnel % p.get('tunnelCount') * TUNNEL + 48
            self.tunnel += 1
            self.tunnel_time = 0
            p.write(p.names['ship'], p.read(at, 12))
            p.put('invincibleTime', 0x20000)        # so it goes in from every side
        elif n % 350 == 290 and p.get('goalCount'):     # to where the next task is
            p.write(p.names['ship'], p.read(p.names['goals'] + p.get('currentGoal') * GOAL, 12))
        elif n % 90 == 60 and count > 0:            # before an enemy that still lives
            enemies = p.get('enemies')
            for i in range(count):
                self.enemy = (self.enemy + 7) % count
                x, y, z, _, _, _, _, health = struct.unpack('<8i', p.read(enemies + self.enemy * ENEMY, 32))
                if health > 0:
                    break
            p.put('ship', x, y + 0x60000, z - 0x400000, 0, 0, 0)

    def change_enemies(self, turn):
        """Every kind of enemy gets another of the ways to act, one after the other"""
        p = self.p
        for i in range(p.get('enemyTypeCount')):
            at = p.get('enemyTypes') + KIND * i
            way = (turn + 7 * i) % 65
            if way in (9, 16, 19, 21, 41, 42, 44, *range(46, 53), 62):
                way = 0                             # those need a model or others of their own, a tunnel or a course
            p.set_value(at + 12, way)
            if not 0 <= p.value(at + 220) <= 17:    # what it shoots must be something that drawLaser knows
                p.set_value(at + 220, 0)
            for k in (100, 104, 108):               # the speeds: it divides by them
                if not p.value(at + k):
                    p.set_value(at + k, 0x8000 if k == 108 else 0x50000)
        for i in range(p.get('enemyCount')):        # each begins its new way at the start
            at = p.get('enemies') + ENEMY * i
            p.write(at + 100, bytes(16))
            p.write(at + 320, bytes(8))


class Comparison:
    def __init__(self, a, b, names, sizes):
        self.a, self.b, self.found, self.heap = a, b, {}, 0x1000000
        self.names, self.sizes = names, sizes           # [name], {name: size}
        self.back = sorted((b.names[n], n) for n in b.names if n in a.names)
        self.starts = [x for x, _ in self.back]
        self.spans = {}
        for p in (a, b):
            lo = min(p.names[n] for n in names)
            hi = max(p.names[n] + sizes[n] for n in names)
            self.spans[p] = lo, hi - lo

    def same(self, x, y):
        """Is the address y in b what x is in a?"""
        if x == y:
            return True
        k = bisect.bisect(self.starts, y) - 1
        if k < 0:
            return False
        start, n = self.back[k]
        return self.a.names[n] + y - start == x

    def picture(self, where):
        a, b = self.a, self.b
        (la, sa), (lb, sb) = self.spans[a], self.spans[b]
        a.send('r %x %x' % (la, sa)), a.process.stdin.flush()
        b.send('r %x %x' % (lb, sb)), b.process.stdin.flush()
        x, y = a.process.stdout.read(sa), b.process.stdout.read(sb)
        for n in self.names:
            i, j, size = a.names[n] - la, b.names[n] - lb, self.sizes[n]
            if x[i:i + size] != y[j:j + size]:
                self.look(n, x[i:i + size], y[j:j + size], where)
        for what, at, size in (('the picture', 'frameBuffer', a.get('screenWidth') * a.get('screenHeight')),
                               ('the enemies', 'enemies', a.get('enemyCount') * ENEMY),
                               ('the clock', None, 4)):
            p, q = (a.get(at), b.get(at)) if at else (a.clock, b.clock)
            if size > 0 and p and q:
                u, v = a.read(p, size), b.read(q, size)
                if u != v:
                    if at == 'frameBuffer':
                        v = self.without_map(u, v)
                    self.look(what, u, v, where)

    def without_map(self, u, v):
        """drawCavernMap reads before the start of cavernMap when the ship is near the edge: its first row and column are
        not brought into 0 to 127. What lies there is another variable, or as here a gap that has another size in ours"""
        g, v = self.a.get, bytearray(v)
        left, top, wide, high, span = (g(n) for n in ('mapX', 'mapY', 'mapWidth', 'mapHeight', 'mapRange'))
        if not wide or not high or g('colorBits') != 8:
            return bytes(v)
        x, z = ((g('ship', k) >> 3) + (-1 if k == 0 else 1) * (span << 15) for k in (0, 2))
        for i in range(high):
            c = x
            for j in range(wide):
                if (z >> 16) * 128 + (c >> 16) < 0:
                    k = (top + i) * g('screenWidth') + left + j
                    v[k] = u[k]
                    self.outside = getattr(self, 'outside', 0) + 1
                else:
                    break
                c = c + (span << 16) // wide & 0x7fffff
            z = z - (span << 16) // high & 0x7fffff
        return bytes(v)

    def look(self, n, u, v, where):
        """Notes the first number that differs. An address on the heap that only lies elsewhere is noted by itself, so that
        it doesn't hide what comes behind it"""
        for k in range(0, len(u), 4):
            if u[k:k + 4] != v[k:k + 4]:
                p, q = int.from_bytes(u[k:k + 4], 'little'), int.from_bytes(v[k:k + 4], 'little')
                if self.same(p, q):
                    continue
                moved = self.heap <= min(p, q) and max(p, q) < 0x6000000 and p & 3 == q & 3
                name = n + (' (heap)' if abs(p - q) < 0x1000 else ' (heap, far)') if moved else n
                if name in self.found:
                    self.found[name][1] += self.found[name][3] != where
                    self.found[name][3] = where
                else:
                    self.found[name] = [where, 1, '+%x: %x, %x' % (k, p, q), where]
                    print('  ', name, where, self.found[name][2], flush=True)
                if not moved:
                    return


def by_code(exe, ours, symbols, theirs):
    """{address in exe: address in ours}: what the functions that are the same in both have at the same place"""
    out, ends = {}, sorted(symbols.values())
    (base, code, _), (base2, code2, _) = exe.code, ours.code
    for n, a in symbols.items():
        b = theirs.get(n)
        if b is None or not base <= a < base + len(code) or not base2 <= b < base2 + len(code2):
            continue
        places = [k for k in range(ends[bisect.bisect(ends, a)] - a) if a + k in exe.fixups]
        if places != [k for k in range(places[-1] + 1 if places else 0) if b + k in ours.fixups]:
            continue
        x, y = (bytearray(c[f - s:][:ends[bisect.bisect(ends, a)] - a]) for c, f, s in ((code, a, base), (code2, b, base2)))
        for k in places:
            x[k:k + 4] = y[k:k + 4] = bytes(4)
        if sum(p != q for p, q in zip(x, y)) > len(x) // 4:      # calls go somewhere else, the rest is the same
            continue
        for k in places:
            out.setdefault(exe.fixups[a + k], []).append(ours.fixups[b + k])
    return {a: max(set(v), key=v.count) for a, v in out.items()}


def sizes_of(names, places):
    """{name: how far it is to the next}"""
    places = sorted(places)
    return {n: places[bisect.bisect(places, a)] - a if a < places[-1] else 4 for n, a in names.items()}


def debugger(folder):
    """Compiles hellrun.c there, with Fury3's Visual C++ 2.2: 4.1 would do too"""
    shutil.copy(os.path.join(os.path.dirname(os.path.abspath(__file__)), 'hellrun.c'), folder)
    vc = os.path.realpath(os.environ.get('VC_DIR', os.path.join(photex.ROOT, 'vc22')))
    there = vc if os.name == 'nt' else 'Z:' + vc.replace('/', '\\')
    env = dict(os.environ) if os.name == 'nt' else {k: os.environ[k] for k in ('HOME', 'PATH', 'WINEPREFIX', 'DISPLAY') if k in os.environ}
    env.update(INCLUDE=there + '\\INCLUDE', LIB=there + '\\LIB', WINEDEBUG='-all', WINEDLLOVERRIDES='mscoree,mshtml=')
    env['PATH' if os.name == 'nt' else 'WINEPATH'] = there + '\\BIN' + (';' + env['PATH'] if os.name == 'nt' else '')
    subprocess.run(WINE + [os.path.join(vc, 'BIN', 'CL.EXE'), '/nologo', '/O2', '/W3', 'hellrun.c', 'user32.lib'],
                   cwd=folder, env=env, stdout=subprocess.DEVNULL, check=True)
    for k in '12':
        shutil.copy(os.path.join(folder, 'hellrun.exe'), os.path.join(folder, k))


def files(a, b):
    """Tells which files of the two folders are not the same, but for the programs"""
    found = [{os.path.relpath(os.path.join(at, n), f) for at, _, names in os.walk(f) for n in names} for f in (a, b)]
    for n in sorted(found[0] | found[1]):
        if n.lower().endswith('.exe'):
            continue
        if n not in found[0] or n not in found[1]:
            print('file only in one:', n)
            continue
        with open(os.path.join(a, n), 'rb') as f, open(os.path.join(b, n), 'rb') as g:
            x, y = f.read(), g.read()
        if x != y:
            at = [k for k in range(0, min(len(x), len(y)) - 3, 4) if x[k:k + 4] != y[k:k + 4]]
            print('file differs: %s, %d and %d bytes, %d numbers' % (n, len(x), len(y), len(at)),
                  *('+%x: %s, %s' % (k, x[k:k + 4][::-1].hex(), y[k:k + 4][::-1].hex()) for k in at[:6]))


def prepare(folder, exe):
    """A copy of the game with exe"""
    source = os.path.dirname(photex.exe_path())
    if not os.path.isfile(os.path.join(folder, 'SMACKW32.DLL')):
        sys.exit('%s needs SMACKW32.DLL and System/GAME.POD, System/STARTUP.POD of the game' % folder)
    os.makedirs(os.path.join(folder, 'demo'), exist_ok=True)      # where a recorded demo goes
    for name in [os.path.join('Data', 'kept.hel'), os.path.join('demo', 'test.dmo')] + [os.path.join('Data', 'saved%d.hel' % k) for k in range(100)]:
        if os.path.exists(os.path.join(folder, name)):      # of the run before
            os.remove(os.path.join(folder, name))
    shutil.copy(exe, os.path.join(folder, 'HELLBEND.EXE'))
    with open(os.path.join(source, 'system', 'HELLBEND.INI'), newline='') as f:
        lines = f.read().splitlines()
    with open(os.path.join(folder, 'System', 'HELLBEND.INI'), 'w', newline='\r\n') as f:
        for line in lines:
            key = line.partition('=')[0]
            f.write((key + '=' + SETTINGS[key] if key in SETTINGS else line) + '\n')


def main():
    args, limit = sys.argv[1:], 300
    if '--pictures' in args:
        k = args.index('--pictures')
        limit = int(args[k + 1])
        del args[k:k + 2]
    again, wrong = '--again' in args, None
    if '--wrong' in args:
        k = args.index('--wrong')
        wrong = args[k + 1]
        del args[k:k + 2]
    given = {}
    for option in ('--set', '--put', '--called'):
        while option in args:
            k = args.index(option)
            given.setdefault(option, []).append(args[k + 1])
            del args[k:k + 2]
    SETTINGS.update(v.split('=', 1) for v in given.get('--set', []))
    Player.values = [v.split('=', 1) for v in given.get('--put', [])]
    digits, Player.films, Player.sound = ('--' + n in args for n in ('digits', 'films', 'sound'))
    args = [a for a in args if a not in ('--again', '--digits', '--films', '--sound')]
    if Player.sound:
        SETTINGS.update(soundFlag='1', musicFlag='1')
    ours, folder = args[0], os.path.abspath(args[1])
    levels = [n[:-4] if n.endswith('.lvl') else n for n in map(str.lower, args[2:])] or ['f:' + n for n in LEVELS]
    for n in levels:
        if not re.fullmatch(r'[fxbmcldsrvopeg]:[\w-]+', n) or n[0] != 'p' and n[2:] not in LEVELS + ['-']:
            sys.exit('no such way or level: ' + n)
    photex.game = 'hellbender'
    symbols = {n: a for a, n in photex.table('symbols.txt').items()}
    theirs, places = (dict(symbols), set(symbols.values())) if again else map_names(ours + '.map')
    theirs = {n: a for n, a in theirs.items() if n in symbols}
    if not again:
        found = by_code(pe.PE(photex.exe_path()), pe.PE(ours), symbols, theirs)
        for n, a in symbols.items():
            if n not in theirs and a in found and not re.match(r'_|\?_|\?afx', n):
                theirs[n] = found[a]
                places.add(found[a])
            elif n in theirs and a in found and found[a] != theirs[n] and a >= 0x500000:
                print('two places for', n, '%x %x' % (theirs[n], found[a]))
        print('without a place in ours:', *[n for n, a in symbols.items() if n not in theirs and a >= 0x500000 and n[0] not in '_?'])
    both = [n for n in symbols if n in theirs]
    text_end = 0x4aba10                             # behind it the libraries
    functions = [n for n in both if symbols[n] < text_end]
    data = 0x500000
    # a variable's size: up to the next, in the program or in ours, whichever is nearer. Not those of the C library and MFC
    variables = [n for n in both if symbols[n] >= data and not re.match(r'_|\?_|\?afx', n)]
    x, y = sizes_of(symbols, symbols.values()), sizes_of(theirs, places)
    sizes = {n: min(x[n], y[n]) for n in variables}
    print('%d variables, %d bytes' % (len(variables), sum(sizes.values())))
    debugger(folder)
    programs = []
    for title, exe, names, wine in (('original', photex.exe_path(), symbols, {}),
                                    ('again' if again else 'ours', photex.exe_path() if again else ours, theirs,
                                     {k: os.environ[k + '2'] for k in ('WINEPREFIX', 'DISPLAY') if k + '2' in os.environ})):
        where = os.path.join(folder, '1' if title == 'original' else '2')
        prepare(where, exe)
        programs.append(Program(title, where, exe, names, wine))
    a, b = programs
    players = [Player(p, levels, limit) for p in programs]
    players[1].wrong = wrong
    stops = PICTURE + ['playLevel', 'processDemo', 'error', NO_TITLE, *LEFTOVERS, *SCENES, *STORIES, *NAMES_FOR] + list(DIGITS if digits else ())
    if Player.sound:
        stops.append('playSFXPan')
    functions.remove('feedWaveOut')
    # in the original also those that ours has no name for, as statics: it is for --called
    others = [n for n, at in symbols.items() if 0x401000 <= at < text_end and n not in theirs]
    for p in programs:
        p.begin(functions + (others if p is a or again else []), stops)
        p.write(p.names['feedWaveOut'], b'\xc3')    # the options may turn the sound on, too
    if digits:
        Player.digits = Digits()
    comparison = Comparison(a, b, variables, sizes)
    try:
        while True:
            for w in players:
                while w.p.go()[0] != 'end' and not w.stop():
                    pass
            ends = [p.result[0] == 'end' for p in programs]
            if any(ends):
                break
            if len({(w.level, w.n) for w in players}) > 1:
                print('not at the same picture:', [(w.level, w.n, w.pictures) for w in players])
            comparison.picture((players[0].level, players[0].n))
            if players[0].pictures % 100 == 0:
                print([(w.level, w.n, w.pictures) for w in players], flush=True)
            for w in players:
                w.picture()
    finally:
        for p in programs:
            try:
                p.send('k'), p.process.stdin.close()
            except (OSError, ValueError):
                pass
    for p, w in zip(programs, players):
        print(p.title, p.result, 'levels %d, pictures %d, functions %d' % (w.level, w.pictures, len(p.seen)), 'errors', p.errors[:10])
    if digits:
        print('last digits set right %d times, more than those %d times, of %d calls' % (Player.digits.count, Player.digits.other, Player.digits.calls))
    print('scenes', *(w.scenes for w in players))
    if Player.sound:
        u, v = (w.sounds for w in players)
        print('sounds asked for: %d and %d, %s, %d names, %d with a place' % (len(u), len(v), 'the same' if u == v else 'NOT THE SAME', len({x[0] for x in u}),
                                                                             sum(x[2] != b'\xff' * 12 for x in u)))
    for path in given.get('--called', []):          # the functions called in any run so far
        old = set(open(path).read().split()) if os.path.exists(path) else set()
        with open(path, 'w') as f:
            f.write('\n'.join(sorted(old | a.seen | {n for n in stops if n in a.stopped})) + '\n')
    files(os.path.join(folder, '1'), os.path.join(folder, '2'))
    print('only called in one:', sorted((a.seen ^ b.seen) - set(others)))
    for n, (where, count, what, _) in comparison.found.items():
        print('differs', n, 'from', where, 'in', count, what)
    if min(w.level for w in players) < len(levels) - 1 or any(p.errors for p in programs):
        sys.exit('NOT PLAYED TO THE END: %d of %d levels' % (min(w.level for w in players), len(levels)))


if __name__ == '__main__':
    main()
