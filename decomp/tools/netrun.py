#!/usr/bin/env python3
"""Plays Hellbender's network game with two players: once with the original HELLBEND.EXE for both, once with ours, and compares them.

    python decomp/tools/betweennumbers.py --with linkwin hellbender --all OURS.EXE      (it writes OURS.EXE.map too)
    python decomp/tools/netrun.py OURS.EXE FOLDER [--first WHO] [--second WHO] [--script NAME] [--pictures N] [--level N]
                                  [--wrong NAME[+PLACE]] [--called FILE] [--shots]

WHO is two letters, the host's program and the guest's, o for the original and u for ours: the first game is oo and the second uu if
nothing else is said. "--second oo" is the test of the test, "--second ou" a guest of ours with the original's host. --wrong adds 1 to a
variable of the second game's host at the fifth picture of the level, which must be seen. --script is one of make_scripts() below.

FOLDER is one outside the repository. FOLDER/game must have SMACKW32.DLL and System with GAME.POD and STARTUP.POD of the CD. All
else is made there. Linux only: it needs Wine and Xvfb. Four programs run at once, each on its own display and with its own WINEPREFIX,
FOLDER/wine1 to wine4. Start it with "unshare -n": nothing here needs a net.

Hellbender has DirectPlay in itself, and loads the service that does the sending from System: DPWSOCK.DLL. Instead of Microsoft's
there is one of ours here, netrun.c, which hands the messages on in a file that both players have mapped. As only one of the
two runs at a time, each to its next picture, a game goes the same way every time. The clock, the random numbers and the debugger are
hellrun.py's. The program's own timers (SetTimer) never run out: netrun.py sends their messages itself, when the dialog waits.

Compared are, for the host with the host and the guest with the guest: what they send, byte by byte, without those bytes that the
source never sets (LOOSE; how often they differ is told); at each picture of the level all variables, the enemies, the picture; in the
dialogs all variables too, and the display as Xvfb has it, every point of it, that is the dialogs' texts, lists and drawn buttons; and
the settings and other files at the end.
"""
import mmap
import os
import re
import shutil
import signal
import struct
import subprocess
import sys
import time
import zlib

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import hellrun  # noqa: E402
import pe  # noqa: E402
import photex  # noqa: E402
from hellrun import Comparison, Dice, Program, by_code, map_names, sizes_of  # noqa: E402

NET_GAME, DPERR = 32819, 0x88770000                  # the line of the menu; DirectPlay's errors
ERRORS = [*(DPERR | n for n in (150, 130, 270, 90, 250, 20, 280, 30, 190, 5)), 0x80070057, 0x80004005, 0x80004001]
DISPLAY = 84                                         # and the three after it
TIMERS = {n: int.from_bytes(n.encode(), 'big') for n in ('sess', 'gthr', 'slsh', 'blit')}
# netrun.c's structures
SESSION, PLAYER_HEAD, WAITER = 124, 20 + 72, 8 + 600
SHARED = 20 + SESSION + 16 * (PLAYER_HEAD + 256 * WAITER)
DIALOGS = {'?OnInitDialog@C%sDialog@@UAEHXZ' % n: n for n in ('Title', 'Service', 'NetGame', 'Gather', 'Ship', 'Results', 'Pilot', 'Host', 'Join',
                                                              'Session', 'Waiting')}
KINDS = {1: 'open', 2: 'create player', 3: 'destroy player', 4: 'close', 5: 'new players', 6: 'send', 7: 'TOO MANY WAIT'}
# {packet: bytes that nothing sets, as (from, to) or for a text from its end to (to)}: what is in them was on the stack
LOOSE = {1: [(16, 20)], 3: ['4-48'], 14: ['8-28'], 21: [(8, 12)]}
LOOSE_BITS = {2: {5: 0xf0, 6: 0xff, 7: 0xff, 12: 0xfe, 13: 0xff, 14: 0xff, 15: 0xff}}


def crc_table():
    out = []
    for i in range(256):
        for _ in range(8):
            i = i >> 1 ^ (0xa001 if i & 1 else 0)
        out.append(i - 65536 if i & 32768 else i)
    return out


CRC = crc_table()


def checksum(data):
    s = 0
    for c in data:
        s, k = s >> 8, (c ^ s) & 255
        s ^= CRC[k]
    return s


def bare(packet):
    """(the packet with 0 where nothing sets a byte, and without its sum; is the sum right)"""
    data, right = bytearray(packet[:-4]), checksum(packet[:-4]) == int.from_bytes(packet[-4:], 'little', signed=True)
    kind = int.from_bytes(data[:4], 'little') if len(data) != 5 else -1
    for x in LOOSE.get(kind, []):
        if isinstance(x, str):
            a, b = map(int, x.split('-'))
            a = data.index(0, a) + 1 if 0 in data[a:b] else b
        else:
            a, b = x
        data[a:b] = bytes(len(data[a:b]))
    for k, bits in LOOSE_BITS.get(kind, {}).items():
        data[k] &= ~bits
    return bytes(data), right


class Net:
    """The file through which the two players of a game talk"""

    def __init__(self, path):
        self.path = path
        with open(path, 'wb') as f:
            f.truncate(SHARED)
        open(path + '.log', 'wb').close()
        self.file = open(path, 'r+b')
        self.map = mmap.mmap(self.file.fileno(), SHARED)
        self.sent, self.log = {1: [], 2: []}, open(path + '.log', 'rb')

    def fail(self, answer):
        """The next call of the service that can fail does so"""
        self.map[:4] = struct.pack('<I', answer)

    def give(self, player, *numbers, sender=None, right=True):
        """A message of DirectPlay's own for the player with this place, or one that the player with the place sender has not sent"""
        at = 20 + SESSION + player * (PLAYER_HEAD + 256 * WAITER)
        n = struct.unpack_from('<I', self.map, at + 12)[0]
        data, who = struct.pack('<%dI' % len(numbers), *(v & 0xffffffff for v in numbers)), 0
        if sender is not None:
            who = struct.unpack_from('<I', self.map, 20 + SESSION + sender * (PLAYER_HEAD + 256 * WAITER))[0]
            data += struct.pack('<i', checksum(data) + (not right))
        w = at + PLAYER_HEAD + n % 256 * WAITER
        self.map[w:w + 8 + len(data)] = struct.pack('<2I', who, len(data)) + data
        self.map[at + 12:at + 16] = struct.pack('<I', n + 1)

    def news(self):
        while True:
            head = self.log.read(20)
            if len(head) < 20:
                return
            kind, seat, a, b, size = struct.unpack('<5i', head)
            self.sent[seat].append((kind, a, b, self.log.read(size)))


def screen(path):
    """(width, height, the points) of an Xvfb's display"""
    with open(path, 'rb') as f:
        d = f.read()
    head = struct.unpack('>25I', d[:100])
    at = head[0] + head[19] * 12
    return head[4], head[5], d[at:at + head[12] * head[5]]


def write_png(path, width, height, points):
    rows = b''
    for y in range(height):
        row = points[y * width * 4:(y + 1) * width * 4]
        out = bytearray(width * 3)
        out[0::3], out[1::3], out[2::3] = row[2::4], row[1::4], row[0::4]
        rows += b'\0' + out

    def part(name, data):
        return struct.pack('>I', len(data)) + name + data + struct.pack('>I', zlib.crc32(name + data))
    with open(path, 'wb') as f:
        f.write(b'\x89PNG\r\n\x1a\n' + part(b'IHDR', struct.pack('>2I5B', width, height, 8, 2, 0, 0, 0)) +
                part(b'IDAT', zlib.compress(rows)) + part(b'IEND', b''))


class Seat:
    """One program with what the player before it does: a generator that is asked again each time the program waits"""

    def __init__(self, program, seat, net, steps):
        self.p, self.seat, self.net = program, seat, net
        self.dice, self.n, self.level, self.step, self.stage, self.ended = Dice(4711 + seat), 0, 0, 0, 'start', False
        self.held, self.count, self.wrong = (0, 0, 0, 0), 0, None
        self.dialog = None
        self.steps = steps(self)
        next(self.steps)

    def run(self):
        """On to the next picture or until it waits for a message"""
        p = self.p
        while True:
            what = p.go()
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
            if name in hellrun.PICTURE:
                return 'picture'
            if name in hellrun.LEFTOVERS:
                p.write(esp - 512, bytes(512))
            elif name in DIALOGS:
                self.dialog = DIALOGS[name]
            elif name == 'playLevel':
                self.level += 1
                self.n = 0
                p.set_value(p.clock, 1000000 * self.level)
            elif name == 'error':
                p.errors.append((p.read(p.value(esp + 4), 80).split(b'\0')[0].decode('latin1'), self.stage, self.n))
            elif name == hellrun.NO_TITLE and self.stage != 'start':
                p.put('titleShown', 0)
                p.put('pictureShown', 0)
                p.send('j %x 4' % p.value(esp))

    def act(self, what):
        """After the comparison"""
        p = self.p
        self.step += 1
        if what == 'picture':
            self.n += 1
            p.set_value(p.clock, p.value(p.clock) + 25 + (self.step + self.seat) * 7919 % 60)
        else:
            p.set_value(p.clock, 3000000 + 200 * self.step)
        try:
            self.steps.send(what)
        except StopIteration:
            self.stage = 'done'

    def begin(self, script):
        if script == 'lobby':                           # what /H and /J:address on the command line set
            self.p.put('lobbyKind', self.seat)
            self.p.write(self.p.names['netAddress'], b'127.0.0.1\0')

    def close(self):
        self.p.put('quitFlag', 1)
        self.p.send('m 10 0 0')
        for _ in range(20):
            if self.run() == 'end':
                return
        self.p.errors.append('does not end')
        self.p.send('k')
        self.ended = True

    # what the scripts are made of
    def press(self, button):
        self.p.send('d %x' % button)

    def click(self, button):
        self.p.send('s %x f5 0 0' % button)

    def text(self, field, text):
        """In the place of what the field holds"""
        self.p.send('s %x b1 0 ffffffff' % field)
        for c in text.encode('latin1'):
            self.p.send('s %x 102 %x 0' % (field, c))

    def timer(self, name):
        self.p.send('s 0 113 %x 0' % TIMERS[name])

    def line(self, control, n):
        self.p.send('s %x 186 %x 0' % (control, n))

    def key(self, name_or_number, v=1):
        k = name_or_number if isinstance(name_or_number, int) else self.p.get(name_or_number)
        self.p.write(self.p.names['keys'] + k, bytes([v]))

    def letter(self, c):
        k = self.p.get('keysIn')
        self.p.put('keyQueue', c, at=4 * k)
        self.p.put('keysIn', (k + 1) % 20)

    def play(self):
        """The keys for one picture"""
        p, n, roll = self.p, self.n, self.dice
        if self.wrong and self.count == 5:
            name, _, k = self.wrong.partition('+')
            k = p.names[name] + int(k or '0', 16)
            p.set_value(k, p.value(k) + 1)
        keys = bytearray(256)
        if n % 25 == 1:
            self.held = roll() % 3, roll() % 5, roll() % 4, roll() % 13
        a, b, c, d = self.held
        if n % 300 == 2:                                # some of every weapon
            guns = list(struct.unpack('<64i', p.read(p.names['weapons'], 256)))
            for i in range(0, 32, 2):
                guns[i:i + 2] = max(guns[i], 40), max(guns[i + 1], 1 + self.level % 3)
            p.put('weapons', *guns)
        if n % 60 < 25:                                 # after they have met they fly straight on and shoot
            keys[57] = n % 4 > 1
            keys[45] = n % 6 == 0
        else:
            if a:
                keys[75 if a == 1 else 77] = 1
            if b in (1, 2):
                keys[72 if b == 1 else 80] = 1
            keys[57] = c > 0
            keys[45] = n % 3 == 0 and c != 3
            if n % 25 == 3:
                keys[41 if d == 0 else d + 1] = 1       # each weapon, and the ones before and after
            if n % 40 == 7:
                k = roll() % 86 + 2
                if k not in (0x19, 0x1c, 0x3b, 0x3c, 0x3d, 0x3e):
                    keys[k] = 1
        if n % 80 == 10:
            keys[0x1f] = 1                              # the ranks, and away again
        p.write(p.names['keys'], bytes(keys))
        if n % 60 == 59 and p.get('shield') > 0:        # they meet: the guest comes before the host, and they look at each other
            if self.seat == 1:
                p.put('ship', 0, 0, 0, at=12)
            elif n % 240 == 119:                        # but now and then to where something can be taken
                at = struct.unpack('<3i', p.read(p.names['goals'] + 256 * (n // 240 % max(1, p.get('goalCount'))), 12))
                p.put('ship', *at, 0, 0, 0)
            else:
                x, y, z = struct.unpack('<3i', p.read(p.names['remotes'], 12))
                p.put('ship', x, y, z + 0x240000, 0, 0, 32768)


# The parts of the scripts. Each begins where the one before it got its last answer, 'quiet' or 'picture', and ends in the same way
def waits(s, dialog=None):
    """Till the program waits, in this dialog"""
    for _ in range(60):
        if (yield) == 'quiet' and (not dialog or s.dialog == dialog):
            return
    sys.exit('%s waits for %s in vain, stage %s' % (s.p.title, dialog, s.stage))


def go(s, button, dialog=None):
    """Presses a button and waits for the dialog that comes then"""
    s.dialog = None
    s.press(button)
    yield from waits(s, dialog)


def message(s, *numbers):
    """A message to the dialog, or with 'm' before it to the program's window"""
    s.p.send(('m %x %x %x' if numbers[0] == 'm' else 's %x %x %x %x') % tuple(n for n in numbers if n != 'm'))
    yield from waits(s)


def double_click(s, control, n, dialog):
    """On a line of a list"""
    s.dialog = None
    for m in 0x201, 0x202, 0x203, 0x202:
        s.p.send('s %x %x 0 %x' % (control, m, (10 * n + 5) << 16 | 20))
    yield from waits(s, dialog)


def title(s, button=6007, dialog='Service'):
    """The title's button for a game with others"""
    yield from waits(s, 'Title')
    s.stage = 'title'
    s.p.put('appActive', 1)
    s.p.put('showDemoFlag', 0)                          # or it comes when nobody does anything for a while
    yield from go(s, button, dialog)


def menu(s, command, dialog):
    """The title without its dialog: a line of the menu"""
    s.stage = 'menu'
    s.dialog = None
    s.p.put('appActive', 1)
    s.p.send('m 111 %x 0' % command)
    yield from waits(s, dialog)


def choose_service(s, line=0):
    s.stage = 'service'
    s.line(6201, line)
    yield from go(s, 6202, 'NetGame')


def host_game(s, name, game, level):
    s.stage = 'newgame'
    s.click(6303)
    if name:
        s.text(6301, name)
    yield from waits(s)                                 # the other fields are shown only then
    if game:
        s.text(6305, game)
    s.p.send('s %x 14e %x 0' % (6307, level))
    yield from waits(s)
    yield from go(s, 6313, 'Gather')


def opened(s, times):
    """Has the host made so many games?"""
    return sum(x[0] == 1 and x[1] == 2 for x in s.net.sent[1]) >= times


def join_game(s, name, times=1, by_list=False):
    s.stage = 'games'
    s.click(6302)
    s.text(6301, name)
    yield from waits(s)
    while not opened(s, times):
        yield from waits(s)
    s.timer('sess')                                     # it sees the host's game now
    yield from waits(s)
    if by_list:
        yield from double_click(s, 6311, 0, 'Gather')
    else:
        s.line(6311, 0)
        yield from go(s, 6313, 'Gather')


WORDS = 'Hello there', 'A line that is much longer than the forty letters that the list has room for'


def players(s):
    return sum({2: 1, 3: -1}.get(x[0], 0) for k in (1, 2) for x in s.net.sent[k])


def gather(s, turns=6, start=True):
    """Until the host starts the game"""
    s.stage = 'gather'
    while players(s) < 2:
        s.timer('gthr')
        yield from waits(s)
    for n in range(turns):
        if s.seat - 1 == n % 2 and n // 2 < len(WORDS):
            s.text(6402, WORDS[n // 2])
        elif n == 4:
            s.p.send('s 0 111 1 0')                     # Enter
        s.timer('gthr')
        yield from waits(s)
    if not start:
        return
    s.dialog = None
    if s.seat == 1:
        s.press(6404)
    else:
        while s.net.sent[1][-1][0] != 5:                # the host has shut the door
            s.timer('gthr')
            yield from waits(s)
        for _ in range(6):                              # a few messages at each; the next dialog does nothing with this timer
            s.timer('gthr')
    yield from waits(s, 'Ship')


def ships(s, *order):
    """Presses the buttons of these ships, the last of which it takes"""
    s.stage = 'ships'
    for k in order:
        s.click(6500 + k)
        s.timer('slsh')
        s.timer('blit')
        yield from waits(s)
    s.press(6511)
    for _ in range(60):
        s.timer('slsh')
        s.timer('blit')
        if (yield) == 'picture':
            return
    sys.exit('the level does not start')


def level(s, pictures, errors=()):
    s.stage = 'level'
    said = 0
    for _ in range(pictures):
        s.count += 1
        s.play()
        n = s.count
        if errors and n % 20 == 5:
            s.net.fail(errors[n // 20 % len(errors)])
        if n % 150 == 40:                               # the taunts, with a sound and with words
            s.key('keyMultiTaunt%d' % (n // 150 % 7 + 1))
            s.key(42, n // 150 % 2)
        if n % 200 == 80:
            s.key('keyMultiTalk')
            said = 1
        elif said and s.p.get('typingMessage'):
            words = 'Got you, %d!' % n
            s.letter(ord(words[said - 1]) if said <= len(words) else 13)
            said = said + 1 if said <= len(words) else 0
        if (yield) == 'quiet' and s.dialog == 'Results':
            return


def take(s, pictures):
    """Flies from one thing to take to the next and turns the cloak on and off; packets come that no program sends in such a level.
    The three net levels have neither enemies nor anything to take, so one thing of every kind is put there first"""
    s.stage = 'taking'
    kinds = [k for k in range(31) if k != 22]           # 22 has to belong to a goal
    things = len(kinds)
    for n in range(pictures):
        s.count += 1
        s.play()
        if not s.p.get('powerUpCount') and s.n > 18:    # now it has its place, and again after each death
            x, y, z = struct.unpack('<3i', s.p.read(s.p.names['ship'], 12))
            places = [(x + i % 6 * 0x60000, y, z + i // 6 * 0x60000) for i in range(things)]
            s.p.put('powerUps', *(v for i, k in enumerate(kinds) for v in (*places[i], k, 0x300000, 0)))
            s.p.put('powerUpCount', things)
        if s.n > 20 and n % 6 < 2:
            at = struct.unpack('<3i', s.p.read(s.p.names['powerUps'] + 24 * ((n // 6 * 7 + s.seat) % things), 12))
            s.p.put('ship', *at)
            if 0 < s.p.get('shield'):
                s.p.put('shield', 40000)                # or it has enough of all
            s.p.put('shipEnergy', 20000)
        s.key('keyCloak', n % 40 // 20)
        if n % 50 == 25 and s.p.get('powerUpCount'):
            other = 2 - s.seat                          # DirectPlay's places count from 0
            packet = [(11,), (12, 0), (0,), (4, 0, 0, 0, 0, 0, 0), (7, 0, *places[0]), (10, 0, 100000, 10), (8, other), (20, 1, 0, 0, 0), (9, 0, s.seat - 1), (2, 1)][n // 50 % 10]
            s.net.give(s.seat - 1, *packet, sender=other, right=len(packet) != 2 or packet[0] != 2)
        yield


def leave(s):
    """Escape, No to the question, and again with Yes"""
    s.stage = 'leaving'
    s.dialog = None
    for answer in 'NY':
        what = 'picture'
        while what != 'quiet':
            s.p.put('shield', 65535)
            s.key(1)
            what = yield
        if s.dialog == 'Results':                       # it was over already
            return
        s.letter(ord(answer))
        what = yield
    if what != 'quiet' or s.dialog != 'Results':
        yield from waits(s, 'Results')


def results(s):
    s.stage = 'results'
    yield from go(s, 1)


def close(s):
    s.stage = 'closing'
    yield


def script(*parts):
    def run(s):
        for part, *args in parts:
            yield from part(s, *args)
    return run


def make_scripts(n, lvl):
    """{name: (what the host does, what the guest does)}"""
    way = [(title,), (choose_service,)]
    # not 'Red Baron': nine letters and the sixth taunt are too long for sendRidicule, in the original too
    host = [*way, (host_game, 'Baron', 'The arena', lvl), (gather,), (ships, 1, 2)]
    guest = [*way, (join_game, 'Snoopy'), (gather,), (ships, 5, 3)]
    end = [(results,), (close,)]
    return {
        # the guest leaves, and a little later the host
        'game': (script(*host, (level, n + 60), (leave,), *end), script(*guest, (level, n), (leave,), *end)),
        # the host leaves
        'hostleaves': (script(*host, (level, n), (leave,), *end), script(*guest, (level, 100000), *end)),
        # started by a program that finds other players: over TCP/IP at once
        'lobby': (script((lobby,), (host_game, 'Baron', 'The arena', lvl), (gather,), (ships, 1, 2), (level, n + 60), (leave,), *end),
                  script((lobby,), (join_game, 'Snoopy'), (gather,), (ships, 5, 3), (level, n), (leave,), *end)),
        # the guest comes through the dialogs of an earlier version, whose lines the menu has no more
        'old': (script((title, 1240, None), (old_host,), (host_game, 'Baron', 'The arena', lvl), (gather,), (ships, 1, 2), (level, n), (leave,), *end),
                script((title, 1240, None), (old_join,), (ships, 5, 3), (level, 100000), *end)),
        # they take what lies about, with cloaks
        'taking': (script(*way, (host_game, 'Baron', 'The arena', lvl), (gather,), (ships, 7, 8), (take, n + 60), (leave,), *end),
                   script(*way, (join_game, 'Snoopy'), (gather,), (ships, 6, 4), (take, n), (leave,), *end)),
        # all goes wrong: each call may fail, and at the end the guest loses the session, and the host hears nothing of it
        'lost': (script(*host, (level, n, ERRORS), (level, 700), (leave,), *end), script(*guest, (level, n, ERRORS), (lose,), *end)),
        # every dialog
        'dialogs': (script((host_dialogs,), (close,)), script((guest_dialogs,), (close,))),
    }


def lobby(s):
    s.stage = 'lobby'
    yield from waits(s, 'NetGame')


def old_host(s):
    yield from menu(s, 32820, None)                     # does nothing but to begin and end the net
    yield from menu(s, NET_GAME, 'Service')
    yield from choose_service(s)


def old_join(s):
    """Pilot, service, game, who is there"""
    yield from menu(s, 32821, 'Pilot')
    s.stage = 'oldjoin'
    yield from go(s, 2)                                 # Cancel
    yield from menu(s, 32821, 'Pilot')
    s.stage = 'oldjoin'
    s.text(1024, 'Manfred')
    s.text(1116, 'Snoopy')
    yield from waits(s)
    yield from go(s, 1, 'Join')
    yield from message(s, 1042, 0x100, 0x28, 0)
    yield from double_click(s, 1042, 0, 'Session')
    s.timer('sess')
    yield from waits(s)
    while not opened(s, 1):
        yield from waits(s)
    s.timer('sess')
    yield from waits(s)
    yield from message(s, 1047, 0x100, 0x28, 0)
    yield from double_click(s, 1047, 0, 'Waiting')
    s.timer('gthr')
    yield from waits(s)
    while s.net.sent[1][-1][0] != 5:
        yield from waits(s)
    s.p.put('playersWanted', 2)                         # it waits for eight
    s.dialog = None
    s.timer('gthr')
    yield from waits(s, 'Ship')


def lose(s):
    """DirectPlay says that a player has gone, something unknown, and that the session is lost"""
    s.stage = 'lost'
    s.dialog = None
    s.net.give(1, 5, 999)
    s.net.give(1, 0x21, 0)
    s.net.give(1, 77)
    s.net.give(1, 0x31)
    while (yield) != 'quiet':
        s.play()
    s.press(1)                                          # the box about it
    while (yield) != 'quiet' or s.dialog != 'Results':
        s.play()


def host_dialogs(s):
    """Every dialog of the host's, every button of it and what goes wrong. The guest's part is guest_dialogs"""
    yield from title(s, 1240, None)                     # only the menu
    yield from menu(s, NET_GAME, 'Service')
    yield from go(s, 6203)                              # Cancel
    yield from menu(s, NET_GAME, 'Service')
    s.stage = 'service'
    yield from message(s, 6201, 0x100, 0x28, 0)         # the key Down in the list: OnChoose
    yield from double_click(s, 6201, 1, 'NetGame')
    s.stage = 'newgame'
    yield from message(s, 6302, 0xf5, 0, 0)             # Join, and Host again
    yield from message(s, 6303, 0xf5, 0, 0)
    s.timer('sess')
    yield from waits(s)
    yield from go(s, 6403, 'Service')                   # Back
    yield from go(s, 6202, 'NetGame')
    yield from go(s, 6314)                              # Cancel
    yield from menu(s, NET_GAME, 'Service')
    yield from go(s, 6202, 'NetGame')
    s.stage = 'newgame'
    s.click(6303)
    yield from waits(s)
    s.net.fail(DPERR | 250)
    yield from go(s, 6313)                              # "Connection failed"
    yield from go(s, 1)
    yield from host_game(s, '', '', 0)                  # without names: John Doe's game
    yield from gather(s, 2, False)
    yield from go(s, 6312, 'NetGame')                   # Back: the guest hears of it
    yield from host_game(s, 'Baron', '', 1)
    yield from gather(s, 2, False)
    yield from go(s, 6405)                              # Cancel: this too
    yield from menu(s, NET_GAME, 'Service')
    yield from choose_service(s, 1)
    yield from host_game(s, 'Baron', 'The third', 2)
    yield from gather(s, 2)
    s.stage = 'ships'
    for k in 1, 2, 3, 4, 5, 6, 7, 8, 8, 4, 5:        # and at the end the ninth
        s.click(6500 + k)
        s.timer('slsh')
        s.timer('blit')
        yield from waits(s)
    yield from go(s, 6512)                              # Cancel: "Game cancelled by the host"


def guest_dialogs(s):
    yield from title(s)
    yield from choose_service(s, 0)
    s.stage = 'games'
    s.click(6302)
    yield from waits(s)
    s.net.fail(DPERR | 90)
    s.timer('sess')                                     # it cannot look for games
    yield from waits(s)
    s.timer('sess')                                     # there is none
    yield from waits(s)
    s.press(6313)                                       # so the list has no line chosen: "Connection failed"
    yield from waits(s)
    yield from go(s, 1)
    yield from join_game(s, 'Snoopy', 2, True)
    yield from gather(s, 2, False)
    for times in 3, 4:
        while s.net.sent[1][-1][0] not in (1, 4):       # until the host has gone
            s.timer('gthr')
            yield from waits(s)
        s.timer('gthr')
        yield from waits(s)
        s.dialog = None
        yield from go(s, 1, 'NetGame')                  # "The game was terminated by the host"
        yield from join_game(s, 'Snoopy the second', times)
        yield from gather(s, 2, times == 4)
    s.stage = 'ships'
    while s.net.sent[1][-1][0] not in (3, 4):
        s.timer('slsh')
        s.timer('blit')
        yield from waits(s)
    s.timer('slsh')
    yield from waits(s)
    yield from go(s, 2)


def start_displays(folder, first=DISPLAY, count=4):
    out = []
    for k in range(count):
        d = os.path.join(folder, 'fb%d' % (k + 1))
        os.makedirs(d, exist_ok=True)
        out.append(subprocess.Popen(['Xvfb', ':%d' % (first + k), '-screen', '0', '1024x768x24', '-nolisten', 'tcp', '-fbdir', d],
                                    stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL))
    time.sleep(2)
    return out


def service(folder):
    """Compiles netrun.c there"""
    shutil.copy(os.path.join(os.path.dirname(os.path.abspath(__file__)), 'netrun.c'), folder)
    vc = os.path.realpath(os.environ.get('VC_DIR', os.path.join(photex.ROOT, 'vc22')))
    there = 'Z:' + vc.replace('/', '\\')
    env = {k: os.environ[k] for k in ('HOME', 'PATH', 'WINEPREFIX', 'DISPLAY')}
    env.update(INCLUDE=there + '\\INCLUDE', LIB=there + '\\LIB', WINEDEBUG='-all', WINEDLLOVERRIDES='mscoree,mshtml=', WINEPATH=there + '\\BIN')
    for _ in range(4):                                  # Wine 9 sometimes dies at its start
        if not subprocess.run(['wine', os.path.join(vc, 'BIN', 'CL.EXE'), '/nologo', '/O2', '/W3', '/LD', 'netrun.c', '/Fedpwsock.dll'],
                              cwd=folder, env=env, stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL).returncode:
            return
    sys.exit('netrun.c cannot be compiled')


def names_of(ours):
    """symbols.txt's names in the original and in ours, the functions and the variables that both have, and the variables' sizes: as
    in hellrun.py"""
    symbols = {n: a for a, n in photex.table('symbols.txt').items()}
    theirs, places = map_names(ours + '.map')
    theirs = {n: a for n, a in theirs.items() if n in symbols}
    found = by_code(pe.PE(photex.exe_path()), pe.PE(ours), symbols, theirs)
    for n, a in symbols.items():
        if n not in theirs and a in found and not re.match(r'_|\?_|\?afx', n):
            theirs[n] = found[a]
            places.add(found[a])
    both = [n for n in symbols if n in theirs]
    functions = [n for n in both if symbols[n] < 0x4aba10 and n != 'feedWaveOut']
    variables = [n for n in both if symbols[n] >= 0x500000 and not re.match(r'_|\?_|\?afx', n)]
    x, y = sizes_of(symbols, symbols.values()), sizes_of(theirs, places)
    return symbols, theirs, functions, variables, {n: min(x[n], y[n]) for n in variables}


class Packets:
    """What the first and the second game's player sent"""

    def __init__(self, first, second, seat):
        self.a, self.b, self.seat, self.at, self.kinds, self.loose, self.wrong, self.bad = first, second, seat, 0, {}, {}, 0, 0

    def look(self, where, waits=False):
        x, y = self.a.sent[self.seat], self.b.sent[self.seat]
        while self.at < min(len(x), len(y)):
            u, v = x[self.at], y[self.at]
            self.at += 1
            what = KINDS.get(u[0], u[0])
            if u[0] == 7 or v[0] == 7:
                self.bad += 1
            if u[0] == 6 == v[0]:
                k = int.from_bytes(u[3][:4], 'little') if len(u[3]) != 9 else 'BAK'
                (p, good), (q, right) = bare(u[3]), bare(v[3])
                self.bad += not (good and right)
                what = 'packet %s' % k
                if u[3] != v[3] and p == q:
                    self.loose[k] = self.loose.get(k, 0) + 1
                u, v = (*u[:3], p), (*v[:3], q)
            self.kinds[what] = self.kinds.get(what, 0) + 1
            if u != v:
                self.wrong += 1
                if self.wrong < 12:
                    print('   seat %d sends another %s, number %d, %s: %s, %s' % (self.seat, what, self.at, where, *(
                        '%s %d %d %s' % (KINDS.get(w[0]), w[1], w[2], w[3].hex()) for w in (u, v))), flush=True)
        if len(x) != len(y) and not waits:              # in a dialog one may still be at it
            self.wrong += 1
            if self.wrong < 12:
                print('   seat %d has sent %d and %d by %s' % (self.seat, len(x), len(y), where), flush=True)


def option(args, name, default=None):
    if name not in args:
        return default
    k = args.index(name)
    v = args[k + 1]
    del args[k:k + 2]
    return v


class Run:
    def __init__(self, ours, folder, given, shots):
        self.ours, self.folder, self.given, self.shots = ours, folder, given, shots
        self.symbols, self.theirs, self.functions, self.variables, self.sizes = names_of(ours)
        print('%d variables, %d bytes' % (len(self.variables), sum(self.sizes.values())))
        self.count, self.screens, self.other, self.seats = {}, 0, 0, []

    def start(self):
        folder = self.folder
        os.environ.update(WINEPREFIX=os.path.join(folder, 'wine1'), DISPLAY=':%d' % DISPLAY)
        os.makedirs(os.path.join(folder, 'shots'), exist_ok=True)
        service(folder)
        for k in range(4):                              # no cursor that blinks: it would be on in one and off in the other
            env = {n: os.environ[n] for n in ('HOME', 'PATH')}
            env.update(WINEPREFIX=os.path.join(folder, 'wine%d' % (k + 1)), DISPLAY=':%d' % (DISPLAY + k), WINEDEBUG='-all')
            subprocess.run(['wine', 'reg', 'add', 'HKCU\\Control Panel\\Desktop', '/v', 'CursorBlinkRate', '/d', '100000000', '/f'],
                           env=env, stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL)
        for n in '12':
            for m in '12':
                d = os.path.join(folder, n, m)
                if not os.path.exists(d):
                    shutil.copytree(os.path.join(folder, 'game'), d)
                for name in 'dpwsock.dll', 'dpserial.dll', 'dpsocket.dll':
                    shutil.copy(os.path.join(folder, 'dpwsock.dll'), os.path.join(d, 'System', name))
                with open(os.path.join(d, 'System', 'dpspinfo.txt'), 'w', newline='\r\n') as f:       # it can name others, too
                    f.write('1\n{0123456789abcdefFEDCBA9876543210}\nFrom the file\n.\\system\\dpwsock.dll\n')
            hellrun.debugger(os.path.join(folder, n))
        nets = self.nets = [Net(os.path.join(folder, 'net%s' % n)) for n in '12']
        # as in hellrun.py: those of the original that ours has no name for, for --called
        others = [n for n, a in self.symbols.items() if 0x401000 <= a < 0x4aba10 and n not in self.theirs]
        steps = make_scripts(self.given['pictures'], self.given['level'])[self.given['script']]
        for n, who in enumerate((self.given['first'], self.given['second'])):
            for m in range(2):
                exe, names = (photex.exe_path(), self.symbols) if who[m] == 'o' else (self.ours, self.theirs)
                where = os.path.join(folder, str(n + 1), str(m + 1))
                hellrun.prepare(where, exe)
                k = 2 * n + m
                p = Program('%s %s' % (('first', 'second')[n], ('host', 'guest')[m]), where, exe, names, {
                    'WINEPREFIX': os.path.join(folder, 'wine%d' % (k + 1)), 'DISPLAY': ':%d' % (DISPLAY + k),
                    'HELLNET': 'Z:' + nets[n].path.replace('/', '\\'), 'HELLSEAT': str(m + 1)})
                self.seats.append(Seat(p, m + 1, nets[n], steps[m]))
                p.begin(self.functions + (others if (n, who[m]) == (0, 'o') else []), hellrun.PICTURE + ['playLevel', 'error', hellrun.NO_TITLE, *hellrun.LEFTOVERS, *DIALOGS])
                p.write(p.names['feedWaveOut'], b'\xc3')
                p.write(p.clock + 32, b'\x8b\x44\x24\x08\xc2\x10\x00')      # mov eax,[esp+8]; ret 16
                self.seats[-1].begin(self.given['script'])
                p.set_value(next(a for a, x in pe.PE(exe).imports.items() if x == 'SetTimer'), p.clock + 32)
        self.seats[2].wrong = self.given['wrong']
        self.comparisons = [Comparison(self.seats[m].p, self.seats[m + 2].p, self.variables, self.sizes) for m in range(2)]
        self.packets = [Packets(*nets, m + 1) for m in range(2)]

    def play(self):
        for turn in range(1000000):
            for m in range(2):
                pair = self.seats[m], self.seats[m + 2]
                if not any(s.ended for s in pair) and not self.step(m, pair):
                    return
            if turn % 200 == 0:
                print(turn, [(s.stage, s.level, s.n) for s in self.seats], flush=True)
            if all(s.ended for s in self.seats):
                return

    def step(self, m, pair):
        if pair[0].stage == 'closing' == pair[1].stage:
            for s in pair:
                s.close()
            for net in self.nets:
                net.news()
            self.packets[m].look(('closing', pair[0].level, 0))
            return True
        what = [s.run() for s in pair]
        for net in self.nets:
            net.news()
        s = pair[0]
        where = s.stage, s.level, s.n
        self.packets[m].look(where, what[0] == 'quiet')
        if what[0] != what[1] or len({(x.stage, x.level, x.n) for x in pair}) > 1:
            print('seat %d: NOT AT THE SAME PLACE:' % (m + 1), what, [(x.stage, x.level, x.n) for x in pair])
            return False
        if 'end' in what:
            return True
        self.count[s.stage, what[0]] = self.count.get((s.stage, what[0]), 0) + 1
        if what[0] == 'quiet' and s.stage != 'start':   # its picture comes while the time runs
            self.look_at_displays(m, s, where)          # it waits a little for the slower one
        self.comparisons[m].picture((m + 1, *where))
        for x in pair:
            x.act(what[0])
        return True

    def look_at_displays(self, m, s, where):
        for _ in range(25):                             # the cursor blinks, and one may be slower
            u, v = (screen(os.path.join(self.folder, 'fb%d' % (k + 1), 'Xvfb_screen0')) for k in (m, m + 2))
            if u == v:
                break
            time.sleep(0.1)
        self.screens += 1
        name = os.path.join(self.folder, 'shots', '%s%d-%03d-%s' % (self.given['script'], m + 1, s.step, s.stage))
        if u != v:
            self.other += 1
            points = sum(u[2][k:k + 4] != v[2][k:k + 4] for k in range(0, len(u[2]), 4))
            print('   seat %d: %d points of the display differ, %s, step %d' % (m + 1, points, where, s.step), flush=True)
            write_png(name + '-second.png', *v)
        if self.shots or u != v:
            write_png(name + '.png', *u)

    def tell(self):
        for s in self.seats:
            print(s.p.title, s.p.result, s.stage, 'levels %d, functions %d' % (s.level, len(s.p.seen)), 'errors', s.p.errors[:6])
        print('pictures and waits:', ', '.join('%s %s %d' % (*k, v) for k, v in self.count.items()))
        print('displays compared %d, not the same %d' % (self.screens, self.other))
        for k in self.packets:
            print('seat %d sent' % k.seat, dict(sorted(k.kinds.items())), '- other ones: %d, the same but for loose bytes: %s, wrong sums or lost: %d'
                  % (k.wrong, k.loose, k.bad))
        for m, c in enumerate(self.comparisons):
            for n, (where, times, what, _) in c.found.items():
                print('seat %d differs' % (m + 1), n, 'from', where, 'in', times, what)
            print('seat %d only called in one:' % (m + 1), sorted((self.seats[m].p.seen ^ self.seats[m + 2].p.seen) & {*self.functions}))
            hellrun.files(os.path.join(self.folder, '1', str(m + 1)), os.path.join(self.folder, '2', str(m + 1)))
        path = self.given['called']
        if path:                                        # the functions called in any run so far, as hellrun.py's
            old = set(open(path).read().split()) if os.path.exists(path) else set()
            with open(path, 'w') as f:
                f.write('\n'.join(sorted(old.union(*(s.p.seen | {n for n in s.p.stopped if n} for s in self.seats[:2])))) + '\n')


def main():
    args = sys.argv[1:]
    given = {n: option(args, '--' + n, d) for n, d in (('first', 'oo'), ('second', 'uu'), ('script', 'game'), ('pictures', '600'),
                                                     ('level', '0'), ('wrong', None), ('called', None))}
    given['pictures'], given['level'] = int(given['pictures']), int(given['level'])
    shots = '--shots' in args
    args = [a for a in args if a != '--shots']
    photex.game = 'hellbender'
    run = Run(args[0], os.path.abspath(args[1]), given, shots)
    signal.signal(signal.SIGTERM, lambda *_: sys.exit('ended'))
    displays = start_displays(run.folder)
    try:
        run.start()
        run.play()
        run.tell()
    finally:
        for s in run.seats:
            try:
                s.p.send('k'), s.p.process.stdin.close()
            except (OSError, ValueError):
                pass
        time.sleep(1)
        for d in displays:
            d.terminate()


if __name__ == '__main__':
    main()
