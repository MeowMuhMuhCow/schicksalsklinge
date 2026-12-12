# Linux-Port selbst bauen (Die Schicksalsklinge, 64 Bit)

Diese Anleitung gilt für einen frischen Klon des Repos `schicksalsklinge`. Der Linux-Port nutzt denselben Ordner `Nativ/` wie der Windows-Port (`Nativ/src/` ist bereits vorbereitet, `Nativ/platform/` enthält die Linux-Zweige). Spieldaten werden zum Bauen nicht gebraucht, nur zum Spielen (deutsche GOG-Fassung V3.02de).

## Voraussetzungen

| Was | Version / Hinweis |
| --- | --- |
| Linux x86_64 (auch WSL) | 64-Bit-Bau. |
| Python | 3.10 oder neuer (`python3`). |
| GCC/G++ | z. B. Debian/Ubuntu: `gcc g++`. Das Paket 1.0.1 wurde mit Ubuntu-GCC 15.2.0 (`15.2.0-16ubuntu1`) gebaut. |
| SDL2 | z. B. `libsdl2-dev` (Paket 1.0.1: SDL2 2.32.10 aus Ubuntu 26.04). |

## Bauen

Aus dem Repo-Ordner:

```bash
python3 Nativ/bauen_port.py alle_stufen --linux --build-dir=/tmp/schick_bau --out-dir=Nativ/build_linux
```

- Übersetzt die 112 Spielmodule und die Plattformschicht (`platform/`, `third_party/`) in drei Fix-Stufen.
- Gelinkt wird mit festem Lader `/lib64/ld-linux-x86-64.so.2` und dem Suchpfad (RPATH) nur `$ORIGIN/lib`, also dem Ordner `lib/` neben dem Programm. Nach dem Linken bricht `bauen_port.py` ab, wenn Lader oder RPATH einen anderen Pfad enthalten (z. B. `/tmp/...` einer ausgepackten Toolchain).
- Gibt es eine ausgepackte Ubuntu-Toolchain (Ordner in `SCHICK_TOOLCHAIN` oder dort, wo der Compiler `libSDL2.so` findet), wird deren GCC 15 benutzt (so entstand das Paket), sonst `gcc`/`g++` des Systems.
- Objekte werden nur nach Dateizeit neu übersetzt. Für ein Paket deshalb immer einen leeren `--build-dir` nehmen.

Ergebnis im `--out-dir`: `SCHICK_PORT_ORIG`, `SCHICK_PORT_WICHTIG`, `SCHICK_PORT_ALLES`, `SCHICK_PORT` (= ALLES).

## Paket schnüren

```bash
python3 Nativ/tools/paket_linux.py --bin-ordner Nativ/build_linux --vorlage Nativ --ziel /tmp/schick_paket --tar DSA1_Schicksalsklinge_Linux_x86_64.tar.gz
```

- Kopiert Startskripte, `LIESMICH_LINUX.txt`, diese Anleitung, `Probenlog/` und die vier Programme und sammelt die Bibliotheken ein: alles, was die Programme und `libSDL2` nach sich ziehen (SDL2, X11, Wayland, PulseAudio, ALSA, libstdc++, libgcc_s …, Dateiname = SONAME) nach `lib/`, die glibc mit Lader nach `lib/glibc/`.
- `lib/glibc/` liegt absichtlich nicht im RPATH: Die Startskripte starten das Programm über `lib/glibc/ld-linux-x86-64.so.2 --library-path lib/glibc:lib`. So braucht das Spiel keine Pakete des Systems und läuft auch mit älterer System-glibc. Wer die System-glibc nutzen will: `SCHICK_SYSTEM_GLIBC=1` oder das Programm direkt starten (dann glibc ab 2.43 nötig, weil die mitgelieferten Ubuntu-26.04-Bibliotheken sie verlangen).
- Einzige Änderung an fremden Bibliotheken: ein fester Suchpfad (`libpulse.so.0`: `…/pulseaudio`) wird auf `$ORIGIN` umgeschrieben.
- `lib/BIBLIOTHEKEN.txt` nennt Bibliothek, Ubuntu-Paket und Version, `lib/lizenzen/` enthält die Copyright-Dateien der Pakete.
- Das tar.gz ist reproduzierbar (Wurzelordner `release/`, Eigentümer 0/0, feste Zeit, sortiert).

## Prüfen

```bash
python3 Nativ/tools/pruefe_linux_paket.py start --tar DSA1_Schicksalsklinge_Linux_x86_64.tar.gz --spiel KOPIE_DES_SPIELORDNERS --aus /tmp/p1 --ohne-desktop
python3 Nativ/tools/pruefe_linux_paket.py ldd   --tar DSA1_Schicksalsklinge_Linux_x86_64.tar.gz --aus /tmp/p2
python3 Nativ/tools/pruefe_linux_paket.py rechte --tar DSA1_Schicksalsklinge_Linux_x86_64.tar.gz --orig-exe SCHICKM.EXE --aus /tmp/p3
```

Die Prüfungen laufen in einer bubblewrap-Sandbox (`bwrap`): `/tmp`, `/home`, `/mnt` leer, Umgebung geleert, Paket frisch entpackt, Spielordner schreibgeschützt. `--ohne-desktop` blendet zusätzlich alle Desktop-Bibliotheken des Systems aus (SDL2, X11, Wayland, PulseAudio, ALSA …), übrig bleibt ein Grundsystem. `start` startet jede Fassung über das Startskript und direkt mit einem kurzen Replay, `replays` spielt Replays aus `tests/`, `rechte` prüft die Programme gegen jedes 64-Byte-Fenster der Original-`SCHICKM.EXE` (Soll: 0).

## Bytegleichheit

Zwei frische Bauten mit derselben Toolchain sind bytegleich. Mit dem GCC und SDL2 der eigenen Distribution entsteht ein Programm mit anderen Bytes, aber gleichem Verhalten.
