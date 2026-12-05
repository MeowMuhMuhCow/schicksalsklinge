# Probenlog – sehen, was das Spiel würfelt

Zusatzfunktion der Bugfix-Fassung (WICHTIG und ALLES), ab Version 1.3. Jede Probe, die das Spiel würfelt, erscheint
live in einem zweiten Fenster und wird in einer Datei mitgeschrieben. Das gilt auch für die versteckten Proben,
die man sonst nie sieht, etwa Gefahrensinn oder Sinnesschärfe an Fallen.

```
17. Praios 15 Hal, 08:17 | TALIMEE zaubert Visibili (Zauberfertigkeit 3) → Probe auf KL/KL/GE (13/13/13), gesamt erleichtert um 3: 12, 10, 9 → gelungen, 11 Punkte übrig
```

## So geht's

| | Windows | Linux |
|---|---|---|
| Spielen mit Probenlog | `BLADEM_FIX_WICHTIG_MIT_PROBENLOG_STARTEN.bat` (bzw. `…_ALLES_…`) doppelklicken. Neben dem Spiel geht ein Fenster auf, in dem jede Probe erscheint | `bash Linux/starten.sh wichtig log` (bzw. `alles log`). Die Proben erscheinen im Terminal |
| Ohne Probenlog | wie bisher `BLADEM_FIX_WICHTIG_STARTEN.bat` | `bash Linux/starten.sh wichtig` |
| Hinterher ansehen | `Probenlog_Schicksalsklinge.html` im Browser öffnen und die Datei `PROBEN.CSV` hineinziehen: alle Proben als Tabelle, dazu Erfolgsquote je Held, Talent und Zauber. In Chrome/Edge kann die Seite auch live mitlesen | ebenso |

Die Datei liegt im Spielstand-Ordner der Fassung (`Build\Testspielstaende_Fix_Wichtig\PROBEN.CSV`, unter Linux
`Build/Linux_C_Fix_Wichtig/PROBEN.CSV`). Beim nächsten Start wandert sie nach `Build\Probenlogs`, mit Datum im Namen.

## Was drinsteht

| Probe | Angezeigt |
|---|---|
| Eigenschaftsprobe (MU, KL, KK …) | Eigenschaft, Wert, Zuschlag, der W20, Ergebnis |
| Talentprobe | Talent, Talentwert, Zuschlag, die drei Eigenschaften mit Werten, **jeder der drei W20**, Ergebnis mit Restpunkten |
| Fernkampf (Schuss- und Wurfwaffen) | Zielwert, W20, Treffer oder daneben |
| Zauberprobe | Zauber, Zauberfertigkeit, Zuschlag (mit Magieresistenz des Ziels), drei W20, Ergebnis |
| Gegnerzauber (ab 1.5i) | Gegnername, Zauber, Ziel, die drei Eigenschaften mit Werten, Zuschlag (Magieresistenz), drei W20, Ergebnis und Wirkung (Schaden, wie viel Feuerbann und Gardianum abfangen, verbleibender Schild, Statuswirkung) |
| Kampf | jede Attacke und Parade, von Helden und Gegnern, mit W20 und AT- bzw. PA-Wert; ab 1.5q auch der freie Gegenschlag nach einem Patzer des Angreifers |
| Schaden (ab 1.5o) | jeder Nah- und Fernkampftreffer von Helden und Gegnern: Waffe bzw. Gegner, Würfelformel, Wurf, KK-Zuschlag oder Entfernungszuschlag und Fernkampfprobe, Zuschläge (Gift, Saft Kraft Monstermacht, Ecliptifactus, Waffe gegen bestimmte Gegner), Rüstung, Schaden am Ziel – z. B. „ALRIKE mit Schwert 1W6+4: Wurf 3 +2 KK → 9 TP, RS 2 → 7 SP auf Ork“ |
| Sonderfälle (ab 1.5o) | Tür einschlagen (welche Helden mit welcher KK zählen, Summe, nötig), Erdrutsch Ottarje–Orvil (Sturzschaden), Krakenmolch auf See (jede GE-Probe, Würgegriff, über Bord, jeder Angriff der Helden mit W20 gegen AT, Abschluss) |
| Stufenanstieg (ab 1.5) | jeder Steigerungswurf für Talente und Zauber (alter Wert, Wurf, gelungen oder nicht), die gesteigerte positive Eigenschaft, die drei W20 beim Senken der negativen Eigenschaft, der LE-Wurf (bei Zauberkundigen die Punkte für LE und AE) und beim Magier der AE-Tausch. Im Anfängermodus, wo das Spiel selbst steigert, sieht man so erstmals, was passiert |
| Ereignisse (ab 1.5d) | die gewürfelte Gegnerzahl bei Kämpfen mit zufälliger Gegnerzahl (z. B. WILD8), der Überfallwurf im Nachtlager und beim Lagern im Dungeon (mit Schwelle, Wache, Travias Segen und in welcher Wache der Überfall kommt), auf Reisen für jeden Tag der Wurf auf Zufallsbegegnung und auf Kampf sowie die Art der Zufallsbegegnung (Landschaftstyp, W100 für die Begegnung, welche Begegnung es wurde und bei Kämpfen der W100, ob der Kampf stattfindet, ab 1.5j) und bei Stürzen in Fallgruben oder durch Falltüren je gestürztem Held eine Zeile mit dem Wurf (im Dunkeln ohne Wurf für die ganze Gruppe), der Zahl der Gestürzten und dem Schaden (ab 1.5j) |
| Krankheiten (ab 1.5q) | täglicher Verlauf jeder Krankheit: Schaden, Ansteckung der Gefährten (W100 gegen Schwelle), Verschlimmerung von Dumpfschädel zu Blauer Keuche, gewürfelte Dauer, Wurf auf das Ende, Todeswurf beim Schlachtfeldfieber, dauerhafter Schaden (Frost, Blaue Keuche) und Genesung (Filter „Ereignisse“) |
| Göttergunst (ab 1.5q) | jede Änderung der Göttergunst: Gott, alter Wert, Änderung, neuer Wert und Anlass, z. B. Tempelspende, Wunder, Hetmann, Leichen, Statuen, Altar, Opferschrein, Orkstatue (Filter „Ereignisse“) |

Steigerungswurf: Das Spiel würfelt hier nicht 2W6 bzw. 3W6, sondern eine gleichverteilte Zahl von 2 bis 12 (Talentwert unter 11)
bzw. 3 bis 18 (ab 11). Gelungen ist die Steigerung, wenn der Wurf über dem bisherigen Wert liegt.

Gut zu wissen: Die Schicksalsklinge würfelt Talent- und Zauberproben nicht nach der Tischregel (jeder Wurf gegen seine
Eigenschaft). Sie zählt die drei W20 samt Zuschlag zusammen und vergleicht die Summe mit der Summe der drei
Eigenschaften. Das Log zeigt genau das.

## Technik

Das Spiel schreibt nur, wenn `PROBEN.CSV` schon da ist. Die Startdatei legt sie an, ohne Datei läuft alles wie
bisher. In der Datei stehen nur Zahlen und der Heldenname, eine Zeile pro Probe. Daraus machen das Fenster
(`probenlog_fenster.ps1`, unter Linux `probenlog.py`) und die HTML-Seite den Klartext. Die Proben laufen dabei exakt
gleich ab, mit gleich vielen Würfen in derselben Reihenfolge. Das Spielstandformat ist unverändert, und die
Standard-EXE bleibt bytegleich mit dem Original.

Zeilenformat: `Art;Tag;Monat;Jahr;Minute des Tages;Name;Werte…` mit Art 1 Eigenschaftsprobe
(Eigenschaft, Wert, Zuschlag, W20, Ergebnis), 3 Dreifachprobe (3 Eigenschaften, 3 Werte, Zuschlag, 3 W20, Ergebnis),
4 Talent (Talent, Talentwert bzw. Zielwert, Zuschlag, Fernkampf ja/nein, W20, Ergebnis), 5 Zauber (Zauber, ZfW,
Zuschlag), 6 Attacke und 7 Parade (Wert, W20, Gegnertyp, Richtung), 8 Stufenanstieg (Typ, Nr., alter Wert, Wurf, Ergebnis; Typ 1
Talent, 2 Zauber, 3 positive Eigenschaft +1, 4 negative Eigenschaft senken mit drei W20, 5 LE-Wurf, 6 AE-Tausch), 9 Ereignis: Typ 1 Gegnerzahl (Kampf, gewürfelte Obergrenze, Gegner in der
Kampfliste, davon im Kampf), 2 Nachtlager (W100, Schwelle, Travias Segen, Wache des Überfalls oder −1), 3 Lager im
Dungeon (W100, Schwelle, Stunden, Wache oder −1), 4 Reisebegegnung und 5 Reisekampf (W100, Schwelle, ja/nein), 6–8 Seereise (Totenschiff, Krakenmolch, Piratenangriff), 9 Krankheitsprobe (mit Heldennamen: Krankheit, W100, Schwelle, angesteckt), 10 Gardianum-Schutzschirm (mit Heldennamen: eingesetzte AE, Zuwachs, Gesamtschild), 11 Sturz in Grube/Falltür (mit Heldennamen: Wurf auf W Gruppengröße bzw. 0 im Dunkeln, Gruppengröße, Anzahl Gestürzter, Schaden, höchster Schaden), 12 Art der Zufallsbegegnung auf Landreisen (Landschaftstyp, W100, Begegnungs-ID 0–13 oder −1, Kampf-W100, Kampf entfällt), 13 Treffen mit Olvir oder Treborn Kolberg auf Reisen (W100, Schwelle 2, Treffen ja/nein; gewürfelt erst ab dem 4. Monat der Queste), 14 Regeneration im Schlaf (mit Heldennamen: Lagerqualität, W6 LE, W6 AE, Ergebnis LE, Ergebnis AE; vor dem Tausch bei Magiebegabten und der Verdopplung durch Ruhe Körper) und 15 Wundfieber nach misslungener Wundheilung (mit Heldennamen: W20, Zustand vorher −1 krank, 0 gesund, 1 Genesung, neu begonnen ja/nein) und 16 Schaden durch einen Zauber (Name: der zaubernde Held bzw. bei einem Gegnerzauber der getroffene Held; Zauber, Zaubernder 0 Held / 1 Gegner, Gegnertyp des Zaubernden, Zielart 1 Held / 2 Gegner, Ziel (Heldenplatz bzw. Gegnertyp), Schaden, abgefangen durch Feuerbann, abgefangen durch Gardianum, Schaden am Ziel; in der HTML-Seite unter „Kampf“), 17 Schaden eines Helden-Treffers (Name: der Held; Waffe, Art 0 Nahkampf/1 Fernkampf/2 ohne Waffe, Anzahl W6, Konstante, Wurf, KK- bzw. Entfernungszuschlag, Fernkampfprobe, Zuschlag gegen die Gegnerart, Saft Kraft Monstermacht, Gift/Elixier, Ecliptifactus, RS, Sonderfall 1 versteinert/2 nur magisch verwundbar/3 auf LE+1 begrenzt/4 Kukris, Zielart, Ziel, Schaden), 18 Schaden eines Gegner-Treffers (Name: der getroffene Held; Gegnertyp, Art 0 Nahkampf/1 Schuss/2 Wurf, Formel 1/2, Würfel, Seiten, Konstante, Wurf, nach 80 % (Fernkampf gegen Helden), RS, Sonderabzug, Sonderfall 1 versteinert/2 magisch/3 Totenkopfgürtel, Saft Kraft, Waffe zerbrochen, Zielart, Ziel, Schaden), 19 Tür einschlagen (Platz und KK des ersten und zweiten gezählten Helden, Summe, nötig, Ergebnis), 20 Erdrutsch Ottarje–Orvil (Art 1 schwerer Sturz/2 Rutschen/3 Umweg, Seil und Strickleiter: 0 nein, 1 ja, ab 11: 10 + Trägerplatz, Würfelseiten, Wurf, Zuschlag, Schaden, Kletterprobe) 21 Krakenmolch (Runde, GE-Probe, Zweig 1 Würgegriff/2 über Bord/3 Angriff/4 Abschluss, W6-Schaden, Schwimmen-Probe, zweiter W6, AT, W20, Treffer, Treffer bisher, über Bord), 22 Krankheitsverlauf (ab 1.5q, mit Heldennamen: Krankheit, Ereignis 1 Schaden/2 Verschlimmerung/3 Dauer/4 Wurf auf das Ende/5 Todeswurf/6 dauerhafter Schaden durch Frost/7 überstanden/8 Dauerschaden am Ende der Blauen Keuche/9 Verlust durch Paralyse, dann drei Werte je nach Ereignis) und 23 Göttergunst (ab 1.5q: Gott 0–14, Anlass 1–13, alter und neuer Wert je als zwei 16-Bit-Zahlen) sowie 10 Gegnerzauber. Art 6 mit Richtung 3 bzw. 4 (ab 1.5q) ist der freie Gegenschlag des angegriffenen Helden bzw. Gegners nach einem Patzer des Angreifers.
