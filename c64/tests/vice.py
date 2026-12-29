"""Comanda VICE dal monitor binario, senza finestra e senza audio: legge la memoria, muove il joystick, fotografa."""
import os
import random
import signal
import socket
import struct
import subprocess
import time
from pathlib import Path
QUI = Path(__file__).resolve().parent.parent
COSTRUITO = QUI / 'build'
NM = os.path.expanduser(os.environ.get('LLVM_MOS', '~/.local/opt/llvm-mos')) + '/bin/llvm-nm'
COLODORE = [
    '000000',
    'ffffff',
    '813338',
    '75cec8',
    '8e3c97',
    '56ac4d',
    '2e2c9b',
    'edf171',
    '8e5029',
    '553800',
    'c46c71',
    '4a4a4a',
    '7b7b7b',
    'a9ff9f',
    '706deb',
    'b2b2b2']


class Fine(Exception):
    pass


class Vice:
    def __init__(s, ntsc=False, disco=False, wav=None):
        s.sim = {l.split()[-1]: int(l.split()[0], 16) for l in subprocess.check_output([NM,
                                                                                        str(COSTRUITO / 'pac-gal.prg.elf')], text=True).splitlines()}
        s.n = 0
        porta = random.randint(20000, 40000)
        a = ['xvfb-run',
             '-n',
             str(random.randint(200,
                                900)),
             'x64sc',
             '-default',
             '-ntsc' if ntsc else '-pal',
             '-sounddev',
             'dummy',
             '-warp',
             '-controlport2device',
             '37',
             '-binarymonitor',
             '-binarymonitoraddress',
             f'ip4://127.0.0.1:{porta}']
        if wav:
            a.remove('-warp')
            a[a.index('dummy')] = 'wav'
            a += ['-soundarg', str(wav)]   # su file, niente casse
        if not disco:
            a += ['-autostartprgmode', '1']
        a += ['-autostart', str(COSTRUITO / ('pac-gal.d64' if disco else 'pac-gal.prg'))]
        s.p = subprocess.Popen(
            a,
            stdout=subprocess.DEVNULL,
            stderr=subprocess.DEVNULL,
            start_new_session=True)
        for _ in range(100):
            try:
                s.k = socket.create_connection(('127.0.0.1', porta), 1)
                break
            except OSError:
                time.sleep(.1)
        s.k.settimeout(15)
        s.leva(0)

    def _prendi(s, n):
        b = b''
        while len(b) < n:
            c = s.k.recv(n - len(b))
            if not c:
                raise Fine()
            b += c
        return b

    def _messaggio(s):
        _, _, n, tipo, err, rid = struct.unpack('<BBIBBI', s._prendi(12))
        return tipo, err, rid, s._prendi(n)

    def cmd(s, c, corpo=b''):
        s.n += 1
        s.k.sendall(struct.pack('<BBIIB', 2, 2, len(corpo), s.n, c) + corpo)
        while 1:
            t, e, r, d = s._messaggio()
            if r == s.n:
                assert e == 0, ('errore del monitor', hex(c), e)
                return d

    def leggi(s, a, n): return s.cmd(1, struct.pack('<BHHBH', 0, a, a + n - 1, 0, 0))[2:]
    def num(s, nome, n=1): return int.from_bytes(s.leggi(s.sim[nome], n), 'little')
    def scrivi(s, a, b): s.cmd(2, struct.pack('<BHHBH', 0, a, a + len(b) - 1, 0, 0) + bytes(b))
    def leva(s, v): s.cmd(0xA2, struct.pack('<HH', 1, 31 ^ v))   # 0 = premuto

    def ferma(
        s, nome): return struct.unpack(
        '<I', s.cmd(
            0x12, struct.pack(
                '<HHBBBB', s.sim[nome], s.sim[nome], 1, 1, 4, 0))[
                    :4])[0]

    def togli(s, n): s.cmd(0x13, struct.pack('<I', n))

    def vai(s):
        """Riparte e aspetta il prossimo punto di fermata; torna l'indirizzo."""
        s.n += 1
        s.k.sendall(struct.pack('<BBIIB', 2, 2, 0, s.n, 0xAA))
        partito = False
        while 1:
            t, e, r, d = s._messaggio()
            if t == 0xAA:
                partito = True
            if r == s.n:
                partito = True
            if t == 0x62 and partito:
                return struct.unpack('<H', d[:2])[0]

    def lascia(s, sec=.2): s.cmd(0xAA); time.sleep(sec)

    def quadri(s, n, dove='schermo_fotogramma'):
        """Fa passare n fotogrammi."""
        b = s.ferma(dove)
        for _ in range(n):
            s.vai()
        s.togli(b)

    def premi(s, v, tieni=4, lascia=4): s.leva(v); s.quadri(tieni); s.leva(0); s.quadri(lascia)

    def testo(s, riga):
        return s.leggi(0xE800 + riga * 40, 40).decode('cp437')

    def foto(s, nome, bordo=False):
        from PIL import Image
        d = s.cmd(0x84, struct.pack('<BB', 1, 0))
        h = struct.unpack('<I', d[:4])[0]
        W, H, x, y, w, hh = struct.unpack('<HHHHHH', d[4:16])
        b = d[4 + h + 4:] if len(d) - (4 + h) == W * H + 4 else d[-W * H:]
        im = Image.frombytes('P', (W, H), b[:W * H])
        im.putpalette(bytes.fromhex(''.join(COLODORE)))
        b = 36 if bordo else 0
        im = im.crop((max(0, x - b), max(0, y - b), min(W, x + w + b), min(H, y + hh + b)))
        im.convert('RGB').save(nome)

    def chiudi(s):
        try:
            os.killpg(s.p.pid, signal.SIGTERM)
        except OSError:
            pass
