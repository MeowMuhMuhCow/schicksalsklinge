# probenlog_fenster.ps1 - zeigt das Probenlog der Bugfix-Fassung live als Klartext (Konsolenfenster neben dem Spiel).
# Aufruf ueber die *_MIT_PROBENLOG.bat. Das Spiel schreibt nur Zahlen nach PROBEN.CSV, dieses Fenster liest mit.
# Laeuft mit Windows PowerShell 5.1 und PowerShell 7.
param([Parameter(Mandatory=$true)][string]$Datei, [string]$Spiel = 'Schicksalsklinge')
$ErrorActionPreference = 'Stop'
try { $Host.UI.RawUI.WindowTitle = "Probenlog $Spiel" } catch {}
$EIG = @('MU', 'KL', 'CH', 'FF', 'GE', 'IN', 'KK', 'AG', 'HA', 'RA', 'GG', 'TA', 'NG', 'JZ')
$TALENT = @('Waffenlos', 'Hiebwaffen', 'Stichwaffen', 'Schwerter', 'Äxte', 'Speere', 'Zweihänder', 'Schusswaffen', 'Wurfwaffen', 'Akrobatik', 'Klettern', 'Körperbeherrschung', 'Reiten', 'Schleichen', 'Schwimmen', 'Selbstbeherrschung', 'Tanzen', 'Verstecken', 'Zechen', 'Bekehren', 'Betören', 'Feilschen', 'Gassenwissen', 'Lügen', 'Menschenkenntnis', 'Schätzen', 'Fährtensuchen', 'Fesseln', 'Orientierung', 'Pflanzenkunde', 'Tierkunde', 'Wildnisleben', 'Alchimie', 'Alte Sprachen', 'Geographie', 'Geschichte', 'Götter/Kulte', 'Kriegskunst', 'Lesen', 'Magiekunde', 'Sprachen', 'Abrichten', 'Fahrzeuge', 'Falschspiel', 'Heilen Gift', 'Heilen Krankheiten', 'Heilen Wunden', 'Musizieren', 'Schlösser', 'Taschendiebstahl', 'Gefahrensinn', 'Sinnesschärfe')
$ZAUBER = @('-', 'Beherrschung brechen', 'Destructibo', 'Gardianum', 'Illusionen zerstören', 'Verwandlung beenden', 'Band und Fessel', 'Bannbaladin', 'Böser Blick', 'Große Gier', 'Große Verwirrung', 'Herr der Tiere', 'Horriphobus', 'Magischer Raub', 'Respondami', 'Sanftmut', 'Somnigravis', 'Zwingtanz', 'Furor Blut', 'Geister bannen', 'Geister rufen', 'Heptagon', 'Krähenruf', 'Skelettarius', 'Elementare', 'Nihilatio', 'Solidirid', 'Axxeleratus', 'Foramen', 'Motoricus', 'Spurlos', 'Transversalis', 'Über Eis', 'Balsam', 'Hexenspeichel', 'Klarum Purum', 'Ruhe Körper', 'Tiere heilen', 'Adleraug', 'Analüs', 'Eigenschaften', 'Exposami', 'Odem Arcanum', 'Penetrizzel', 'Sensibar', 'Chamaelioni', 'Duplicatus', 'Harmlos', 'Hexenknoten', 'Blitz', 'Ecliptifactus', 'Eisenrost', 'Fulminictus', 'Ignifaxius', 'Plumbumbarum', 'Radau', 'Saft, Kraft, Monstermacht', 'Scharfes Auge', 'Hexenblick', 'Nekropathia', 'Adler, Wolf', 'Arcano', 'Armatrutz', 'CH steigern', 'Feuerbann', 'FF steigern', 'GE steigern', 'IN steigern', 'KK steigern', 'KL steigern', 'MU steigern', 'Mutabili', 'Paralü', 'Salander', 'See und Fluss', 'Visibili', 'Abvenenum', 'Aeolitus', 'Brenne', 'Claudibus', 'Dunkelheit', 'Erstarre', 'Flim Flam', 'Schmelze', 'Silentium', 'Sturmgebrüll')
$GZAUBER = @('-', 'Verwandlung beenden', 'Bannbaladin', 'Böser Blick', 'Horriphobus', 'Axxeleratus', 'Balsam', 'Blitz', 'Eisenrost', 'Fulminictus', 'Ignifaxius', 'Plumbumbarum', 'Saft, Kraft, Monstermacht', 'Armatrutz', 'Paralü')
$GEGNER = @('', 'Oger', 'Ork', 'Goblin', 'Heshthot', 'Säbelzahntiger', 'Skelett', 'Waldschrat', 'Mumie', 'Harpyie', 'Waldspinne', 'Großer Schröter', 'Pirat', 'Steuermann', 'Kapitän', 'Streuner', 'Zombie', 'Heshthot', 'Druide', 'Druide', 'Thorwaler', 'Thorwaler', 'Thorwaler', 'Thorwaler', 'Goblin', 'Goblin', 'Ork', 'Ork', 'Pirat', 'Pirat', 'Streuner', 'Streuner', 'Streuner', 'Skelett', 'Folterknecht', 'Grimwolf', 'Grimwolf', 'Höhlenspinne', 'Höhlenspinne', 'Höhlenspinne', 'Krieger', 'Stadtgardist', 'Stadtgardist', 'Stadtgardist', 'Kriegsveteran', 'Mumie', 'Magier', 'Magier', 'Zauberer', 'Zauberer', 'Zwerg', 'Lindwurm', 'Höhlendrache', 'Kultist', 'Kultist', 'Kultist', 'Kultist', 'Priester', 'Priester', 'Hohepriester', 'Estorik', 'Piratenboss', 'Pirat', 'Magier', 'Zwergenveteran', 'Räuber', 'Räuber', 'Räuber', 'Räuber', 'Räuber', 'Gorah', 'Steppenhund', 'Orkchampion', 'Pirat', 'Stadtgardist', 'Waldlöwe', 'Spinnendämon', 'Heshthot')
$MONAT = @('', 'Praios', 'Rondra', 'Efferd', 'Travia', 'Boron', 'Hesinde', 'Firun', 'Tsa', 'Phex', 'Peraine', 'Ingerimm', 'Rahja', 'Namenlose Tage')
$KRANKHEIT = @('keine', 'Wundfieber', 'Dumpfschädel', 'Blaue Keuche', 'Paralyse', 'Schlachtenfieber', 'Frostschäden', 'Tollwut')
$BEGEGNUNG = @('Kampf WILD1 (2 bis 7 Goblins)', 'Kampf WILD2 (1 bis 3 Oger)', 'Karenjagd', 'Kampf WILD3 (1 bis 2 Säbelzahntiger)', 'Kvillotter', 'Kampf WILD4 (2 bis 7 Grimwölfe)', 'Kampf WILD4 (4 bis 6 Grimwölfe)', 'Kampf WILD5 (2 bis 3 Steppenhunde)', 'Nashornjagd', 'Wildschweinjagd', 'Kampf WILD6 (1 bis 3 Waldspinnen)', 'Bisonjagd', 'Kampf WILD7 (1 bis 3 Harpyien)', 'Höhlenbär')
$KAMPF = @('ZUFALL1_LAND', 'LAND_FIGHT1_1', 'ZUFALL2_LAND', 'ZUFALL3_LAND', 'ZUFALL4_LAND', 'SHIP3', 'SHIP4', 'SHIP5', 'SHIP6', 'SHIP8', 'SHIP9', 'SHIP12', 'SHIP14', 'SHIP15', 'SHIP17', 'SHIP18', 'SHIP19', 'SHIP21', 'SHIP22', 'SHIP23A', 'SHIP23B', 'SHIP24', 'SHIP10', 'F061_2', 'F061_3', 'F061_4B', 'F061_4A', 'F061_5', 'F061_6A', 'F108_1', 'F108_2', 'F108_3A', 'F108_3B', 'F108_3C', 'F108_4', 'F108_6', 'F108_9', 'F108_7', 'F051_05_4', 'F051_05_3', 'F051_05_2', 'F051_05_1', 'F051_07', 'F051_09', 'F051_13', 'F108_15', 'F051_15', 'F051_16', 'F051_16_1', 'F051_03', 'F051_04', 'F051_17', 'F051_18', 'F051_19', 'F051_20_2', 'F051_18_3', 'F046_01', 'F046_04', 'F046_06', 'F046_07', 'F046_10', 'F046_12', 'F046_13', 'F046_15', 'F046_16', 'F046_18', 'F046_22', 'F046_24', 'F046_25', 'F046_26', 'F046_26_5', 'F046_27', 'F046_28', 'F046_31', 'F076_04', 'F076_06', 'F076_07', 'F076_10', 'F076_11', 'F076_13', 'F094_02', 'F094_05', 'F094_10', 'F094_13', 'F094_17', 'F094_19', 'F094_22', 'F100_01', 'F100_03', 'F100_05', 'F100_12', 'F100_13', 'F126_03', 'F126_07', 'F126_08', 'F126_09', 'F126_11', 'F126_12', 'F126_13', 'F126_17', 'F126_18', 'F126_20', 'F126_22', 'F126_23', 'F126_25', 'F126_27', 'F126_28', 'F129_05', 'F129_08', 'F129_09', 'F129_18', 'F129_21', 'F129_23', 'F129_24', 'F129_25', 'F129_27', 'F129_28', 'F129_29', 'F129_30', 'F131_01A', 'F131_01B', 'F131_04', 'F131_05', 'F131_06', 'F131_07', 'F131_08', 'F131_10', 'F131_11_1', 'F131_14A', 'F131_14B', 'F131_16', 'DFIN12', 'DFIN16', 'DFIN18A', 'DFIN18B', 'DFIN26', 'DFIN27A', 'DFIN27B', 'DFIN28', 'DFIN30', 'DPRE10_1', 'DOBE07', 'DOBE09', 'DOBE11', 'DOBE20', 'DOBE19', 'DOBE22', 'DTHO03', 'DTHO05', 'DTHO06', 'DTHO09', 'DTHO10', 'DTHO13', 'DTHO15', 'DTHO16', 'DTHO18', 'DTHO19', 'DTHO20', 'DTHO20_1', 'DTHO21A', 'DTHO21B', 'DTHO23', 'DTHO25', 'DTHO27', 'DTHO43', 'DTHO48_1', 'DTHO49', 'DTHO50', 'DTHO53', 'DTHO55', 'DTHO56', 'DTHO57', 'DTHO57_1', 'DTHO58', 'DTHO59', 'DTHO60', 'DTHO61', 'F031', 'F035', 'F046', 'F064', 'F066', 'F074', 'F075_A', 'F075_B', 'F075_C', 'F077', 'F080', 'F084', 'F099', 'F101', 'F122', 'F144', 'DASP1A', 'DASP1B', 'DASP2', 'DASP3', 'DASP4', 'DASP5', 'DASP6A', 'DASP6B', 'DASP7', 'DASP8', 'DASP9', 'DASP10', 'DASP11', 'DASP12A', 'DASP12B', 'DASP13', 'DASP14', 'DASP16', 'DASP17', 'DASP18', 'THOR8', 'CITYFIGHT1', 'CITYFIGHT2', 'CITYFIGHT3', 'CAMPFIGHT1', 'CAMPFIGHT2', 'CAMPFIGHT3', 'SHIP10_1', 'F061_6B', 'F051_16A', 'F051_16B', 'F051_14A', 'F051_14B', 'F051_117', 'F129_124', 'F131_08A', 'F131_08B', 'F031_14A', 'DTH021A', 'CAMPFIGHT4', 'SHIP10_2', 'F051_02', 'F051_5', 'PHEX3', 'PHEX22', 'PHEX23', 'PHEX24', 'F131_01', 'F129_08A', 'DTHO14', 'WILD1', 'WILD2', 'WILD3', 'WILD4', 'WILD5', 'WILD6', 'WILD7', 'WILD8', 'S001', 'F051_14C', 'F129_17', 'DCAMPFIGHT1', 'DCAMPFIGHT2', 'DCAMPFIGHT3', 'DCAMPFIGHT4')
function Nm($liste, [int]$i) { if ($i -ge 0 -and $i -lt $liste.Count) { $liste[$i] } else { "Nr. $i" } }
function Gegner([int]$i) { if ($i -gt 0 -and $i -lt $GEGNER.Count) { $GEGNER[$i] } else { "Gegner Nr. $i" } }
function Zuschlag([int]$z) { if ($z -gt 0) { " erschwert um $z" } elseif ($z -lt 0) { " erleichtert um $(-$z)" } else { '' } }
function Erg3([int]$r) { if ($r -eq -99) { 'PATZER (zweimal 20)' } elseif ($r -gt 0) { "gelungen, $($r - 1) Punkte übrig" } else { "misslungen, $(1 - $r) Punkte zu wenig" } }
$WAFFE = @{1 = 'Schwert'; 2 = 'Knüppel'; 3 = 'Säbel'; 4 = 'Messer'; 5 = 'Speer'; 6 = 'Kurzschwert'; 8 = 'Kriegsbeil'; 9 = 'Kurzbogen'; 11 = 'Streitaxt'; 12 = 'Armbrust'; 14 = 'Dolch'; 16 = 'Wurfbeil'; 17 = 'Wurfstern'; 18 = 'Zweihänder'; 19 = 'Langbogen'; 20 = 'Morgenstern'; 21 = 'Vulkanglasdolch'; 33 = 'Wurfaxt'; 44 = 'Pike'; 66 = 'Streitkolben'; 67 = 'Degen'; 68 = 'Florett'; 69 = 'Kampfstab'; 71 = 'Peitsche'; 98 = 'Wurfmesser'; 99 = 'Sichel'; 100 = 'Sense'; 101 = 'Kriegshammer'; 102 = 'Dreizack'; 103 = 'Hellebarde'; 104 = 'Dreschflegel'; 105 = 'Zweililien'; 106 = 'Ochsenherde'; 107 = 'Basiliskenzunge'; 108 = 'Ogerfänger'; 109 = 'Mengbilar'; 110 = 'Schwerer Dolch'; 111 = 'Rondrakamm'; 112 = 'Entermesser'; 113 = 'Bastardschwert'; 114 = 'Tuzakmesser'; 115 = 'Rabenschnabel'; 116 = 'Brabakbengel'; 117 = 'Rapier'; 118 = 'Khunchomer'; 119 = 'Doppelkhunchomer'; 120 = 'Schleuder'; 133 = 'Zauberstab'; 134 = 'Skraja'; 135 = 'Kriegsbeil'; 136 = 'Orknase'; 137 = 'Schneidzahn'; 138 = 'Robbentöter'; 139 = 'Wolfsmesser'; 140 = 'Hexenbesen'; 158 = 'Bastardschwert (magisch)'; 159 = 'Orknase (magisch)'; 160 = 'Kurzschwert (magisch)'; 161 = 'Sichel (magisch)'; 172 = 'Säbel (magisch)'; 178 = 'Zweihänder (magisch)'; 181 = 'Grimring'; 193 = 'Kukrisdolch'; 199 = 'Schwert (magisch)'; 200 = 'Kukris-Mengbilar'; 214 = 'Silberstreitkolben'; 216 = 'Speer (magisch)'; 218 = 'Wurfdolch (magisch)'}
function Waffe([int]$i) { if ($i -le 0) { 'bloßer Hand' } elseif ($WAFFE.ContainsKey($i)) { $WAFFE[$i] } else { "Gegenstand Nr. $i" } }
function Vz([int]$c) { if ($c -ge 0) { "+$c" } else { "$c" } }
function Formel([int]$n, [int]$s, [int]$c) { if ($c -ne 0) { "${n}W$s$(Vz $c)" } else { "${n}W$s" } }
function Erg1([int]$r) { if ($r -eq -99) { 'Patzer' } elseif ($r -gt 0) { 'gelungen' } else { 'misslungen' } }
function Neu17bis21([string]$name, $w) {
    $typ = $w[0]
    if ($typ -eq 17 -and $w.Count -ge 17) {
        $wf = $w[1]; $art = $w[2]; $n = $w[3]; $c = $w[4]; $wurf = $w[5]; $z1 = $w[6]; $probe = $w[7]; $gegen = $w[8]; $saft = $w[9]; $gift = $w[10]; $ecl = $w[11]; $rs = $w[12]; $sonder = $w[13]; $zart = $w[14]; $ziel = $w[15]; $sp = $w[16]
        $zt = if ($zart -eq 1) { "Held Nr. $ziel" } else { Gegner $ziel }
        if ($art -eq 2) { $t = "$name mit bloßer Hand 1W6: Wurf $wurf" } else { $t = "$name mit $(Waffe $wf) $(Formel $n 6 $c): Wurf $wurf" }
        if ($art -eq 0 -and $z1 -ne 0) { $t += " +$z1 KK" }
        if ($art -eq 1) { if ($probe -gt 0) { $t += ', Fernkampfprobe gelungen'; if ($z1 -ne 0) { $t += " ($(Vz $z1) Entfernung)" } } else { $t += ', Fernkampfprobe misslungen' } }
        $tp = if ($art -eq 1 -and $probe -le 0) { 0 } else { $wurf + $c + $z1 }
        if ($sonder -eq 4) { $t += ', Kukris' } else { if ($gegen -ne 0) { $t += " +$gegen gegen diese Gegnerart" }; $tp += $gegen }
        if ($saft -ne 0) { $t += " +$saft Saft, Kraft, Monstermacht" }
        if ($gift -ne 0) { $t += " +$gift Gift/Elixier auf der Waffe" }
        $tp += $saft + $gift
        if ($ecl) { $t += ' ×2 Ecliptifactus'; $tp *= 2 }
        if ($sonder -ne 4) { $t += " → $tp TP, RS $rs" } else { $t += ' → tödlich' }
        if ($sp -gt 0) { $t += " → $sp SP auf $zt" } else { $t += " → kein Schaden an $zt" }
        if ($sonder -eq 1) { $t += ' (Ziel versteinert)' } elseif ($sonder -eq 2) { $t += ' (nur mit magischer Waffe verwundbar)' } elseif ($sonder -eq 3) { $t += ' (auf LE + 1 begrenzt: tödlicher Treffer)' }
        $farbe = if ($zart -eq 1) { 'Red' } elseif ($sp -gt 0) { 'Green' } else { 'Gray' }
        return @($t, $farbe)
    }
    if ($typ -eq 18 -and $w.Count -ge 17) {
        $mon = $w[1]; $art = $w[2]; $fnr = $w[3]; $n = $w[4]; $s = $w[5]; $c = $w[6]; $wurf = $w[7]; $n80 = $w[8]; $rs = $w[9]; $abzug = $w[10]; $sonder = $w[11]; $saft = $w[12]; $gebr = $w[13]; $zart = $w[14]; $ziel = $w[15]; $sp = $w[16]
        $zt = if ($zart -eq 1) { if ($name) { $name } else { 'einen Helden' } } else { Gegner $ziel }
        $wie = if ($art -eq 1) { 'Schuss' } elseif ($art -eq 2) { 'Wurf' } else { 'Nahkampf' }
        $t = "$(Gegner $mon) ($wie) trifft ${zt}: $(Formel $n $s $c)"
        if ($fnr -eq 2) { $t += ' (2. Formel)' }
        $t += ": Wurf $wurf → $($wurf + $c) TP"
        if ($n80 -ge 0) { $t += ", Fernkampf 80 % → $n80" }
        $t += ", RS $rs"
        if ($abzug -ne 0) { $t += ", verfluchtes Kettenhemd $abzug" }
        if ($saft -ne 0) { $t += ", +$saft Saft, Kraft, Monstermacht" }
        if ($gebr) { $t += ', Waffe zerbrochen: halbiert' }
        if ($sp -gt 0) { $t += " → $sp SP" } else { $t += ' → kein Schaden' }
        if ($sonder -eq 1) { $t += ' (Ziel versteinert)' } elseif ($sonder -eq 2) { $t += ' (nur mit magischer Waffe verwundbar)' } elseif ($sonder -eq 3) { $t += ' (Totenkopfgürtel)' }
        $farbe = if ($zart -eq 1 -and $sp -gt 0) { 'Red' } else { 'Gray' }
        return @($t, $farbe)
    }
    if ($typ -eq 19 -and $w.Count -ge 8) {
        $t = "${name}: Tür einschlagen – KK Platz $($w[1]) ($($w[2]))"
        if ($w[3]) { $t += " + Platz $($w[3]) ($($w[4]))" } else { $t += ' (kein zweiter Held gezählt)' }
        $t += " = $($w[5]), nötig $($w[6]) → $(if ($w[7]) { 'Tür bricht auf' } else { 'Tür hält' }) (die ersten beiden Helden verlieren je 1 LE)"
        return @($t, $(if ($w[7]) { 'Green' } else { 'Red' }))
    }
    if ($typ -eq 20 -and $w.Count -ge 9) {
        $s2 = if ($w[2] -ge 11) { "ja (Platz $($w[2] - 10))" } elseif ($w[2]) { 'ja' } else { 'nein' }
        $s3 = if ($w[3] -ge 11) { "ja (Platz $($w[3] - 10))" } elseif ($w[3]) { 'ja' } else { 'nein' }
        $mit = " (Seil $s2, Strickleiter $s3)"
        if ($w[1] -eq 1) { $t = "${name}: Erdrutsch, Kletterprobe misslungen ($($w[8])) → schwerer Sturz: W$($w[4]) = $($w[5]) + $($w[6]) → $($w[7]) LE$mit" }
        elseif ($w[1] -eq 2) { $t = "${name}: Erdrutsch, Kletterprobe misslungen ($($w[8])) → rutscht ab: W$($w[4]) = $($w[5]) → $($w[7]) LE$mit" }
        else { $t = "${name}: Erdrutsch umgehen misslungen: W$($w[4]) = $($w[5]) → $($w[7]) LE" }
        return @($t, 'Red')
    }
    if ($typ -eq 21 -and $w.Count -ge 12) {
        if ($w[3] -eq 4) { return @("Krakenmolch flieht nach $($w[1]) Runden ($($w[10]) Treffer), jeder Held der Gruppe verliert $($w[4]) LE (+5 AP)", 'Yellow') }
        $t = "Krakenmolch, Runde $($w[1]): ${name}: GE-Probe $(Erg1 $w[2]) ($($w[2]))"
        if ($w[3] -eq 1) { return @("$t → Würgegriff, W6 = $($w[4]) LE (+5 AP)", 'Red') }
        if ($w[3] -eq 2) {
            $t += " → über Bord gerissen, W6 = $($w[4]) LE (+20 AP), Schwimmen $(Erg1 $w[5]) ($($w[5]))"
            if ($w[11]) { $t += " → W6 = $($w[6]) LE, bleibt im Wasser" } else { $t += ' → zurück an Bord' }
            return @($t, 'Red')
        }
        $t += " → greift an: W20 = $($w[8]) gegen AT $($w[7]) → $(if ($w[9]) { 'TREFFER' } else { 'daneben' }) ($($w[10]) von 6)"
        return @($t, $(if ($w[9]) { 'Green' } else { 'Gray' }))
    }
    if ($typ -eq 22 -and $w.Count -ge 6) {
        $kr = Nm $KRANKHEIT $w[1]; $ev = $w[2]; $a = $w[3]; $b = $w[4]; $c = $w[5]
        $wer = if ($name) { "${name}: " } else { "" }
        if ($ev -eq 1) { $t = "$wer${kr}, Tag ${b}: Schaden → $a LE"; if ($c) { $t += ' (die Krankheit war heute schon beendet)' }; return @($t, 'Red') }
        if ($ev -eq 2) { return @("$wer${kr}: Verschlimmerung zu Blauer Keuche W100 = $a, bei höchstens $b → $(if ($c) { 'JA, jetzt Blaue Keuche' } else { 'nein' })", $(if ($c) { 'Red' } else { 'Green' })) }
        if ($ev -eq 3) { return @("$wer${kr}, Tag ${a}: Krankheitsdauer $b Tage → $(if ($c) { 'Genesung beginnt' } else { 'noch krank' })", $(if ($c) { 'Green' } else { 'Yellow' })) }
        if ($ev -eq 4) { return @("$wer${kr}: Wurf auf das Ende W100 = $a, bei höchstens $b → $(if ($c) { 'die Krankheit endet' } else { 'noch krank' })", $(if ($c) { 'Green' } else { 'Yellow' })) }
        if ($ev -eq 5) { return @("$wer${kr}: Todeswurf W100 = $a, bei höchstens $b → $(if ($c) { 'STIRBT' } else { 'überlebt' })", $(if ($c) { 'Red' } else { 'Green' })) }
        if ($ev -eq 6) { return @("$wer${kr}: Wurf auf dauerhaften Schaden W100 = $a, bei höchstens $b → $(if ($c) { 'GE −1 dauerhaft' } else { 'nein' })", $(if ($c) { 'Red' } else { 'Green' })) }
        if ($ev -eq 7) { return @("$wer${kr}: Genesung → ganz überstanden", 'Green') }
        if ($ev -eq 8) { return @("$wer$kr endet: KK −$c und LE-Maximum −$a dauerhaft → LE −$b", $(if ($b -eq 0) { 'Yellow' } else { 'Red' })) }
        if ($ev -eq 9) { return @("$wer${kr}: Verlust → GE −$a, KK −$b", 'Red') }
        return @("$wer${kr}: Ereignis $ev", 'Yellow')
    }
    if ($typ -eq 23 -and $w.Count -ge 7) {
        $GOTT = @('ungenutzter Eintrag 0', 'Praios', 'Rondra', 'Efferd', 'Travia', 'Boron', 'Hesinde', 'Firun', 'Tsa', 'Phex', 'Peraine', 'Ingerimm', 'Rahja', 'Swafnir', 'Ifirn')
        $ANL = @('', 'Leiche untersucht (−20) oder Borons Segen (+20)', 'Spende im Tempel', 'Wunder erbeten (−10 je Bitte)', 'Hetmann Tronde (Kartenteile)', 'Nacht bei der Liebesdienerin', 'Totenschiff: Amulett genommen', 'Goblinhöhle: Goblin bekämpft (−15) oder verschont (+15)', 'Kultstätte des Namenlosen: Statue zerschlagen', 'Kultstätte des Namenlosen: finsterer Altar', 'Alte Zwingfeste: Opferschrein des Phex geplündert', 'tote Abenteurerin begraben', 'Orkstatue zerschlagen', 'Orkstatue stehen gelassen')
        $alt = [long](($w[3] -band 0xFFFF) * 65536 + ($w[4] -band 0xFFFF)); if ($w[3] -band 0x8000) { $alt -= 4294967296 }
        $neu = [long](($w[5] -band 0xFFFF) * 65536 + ($w[6] -band 0xFFFF)); if ($w[5] -band 0x8000) { $neu -= 4294967296 }
        $d = $neu - $alt; $dt = if ($d -ge 0) { "+$d" } else { "$d" }
        return @("Göttergunst $(Nm $GOTT $w[1]) ($(Nm $ANL $w[2])): $alt $dt → $neu", $(if ($d -ge 0) { 'Green' } else { 'Red' }))
    }
    return @("Ereignis (Typ $typ)", 'Yellow')
}
$script:vor = $null
function Zeile([string]$roh) {
    $f = $roh.Trim().Split(';')
    if ($f.Count -lt 6) { return $null }
    $n = @(); foreach ($x in $f) { $n += 0 }
    try { for ($i = 0; $i -lt 5; $i++) { $n[$i] = [int]$f[$i] } } catch { return $null }
    $art = $n[0]; $name = $f[5]
    $w = @(); for ($i = 6; $i -lt $f.Count; $i++) { if ($f[$i] -ne '') { $w += [int]$f[$i] } }
    $min = $n[4]
    $zeit = ('{0,2}. {1} {2} Hal, {3:00}:{4:00}' -f $n[1], (Nm $MONAT $n[2]), $n[3], [math]::Floor($min / 60), ($min % 60))
    $t = $null; $farbe = 'Gray'
    if ($art -eq 1 -and $w.Count -ge 5) {
        $e = Nm $EIG $w[0]; $r = $w[4]
        $t = "${name}: $e-Probe$(Zuschlag $w[2]): W20 = $($w[3]) gegen $e $($w[1])"
        if ($r -eq -99) { $t += ' → PATZER (20)'; $farbe = 'Magenta' } elseif ($r -gt 0) { $t += " → gelungen ($($r - 1) übrig)"; $farbe = 'Green' } else { $t += ' → misslungen'; $farbe = 'Red' }
    } elseif ($art -eq 3 -and $w.Count -ge 11) {
        $eig = ((Nm $EIG $w[0]), (Nm $EIG $w[1]), (Nm $EIG $w[2])) -join '/'
        $eig += " ($($w[3])/$($w[4])/$($w[5]))"
        $wue = (@($w[7], $w[8], $w[9]) | Where-Object { $_ -ne 0 }) -join ', '
        $r = $w[10]
        if ($script:vor -and $script:vor[0] -eq $name) {
            $zs = Zuschlag $w[6]; if (-not $zs) { $zs = ' ohne Zuschlag' }
            $t = "$($script:vor[1]) → Probe auf $eig, gesamt${zs}: $wue → $(Erg3 $r)"
        } else { $t = "${name}: Probe auf $eig$(Zuschlag $w[6]): $wue → $(Erg3 $r)" }
        $script:vor = $null
        if ($r -eq -99) { $farbe = 'Magenta' } elseif ($r -gt 0) { $farbe = 'Green' } else { $farbe = 'Red' }
    } elseif ($art -eq 4 -and $w.Count -ge 6) {
        $ta = Nm $TALENT $w[0]
        if ($w[3] -ne 0) {
            $script:vor = $null; $r = $w[5]
            $t = "${name}: $ta$(Zuschlag $w[2]): W20 = $($w[4]) gegen Zielwert $($w[1])"
            if ($r -eq -1) { $t += ' → PATZER (20)'; $farbe = 'Magenta' } elseif ($r -eq 99) { $t += ' → Glückswurf (1)'; $farbe = 'Green' } elseif ($r -gt 0) { $t += " → getroffen ($($r - 1) übrig)"; $farbe = 'Green' } else { $t += ' → daneben'; $farbe = 'Red' }
        } else { $script:vor = @($name, "${name}: $ta (Talentwert $($w[1]))$(Zuschlag $w[2])"); return $null }
    } elseif ($art -eq 5 -and $w.Count -ge 3) {
        $script:vor = @($name, "$name zaubert $(Nm $ZAUBER $w[0]) (Zauberfertigkeit $($w[1]))$(Zuschlag $w[2])"); return $null
    } elseif (($art -eq 6 -or $art -eq 7) -and $w.Count -ge 4) {
        $script:vor = $null
        $wert = $w[0]; $wurf = $w[1]; $mon = $w[2]; $rtg = $w[3]
        $kurz = if ($art -eq 6) { 'AT' } else { 'PA' }
        $ok = ($wurf -le $wert -and $wurf -ne 20)
        if ($art -eq 6) { $erf = if ($ok) { 'trifft' } else { 'verfehlt' } } else { $erf = if ($ok) { 'pariert' } else { 'pariert nicht' } }
        if ($wurf -eq 20) { $erf += ' (20: Patzer möglich)' }
        if ($art -eq 6) {
            if ($rtg -eq 0) { $wer = if ($mon -lt 0) { "$name attackiert einen Helden" } else { "$name attackiert $(Gegner $mon)" }; $farbe = if ($ok) { 'Green' } else { 'Red' } }
            elseif ($rtg -eq 1) { $wer = "$(Gegner $mon) attackiert $name"; $farbe = if ($ok) { 'Red' } else { 'Green' } }
            elseif ($rtg -eq 3) { $wer = "$name schlägt nach dem Patzer des Angreifers zurück (Gegenschlag)"; $farbe = if ($ok) { 'Green' } else { 'Red' } }
            elseif ($rtg -eq 4) { $wer = "$(Gegner $mon) schlägt nach dem Patzer von $name zurück (Gegenschlag)"; $farbe = if ($ok) { 'Red' } else { 'Green' } }
            else { $wer = "$(Gegner $mon) attackiert einen anderen Gegner" }
        } else {
            if ($rtg -eq 0) { $wer = if ($mon -lt 0) { "$name pariert" } else { "$(Gegner $mon) pariert gegen $name" }; $farbe = if ($ok) { 'Red' } else { 'Green' } }
            elseif ($rtg -eq 1) { $wer = "$name pariert gegen $(Gegner $mon)"; $farbe = if ($ok) { 'Green' } else { 'Red' } }
            else { $wer = "Ein Gegner pariert gegen $(Gegner $mon)" }
        }
        $t = "${wer}: W20 = $wurf gegen $kurz $wert → $erf"
    } elseif ($art -eq 8 -and $w.Count -ge 5) {
        $script:vor = $null; $typ = $w[0]; $nr = $w[1]; $alt = $w[2]; $farbe = 'Cyan'
        if ($typ -eq 1 -or $typ -eq 2) {
            if ($typ -eq 1) { $was = "$(Nm $TALENT $nr) (TaW $alt)" } else { $was = "$(Nm $ZAUBER $nr) (ZfW $alt)" }
            $ber = if ($alt -ge 11) { '3–18' } else { '2–12' }
            $t = "${name}: Stufenanstieg, ${was}: Steigerungswurf $($w[3]) ($ber), muss über $alt liegen"
            if ($w[4]) { $t += " → gelungen, jetzt $($alt + 1)"; $farbe = 'Green' } else { $t += ' → misslungen'; $farbe = 'Red' }
        } elseif ($typ -eq 3) { $t = "${name}: Stufenanstieg, $(Nm $EIG $nr) +1 ($alt → $($alt + 1))" }
        elseif ($typ -eq 4 -and $w.Count -ge 7) {
            $e = Nm $EIG $nr
            $t = "${name}: Stufenanstieg, $e senken ($e $alt): W20 = $($w[3]), $($w[4]), $($w[5]), einer muss höchstens $alt sein"
            if ($w[6]) { $t += " → gelungen, jetzt $($alt - 1)"; $farbe = 'Green' } else { $t += ' → misslungen'; $farbe = 'Red' }
        } elseif ($typ -eq 5) {
            if ($w[4] -gt $w[3]) { $t = "${name}: Stufenanstieg, W6 = $($w[3]) + 2 → $($w[4]) Punkte für LE und AE (LE vorher $alt)" }
            else { $t = "${name}: Stufenanstieg, W6 = $($w[3]) → LE $alt → $($alt + $w[4])" }
        } elseif ($typ -eq 6) { $t = "${name}: Stufenanstieg, 10 Zaubersteigerungen gegen AE getauscht: Wurf $($w[3]) (3–8) → AE $alt → $($alt + $w[4])" }
        else { $t = "${name}: Stufenanstieg (Typ $typ)" }
    } elseif ($art -eq 9 -and $w.Count -ge 4) {
        $script:vor = $null; $typ = $w[0]; $farbe = 'Yellow'
        $wa = if ($w.Count -ge 5 -and $w[4] -ge 0) { "in der $($w[4] + 1). Wache" } else { '' }
        if ($typ -eq 1 -and $w.Count -ge 5) {
            $k = Nm $KAMPF $w[1]; if (-not $k) { $k = "Nr. $($w[1])" }
            if ($w[2] -gt 0) { $t = "Kampf ${k}: Gegnerzahl gewürfelt, höchstens $($w[2]) → $($w[4]) von $($w[3]) Gegnern der Kampfliste kämpfen mit" }
            else { $t = "Kampf ${k}: feste Kampfliste → $($w[3]) Gegner" }
        } elseif ($typ -eq 2 -and $w.Count -ge 5) {
            $wo = if ($w[2] -eq 60) { 'keine Wache' } else { 'mit Wache' }
            $t = "Nachtlager: Überfallwurf W100 = $($w[1]), Überfall bei weniger als $($w[2]) ($wo)"
            if ($w[4] -ge 0) { $t += " → ÜBERFALL $wa"; $farbe = 'Red' }
            elseif ($w[3] -and $w[1] -lt $w[2]) { $t += ' → kein Überfall, Travias Segen schützt'; $farbe = 'Green' }
            else { $t += ' → kein Überfall'; $farbe = 'Green' }
        } elseif ($typ -eq 3 -and $w.Count -ge 5) {
            $t = "Lager im Dungeon ($($w[3]) Std.): Überfallwurf W100 = $($w[1]), Überfall bei weniger als $($w[2])"
            if ($w[3] -and $w[2] -eq 4 * $w[3]) { $t += ' (ohne Wache: 4 × Stunden)' }
            if ($w[4] -ge 0) { $t += " → ÜBERFALL $wa"; $farbe = 'Red' } else { $t += ' → kein Überfall'; $farbe = 'Green' }
        } elseif ($typ -eq 4 -or $typ -eq 5) {
            $was = if ($typ -eq 4) { 'Zufallsbegegnung' } else { 'Kampf' }
            $t = "Reise: ${was}$(if ($typ -eq 4) { 's' })wurf W100 = $($w[1]), $was bei höchstens $($w[2]) → $(if ($w[3]) { 'JA' } else { 'nein' })"
            if ($typ -eq 5) { $farbe = if ($w[3]) { 'Red' } else { 'Green' } }
        } elseif ($typ -ge 6 -and $typ -le 8) {
            $was = if ($typ -eq 6) { 'Totenschiff' } elseif ($typ -eq 7) { 'Krakenmolch' } else { 'Piratenangriff' }
            $t = "Seereise: Wurf auf $was W100 = $($w[1]), $was bei höchstens $($w[2]) → $(if ($w[3]) { 'JA' } else { 'nein' })"
            $farbe = if ($w[3]) { 'Red' } else { 'Green' }
        } elseif ($typ -eq 9 -and $w.Count -ge 5) {
            $kr = Nm $KRANKHEIT $w[1]
            $wer = if ($name) { "${name}: " } else { "" }
            $t = "${wer}Krankheitsprobe auf ${kr}: W100 = $($w[2]), Ansteckung bei höchstens $($w[3]) → $(if ($w[4]) { 'ANGESTECKT' } else { 'nicht angesteckt' })"
            $farbe = if ($w[4]) { 'Red' } else { 'Green' }
        } elseif ($typ -eq 10 -and $w.Count -ge 4) {
            $wer = if ($name) { "${name}: " } else { "" }
            $t = "${wer}Gardianum-Schutzschirm ($($w[1]) AE eingesetzt, +$($w[2])) → fängt bis zu $($w[3]) SP ab"
            $farbe = 'Green'
        } elseif ($typ -eq 11 -and $w.Count -ge 6) {
            $wer = if ($name) { "${name}: " } else { "" }
            if ($w[1] -gt 0) {
                $t = "${wer}Sturz in eine Grube – Wurf W$($w[2]) = $($w[1]) → $($w[3]) von $($w[2]) Helden stürzen, verliert $($w[4]) LE (1W$($w[5]))"
            } else {
                $t = "${wer}Sturz im Dunkeln – die ganze Gruppe ($($w[3])) stürzt, verliert $($w[4]) LE (1W$($w[5]))"
            }
            $farbe = 'Red'
        } elseif ($typ -eq 12 -and $w.Count -ge 6) {
            if ($w[3] -lt 0) {
                $t = "Reise: Art der Begegnung (Landschaftstyp $($w[1])): W100 = $($w[2]) → keine"
                $farbe = 'Green'
            } else {
                $b = Nm $BEGEGNUNG $w[3]
                $t = "Reise: Art der Begegnung (Landschaftstyp $($w[1])): W100 = $($w[2]) → $b"
                if (@(0, 1, 3, 5, 6, 7, 10, 12) -contains $w[3]) {
                    $t += ", Kampfwurf W100 = $($w[4]), Kampf bei höchstens 33 → $(if ($w[5]) { 'entfällt' } else { 'KAMPF' })"
                    $farbe = if ($w[5]) { 'Green' } else { 'Red' }
                }
            }
        } elseif ($typ -eq 13) {
            $t = "Olvir/Treborn: W100 $($w[1]) (bis $($w[2])) → Treffen $(if ($w[3]) { 'ja' } else { 'nein' }) (ab dem 4. Monat der Queste)"
        } elseif ($typ -eq 14 -and $w.Count -ge 6) {
            $wer = if ($name) { "${name}: " } else { "" }
            $t = "${wer}Regeneration: Lager $($w[1]), W6 LE $($w[2]), W6 AE $($w[3]) → LE $($w[4]), AE $($w[5]) (vor Tausch/Verdopplung)"
            $farbe = 'Green'
        } elseif ($typ -eq 15) {
            $wer = if ($name) { "${name}: " } else { "" }
            $vorher = if ($w[2] -eq -1) { 'krank' } elseif ($w[2] -eq 0) { 'gesund' } elseif ($w[2] -eq 1) { 'Genesung' } else { "$($w[2])" }
            $t = "${wer}Wundfieber nach Wundheilung: W20 $($w[1]) (bis 7), vorher $vorher → neu begonnen $(if ($w[3]) { 'ja' } else { 'nein' })"
            $farbe = if ($w[3]) { 'Red' } else { 'Green' }
        } elseif ($typ -eq 16 -and $w.Count -ge 10) {
            $zp = if ($w[2]) { Nm $GZAUBER $w[1] } else { Nm $ZAUBER $w[1] }
            $wer = if ($w[2]) { "$zp ($(Gegner $w[3]))" } else { "${name}: $zp" }
            $ziel = if ($w[4] -eq 1) { if ($w[2]) { if ($name) { $name } else { 'einen Helden' } } else { "Held Nr. $($w[5])" } } else { Gegner $w[5] }
            $t = "$wer auf ${ziel}: $($w[6]) SP"
            if ($w[7] -gt 0) { $t += ", Feuerbann halbiert (−$($w[7]))" }
            if ($w[8] -gt 0) { $t += ", Gardianum fängt $($w[8]) ab" }
            $t += " → $($w[9]) SP am Ziel"
            $farbe = if ($w[2]) { 'Red' } else { 'Green' }
        } elseif ($typ -ge 17 -and $typ -le 23) {
            $r = Neu17bis21 $name $w; $t = $r[0]; $farbe = $r[1]
        } else { $t = "Ereignis (Typ $typ)" }
    } elseif ($art -eq 10 -and $w.Count -ge 20) {
        $script:vor = $null
        $mon = $w[0]; $sp = $w[1]; $ztyp = $w[2]; $zid = $w[3]; $r = $w[14]
        $w1 = $w[15]; $w2 = $w[16]; $w3 = $w[17]; $w4 = $w[18]; $w5 = $w[19]
        $ziel = if ($ztyp -eq 0) { 'auf sich selbst' } elseif ($ztyp -eq 1) { "auf $(if ($name) { $name } else { 'einen Helden' })" } else { "auf $(Gegner $zid)" }
        $eig = ((Nm $EIG $w[4]), (Nm $EIG $w[5]), (Nm $EIG $w[6])) -join '/'
        $eig += " ($($w[7])/$($w[8])/$($w[9]))"
        $wue = (@($w[11], $w[12], $w[13]) | Where-Object { $_ -ne 0 }) -join ', '
        $zs = Zuschlag $w[10]; if (-not $zs) { $zs = ' ohne Zuschlag' }
        $t = "$(Gegner $mon) zaubert $(Nm $GZAUBER $sp) $ziel → Probe auf $eig,${zs}: $wue → $(Erg3 $r)"
        if ($r -gt 0) {
            if ($w1 -eq -9) { $t += ' → Magie durch Rondra gesperrt'; $farbe = 'Green' }
            else {
                $farbe = 'Red'
                if ($sp -eq 9 -or $sp -eq 10) {
                    $abg = @()
                    if ($w3 -gt 0) { $abg += "$w3 durch Feuerbann" }
                    if ($w4 -gt 0) { $abg += "$w4 durch Gardianum (Schild noch $w5)" }
                    if ($abg.Count -gt 0) { $t += " → $w1 SP, $($abg -join ' und ') abgefangen → $w2 SP" }
                    else { $t += " → $w2 SP" }
                } elseif ($sp -eq 1) {
                    $wk = if ($w1 -eq 1) { 'Versteinerung aufgehoben' } elseif ($w1 -eq 2) { 'Pilzverwandlung aufgehoben' } elseif ($w1 -eq -1) { 'nicht genug AE (wirkungslos)' } else { 'Ziel nicht verwandelt (wirkungslos)' }
                    $t += " → $wk"
                } elseif ($sp -eq 2) { $t += ' → Ziel greift nicht mehr an' }
                elseif ($sp -eq 3) { $t += ' → Ziel kämpft gegen die eigene Gruppe' }
                elseif ($sp -eq 4) { $t += ' → Ziel flieht verängstigt' }
                elseif ($sp -eq 5) { $t += ' → Attacken +1, AT +1, PA +1, BP ×2' }
                elseif ($sp -eq 6) { $t += if ($w1 -gt 0) { " → +$w1 LE geheilt" } else { ' → keine Heilung (0 LE)' } }
                elseif ($sp -eq 7) { $t += " → $w1 Runden geblendet" }
                elseif ($sp -eq 8) { $t += if ($w1 -gt 0) { ' → Waffe zerbrochen' } else { ' → keine zerbrechliche Waffe (wirkungslos)' } }
                elseif ($sp -eq 11) { $t += " → AT -$w1" }
                elseif ($sp -eq 12) { $t += " → AT +$w1, PA -$w1, TP +$w1 ($w2 AE)" }
                elseif ($sp -eq 13) { $t += " → RS +$w1 ($w2 AE)" }
                elseif ($sp -eq 14) { $t += ' → Ziel versteinert' }
            }
        } else { $farbe = 'Green' }
    } else { $t = "${name}: unbekannte Zeile (Art $art)" }
    if ($t) { return @("$zeit | $t", $farbe) }
    return $null
}
Write-Host "Probenlog $Spiel - jede Probe erscheint hier, sobald im Spiel gewuerfelt wird."
Write-Host "Gruen = gelungen fuer die Helden, Rot = misslungen, Violett = Patzer, Tuerkis = Stufenanstieg, Gelb = Ereignis (Gegnerzahl, Lager, Reise, Krankheit, Göttergunst). Fenster schliessen beendet nur das Log."
Write-Host ''
try { $enc = [System.Text.Encoding]::GetEncoding(437) } catch { $enc = [System.Text.Encoding]::GetEncoding(28591) }
while (-not (Test-Path -LiteralPath $Datei)) { Start-Sleep -Milliseconds 500 }
$fs = [System.IO.File]::Open($Datei, 'Open', 'Read', 'ReadWrite, Delete')
$sr = New-Object System.IO.StreamReader($fs, $enc)
$rest = ''
while ($true) {
    $s = $sr.ReadToEnd()
    if ($s.Length -eq 0) { Start-Sleep -Milliseconds 300; continue }
    $rest += $s
    $teile = $rest -split "`n"
    $rest = $teile[-1]
    for ($i = 0; $i -lt $teile.Count - 1; $i++) {
        $z = Zeile $teile[$i]
        if ($z) { Write-Host $z[0] -ForegroundColor $z[1] }
    }
}
