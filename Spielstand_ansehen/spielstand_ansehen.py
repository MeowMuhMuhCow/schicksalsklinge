#!/usr/bin/env python3
"""spielstand_ansehen.py - zeigt einen Spielstand der Schicksalsklinge (.GAM) als Text: je Held die Eigenschaften
(Grundwert, aktueller Wert) und alle laufenden Zeitgeber und Zustaende, die Werte veraendern.

   python3 spielstand_ansehen.py SPIEL.GAM            Ausgabe auf dem Bildschirm
   python3 spielstand_ansehen.py SPIEL.GAM --datei    zusaetzlich SPIEL.GAM.txt neben diesem Skript ablegen

Die Datei wird nur gelesen. Gedacht fuer die Fehlersuche: Ist eine Eigenschaft gesenkt, zeigt das Werkzeug, welcher
Zeitgeber sie wann zurueckgibt - oder dass keiner mehr laeuft (dann bliebe der Abzug fuer immer).
Nur Python 3, keine weiteren Pakete."""
import os
import struct
import sys

HELD_GROESSE = 1754
STATUS_START = 0x14                # Datei-Offset des Status-Blocks (Datensegment ab ds:0x2d34)
STATUS_LAENGE = 0x1740
DS_STATUS = 0x2d34
TABELLE = STATUS_START + STATUS_LAENGE   # 286 Dateilaengen
ARCHIV_START = TABELLE + 286 * 4
NSC_ERSTE = 226                    # Archivdatei des NSC: npc_id + 225
ZEITGEBER = STATUS_START + (0x2e2c - DS_STATUS)   # 100 x 8 Byte: Restzeit, Offset im Helden, timer_id, Wert
TICKS_MINUTE = 90

MONAT = ['', 'Praios', 'Rondra', 'Efferd', 'Travia', 'Boron', 'Hesinde', 'Firun', 'Tsa', 'Phex', 'Peraine', 'Ingerimm',
         'Rahja', 'Namenlose Tage']
EIG = ['MU', 'KL', 'CH', 'FF', 'GE', 'IN', 'KK', 'AG', 'HA', 'RA', 'GG', 'TA', 'NG', 'JZ']
TYPUS = ['-', 'Gaukler', 'Jäger', 'Krieger', 'Streuner', 'Thorwaler', 'Zwerg', 'Hexe', 'Druide', 'Magier',
         'Auelf', 'Firnelf', 'Waldelf']
WAFFENART = ['Waffenlos', 'Hiebwaffen', 'Stichwaffen', 'Schwerter', 'Äxte', 'Speere', 'Zweihänder']
KRANKHEIT = ['-', 'Wundfieber', 'Dumpfschädel', 'Blaue Keuche', 'Paralyse', 'Schlachtfeldfieber', 'Frostschäden',
             'Tollwut']
GIFT = ['-', 'Shurinknollengift', 'Arax', 'Angstgift', 'Schlafgift', 'Goldleim', 'Krötenschemelgift', 'Lotusgift',
        'Kukris', 'Bannstaub']
FLAGS = [(0xAA, 0, 'tot'), (0xAA, 1, 'schläft'), (0xAA, 2, 'versteinert'), (0xAA, 3, 'braut einen Trank'),
         (0xAA, 4, 'Chamaelioni'), (0xAA, 5, 'verhext durch Böser Blick (renegade, Fluch für die Akademie)'),
         (0xAA, 6, 'bewusstlos'), (0xAA, 7, 'gefesselt'),
         (0xAB, 0, 'verängstigt'), (0xAB, 2, 'Duplicatus'), (0xAB, 3, 'zahm (Bannbaladin)'),
         (0xAB, 4, 'hat das Phantom der Verfallenen Herberge gesehen'), (0xAB, 5, 'Götterzorn (keine Wunder)'),
         (0xAB, 6, 'verflucht durch die Truhe im Totenschiff (transformed: alle guten Eigenschaften -1)'),
         (0xAB, 7, 'ermutigt (MU +3, Elfengeist)')]


def feldname(off):
    """Name des Heldenfelds an diesem Offset (Ziel eines Zeitgebers)"""
    if 0x34 <= off < 0x5E:
        k, r = divmod(off - 0x34, 3)
        return f'{EIG[k]} ' + ('Grundwert' if r == 0 else ('aktuell' if r == 1 else 'Zuschlag'))
    if 0x68 <= off < 0x6F:
        return f'AT {WAFFENART[off - 0x68]}'
    if 0x6F <= off < 0x76:
        return f'PA {WAFFENART[off - 0x6F]}'
    if 0x108 <= off < 0x13C:
        return f'Talent Nr. {off - 0x108}'
    if 0x13D <= off < 0x193:
        return f'Zauber Nr. {off - 0x13D}'
    return {0x30: 'RS', 0x32: 'Behinderung', 0x33: 'BP im Kampf', 0x66: 'MR', 0x67: 'AT/PA-Basis',
            0x76: 'AT-Zuschlag der Waffe', 0x77: 'PA-Zuschlag der Waffe', 0x7D: 'Kräuter', 0x95: 'Ruhe Körper',
            0x98: 'Saft, Kraft, Monstermacht (Schaden +)', 0x99: 'Feuerbann', 0x9A: 'Visibili',
            0xA0: 'Axxeleratus'}.get(off, f'Feld 0x{off:x}')


def dauer(ticks):
    m = ticks // TICKS_MINUTE
    if m >= 60 * 24:
        return f'{m // (60 * 24)} T {m % (60 * 24) // 60} Std {m % 60} Min'
    if m >= 60:
        return f'{m // 60} Std {m % 60} Min'
    return f'{m} Min' if m > 0 else f'{ticks} Takte'


def text(b):
    return b.split(b'\0', 1)[0].decode('cp437', 'replace').strip()


class Held:
    def __init__(self, b, quelle):
        self.b, self.quelle = b, quelle
        self.name = text(b[0x00:0x10])
        self.rufname = text(b[0x10:0x20])
        self.typus = b[0x21]
        self.stufe = b[0x27]
        self.timer_id = b[0x7B]
        self.gruppe = b[0x87]
        self.npc = b[0x89]
        self.platz = b[0x8A]

    def s8(self, o):
        return struct.unpack_from('<b', self.b, o)[0]

    def s16(self, o):
        return struct.unpack_from('<h', self.b, o)[0]

    def s32(self, o):
        return struct.unpack_from('<i', self.b, o)[0]

    def flag(self, o, bit):
        return (self.b[o] >> bit) & 1

    def kurz(self):
        t = self.rufname or self.name or '(ohne Namen)'
        wo = f'Platz {self.platz}' if 1 <= self.platz <= 6 else ('NSC (Platz 7)' if self.platz == 7 else 'nicht in der Gruppe')
        return f'{t} ({nm(TYPUS, self.typus)}, Stufe {self.stufe}, {wo}, Gruppe {self.gruppe}, {self.quelle})'


def nm(liste, i):
    return liste[i] if 0 <= i < len(liste) else f'Nr. {i}'


def lese(pfad):
    d = open(pfad, 'rb').read()
    if len(d) < ARCHIV_START + HELD_GROESSE:
        raise SystemExit(f'{pfad}: zu kurz für einen Spielstand ({len(d)} Byte)')
    version = d[:12].split(b'\0', 1)[0].decode('ascii', 'replace')
    chr_start = struct.unpack_from('<I', d, 0x10)[0]
    status = d[STATUS_START:STATUS_START + STATUS_LAENGE]
    laengen = struct.unpack_from('<286I', d, TABELLE)
    helden = []
    pos = ARCHIV_START
    for i, ln in enumerate(laengen):
        if ln and NSC_ERSTE <= i <= NSC_ERSTE + 5 and ln >= HELD_GROESSE:
            helden.append(Held(d[pos:pos + HELD_GROESSE], f'NSC-Datei {i}'))
        pos += ln
    if pos != chr_start:
        print(f'Hinweis: Archivteil endet bei 0x{pos:x}, Heldenblöcke laut Kopf ab 0x{chr_start:x}')
    n = (len(d) - chr_start) // HELD_GROESSE
    for k in range(n):
        o = chr_start + k * HELD_GROESSE
        helden.append(Held(d[o:o + HELD_GROESSE], f'Heldenblock {k + 1}'))
    return version, status, helden


def zeitgeber(status):
    out = []
    for i in range(100):
        zeit, off, ziel, wert = struct.unpack_from('<iHbb', status, ZEITGEBER - STATUS_START + 8 * i)
        if off:
            out.append((i, zeit, off, ziel, wert))
    return out


def bericht(pfad):
    version, status, helden = lese(pfad)
    z = []
    tag, monat, jahr = (status[o - STATUS_START] for o in (0xA0, 0xA1, 0xA2))
    tagzeit = struct.unpack_from('<i', status, 0x9B - STATUS_START)[0]
    auff = []
    z.append(f'Spielstand {os.path.basename(pfad)} (Version {version}), {tag}. {nm(MONAT, monat)} {jahr} Hal, '
             f'{tagzeit // TICKS_MINUTE // 60:02d}:{tagzeit // TICKS_MINUTE % 60:02d} Uhr, aktive Gruppe {status[0x15 - STATUS_START]}')
    slots = zeitgeber(status)
    im_spiel = [h for h in helden if h.typus]
    nach_id = {}
    for h in im_spiel:
        if h.timer_id:
            nach_id.setdefault(h.timer_id, []).append(h)
    z.append('')
    for h in im_spiel:
        z.append('=' * 100)
        z.append(h.kurz())
        geld = h.s32(0x2C)
        z.append(f'  LE {h.s16(0x60)}/{h.s16(0x5E)}  AE {h.s16(0x64)}/{h.s16(0x62)}  MR {h.s8(0x66)}  '
                 f'Geld {geld // 100} D {geld % 100 // 10} S {geld % 10} H  '
                 f'Zeitgeber-Kennung (timer_id) {h.timer_id}')
        eigene = [s for s in slots if s[3] == h.timer_id and h.timer_id] if h.timer_id else []
        erkl = [0] * 14
        for (_, _, off, _, wert) in eigene:
            if 0x34 <= off < 0x5E and (off - 0x34) % 3 == 1:
                erkl[(off - 0x34) // 3] += wert
        betrunken = h.b[0xA1]
        if betrunken:
            for k, dv in enumerate([1, -1, -1, -1, -1, 1, 1, 1, -1, -1, 1, -1, 1, 1]):
                erkl[k] += dv
        if h.flag(0xAB, 7):
            erkl[0] += 3
        if h.flag(0xAB, 6):
            for k in range(7):
                erkl[k] -= 1
        if h.s8(0xD6 + 3 * 5 + 4):     # Angstgift: Merker log_3 (MU -2)
            erkl[0] -= 2
        z.append('  Eigenschaft  Grundwert  aktuell  Zuschlag  Differenz  davon erklärt')
        for k in range(14):
            nrm, cur, mod = h.s8(0x34 + 3 * k), h.s8(0x35 + 3 * k), h.s8(0x36 + 3 * k)
            diff = cur - nrm
            if diff == 0 and erkl[k] == 0 and mod == 0:
                hinweis = ''
            elif diff == erkl[k]:
                hinweis = 'ja'
            else:
                hinweis = f'NEIN, {diff - erkl[k]:+d} ohne Zeitgeber'
                auff.append(f'{h.rufname}: {EIG[k]} {cur}/{nrm}, {diff - erkl[k]:+d} ohne laufenden Zeitgeber')
                if k in (2, 4, 6, 11):
                    hinweis += ' (kann auch von Ausrüstung oder Krankheit kommen)'
            z.append(f'  {EIG[k]:<11}  {nrm:>9}  {cur:>7}  {mod:>8}  {diff:>+9}  {hinweis}')
        z.append('  Laufende Zeitgeber dieses Helden:' if eigene else '  Laufende Zeitgeber dieses Helden: keine')
        for (i, zeit, off, _, wert) in eigene:
            z.append(f'    Nr. {i:2d}: {feldname(off)} {wert:+d}, läuft ab in {dauer(zeit)}')
        zust = []
        if betrunken: zust.append('betrunken (MU +1, KL/CH/FF/GE -1, IN/KK +1 bis 10 Uhr)')
        for (o, bit, t) in FLAGS:
            if h.flag(o, bit): zust.append(t)
        for nr in range(1, 8):
            st, tz = h.s8(0xAE + 5 * nr), h.s8(0xAE + 5 * nr + 1)
            if st:
                zust.append(f'{KRANKHEIT[nr]}: {"krank" if st == -1 else "Genesung"} seit {tz} Tagen '
                            f'(Merker {h.s8(0xAE + 5 * nr + 2)}/{h.s8(0xAE + 5 * nr + 3)}/{h.s8(0xAE + 5 * nr + 4)})')
        for nr in range(1, 10):
            st, tz = h.s8(0xD6 + 5 * nr), h.s8(0xD6 + 5 * nr + 1)
            if st:
                zust.append(f'{GIFT[nr]}: {"vergiftet" if st == -1 else "Genesung"} seit {tz} × 5 Min '
                            f'(Merker {h.s8(0xD6 + 5 * nr + 2)}/{h.s8(0xD6 + 5 * nr + 3)}/{h.s8(0xD6 + 5 * nr + 4)})')
        if h.s32(0x8B) > 0: zust.append(f'Heilung gesperrt noch {dauer(h.s32(0x8B) * 5 * TICKS_MINUTE)}')
        if h.s32(0x8F) > 0: zust.append(f'Stabzauber gesperrt noch {dauer(h.s32(0x8F) * 5 * TICKS_MINUTE)}')
        if h.b[0x7E]: zust.append(f'satt durch Wunder noch {h.b[0x7E]} Tage')
        if h.b[0x7F] or h.b[0x80]: zust.append(f'Hunger {h.b[0x7F]} %, Durst {h.b[0x80]} %')
        if h.s8(0x7A): zust.append(f'LE-Maximum durch Hunger gesenkt um {h.s8(0x7A)}')
        if h.b[0x9F]: zust.append('im Kerker')
        if h.b[0x94]: zust.append(f'Trank fertig in {h.b[0x94]} Tagen')
        z.append('  Zustände: ' + ('; '.join(zust) if zust else 'keine'))
        if h.timer_id and len(nach_id.get(h.timer_id, [])) > 1:
            andere = ', '.join(x.rufname for x in nach_id[h.timer_id] if x is not h)
            z.append(f'  ACHTUNG: dieselbe Zeitgeber-Kennung {h.timer_id} hat auch {andere}. Laufen Zeitgeber ab, bekommt '
                     'der Held auf dem niedrigeren Platz alle Rückgaben, der andere bleibt gesenkt.')
    fremd = [s for s in slots if s[3] and s[3] not in nach_id]
    allg = [s for s in slots if s[3] == 0]
    z.append('=' * 100)
    if fremd:
        z.append('Zeitgeber ohne Helden im Spielstand (gehören zu einem entlassenen Helden oder NSC; laufen sie ab, '
                 'wird nichts zurückgegeben und der Wert bleibt beim Helden so, wie er war):')
        for (i, zeit, off, ziel, wert) in fremd:
            z.append(f'  Nr. {i:2d}: Kennung {ziel}, {feldname(off)} {wert:+d}, läuft ab in {dauer(zeit)}')
    if allg:
        z.append('Zeitgeber auf Spielwerte (nicht auf Helden):')
        for (i, zeit, off, ziel, wert) in allg:
            z.append(f'  Nr. {i:2d}: Spielstand-Byte ds:0x{DS_STATUS + off:x} {wert:+d}, läuft ab in {dauer(zeit)}')
    z.append(f'{len(slots)} von 100 Zeitgebern belegt.')
    z.append('')
    if auff:
        z.append('AUFFÄLLIG (Wert gesenkt oder erhöht, ohne dass ein Zeitgeber ihn zurückgibt; bei CH/GE/KK/TA kann es '
                 'auch Ausrüstung oder eine Krankheit sein):')
        z.extend('  ' + a for a in auff)
    else:
        z.append('Keine Auffälligkeit: jede Abweichung vom Grundwert wird von einem laufenden Zeitgeber oder Zustand erklärt.')
    return '\n'.join(z)


def main():
    a = [x for x in sys.argv[1:] if not x.startswith('--')]
    if not a:
        sys.exit(__doc__)
    for pfad in a:
        t = bericht(pfad)
        print(t)
        if '--datei' in sys.argv:
            ziel = os.path.join(os.path.dirname(os.path.abspath(__file__)), os.path.basename(pfad) + '.txt')
            open(ziel, 'w', encoding='utf-8').write(t + '\n')
            print(f'\nGespeichert: {ziel}')


if __name__ == '__main__':
    main()
