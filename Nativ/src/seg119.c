/*
 * seg119 - Krankheiten: taegliche Wirkung
 *
 * Inhalt:    disease_effect() laeuft einmal am Tag (nach Mitternacht) fuer alle
 *            lebenden Helden und spielt die sieben Krankheiten durch: Wundfieber,
 *            Dumpfschaedel, Blaue Keuche, Paralyse, Schlachtfeldfieber,
 *            Frostschaeden, Tollwut. Verschlimmerung (LE-Verlust, Abzuege auf
 *            Eigenschaften und AT/PA, Ansteckung der Gruppe), Uebergang in die
 *            Genesung und schrittweise Rueckgabe der Abzuege. Faellt KK oder GE
 *            auf 0, stirbt der Held.
 * Aufrufer:  Spielschleife (seg002, wenn g_check_disease gesetzt), Seereise
 *            (seg063) und Landreise (seg094).
 * Daten:     je Held disease[8] (status, time_counter = Tage, log_1..log_3 =
 *            Merker fuer die schon verursachten Abzuege).
 * Besonders: Paralyse/Frostschaeden: Genesung vertauscht (Original-Bug 44),
 *            Schlachtfeldfieber endet nie (Bug 45), Meldung bei Blauer Keuche
 *            (Bug 48; der BE-Fix nutzt log_3, das nur den voruebergehenden Abzug
 *            anzeigt). Frostschaeden gehen nie von selbst in die Genesung ueber.
 *            Dumpfschaedel: "5 %" sind 4 %. Tollwut ruft rabies_frenzy() (seg120).
 *            Probenlog: Typ 22 (Verlauf: Schaden, Verschlimmerung, Dauer, Genesung) und Typ 9 (Ansteckung der
 *            Gefaehrten), nur Lesen der Wuerfe, Reihenfolge der Zufallsaufrufe unveraendert.
 *
 * Uebersetzen: BCC.EXE -mlarge -O- -c -1 -Yo seg119.c
 */

#include <stdio.h>

#include "v302de.h"
#include "common.h"

#include "seg002.h"
#include "seg007.h"
#include "seg047.h"
#include "seg096.h"
#include "seg097.h"
#include "seg120.h"

/*
 * Each disease is described by 5 consecutive bytes.
 * The first two bytes have for all diseases the same meaning.
 * Byte 0 means:	-1 = the disease has not been healed,
 *			 0 = not diseased,
 *			 1 = the disease has been healed and the hero gets better.
 *
 * Byte 1 means:	The number of days since the infection or the healing. Depends on Byte 0.
 */

#if FIX_PROBENLOG
/* Probenlog Art 9, Typ 22: Krankheitsverlauf am Tag (Werte: Typ, Krankheit, Ereignis, a, b, c)
 * Ereignis 1 Schaden (a = LE-Verlust, b = Krankheitstage, c = 1: Krankheit heute schon beendet)
 *          2 Verschlimmerung zu Blauer Keuche (a = W100, b = hoechstens, c = ja/nein)
 *          3 Dauer (a = Krankheitstage, b = Grenze, c = Genesung beginnt ja/nein)
 *          4 Wurf auf das Ende der Blauen Keuche (a = W100, b = hoechstens, c = ja/nein)
 *          5 Todeswurf Schlachtfeldfieber (a = W100, b = hoechstens, c = ja/nein)
 *          6 Wurf auf dauerhaften Schaden durch Frost (a = W100, b = hoechstens, c = ja/nein)
 *          7 Krankheit ganz ueberstanden
 *          8 Dauerschaden am Genesungstag der Blauen Keuche (a = LE-Maximum weniger, b = LE weniger, c = KK weniger)
 *          9 Paralyse: Verlust (a = GE weniger, b = KK weniger) */
static void fix_plog_krank(const struct struct_hero *hero, const signed int krankheit, const signed int ereignis,
				const signed int a, const signed int b, const signed int c)
{
	dsa_trace_enter(1189, "seg119:fix_plog_krank");
	signed int w[6];

	w[0] = 22;
	w[1] = krankheit;
	w[2] = ereignis;
	w[3] = a;
	w[4] = b;
	w[5] = c;
	fix_probenlog(9, hero->alias, 6, w);
}

/* Ansteckung eines Gefaehrten wie bei hero_disease_test(): Art 9, Typ 9 (Krankheit, W100, hoechstens, angesteckt) */
static void fix_plog_anst(const struct struct_hero *hero, const signed int krankheit, const signed int wurf,
				const signed int grenze)
{
	dsa_trace_enter(1190, "seg119:fix_plog_anst");
	signed int w[5];

	w[0] = 9;
	w[1] = krankheit;
	w[2] = wurf;
	w[3] = grenze;
	w[4] = (wurf <= grenze) ? 1 : 0;
	fix_probenlog(9, hero->alias, 5, w);
}
#endif

/**
 * \brief   Effects of diseases
 */
void disease_effect(void)
{
	dsa_trace_enter(1191, "seg119:disease_effect");
	signed int hero_pos;
	signed int j; /* multi use: hero_pos (Ansteckung), Waffentalent-Index, Zufallswert, disease_id */
	struct struct_hero *hero;
	struct struct_hero *hero2;
	struct hero_affliction *disease_ptr;
#if FIX_PROBENLOG
	signed int plog_v;
#endif

	g_check_disease = 0;

	for (hero_pos = 0; hero_pos <= 6; hero_pos++) {

		if ((get_hero(hero_pos)->typus != HERO_TYPE_NONE) && !get_hero(hero_pos)->flags.dead) {

			hero = get_hero(hero_pos);

			disease_ptr = &hero->disease[DISEASE_ID_WUNDFIEBER];

			/* TETANUS / WUNDFIEBER: get worse */
			if (disease_ptr->status == DISEASE_STATUS_DISEASED) {

				if (disease_ptr->time_counter > 13) {
					/* Hero feels better after more than 13 days (time_counter > 13) */

#if FIX_PROBENLOG
					fix_plog_krank(hero, DISEASE_ID_WUNDFIEBER, 3, disease_ptr->time_counter, 13, 1);
#endif
					disease_ptr->time_counter = 0;
					disease_ptr->status = DISEASE_STATUS_RECOVER;

					sprintf(g_dtp2, get_ttx(561), hero->alias); /* "%s GEHT ES ENDLICH WIEDER ETWAS BESSER!" */
					// "hero finally feels better"
					GUI_output(g_dtp2);

				} else {
					/* LE loss of 2D6 + 1 - (number of days the hero is diseased) */
					/* so the effect is worst at the beginning and gets better over time */
#if FIX_PROBENLOG
					j = dice_roll(2, 6, -(disease_ptr->time_counter - 1));
					fix_plog_krank(hero, DISEASE_ID_WUNDFIEBER, 1, j, disease_ptr->time_counter, 0);
					sub_hero_le(hero, j);
#else
					sub_hero_le(hero, dice_roll(2, 6, -(disease_ptr->time_counter - 1)));
#endif

					/* Strength is fading, but only to 1 */
					/* (berichtigt: geprueft wird != 0, KK sinkt also bis 0; dann stirbt der Held
					 *  am Ende der Funktion) */
					if (hero->attrib[ATTRIB_KK].current != 0) {

						sprintf(g_dtp2, get_ttx(572), hero->alias); /* "%s SCHWINDEN DIE KRÄFTE!" */
						// "hero is losing some KK"
						GUI_output(g_dtp2);

						disease_ptr->log_1++;
						hero->attrib[ATTRIB_KK].current--;
					}
				}
			}

			/* TETANUS / WUNDFIEBER: get better */
			if (disease_ptr->status == DISEASE_STATUS_RECOVER) {

				if (!disease_ptr->log_1) {
					/* regeneration complete */
					disease_ptr->time_counter = 0;
					disease_ptr->status = DISEASE_STATUS_HEALTHY;
#if FIX_PROBENLOG
					fix_plog_krank(hero, DISEASE_ID_WUNDFIEBER, 7, 0, 0, 0);
#endif
				} else {
					sprintf(g_dtp2, get_ttx(573), hero->alias); /* "LANGSAM SCHAFFT ES %s WIEDER, KRAFT ZU SCHÖPFEN." */
					// "hero regains some KK"
					GUI_output(g_dtp2);

					disease_ptr->log_1--;
					hero->attrib[ATTRIB_KK].current++;
				}
			}


			disease_ptr = &hero->disease[DISEASE_ID_DUMPFSCHAEDEL];

			/* NUMBSKULL / DUMPFSCHAEDEL: get worse */
			if (disease_ptr->status == DISEASE_STATUS_DISEASED) {

				if (!disease_ptr->log_3) {

					disease_ptr->log_3 = 1;

					for (j = 0; j < 7; j++) {
						hero->at_talent_bonus[j] -= 2;
						hero->pa_talent_bonus[j] -= 2;
					}

					hero->attrib[ATTRIB_GE].current -= 2;
					hero->attrib[ATTRIB_KK].current -= 5;

					sprintf(g_dtp2, get_ttx(574), hero->alias); /* "%s FÜHLT SICH PLÖTZLICH MATT UND HAT LEICHTES FIEBER." */
					// "hero has slight fever"
					GUI_output(g_dtp2);
				}

				if (disease_ptr->time_counter > 2) {
					/* after two days, each other hero in the group
					 * can be infectect by a chance of 20 % */

					hero2 = get_hero(0);

					for (j = 0; j <= 6; j++, hero2++) {
#if FIX_PROBENLOG
						if ((hero2->typus != HERO_TYPE_NONE) &&
							(hero2->group_id == gs_active_group_id) &&
							!hero2->flags.dead &&
							(hero2 != hero))
						{
							signed int plog_r = random_schick(100);

							fix_plog_anst(hero2, DISEASE_ID_DUMPFSCHAEDEL, plog_r, 20);
							if (plog_r <= 20) {
								hero_gets_diseased(hero2, DISEASE_ID_DUMPFSCHAEDEL);
							}
						}
#else
						if ((hero2->typus != HERO_TYPE_NONE) &&
							(hero2->group_id == gs_active_group_id) &&
							!hero2->flags.dead &&
							(hero2 != hero) &&
							(random_schick(100) <= 20))
						{
							hero_gets_diseased(hero2, DISEASE_ID_DUMPFSCHAEDEL);
						}
#endif
					}
				}

#if FIX_PROBENLOG
				j = random_schick(100);
				fix_plog_krank(hero, DISEASE_ID_DUMPFSCHAEDEL, 2, j, FIX_0265 ? 5 : 4, (j <= (FIX_0265 ? 5 : 4)) ? 1 : 0);
				if (j <= (FIX_0265 ? 5 : 4)) {
#elif FIX_0265
				/* Fix 265: 5 % wie vorgesehen */
				if (random_schick(100) <= 5) {
#else
				if (random_schick(100) < 5) {
#endif
					/* 5% chance of worsening to Blaue Keuche */
					/* (tatsaechlich 4 %: random_schick(100) < 5 heisst 1..4; anderswo steht "<=") */

					/* remove the effect of Dumpfschaedel */
					disease_ptr->time_counter = 0;
					disease_ptr->status = DISEASE_STATUS_HEALTHY;

					if (disease_ptr->log_3 != 0) {

						disease_ptr->log_3 = 0;

						for (j = 0; j < 7; j++) {
							hero->at_talent_bonus[j] += 2;
							hero->pa_talent_bonus[j] += 2;
						}

						hero->attrib[ATTRIB_GE].current += 2;
						hero->attrib[ATTRIB_KK].current += 5;
					}

					/* infect with the worse Blaue Keuche */
					hero_gets_diseased(hero, DISEASE_ID_BLAUE_KEUCHE);
					/* danach laeuft der Block weiter: time_counter ist 0, es gibt heute
					 * also noch D6-1 LE Verlust durch den eben beendeten Dumpfschaedel */
				}

#if FIX_0266
				/* Fix 266: nach der Verschlimmerung keinen Dumpfschaedel-Schaden mehr */
				if (disease_ptr->status != DISEASE_STATUS_DISEASED) {
				} else
#endif
#if FIX_PROBENLOG
				{
					/* Probenlog: Dauer und Schaden; Schaden mit c = 1, wenn der Dumpfschaedel heute schon in die
					 * Blaue Keuche uebergegangen ist (ohne Fix 266) */
					j = dice_roll(1, 3, 4);
					fix_plog_krank(hero, DISEASE_ID_DUMPFSCHAEDEL, 3, disease_ptr->time_counter, j, (disease_ptr->time_counter > j) ? 1 : 0);
					if (disease_ptr->time_counter > j) {
						disease_ptr->status = DISEASE_STATUS_RECOVER;
					} else {
						j = dice_roll(1, 6, -1);
						fix_plog_krank(hero, DISEASE_ID_DUMPFSCHAEDEL, 1, j, disease_ptr->time_counter,
								(disease_ptr->status != DISEASE_STATUS_DISEASED) ? 1 : 0);
						sub_hero_le(hero, j);
					}
				}
#else
				if (disease_ptr->time_counter > dice_roll(1, 3, 4)) { /* number of days infected > D3 + 4 */
					// Original-Bug? forgot? disease_ptr->time_counter = 0; -- harmlos: der Genesungsblock direkt darunter setzt time_counter = 0
					disease_ptr->status = DISEASE_STATUS_RECOVER;
				} else {
					sub_hero_le(hero, dice_roll(1, 6, -1)); /* LE loss of D6 - 1 */
				}
#endif
			}

			/* NUMBSKULL / DUMPFSCHAEDEL: get better */
			if (disease_ptr->status == DISEASE_STATUS_RECOVER) {

				disease_ptr->time_counter = 0;
				disease_ptr->status = DISEASE_STATUS_HEALTHY;

				if (disease_ptr->log_3 != 0) {

					disease_ptr->log_3 = 0;

					for (j = 0; j < 7; j++) {
						hero->at_talent_bonus[j] += 2;
						hero->pa_talent_bonus[j] += 2;
					}

					hero->attrib[ATTRIB_GE].current += 2;
					hero->attrib[ATTRIB_KK].current += 5;
				}

				/* regeneration complete */
#if FIX_PROBENLOG
				fix_plog_krank(hero, DISEASE_ID_DUMPFSCHAEDEL, 7, 0, 0, 0);
#endif
				sprintf(g_dtp2, get_ttx(575), hero->alias); /* "%sS KOPF WIRD LANGSAM WIEDER KLARER." */
				// "hero's head feals clearer"
				GUI_output(g_dtp2);
			}

			disease_ptr = &hero->disease[DISEASE_ID_BLAUE_KEUCHE];

			/* BLUE COUGH / BLAUE KEUCHE: get worse */
			if (disease_ptr->status == DISEASE_STATUS_DISEASED) {

				if (!disease_ptr->log_3) {

					disease_ptr->log_3 = 1;

					for (j = 0; j < 7; j++) {
						hero->at_talent_bonus[j] -= 4;
						hero->pa_talent_bonus[j] -= 4;
					}

					disease_ptr->log_1 = hero->attrib[ATTRIB_KK].current / 2;
					disease_ptr->log_2 = hero->attrib[ATTRIB_GE].current / 2;


					hero->attrib[ATTRIB_GE].current -= disease_ptr->log_2;
					hero->attrib[ATTRIB_KK].current -= disease_ptr->log_1;

					sprintf(g_dtp2, get_ttx(577), hero->alias); /* "%sS FIEBER VERSCHLIMMERT SICH DRASTISCH." */
					// "hero's fever gets worse"
					GUI_output(g_dtp2);

				}

#if FIX_PROBENLOG
				j = 0;
				if (disease_ptr->time_counter > 3) {
					j = random_schick(100);
					fix_plog_krank(hero, DISEASE_ID_BLAUE_KEUCHE, 4, j, 25, (j <= 25) ? 1 : 0);
				}
				if ((disease_ptr->time_counter > 3) && (j <= 25)) {
#else
				if ((disease_ptr->time_counter > 3) && (random_schick(100) <= 25)) {
#endif

					hero->attrib[ATTRIB_KK].normal--;
					hero->attrib[ATTRIB_KK].current--;
					hero->le_max -= disease_ptr->time_counter / 3;
#if FIX_PROBENLOG
					fix_plog_krank(hero, DISEASE_ID_BLAUE_KEUCHE, 8, disease_ptr->time_counter / 3,
#if FIX_0456
							(hero->le > hero->le_max) ? hero->le - hero->le_max : 0,
#else
							disease_ptr->time_counter / 3,
#endif
							1);
#endif
#if FIX_0456
					/* Fix 456: die Krankheit endet heute ("HAT DIE KRANKHEIT UEBERWUNDEN ..."); der dauerhafte Verlust senkt
					 * nur das LE-Maximum. Im Original zog das Spiel dieselben Punkte zusaetzlich als Schaden ab, was einen
					 * geschwaechten Helden direkt vor der Genesungsmeldung toeten konnte (gemeldet von Andrean). */
					if ((hero->le > hero->le_max) && (hero->le_max > 0)) {
						hero->le = hero->le_max;
					}
#else
					sub_hero_le(hero, disease_ptr->time_counter / 3);
#endif
					// Original-Bug? forgot? disease_ptr->time_counter = 0; -- harmlos: der Genesungsblock direkt darunter setzt time_counter = 0
					disease_ptr->status = DISEASE_STATUS_RECOVER;

				} else {

					hero2 = get_hero(0);

					for (j = 0; j <= 6; j++, hero2++) {
#if FIX_PROBENLOG
						if ((hero2->typus != HERO_TYPE_NONE) &&	(hero2->group_id == gs_active_group_id) &&
							!hero2->flags.dead && (hero2 != hero))
						{
							signed int plog_r = random_schick(100);

							fix_plog_anst(hero2, DISEASE_ID_BLAUE_KEUCHE, plog_r, 20);
							if (plog_r <= 20) {
								hero_gets_diseased(hero2, DISEASE_ID_BLAUE_KEUCHE);
							}
						}
#else
						if ((hero2->typus != HERO_TYPE_NONE) &&	(hero2->group_id == gs_active_group_id) &&
							!hero2->flags.dead && (hero2 != hero) && (random_schick(100) <= 20))
						{
							hero_gets_diseased(hero2, DISEASE_ID_BLAUE_KEUCHE);
						}
#endif
					}

#if FIX_PROBENLOG
					j = dice_roll(1, 6, 2);
					fix_plog_krank(hero, DISEASE_ID_BLAUE_KEUCHE, 1, j, disease_ptr->time_counter, 0);
					sub_hero_le(hero, j);
#else
					sub_hero_le(hero, dice_roll(1, 6, 2));
#endif
				}
			}

			/* BLUE COUGH / BLAUE KEUCHE: get better */
			if (disease_ptr->status == DISEASE_STATUS_RECOVER) {

				/* Original-Bug 48:
				 * When recovering from blaue Keuche, the message
				 * "Das Leben wird wohl nie wieder sein, wie es war!"
				 * ("Life will probably never be the same!")
				 * is shown whether or not a permanent attribute loss actually occurred.
				 */
#ifndef M302de_ORIGINAL_BUGFIX
				/* regeneration complete */
				sprintf(g_dtp2, get_ttx(576), hero->alias); /* "%s HAT DIE KRANKHEIT ÜBERWUNDEN, DOCH DAS LEBEN WIRD WOHL NIE WIEDE..." */
				// "hero has overcome the illness, but life will probably never be the same"
				GUI_output(g_dtp2);
#endif

				disease_ptr->time_counter = 0;
				disease_ptr->status = DISEASE_STATUS_HEALTHY;
#if FIX_PROBENLOG
				fix_plog_krank(hero, DISEASE_ID_BLAUE_KEUCHE, 7, 0, 0, 0);
#endif

				if (disease_ptr->log_3 != 0) {
					/* permanent attribute loss happened. */
					/* Berichtigt: log_3 zeigt nur, dass der VORUEBERGEHENDE Abzug (AT/PA -4,
					 * KK/GE halbiert) angewandt wurde. Den dauerhaften Verlust (KK -1, LE max)
					 * gibt es nur im 25-%-Zweig oben. Der Fix fuer Original-Bug 48 trifft
					 * deshalb nicht genau: nach Heilung durch Heiler/Talent/Kraut ist log_3
					 * meist schon gesetzt, die "nie wieder"-Meldung kommt trotzdem. */

					disease_ptr->log_3 = 0;

					for (j = 0; j < 7; j++) {
						hero->at_talent_bonus[j] += 4;
						hero->pa_talent_bonus[j] += 4;
					}

					hero->attrib[ATTRIB_GE].current += disease_ptr->log_2;
					hero->attrib[ATTRIB_KK].current += disease_ptr->log_1;
					disease_ptr->log_1 = disease_ptr->log_2 = 0;
#ifdef M302de_ORIGINAL_BUGFIX
					/* Original-Bug 48, see above */
					sprintf(g_dtp2, get_ttx(576), hero->alias); /* "%s HAT DIE KRANKHEIT ÜBERWUNDEN, DOCH DAS LEBEN WIRD WOHL NIE WIEDE..." */
					// %s HAT DIE KRANKHEIT ÃœBERWUNDEN, DOCH DAS LEBEN WIRD WOHL NIE WIEDER SEIN, WIE ES WAR!
				} else {
					/* permanent attribute loss did not happen. */

					sprintf(g_dtp2, "%s HAT DIE KRANKHEIT ""\x9a""BERWUNDEN.", hero->alias);
#endif

				}

#ifdef M302de_ORIGINAL_BUGFIX
				GUI_output(g_dtp2);
#endif
			}


			disease_ptr = &hero->disease[DISEASE_ID_PARALYSE];

			/* PARALYSIS / PARALYSE: get worse */
			if (disease_ptr->status == DISEASE_STATUS_DISEASED) {

#if FIX_PROBENLOG
				j = dice_roll(1, 3, 4);
				fix_plog_krank(hero, DISEASE_ID_PARALYSE, 3, disease_ptr->time_counter, j, (disease_ptr->time_counter > j) ? 1 : 0);
				if (disease_ptr->time_counter > j) {
#else
				if (disease_ptr->time_counter > dice_roll(1, 3, 4)) {
#endif
					disease_ptr->time_counter = 0;
					disease_ptr->status = DISEASE_STATUS_RECOVER;
				} else {
					j = random_schick(6);
					disease_ptr->log_2 += j;
					hero->attrib[ATTRIB_GE].current -= j;
#if FIX_PROBENLOG
					plog_v = j;
#endif

					j = random_schick(6);
					disease_ptr->log_1 += j;
					hero->attrib[ATTRIB_KK].current -= j;
#if FIX_PROBENLOG
					fix_plog_krank(hero, DISEASE_ID_PARALYSE, 9, plog_v, j, 0);
#endif

					sprintf(g_dtp2, get_ttx(579), hero->alias); /* "DIE PARALYSE BEI %s NIMMT IMMER GRÖSSERE AUSMASSE AN." */
					// "hero's paralysis is worsening"
					GUI_output(g_dtp2);
				}
			}

			/* PARALYSIS / PARALYSE: get better */
			if (disease_ptr->status == DISEASE_STATUS_RECOVER) {

				if (!disease_ptr->log_1 && !disease_ptr->log_2) {

					disease_ptr->time_counter = 0;
					disease_ptr->status = DISEASE_STATUS_HEALTHY;
#if FIX_PROBENLOG
					fix_plog_krank(hero, DISEASE_ID_PARALYSE, 7, 0, 0, 0);
#endif

				} else {

					if
#if !FIX_0269
					/* Fix 269: FIX_0269 = 1 dreht die Bedingung um (Verlust vorhanden -> zurueckgeben) */
					/* Original-Bug 44:
					 * Recover from Paralyse and Frostschaden does not work, GE and KK are not recovered.
					 * In the two if statements below, the condition is reversed. */
					(!disease_ptr->log_1)
#else
					(disease_ptr->log_1)
#endif
					{

						sprintf(g_dtp2, get_ttx(573), hero->alias); /* "LANGSAM SCHAFFT ES %s WIEDER, KRAFT ZU SCHÖPFEN." */
						// "hero regains some KK"
						GUI_output(g_dtp2);

						disease_ptr->log_1--;
						hero->attrib[ATTRIB_KK].current++;
					}

					if
#if !FIX_0269
					/* Fix 269: FIX_0269 = 1 dreht die Bedingung um (Verlust vorhanden -> zurueckgeben) */
					/* Original-Bug 44, see above. */
					(!disease_ptr->log_2)
#else
					(disease_ptr->log_2)
#endif
					{

						sprintf(g_dtp2, get_ttx(578), hero->alias); /* "LANGSAM ERHOLT SICH DIE GEWANDTHEIT VON %s." */
						// "hero regains some GE"
						GUI_output(g_dtp2);

						disease_ptr->log_2--;
						hero->attrib[ATTRIB_GE].current++;
					}
				}
			}


			disease_ptr = &hero->disease[DISEASE_ID_SCHLACHTENFIEBER];

			/* BATTLEFIELD FEVER / SCHLACHTFELDFIEBER: get worse */
			if (disease_ptr->status == DISEASE_STATUS_DISEASED) {

				if (disease_ptr->time_counter > 7) {

					/* 30 % for elves, 20% for the all other types */
#if FIX_PROBENLOG
					j = random_schick(100);
					fix_plog_krank(hero, DISEASE_ID_SCHLACHTENFIEBER, 5, j, (hero->typus >= HERO_TYPE_AUELF ? 30 : 20),
							(j <= (hero->typus >= HERO_TYPE_AUELF ? 30 : 20)) ? 1 : 0);
					if (j <= (hero->typus >= HERO_TYPE_AUELF ? 30 : 20)) {
#else
					if (random_schick(100) <= (hero->typus >= HERO_TYPE_AUELF ? 30 : 20)) {
#endif

						sprintf(g_dtp2, get_ttx(580), hero->alias); /* "%s ERLIEGT DEN FOLGEN DES SCHLACHTFELDFIEBERS." */
						// "hero dies"
						GUI_output(g_dtp2);

						sub_hero_le(hero, 1000);

					} else {

						if (disease_ptr->log_3) {
							// Original-Bug? forgot? disease_ptr->time_counter = 0; -- harmlos: der Genesungsblock direkt darunter setzt time_counter = 0
							disease_ptr->status = DISEASE_STATUS_RECOVER;
						}
					}
				} else {

					if (disease_ptr->time_counter > 3) {

						if (!disease_ptr->log_3) {

							disease_ptr->log_3 = 1;
							hero->attrib[ATTRIB_KK].current -= 5;

							sprintf(g_dtp2, get_ttx(581), hero->alias, GUI_get_personal_pronoun(hero->sex, GRAMMAR_CASE_1ST)); /* "%sS LIPPEN VERFÄRBEN SICH GELBLICH UND ES SETZEN HEFTIGE LEIBSCHMER..." */
							// "hero's lips turn yellow and he feels intense pain"
							GUI_output(g_dtp2);
						}

						for (j = 0; j <= 6; j++) {

							hero2 = get_hero(j);

#if FIX_PROBENLOG
							if ((hero2->typus != HERO_TYPE_NONE) &&	(hero2->group_id == gs_active_group_id) &&
								!hero2->flags.dead && (hero2 != hero))
							{
								signed int plog_r = random_schick(100);

								fix_plog_anst(hero2, DISEASE_ID_SCHLACHTENFIEBER, plog_r, 5);
								if (plog_r <= 5) {
									hero_gets_diseased(hero2, DISEASE_ID_SCHLACHTENFIEBER);
								}
							}
#else
							if ((hero2->typus != HERO_TYPE_NONE) &&	(hero2->group_id == gs_active_group_id) &&
								!hero2->flags.dead && (hero2 != hero) && (random_schick(100) <= 5))
							{
								hero_gets_diseased(hero2, DISEASE_ID_SCHLACHTENFIEBER);
							}
#endif
						}

#if FIX_PROBENLOG
						j = dice_roll(hero->typus >= HERO_TYPE_AUELF ? 2 : 1, 6, disease_ptr->time_counter - 1);
						fix_plog_krank(hero, DISEASE_ID_SCHLACHTENFIEBER, 1, j, disease_ptr->time_counter, 0);
						sub_hero_le(hero, j);
#else
						sub_hero_le(hero, dice_roll(hero->typus >= HERO_TYPE_AUELF ? 2 : 1, 6, disease_ptr->time_counter - 1));
#endif
					}
				}
			}

			/* BATTLEFIELD FEVER / SCHLACHTFELDFIEBER: get better */
			if (disease_ptr->status == DISEASE_STATUS_RECOVER) {

				/* Original-Bug 45: It is impossible to fully recover from Schlachtenfieber.
				 * There is no way to get the status back to DISEASE_STATUS_HEALTHY. */
#if !FIX_0270
				if (disease_ptr->log_3) {

					disease_ptr->log_3 = 0;
					disease_ptr->time_counter = 0;
					hero->attrib[ATTRIB_KK].current += 5;
				}

				sprintf(g_dtp2, get_ttx(582), hero->alias); /* "DIE GELBLICHE FÄRBUNG VON %sS LIPPEN GEHT ZURÜCK." */
				// "hero's lips do not look yellow any more"
				GUI_output(g_dtp2);
#else
				/* Fix 270: nach der Rueckgabe der KK wird der Held gesund */
				if (disease_ptr->log_3) {
					disease_ptr->log_3 = 0;
					hero->attrib[ATTRIB_KK].current += 5;
				} else {
					disease_ptr->time_counter = 0;
					disease_ptr->status = DISEASE_STATUS_HEALTHY;
#if FIX_PROBENLOG
					fix_plog_krank(hero, DISEASE_ID_SCHLACHTENFIEBER, 7, 0, 0, 0);
#endif
					sprintf(g_dtp2, get_ttx(582), hero->alias); /* "DIE GELBLICHE FÄRBUNG VON %sS LIPPEN GEHT ZURÜCK." */
					// "hero's lips do not look yellow any more"
					GUI_output(g_dtp2);
				}
#endif
			}

			disease_ptr = &hero->disease[DISEASE_ID_FROSTSCHAEDEN];

			/* FROSTBITE / FROSTSCHAEDEN: get worse */
			if (disease_ptr->status == DISEASE_STATUS_DISEASED) {

				j = 0;

				/* (number of days * 5)% chance for *permanent* GE-1 (berichtigt, kein "+ 1") */
				/* Frostschaeden gehen nie von selbst in die Genesung ueber, nur durch Heilung. */
#if FIX_PROBENLOG
				plog_v = random_schick(100);
				fix_plog_krank(hero, DISEASE_ID_FROSTSCHAEDEN, 6, plog_v, disease_ptr->time_counter * 5, (plog_v <= disease_ptr->time_counter * 5) ? 1 : 0);
				if (plog_v <= disease_ptr->time_counter * 5) {
#else
				if (random_schick(100) <= disease_ptr->time_counter * 5) {
#endif

					hero->attrib[ATTRIB_GE].current--;
					hero->attrib[ATTRIB_GE].normal--;

					j = 1;

					sprintf(g_dtp2, get_ttx(583), hero->alias); /* "%s NIMMT DURCH DIE FROSTSCHÄDEN PERMANENTEN SCHADEN!" */
					// "hero takes permanent damage"
					GUI_output(g_dtp2);
				}

#if FIX_PROBENLOG
				plog_v = dice_roll(1, 6, 0);
				fix_plog_krank(hero, DISEASE_ID_FROSTSCHAEDEN, 1, plog_v, disease_ptr->time_counter, 0);
				sub_hero_le(hero, plog_v);
#else
				sub_hero_le(hero, dice_roll(1, 6, 0));
#endif

				if (hero->attrib[ATTRIB_KK].current != 0) {

					disease_ptr->log_1++;
					hero->attrib[ATTRIB_KK].current--;
				}

				if (hero->attrib[ATTRIB_GE].current != 0) {

					disease_ptr->log_2++;
					hero->attrib[ATTRIB_GE].current--;
				}

				if (j == 0) {

					sprintf(g_dtp2, get_ttx(740), hero->alias); /* "%s ZITTERT AM GANZEN LEIB. DIE FROSTSCHÄDEN TUN NOCH IMMER IHR WERK." */
					// "hero shakes"
					GUI_output(g_dtp2);
				}
			}

			/* FROSTBITE / FROSTSCHAEDEN: get better */
			if (disease_ptr->status == DISEASE_STATUS_RECOVER) {

				if (!disease_ptr->log_1 && !disease_ptr->log_2) {
					disease_ptr->time_counter = 0;
					disease_ptr->status = DISEASE_STATUS_HEALTHY;
#if FIX_PROBENLOG
					fix_plog_krank(hero, DISEASE_ID_FROSTSCHAEDEN, 7, 0, 0, 0);
#endif
				} else {
					if
#if !FIX_0269
					/* Fix 269: FIX_0269 = 1 dreht die Bedingung um (Verlust vorhanden -> zurueckgeben) */
					/* Original-Bug 44:
					 * Recover from Paralyse and Frostschaeden does not work, GE and KK are not recovered.
					 * In the two if statements below, the condition is reversed. */
					(!disease_ptr->log_1)
#else
					(disease_ptr->log_1)
#endif
					{

						sprintf(g_dtp2, get_ttx(573), hero->alias); /* "LANGSAM SCHAFFT ES %s WIEDER, KRAFT ZU SCHÖPFEN." */
						// "hero regains some KK"
						GUI_output(g_dtp2);

						disease_ptr->log_1--;
						hero->attrib[ATTRIB_KK].current++;
					}

					if
#if !FIX_0269
					/* Fix 269: FIX_0269 = 1 dreht die Bedingung um (Verlust vorhanden -> zurueckgeben) */
					/* Original-Bug 44, see above. */
					(!disease_ptr->log_2)
#else
					(disease_ptr->log_2)
#endif
					{

						sprintf(g_dtp2, get_ttx(578), hero->alias); /* "LANGSAM ERHOLT SICH DIE GEWANDTHEIT VON %s." */
						// "hero regains some GE"
						GUI_output(g_dtp2);

						disease_ptr->log_2--;
						hero->attrib[ATTRIB_GE].current++;
					}
				}
			}

			disease_ptr = &hero->disease[DISEASE_ID_TOLLWUT];

			/* RABIES / TOLLWUT: get worse */
			if (disease_ptr->status == DISEASE_STATUS_DISEASED) {

#if FIX_PROBENLOG
				j = dice_roll(1, 6, 6);
				fix_plog_krank(hero, DISEASE_ID_TOLLWUT, 3, disease_ptr->time_counter, j, (disease_ptr->time_counter > j) ? 1 : 0);
				if (disease_ptr->time_counter > j) {
#else
				if (disease_ptr->time_counter > dice_roll(1, 6, 6)) {
#endif

					disease_ptr->time_counter = 0;
					disease_ptr->status = DISEASE_STATUS_RECOVER;

				} else {

					hero2 = get_hero(0);

					for (j = 0; j <= 6; j++, hero2++) {


#if FIX_PROBENLOG
						if ((hero2->typus != HERO_TYPE_NONE) &&
							(hero2->group_id == gs_active_group_id) &&
							!hero2->flags.dead &&
							(hero2 != hero))
						{
							signed int plog_r = random_schick(100);

							fix_plog_anst(hero2, DISEASE_ID_TOLLWUT, plog_r, 10);
							if (plog_r <= 10) {
								hero_gets_diseased(hero2, DISEASE_ID_TOLLWUT);
							}
						}
#else
						if ((hero2->typus != HERO_TYPE_NONE) &&
							(hero2->group_id == gs_active_group_id) &&
							!hero2->flags.dead &&
							(hero2 != hero) &&
							(random_schick(100) <= 10))
						{
							hero_gets_diseased(hero2, DISEASE_ID_TOLLWUT);
						}
#endif
					}

#if FIX_PROBENLOG
					j = dice_roll((disease_ptr->time_counter > 3 ? 3 : disease_ptr->time_counter), 6, 0);
					fix_plog_krank(hero, DISEASE_ID_TOLLWUT, 1, j, disease_ptr->time_counter, 0);
					sub_hero_le(hero, j);
#else
					sub_hero_le(hero, dice_roll((disease_ptr->time_counter > 3 ? 3 : disease_ptr->time_counter), 6, 0));
#endif

					disease_ptr->log_1 += 2;
					hero->attrib[ATTRIB_KK].current -= 2;

					if (disease_ptr->time_counter > 2) {

						rabies_frenzy(hero, hero_pos);

					} else {

						sprintf(g_dtp2, get_ttx(572), hero->alias); /* "%s SCHWINDEN DIE KRÄFTE!" */
						// "hero is losing some KK"
						GUI_output(g_dtp2);
					}
				}
			}

			/* RABIES / TOLLWUT: get better */
			if (disease_ptr->status == DISEASE_STATUS_RECOVER) {

				if (!disease_ptr->log_1) {

					disease_ptr->time_counter = 0;
					disease_ptr->status = DISEASE_STATUS_HEALTHY;
#if FIX_PROBENLOG
					fix_plog_krank(hero, DISEASE_ID_TOLLWUT, 7, 0, 0, 0);
#endif

				} else {
					sprintf(g_dtp2, get_ttx(573), hero->alias); /* "LANGSAM SCHAFFT ES %s WIEDER, KRAFT ZU SCHÖPFEN." */
					// "hero regains some KK"
					GUI_output(g_dtp2);

					disease_ptr->log_1--;
					hero->attrib[ATTRIB_KK].current++;
				}
			}

			/* increment day timer for all diseases */
			/* (Frostschaeden und die Genesung vom Schlachtfeldfieber enden nie von selbst;
			 *  nach 127 Tagen wird time_counter negativ) */
			for (j = 1; j <= 7; j++) {

				if (hero->disease[j].status != DISEASE_STATUS_HEALTHY) {
					/* Original-Bug? I think for some of the diseases, an overflow could theoretically happen. */
					hero->disease[j].time_counter++;
				}
			}

			/* kill hero if KK <= 0 */
			if (hero->attrib[ATTRIB_KK].current <= 0) {

				hero->attrib[ATTRIB_KK].current = hero->attrib[ATTRIB_KK].normal;

				sub_hero_le(hero, 5000);
			}

			/* kill hero if GE <= 0 */
			if (hero->attrib[ATTRIB_GE].current <= 0) {

				hero->attrib[ATTRIB_GE].current = hero->attrib[ATTRIB_GE].normal;

				sub_hero_le(hero, 5000);
			}
		}
	}
}
