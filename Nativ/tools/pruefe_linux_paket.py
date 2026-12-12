#!/usr/bin/env python3
"""
pruefe_linux_paket.py (K117, 12.12.2026) - prueft ein Linux-Paket der Schicksalsklinge (64 Bit) oder von
Sternenschweif (32 Bit) in einer frischen Umgebung. Vorbild: Riva tools/pruefe_linux_paket.py (K116).

Die Umgebung ist eine bubblewrap-Sandbox (bwrap) auf dem eigenen System:
  - /tmp, das Heimat-Wurzelverzeichnis, /mnt und /run/user leer (keine Bau-Toolchain, kein ~/.cache,
    keine ausgepackte Toolchain unter /tmp), Umgebung geleert (nur HOME, PATH, LANG, USER, XDG_RUNTIME_DIR)
  - Paket frisch aus dem tar.gz in einen leeren Ordner entpackt; Spielordner (Kopie) schreibgeschuetzt eingehaengt
  - 64 Bit: --ohne-desktop blendet alle Desktop-Bibliotheken des Systems aus (SDL2, X11, Wayland, PulseAudio,
    ALSA, libdecor, libdrm/libgbm ... - Liste DESKTOP), uebrig bleibt ein Grundsystem mit glibc und libstdc++
  - 32 Bit: ohne Schalter hat die Sandbox (wie das Bausystem) gar keine 32-Bit-Bibliotheken;
    --system-glibc ORDNER legt eine 32-Bit-glibc wie nach "apt install libc6-i386" unter /usr/lib32 an
  - --anzeige: X-Server (DISPLAY) und PulseAudio (PULSE_SERVER) des Systems werden hineingereicht,
    sonst SDL_VIDEODRIVER=dummy / SDL_AUDIODRIVER=dummy

Teilaufgaben:
  start     jede Fassung (ORIG, WICHTIG, ALLES, STANDARD) ueber das Startskript und direkt (Programm ohne Skript)
            mit einem kurzen Replay: Bild nach dem Start, Ende
  ldd       ldd-Ausgabe der Programme
  replays   Replays aus tests/ (Liste REPLAYS je Spiel), Bilder und Exit-Code; --vergleich ORDNER vergleicht die
            Bilder mit einem frueheren Lauf (ergebnis.json + Bilder)
  rechte    0 Originalbytes: Programme gegen jedes 64-Byte-Fenster der Original-EXE, alle uebrigen Dateien gegen
            die nicht-trivialen Fenster (wie T4); Spurensuche

Aufruf (Beispiel):
  python3 tools/pruefe_linux_paket.py start --tar DSA1_Schicksalsklinge_Linux_x86_64.tar.gz \
          --spiel KOPIE_DES_SPIELORDNERS --aus /tmp/p1 --ohne-desktop
"""
from __future__ import annotations

import argparse
import collections
import hashlib
import json
import os
from pathlib import Path
import re
import shutil
import subprocess
import sys
import tarfile
import time

TOOLS = Path(__file__).resolve().parent
PORT_DIR = TOOLS.parent
HOME_SB = "/" + "home" + "/tester"   # zusammengesetzt: kein Pfadmuster im Quelltext

SPIELE = {
    "SK": {
        "titel": "Die Schicksalsklinge", "bits": 64, "paket": "Schicksalsklinge_Linux",
        "spielordner": "Realms of Arkania",
        "programm": {"ORIG": "SCHICK_PORT_ORIG", "WICHTIG": "SCHICK_PORT_WICHTIG", "ALLES": "SCHICK_PORT_ALLES",
                     "STANDARD": "SCHICK_PORT"},
        "skript": {"ORIG": "Schicksalsklinge_starten_ORIGINAL.sh", "WICHTIG": "Schicksalsklinge_starten_WICHTIGE_FIXES.sh",
                   "ALLES": "Schicksalsklinge_starten_ALLE_FIXES.sh", "STANDARD": "Schicksalsklinge_starten_STANDARD.sh"},
        # Hauptmenue nach dem Start (ohne Vorspann bei --replay), Bild, Ende
        "start_rpl": "# Starttest\nS +400 start.bmp\nQ +5\n",
        "orig_exe": ("SCHICKM.EXE", "4ce035f95ead01a8b2553b4487544e5d"),
    },
    "SS": {
        "titel": "Sternenschweif", "bits": 32, "paket": "Sternenschweif_Linux",
        "spielordner": "Realms of Arkania 2",
        "programm": {"ORIG": "SCHWEIF_PORT_ORIG", "WICHTIG": "SCHWEIF_PORT_WICHTIG", "ALLES": "SCHWEIF_PORT_ALLES",
                     "STANDARD": "SCHWEIF_PORT"},
        "skript": {"ORIG": "Sternenschweif_starten_ORIGINAL.sh", "WICHTIG": "Sternenschweif_starten_WICHTIGE_FIXES.sh",
                   "ALLES": "Sternenschweif_starten_ALLE_FIXES.sh", "STANDARD": "Sternenschweif_starten_STANDARD.sh"},
        "start_rpl": "# DSA2_REPLAY_V1\nSEED 0x12345678\nF 300 B start.bmp\nF 305 E\n",
        "orig_exe": ("SCHWEIF.EXE", None),
    },
}

# Desktop-Bibliotheken (64 Bit), die --ohne-desktop ausblendet: was libSDL2 nach sich zieht, ausser dem, was jedes
# Grundsystem hat (glibc, libstdc++, libgcc_s, libdbus, libsystemd, libapparmor, libexpat, libffi, Packbibliotheken)
DESKTOP = ["libSDL2", "libasound", "libpulse", "libpulsecommon", "libsamplerate", "libX11", "libX11-xcb", "libXext",
           "libXcursor", "libXi", "libXfixes", "libXrandr", "libXss", "libXrender", "libXau", "libXdmcp", "libxcb",
           "libdrm", "libgbm", "libwayland-egl", "libwayland-client", "libwayland-cursor", "libwayland-server",
           "libxkbcommon", "libdecor-0", "libsndfile", "libasyncns", "libFLAC", "libvorbis", "libvorbisenc", "libopus",
           "libogg", "libmpg123", "libmp3lame"]


def md5(p: Path) -> str:
    return hashlib.md5(p.read_bytes()).hexdigest()


def entpacken(tar: Path, ziel: Path) -> Path:
    """Entpackt das tar.gz und gibt den Paketordner zurueck (Ordner mit den Startskripten)."""
    ziel.mkdir(parents=True, exist_ok=False)
    with tarfile.open(tar) as tf:
        tf.extractall(ziel, filter="tar")
    for kand in [ziel] + sorted(p for p in ziel.rglob("*") if p.is_dir()):
        if any(kand.glob("*_starten_ORIGINAL.sh")):
            return kand
    raise SystemExit("ABBRUCH: im Paket kein *_starten_ORIGINAL.sh gefunden.")


def spiel_von(paket: Path) -> str:
    if list(paket.rglob("SCHICK_PORT*")):
        return "SK"
    if list(paket.rglob("SCHWEIF_PORT*")):
        return "SS"
    raise SystemExit("ABBRUCH: weder SCHICK_PORT noch SCHWEIF_PORT im Paket.")


def programm_pfad(paket: Path, name: str) -> Path:
    for p in (paket / name, paket / "bin" / name):
        if p.is_file():
            return p
    raise SystemExit(f"ABBRUCH: {name} nicht im Paket.")


def bwrap(paket: Path, sp: dict, spiel: Path | None, lauf: Path, befehl: list[str], args, extra_env: dict,
          sekunden: int) -> tuple[int, str, float]:
    in_paket = f"{HOME_SB}/{sp['paket']}"
    cmd = ["bwrap", "--die-with-parent", "--unshare-pid", "--ro-bind", "/", "/", "--dev", "/dev", "--proc", "/proc",
           "--tmpfs", "/tmp", "--tmpfs", "/" + "home", "--tmpfs", "/mnt", "--tmpfs", "/run/user",
           "--bind", str(paket), in_paket, "--bind", str(lauf), f"{HOME_SB}/lauf"]
    if spiel is not None:
        cmd += ["--ro-bind", str(spiel), f"{HOME_SB}/{sp['spielordner']}"]
    if args.ohne_desktop:
        # /usr/lib/x86_64-linux-gnu neu aus Einzel-Einhaengungen ohne die Desktop-Bibliotheken
        basis = "/usr/lib/x86_64-linux-gnu"
        cmd += ["--tmpfs", basis]
        weg = tuple(n + ".so" for n in DESKTOP)
        for e in sorted(os.listdir(basis)):
            if e.startswith(weg):
                continue
            q = os.path.join(basis, e)
            cmd += ["--symlink", os.readlink(q), q] if os.path.islink(q) else ["--ro-bind", q, q]
    if args.system_glibc:
        # wie libc6-i386: /usr/lib32/* und /lib/ld-linux.so.2 (/lib -> usr/lib); /usr neu aus Einzel-Einhaengungen
        cmd += ["--tmpfs", "/usr"]
        for basis in ("/usr", "/usr/lib"):
            if basis == "/usr/lib":
                cmd += ["--dir", "/usr/lib"]
            for e in sorted(os.listdir(basis)):
                q = os.path.join(basis, e)
                if q in ("/usr/lib", "/usr/lib32"):
                    continue
                cmd += ["--symlink", os.readlink(q), q] if os.path.islink(q) else ["--ro-bind", q, q]
        cmd += ["--ro-bind", str(args.system_glibc), "/usr/lib32",
                "--symlink", "../lib32/ld-linux.so.2", "/usr/lib/ld-linux.so.2"]
    env = {"HOME": HOME_SB, "PATH": "/usr/bin:/bin", "LANG": "C.UTF-8", "USER": "tester",
           "XDG_RUNTIME_DIR": "/tmp", "DSA_WATCHDOG_MS": str(max(1000, sekunden * 1000 - 2000)),
           "DSA_SCREENSHOT_DIR": f"{HOME_SB}/lauf", "DSA_NO_PROBENLOG_WINDOW": "1"}
    if args.anzeige:
        cmd += ["--ro-bind", "/mnt/wslg", "/mnt/wslg"] if Path("/mnt/wslg").is_dir() else []
        x11 = Path("/mnt/wslg/.X11-unix") if Path("/mnt/wslg/.X11-unix").is_dir() else Path("/tmp/.X11-unix")
        cmd += ["--ro-bind", str(x11), "/tmp/.X11-unix"]
        env["DISPLAY"] = os.environ.get("DISPLAY", ":0")
        if os.environ.get("PULSE_SERVER"):
            env["PULSE_SERVER"] = os.environ["PULSE_SERVER"]
    else:
        env["SDL_VIDEODRIVER"] = "dummy"
        env["SDL_AUDIODRIVER"] = "dummy"
    env.update(extra_env)
    cmd += ["--clearenv"]
    for k, v in env.items():
        cmd += ["--setenv", k, v]
    cmd += ["--chdir", f"{HOME_SB}/lauf", "--"] + befehl
    t0 = time.monotonic()
    try:
        p = subprocess.run(cmd, stdin=subprocess.DEVNULL, stdout=subprocess.PIPE, stderr=subprocess.STDOUT,
                           timeout=sekunden + 20)
        rc, out = p.returncode, p.stdout.decode("utf-8", "replace")
    except subprocess.TimeoutExpired as e:
        rc, out = 124, (e.stdout or b"").decode("utf-8", "replace") + "\nTIMEOUT"
    return rc, out, round(time.monotonic() - t0, 2)


def bilder(ordner: Path) -> dict[str, str]:
    return {f.name: md5(f) for f in sorted(list(ordner.glob("*.bmp")) + list(ordner.glob("*.png")))}


def fehlerlogs(*ordner: Path) -> dict[str, int]:
    return {str(o / n): (o / n).stat().st_size for o in ordner for n in ("absturz.log", "crash.log", "stubs.log")
            if (o / n).is_file() and (o / n).stat().st_size}


def lauf(paket: Path, sp: dict, spiel: Path, ordner: Path, rpl: str, fassung: str, args, sekunden: int,
         ueber_skript: bool = True, extra: list[str] | None = None) -> dict:
    ordner.mkdir(parents=True)
    (ordner / "probe.rpl").write_text(rpl, encoding="utf-8")
    in_paket, in_spiel, in_lauf = f"{HOME_SB}/{sp['paket']}", f"{HOME_SB}/{sp['spielordner']}", f"{HOME_SB}/lauf"
    extra = extra or []
    if ueber_skript:
        befehl = ["bash", f"{in_paket}/{sp['skript'][fassung]}", in_spiel] + extra + ["--replay", f"{in_lauf}/probe.rpl"]
        env = {}
    else:
        prog = programm_pfad(paket, sp["programm"][fassung]).relative_to(paket)
        (ordner / "saves").mkdir()
        befehl = [f"{in_paket}/{prog}", "--gamedir", in_spiel, "--savedir", f"{in_lauf}/saves"] + extra + [
            "--replay", f"{in_lauf}/probe.rpl"]
        env = {"DSA_SAVE_DIR": f"{in_lauf}/saves"}
    rc, out, dauer = bwrap(paket, sp, spiel, ordner, befehl, args, env, sekunden)
    # Protokolle, die das Programm neben sich schreibt, gehoeren zu genau diesem Lauf
    for d in {programm_pfad(paket, sp["programm"][fassung]).parent, paket}:
        for n in ("absturz.log", "crash.log", "stubs.log", "abspann.log", "abdeckung.tsv"):
            if (d / n).is_file():
                shutil.move(str(d / n), str(ordner / n))
    erwartet = re.findall(r"^(?:S\s+\S+|F\s+\d+\s+B)\s+(.+?)\s*$", rpl, re.M)
    erwartet = [re.split(r"[\\/]", n)[-1] for n in erwartet]
    erg = {"exit": rc, "sekunden": dauer, "bilder": bilder(ordner),
           "fehlende_bilder": [n for n in erwartet if not (ordner / n).is_file()],
           "fehlerlogs": fehlerlogs(ordner), "ausgabe": out[-3000:]}
    (ordner / "lauf.json").write_text(json.dumps(erg, indent=2, ensure_ascii=False), encoding="utf-8")
    return erg


def kurz(erg: dict) -> str:
    letzte = [z for z in erg["ausgabe"].strip().splitlines() if z.strip()][-1:] if erg["exit"] else []
    return (f"exit {erg['exit']}, {erg['sekunden']} s, Bilder {len(erg['bilder'])}, fehlend {erg['fehlende_bilder']}, "
            f"Fehlerlogs {list(erg['fehlerlogs'].values()) or 0}" + (f" | {letzte[0][:200]}" if letzte else ""))


def main() -> int:
    ap = argparse.ArgumentParser(description="Linux-Paket (Schicksalsklinge/Sternenschweif) in frischer Umgebung pruefen")
    ap.add_argument("aufgabe", choices=["start", "ldd", "replays", "rechte"])
    ap.add_argument("--tar", type=Path, required=True)
    ap.add_argument("--spiel", type=Path, help="Kopie des Spielordners (wird nur gelesen)")
    ap.add_argument("--aus", type=Path, required=True, help="Ergebnisordner (neu)")
    ap.add_argument("--ohne-desktop", action="store_true", help="64 Bit: Desktop-Bibliotheken des Systems ausblenden")
    ap.add_argument("--system-glibc", type=Path, help="32 Bit: Ordner mit 32-Bit-glibc (Inhalt von libc6-i386)")
    ap.add_argument("--anzeige", action="store_true", help="X-Server und PulseAudio des Systems verwenden")
    ap.add_argument("--nur-skript", action="store_true", help="start: nur ueber die Startskripte")
    ap.add_argument("--replays", type=Path, help="replays: JSON-Liste [[Name, Datei.rep, Fassung, [Argumente]], ...]")
    ap.add_argument("--tests", type=Path, default=PORT_DIR / "tests", help="Ordner der .rep-Dateien")
    ap.add_argument("--vergleich", type=Path, help="replays: frueherer Ergebnisordner zum Bildvergleich")
    ap.add_argument("--orig-exe", type=Path, help="rechte: Original-EXE des Spiels")
    ap.add_argument("--sekunden", type=int, default=120)
    args = ap.parse_args()
    aus = args.aus.resolve()
    aus.mkdir(parents=True, exist_ok=False)
    paket = entpacken(args.tar.resolve(), aus / "paket")
    kuerzel = spiel_von(paket)
    sp = SPIELE[kuerzel]
    spiel = args.spiel.resolve() if args.spiel else None
    ergebnis: dict = {"tar": args.tar.name, "tar_md5": md5(args.tar), "spiel": sp["titel"],
                      "ohne_desktop": args.ohne_desktop, "system_glibc": bool(args.system_glibc),
                      "anzeige": args.anzeige}
    print(f"{sp['titel']}: {args.tar.name} ({ergebnis['tar_md5']}), Paketordner {paket.relative_to(aus)}")

    if args.aufgabe == "start":
        for fassung in ("ORIG", "WICHTIG", "ALLES", "STANDARD"):
            for skript in ((True,) if args.nur_skript else (True, False)):
                name = f"start_{fassung.lower()}_{'skript' if skript else 'direkt'}"
                erg = lauf(paket, sp, spiel, aus / name, sp["start_rpl"], fassung, args, 60, ueber_skript=skript)
                ergebnis[name] = {k: erg[k] for k in ("exit", "sekunden", "bilder", "fehlende_bilder", "fehlerlogs")}
                ergebnis[name]["ausgabe_ende"] = erg["ausgabe"][-600:]
                print(f"{name}: {kurz(erg)}", flush=True)
    elif args.aufgabe == "ldd":
        (aus / "ldd").mkdir()
        for fassung, prog in sp["programm"].items():
            rel = programm_pfad(paket, prog).relative_to(paket)
            rc, out, _ = bwrap(paket, sp, spiel, aus / "ldd", ["ldd", f"{HOME_SB}/{sp['paket']}/{rel}"], args, {}, 30)
            ergebnis[prog] = {"rc": rc, "ldd": out}
            print(f"== ldd {prog} (rc {rc})\n{out}")
    elif args.aufgabe == "replays":
        liste = json.loads(args.replays.read_text(encoding="utf-8"))
        alt = json.loads((args.vergleich / "ergebnis.json").read_text(encoding="utf-8")) if args.vergleich else None
        for name, datei, fassung, extra in liste:
            rpl = (args.tests / datei).read_text(encoding="latin-1")
            erg = lauf(paket, sp, spiel, aus / name, rpl, fassung, args, args.sekunden, extra=extra)
            e = {k: erg[k] for k in ("exit", "sekunden", "bilder", "fehlende_bilder", "fehlerlogs")}
            zusatz = ""
            if alt and name in alt:
                ab = alt[name]["bilder"]
                gleich = sum(1 for b, m in erg["bilder"].items() if ab.get(b) == m)
                e["vergleich"] = {"exit_alt": alt[name]["exit"], "bytegleich": gleich,
                                  "gemeinsam": len(set(ab) & set(erg["bilder"])), "alt_bilder": len(ab)}
                zusatz = f" | alt exit {alt[name]['exit']}, bytegleich {gleich}/{len(set(ab) | set(erg['bilder']))}"
            ergebnis[name] = e
            print(f"{name} ({fassung}): {kurz(erg)}{zusatz}", flush=True)
    else:
        name, soll = sp["orig_exe"]
        orig = args.orig_exe.read_bytes()
        if soll and hashlib.md5(orig).hexdigest() != soll:
            print(f"WARNUNG: --orig-exe hat nicht die erwartete MD5 {soll}")
        alle = set(orig[i:i + 64] for i in range(len(orig) - 63))

        def nicht_trivial(w: bytes) -> bool:
            c = collections.Counter(w)
            return c.most_common(1)[0][1] <= 56 and len(c) >= 4

        def generisch(stueck: bytes) -> bool:
            """Allgemeine Zahlentabelle: 32-Bit-Woerter ohne Nullen aufeinanderfolgend oder Zehnerpotenzen."""
            for a in range(4):
                w = [int.from_bytes(stueck[i:i + 4], "little") for i in range(a, len(stueck) - 3, 4)]
                z = [x for x in w if x]
                if len(z) >= 4 and (all(y - x == 1 for x, y in zip(z, z[1:])) or all(y == 10 * x for x, y in zip(z, z[1:]))):
                    return True
            return False
        progs = {programm_pfad(paket, p) for p in sp["programm"].values()}
        treffer, dateien = 0, {}
        for p in sorted(paket.rglob("*")):
            if not p.is_file() or p.is_symlink():
                continue
            d = p.read_bytes()
            streng = p in progs
            laeufe, i = [], 0
            while i < len(d) - 63:
                if d[i:i + 64] in alle and (streng or nicht_trivial(d[i:i + 64])):
                    j = i
                    while j < len(d) - 63 and d[j:j + 64] in alle:
                        j += 1
                    laeufe.append((i, j + 63 - i))
                    i = j + 64
                else:
                    i += 1
            gen = sum(1 for a, n in laeufe if not streng and generisch(d[a:a + n]))
            # Programme (streng): Laeufe, in denen KEIN Fenster nicht-trivial ist, sind reine Null-/Fuellbytes
            # (hoechstens 3 verschiedene Bytewerte oder ein Wert > 56-mal) - so etwas hat jedes Programm
            fuell = sum(1 for a, n in laeufe if streng and not any(nicht_trivial(d[k:k + 64])
                                                                    for k in range(a, a + n - 63)))
            dateien[str(p.relative_to(paket))] = {"bytes": len(d), "trefferlaeufe": len(laeufe),
                                                  "davon_zahlentabellen": gen, "davon_fuellbytes": fuell,
                                                  "streng": streng,
                                                  "laeufe": [[hex(a), n] for a, n in laeufe[:20]]}
            treffer += len(laeufe) - gen - fuell
        muster = re.compile(b"|".join([b"wer" + b"ner", b"baum" + b"garten", b"fuchs" + b"bau", b"miau" + b"kuh",
                                       b"/mnt" + b"/c", b"/ho" + b"me/", b"linux" + b"_tc"]), re.I)
        spuren = sorted(k for k in dateien if muster.search((paket / k).read_bytes()))
        ergebnis.update({"orig_exe_md5": hashlib.md5(orig).hexdigest(), "dateien": dateien, "treffer": treffer,
                         "spuren": spuren})
        print(f"Rechte: {len(dateien)} Dateien, {len(progs)} Programme streng gegen {name}; Trefferlaeufe ausser "
              f"allgemeinen Zahlentabellen und Null-/Fuellbytes: {treffer}; Spuren: {spuren or 'keine'}")
        for k, v in dateien.items():
            if v["trefferlaeufe"]:
                print(f"  {k}: {v['trefferlaeufe']} Trefferlaeufe, davon {v['davon_zahlentabellen']} Zahlentabellen, "
                      f"{v['davon_fuellbytes']} Null-/Fuellbytes")
    (aus / "ergebnis.json").write_text(json.dumps(ergebnis, indent=2, ensure_ascii=False), encoding="utf-8")
    return 0


if __name__ == "__main__":
    sys.exit(main())
