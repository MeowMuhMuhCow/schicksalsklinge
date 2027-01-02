/*
 * seg102 - Gegnerzauber im Kampf
 *
 * Inhalt:    MON_cast_spell() prueft die AE des Gegners, wuerfelt die Probe
 *            (Eigenschaften des Gegners, ggf. + MR des Ziels, Zauberfertigkeit
 *            immer 0) und ruft den Handler aus g_mon_spellhandlers. Die
 *            mspell_*()-Handler sind die Gegnerfassungen von Verwandlung beenden,
 *            Bannbaladin, Boeser Blick, Horriphobus, Axxeleratus, Balsam, Blitz,
 *            Eisenrost, Fulminictus, Ignifaxius, Plumbumbarum, Saft Kraft,
 *            Armatrutz und Paralue. Hier liegen auch die globalen Zeiger auf
 *            Zauberer und Ziel, die alle Zauber benutzen.
 * Aufrufer:  Kampf-KI der Gegner (seg043, MON_cast_spell).
 * Daten:     g_mspell_ae_cost (Rueckmeldung wie g_spell_special_aecost in seg098),
 *            g_spelluser, g_spelltarget, g_spelluser_e, g_spelltarget_e,
 *            g_spelltest_result.
 * Besonders: mspell_balsam() heilt bei kleinem LE-Verlust zu viel und bei grossem
 *            gar nicht (BE markiert). mspell_armatrutz() erlaubt wie der
 *            Heldenzauber einen Punkt mehr, als die AE hergeben.
 *            MON_get_target_PA/RS werden nie aufgerufen.
 *
 * Uebersetzen: BCC.EXE -mlarge -O- -c -1 -Yo seg102.c
 */

#include <stdio.h>

#include "v302de.h"
#include "common.h"

#include "seg002.h"
#include "seg007.h"
#include "seg026.h"
#include "seg041.h"
#include "seg096.h"
#include "seg102.h"

#if FIX_0495
/* Fix 495: fuer Schuss- und Wurfwaffen gibt es keinen AT/PA-Wert, at_talent_bonus[7] ist schon ein fremdes Feld. Im
 * Nahkampf kaempft so ein Held waffenlos, also gilt der Zauber diesen Werten */
#define ATPA_TYPE(hero) ((hero)->weapon_type <= WEAPON_TYPE_ZWEIHAENDER ? (hero)->weapon_type : WEAPON_TYPE_WAFFENLOS)
#else
#define ATPA_TYPE(hero) hero->weapon_type
#endif

static signed int g_mspell_ae_cost = -1; // ds:0xaccc

signed int g_spelltest_result;			// ds:0xe5b2
struct enemy_sheet *g_spelltarget_e;		// ds:0xe5b4, Pointer to enemy
struct struct_hero *g_spelltarget;		// ds:0xe5b8
struct struct_hero *g_spelluser;		// ds:0xe5bc
struct enemy_sheet *g_spelluser_e;	// ds:0xe5c0

#if FIX_PROBENLOG
/* Puffer wie PLOG_MSPELL (Art 10, unten): hinterer Teil von g_dtp2 */
#define FIX_PLOG_MS16 ((signed int*)(g_dtp2 + 1200))

/* Probenlog (Art 9, Typ 16): Schaden durch einen Gegnerzauber (Fulminictus, Ignifaxius). Werte wie bei den
 * Heldenzaubern (seg098 FIG_do_spell_damage), Zauber ist hier die Nummer des Gegnerzaubers (1..14), Zaubernder 1.
 * Schaden, Feuerbann und Gardianum kommen aus den schon fuer Art 10 gefuellten Werten w[15], w[17], w[18].
 * Name: der getroffene Held (bei einem Gegner als Ziel leer). */
static void fix_probenlog_mschaden(const signed int damage)
{
	dsa_trace_enter(935, "seg102:fix_probenlog_mschaden");
	signed int plog_zs[10];

	if (FIX_PLOG_MS16[15] <= 0) {
		return;
	}
	plog_zs[0] = 16;
	plog_zs[1] = FIX_PLOG_MS16[1];
	plog_zs[2] = 1;
	plog_zs[3] = g_spelluser_e->monster_id;
	if (g_spelluser_e->target_object_id < 10) {
		plog_zs[4] = 1;
		plog_zs[5] = g_spelluser_e->target_object_id;
	} else {
		plog_zs[4] = 2;
		plog_zs[5] = g_enemy_sheets[g_spelluser_e->target_object_id - 10].monster_id;
	}
	plog_zs[6] = FIX_PLOG_MS16[15];
	plog_zs[7] = FIX_PLOG_MS16[17];
	plog_zs[8] = FIX_PLOG_MS16[18];
	plog_zs[9] = damage;
	fix_probenlog(9, (g_spelluser_e->target_object_id < 10) ? get_hero(g_spelluser_e->target_object_id - 1)->alias : (char*)0,
		10, plog_zs);
}
#endif

void MON_do_spell_damage(const signed int damage)
{
	dsa_trace_enter(936, "seg102:MON_do_spell_damage");
#if FIX_PROBENLOG
	fix_probenlog_mschaden(damage);
#endif
	if (damage > 0) {

		if (g_spelluser_e->target_object_id < 10) {
			/* target is a hero */

			/* set the pointer to the target */
			g_spelltarget = get_hero(g_spelluser_e->target_object_id - 1);

			/* do the damage */
			sub_hero_le(get_spelltarget(), damage);

			/* add a fight message */
			FIG_add_msg(8, damage);

			/* check if someone died */
			if (get_spelltarget()->flags.dead) {
				g_fig_target_dead = 1;
			}

		} else {
			/* target is an enemy */

			/* set the pointer to the target */
			g_spelltarget_e = &g_enemy_sheets[g_spelluser_e->target_object_id - 10];

			/* do the damage */
			FIG_damage_enemy(g_spelltarget_e, damage, 1);

			/* add a fight message */
			FIG_add_msg(11, damage);

			/* check if someone died */
			if (g_spelltarget_e->flags.dead) {
				g_fig_target_dead = 1;
			}
		}
	}
}

/* unused */
signed int MON_get_target_PA(void)
{
	dsa_trace_enter(937, "seg102:MON_get_target_PA");
	if (g_spelluser_e->target_object_id < 10) {
		/* target is a hero */

		/* set the pointer to the target */
		g_spelltarget =  get_hero(g_spelluser_e->target_object_id - 1);

		/* calc and return PA-value */
		return get_spelltarget()->pa_talent_bonus[get_spelltarget()->weapon_type] - get_spelltarget()->fight_atpa_mod;

	} else {
		/* target is an enemy */

		/* set the pointer to the target */
		g_spelltarget_e = &g_enemy_sheets[g_spelluser_e->target_object_id - 10];

		/* calc and return PA-value */
		return g_spelltarget_e->pa;
	}
}

/* unused */
signed int MON_get_target_RS(void)
{
	dsa_trace_enter(938, "seg102:MON_get_target_RS");
	if (g_spelluser_e->target_object_id < 10) {
		/* target is a hero */

		/* set the pointer to the target */
		g_spelltarget = get_hero(g_spelluser_e->target_object_id - 1);

		/* return RS-value */
		return get_spelltarget()->rs_bonus;

	} else {
		/* target is an enemy */

		/* set the pointer to the target */
		g_spelltarget_e = &g_enemy_sheets[g_spelluser_e->target_object_id - 10];

		/* return RS-value (berichtigt, vorher "PA-value") */
		return g_spelltarget_e->rs;
	}
}

/**
 * \brief   AE-Kosten eines Gegnerzaubers
 *
 * \param   half_cost   != 0: misslungen, halbe Kosten (vorher "flag"); variable Kosten
 *                      werden zu 5..10. Anders als get_spell_cost() ohne Mindestkosten 1.
 */
signed int MON_get_spell_cost(const signed int mspell_id, const signed int half_cost)
{
	dsa_trace_enter(939, "seg102:MON_get_spell_cost");
	signed char cost = g_mon_spell_descriptions[mspell_id].ae_cost;

	if (half_cost != 0) {

		cost = (cost == -1 ? random_interval(5, 10) : cost / 2);
	}

	return cost;
}


/**
 * \brief   talent test for enemy
 *
 * \param   enemy       pointer to an enemy sheet (Parametername berichtigt)
 * \param   attrib1     no of 1st attribute
 * \param   attrib2     no of 2nd attribute
 * \param   attrib3     no of 3rd attribute
 * \param   handicap    may be positive or negative. The higher the value, the harder the test.
 */
#if FIX_PROBENLOG
/* Probenlog (Art 10, Gegnerzauber): Puffer im hinteren Teil von g_dtp2 (1500 Byte, Kampf-Meldungen < 100 Byte),
 * belegt 0 Byte in DGROUP. Werte w[0..19]:
 * w[0] Gegnertyp Zauberer, w[1] Gegnerzauber (1..14), w[2] Zielart (0 = selbst, 1 = Held in name, 2 = Gegner),
 * w[3] Gegnertyp Ziel, w[4..6] Eigenschaften, w[7..9] Eigenschaftswerte, w[10] Zuschlag (MR),
 * w[11..13] 3x W20, w[14] Probenergebnis, w[15..19] Wirkung (Schaden, Endschaden, Feuerbann, Gardianum, Schildrest) */
#define PLOG_MSPELL ((signed int*)(g_dtp2 + 1200))

static void fix_probenlog_mspell(const struct enemy_sheet *enemy)
{
	dsa_trace_enter(940, "seg102:fix_probenlog_mspell");
	fix_probenlog(10,
		((enemy->target_object_id > 0) && (enemy->target_object_id < 10)) ?
			get_hero(enemy->target_object_id - 1)->alias : (char*)0,
		20, PLOG_MSPELL);
}

#endif

signed int MON_test_attrib3(const struct enemy_sheet *enemy, const signed int attrib1, const signed int attrib2, const signed int attrib3, signed char handicap)
/* called only from a single position, in MON_test_spell((struct struct_hero*)..) */
{

#ifndef M302de_FEATURE_MOD
	/* Feature mod 6: The implementation of the talent test logic differs from the original DSA2/3 rules.
	 * It is sometimes called the 'pool' variant, where '3W20 + handicap' is compared to the sum of the attributes.
	 * It is significantly easier than the original rule, where each individuall roll must be at most the corresponding attribute,
	 * where positive handicap must be used up during the process, and negative handicap may be used for compensation. */

	signed int randval;
	signed int attr_sum;

#if FIX_PROBENLOG
	PLOG_MSPELL[4] = attrib1;
	PLOG_MSPELL[5] = attrib2;
	PLOG_MSPELL[6] = attrib3;
	PLOG_MSPELL[7] = enemy->attrib[2 * attrib1 + 1];
	PLOG_MSPELL[8] = enemy->attrib[2 * attrib2 + 1];
	PLOG_MSPELL[9] = enemy->attrib[2 * attrib3 + 1];
	PLOG_MSPELL[10] = handicap;
	PLOG_MSPELL[11] = random_schick(20);
	PLOG_MSPELL[12] = random_schick(20);
	PLOG_MSPELL[13] = random_schick(20);
	randval = PLOG_MSPELL[11] + PLOG_MSPELL[12] + PLOG_MSPELL[13] + handicap;
	attr_sum = PLOG_MSPELL[7] + PLOG_MSPELL[8] + PLOG_MSPELL[9];
	PLOG_MSPELL[14] = attr_sum - randval + 1;

	return PLOG_MSPELL[14];
#else
	randval = dice_roll(3, 20, handicap);

	attr_sum = enemy->attrib[2 * attrib1 + 1] + enemy->attrib[2 * attrib2 + 1] + enemy->attrib[2 * attrib3 + 1];

	return attr_sum - randval + 1;
#endif
#else
	/* Here, the original DSA2/3 talent test logic is implemented.
	 * WARNING: This makes talent tests and spell casting (on both sides), and thus the game, significantly harder!
	 * Note that we are not implementing the DSA4 rules, where tests with a positive handicap are yet harder. */
	signed int randval;
	signed int i;
	signed int nr_rolls_1 = 0;
	signed int nr_rolls_20 = 0;
	signed int fail = 0;
	signed int attrib[3];

	attrib[0] = enemy->attrib[2 * attrib1 + 1];
	attrib[1] = enemy->attrib[2 * attrib2 + 1];
	attrib[2] = enemy->attrib[2 * attrib3 + 1];

#if !defined(__BORLANDC__)
	D1_INFO(" (%s %d/%s %d/%s %d) ->",
		names_attrib[attrib1], attrib[0],
		names_attrib[attrib2], attrib[1],
		names_attrib[attrib3], attrib[2]);
#endif

	for (i = 0; i < 3; i++) {

		randval = random_schick(20);

#if !defined(__BORLANDC__)
		D1_INFO(" W20 = %d;", randval);
#endif

		if (randval == 20) {
			if (++nr_rolls_20 == 2) {
#if !defined(__BORLANDC__)
				D1_INFO(" -> UNGLUECKLICH nicht bestanden\n");
#endif
				return -99;
			}
		}

		if (randval == 1) {
			if (++nr_rolls_1 == 2) {
#if !defined(__BORLANDC__)
				D1_INFO(" -> GLUECKLICH bestanden\n");
#endif
				return 99;
			}
		}

		if (!fail) {
			randval -= attrib[i];
			if (handicap <= 0) {
				if (randval > 0) {
					if (randval > -handicap) {
						fail = 1;
#if !defined(__BORLANDC__)
						D1_INFO(" zu hoch!");
#endif
					} else  {
						handicap += randval;
					}
				}
			}
			if (handicap > 0) {
				if (randval > 0) {
					fail = 1;
#if !defined(__BORLANDC__)
					D1_INFO(" zu hoch!");
#endif
				} else {
					handicap += randval;
					if (handicap < 0) {
						handicap = 0;
					}
				}
			}
		}
	}
	if (fail || (handicap > 0)) {
#if !defined(__BORLANDC__)
		D1_INFO(" -> nicht bestanden.\n");
#endif
		return 0;
	} else {
#if !defined(__BORLANDC__)
		D1_INFO(" -> bestanden mit %d.\n",-handicap);
#endif
		return 1 - handicap;
	}
#endif
}


/* called only from a single position, in MON_cast_spell(..) */
/* Name irrefuehrend: prueft einen Gegnerzauber (Probe + MR des Ziels), kein Talent */
signed int MON_test_spell(const struct enemy_sheet *enemy, const signed int mspell_id, signed char handicap)
{
	dsa_trace_enter(941, "seg102:MON_test_spell");
	struct mon_spell_description *desc = &g_mon_spell_descriptions[mspell_id];

	/* depends on MR */
	if (desc->vs_mr) {

		/* add MR */
		handicap += (enemy->target_object_id >= 10 ?	g_enemy_sheets[enemy->target_object_id - 10].mr : get_hero(enemy->target_object_id - 1)->mr);
	}

	/* check if the spell has a valid ID */
	if ((mspell_id >= 1) && (mspell_id <= 14)) {

#if !defined(__BORLANDC__)
		D1_INFO("Gegnerischer Zauber %s Probe %+d", names_mspell[mspell_id], handicap);
#endif

		/* TODO: balancing problem: enemy spells are always cast with talent value 0 */
		return MON_test_attrib3(enemy, desc->attrib1, desc->attrib2, desc->attrib3, handicap);
	}

	return 0;
}

void MON_sub_ae(struct enemy_sheet *enemy, signed int ae)
{
	dsa_trace_enter(942, "seg102:MON_sub_ae");
	if (!enemy->flags.dead) {

		enemy->ae -= ae;

		if (enemy->ae < 0) {
			enemy->ae = 0;
		}
	}
}

signed int MON_cast_spell(struct enemy_sheet* enemy, signed char handicap)
{
	dsa_trace_enter(943, "seg102:MON_cast_spell");
	signed int mspell_id;
	signed int retval;
	signed int cost;
	void (*func)(void);
	signed int tx_file_bak;

	mspell_id = enemy->mspell_id;

	if (mspell_id > 0) {

		cost = MON_get_spell_cost(mspell_id, 0);

		/* check AE */
		if (enemy->ae < cost) {
			return -1;
		}

#if FIX_PROBENLOG
		{
			signed int i;

			for (i = 0; i < 20; i++) {
				PLOG_MSPELL[i] = 0;
			}
			PLOG_MSPELL[0] = enemy->monster_id;
			PLOG_MSPELL[1] = mspell_id;
			if ((enemy->target_object_id > 0) && (enemy->target_object_id < 10)) {
				PLOG_MSPELL[2] = 1;
			} else if (enemy->target_object_id >= 10) {
				if (&g_enemy_sheets[enemy->target_object_id - 10] == enemy) {
					PLOG_MSPELL[2] = 0;
					PLOG_MSPELL[3] = enemy->monster_id;
				} else {
					PLOG_MSPELL[2] = 2;
					PLOG_MSPELL[3] = g_enemy_sheets[enemy->target_object_id - 10].monster_id;
				}
			}
		}
#endif

		g_spelltest_result = MON_test_spell(enemy, mspell_id, handicap);

		if ((g_spelltest_result <= 0) || (gs_ingame_timers[INGAME_TIMER_RONDRA_NO_SPELLS] > 0)) {

			/* spell failed */
			MON_sub_ae(enemy, MON_get_spell_cost(mspell_id, 1));
#if FIX_PROBENLOG
			if (g_spelltest_result > 0) {
				PLOG_MSPELL[15] = -9;
			}
			fix_probenlog_mspell(enemy);
#endif

			return 0;

		} else {

			g_spelluser_e = enemy;

			g_mspell_ae_cost = -1;

			/* terminate output string */
			*g_dtp2 = '\0';

			tx_file_bak = g_tx_file_index;

			load_tx(ARCHIVE_FILE_SPELLTXT_LTX);

			func = g_mon_spellhandlers[mspell_id];
			func();

			if ((tx_file_bak != -1) && (tx_file_bak != ARCHIVE_FILE_SPELLTXT_LTX)) {

				load_tx(tx_file_bak);
			}

			retval = 1;

			if (!g_mspell_ae_cost) {

				retval = -1;

			} else if (g_mspell_ae_cost == -2) {

				MON_sub_ae(enemy, MON_get_spell_cost(mspell_id, 1));

				retval = 0;

			} else if (g_mspell_ae_cost != -1) {

				MON_sub_ae(enemy, g_mspell_ae_cost);

			} else {
				MON_sub_ae(enemy, cost);
			}
#if FIX_PROBENLOG
			if (mspell_id == MONSTER_SPELL_BALSAM) {
				PLOG_MSPELL[15] = g_mspell_ae_cost;
			} else if (mspell_id == MONSTER_SPELL_EISENROST) {
				PLOG_MSPELL[15] = (*g_dtp2 != '\0');
			} else if (mspell_id == MONSTER_SPELL_SAFT_KRAFT_MONSTERMACHT) {
				PLOG_MSPELL[15] = 5;
				PLOG_MSPELL[16] = g_mspell_ae_cost;
			} else if ((mspell_id == MONSTER_SPELL_BLITZ) || (mspell_id == MONSTER_SPELL_PLUMBUMBARUM)) {
				PLOG_MSPELL[15] = 3;
			} else if ((mspell_id == MONSTER_SPELL_BANNBALADIN) || (mspell_id == MONSTER_SPELL_BOESER_BLICK) ||
				(mspell_id == MONSTER_SPELL_HORRIPHOBUS) || (mspell_id == MONSTER_SPELL_AXXELERATUS) ||
				(mspell_id == MONSTER_SPELL_PARALUE))
			{
				PLOG_MSPELL[15] = 1;
			}
			fix_probenlog_mspell(enemy);
#endif

			return retval;
		}
	} else {
		return 0;
	}
}

/**
 * \brief can undo 'petrified' and 'mushroom'-effects on enemies
 */
void mspell_verwandlung(void)
{
	dsa_trace_enter(944, "seg102:mspell_verwandlung");
	/* set pointer to an enemy target */
	g_spelltarget_e = &g_enemy_sheets[g_spelluser_e->target_object_id - 10];

	if (g_spelltarget_e->flags.petrified) {

		/* set the spellcosts */
		g_mspell_ae_cost = 5 * random_schick(10);

		if (g_spelluser_e->ae < g_mspell_ae_cost) {
			/* if not enough AE, all AE will be consumed, without further effect */
			g_mspell_ae_cost = g_spelluser_e->ae;
#if FIX_PROBENLOG
			PLOG_MSPELL[15] = -1;
#endif
		} else {
			/* unset 'petrified' flag */
			g_spelltarget_e->flags.petrified = 0;
#if FIX_PROBENLOG
			PLOG_MSPELL[15] = 1;
#endif

			/* prepare message */
			sprintf(g_dtp2,	get_tx(114), (uint8_t*)GUI_name_inflect_with_article( /* "%s IST NICHT LÄNGER VERSTEINERT." */
				INFLECT_DEFINITE_ARTICLE | INFLECT_SINGULAR | INFLECT_1ST_CASE,
				g_spelltarget_e->monster_id,
				INFLECT_NAME_TYPE_MONSTER
			));
		}

	} else if (g_spelltarget_e->flags.mushroom) {

		/* set the spellcosts */
		g_mspell_ae_cost = 5 * random_schick(10);

		if (g_spelluser_e->ae < g_mspell_ae_cost) {
			/* if not enough AE, all AE will be consumed, without further effect */
			g_mspell_ae_cost = g_spelluser_e->ae;
#if FIX_PROBENLOG
			PLOG_MSPELL[15] = -1;
#endif
		} else {
			/* unset 'mushroom' flag */
			g_spelltarget_e->flags.mushroom = 0;
#if FIX_PROBENLOG
			PLOG_MSPELL[15] = 2;
#endif

			g_mspell_unmushroom_flag = 1;
		}
	} else {
		g_mspell_ae_cost = 2;
	}
}

void mspell_bannbaladin(void)
{
	dsa_trace_enter(945, "seg102:mspell_bannbaladin");
	/* set pointer to hero target */
	g_spelltarget = get_hero(g_spelluser_e->target_object_id - 1);

	/* set the flag */
	get_spelltarget()->flags.tame = 1;

	/* prepare message */
	sprintf(g_dtp2, get_tx(115), get_spelltarget()->alias); /* "%s GREIFT NICHT LÄNGER AN." */
}

void mspell_boeser_blick(void)
{
	dsa_trace_enter(946, "seg102:mspell_boeser_blick");
	/* set pointer to hero target */
	g_spelltarget = get_hero(g_spelluser_e->target_object_id - 1);

	/* set the flag */
	get_spelltarget()->flags.renegade = 1;

	/* prepare message */
	sprintf(g_dtp2, get_tx(116), get_spelltarget()->alias); /* "%s IST VERZAUBERT, UND WIRD DIE EIGENE GRUPPE ANGREIFEN!" */
}

void mspell_horriphobus(void)
{
	dsa_trace_enter(947, "seg102:mspell_horriphobus");
	/* set pointer to hero target */
	g_spelltarget = get_hero(g_spelluser_e->target_object_id - 1);

	/* set the flag */
	get_spelltarget()->flags.scared = 1; /* set 'scared' flag */
	get_spelltarget()->flags.renegade = 0; /* unset 'renegade' flag */

	/* prepare message */
	sprintf(g_dtp2, get_tx(117), get_spelltarget()->alias); /* "%s IST TOTAL VERÄNGSTIGT UND FLIEHT!" */
}

void mspell_axxeleratus(void)
{
	dsa_trace_enter(948, "seg102:mspell_axxeleratus");
	/* set pointer to an enemy target */
	g_spelltarget_e = &g_enemy_sheets[g_spelluser_e->target_object_id - 10];

	/* #Attacks + 1 */
	g_spelltarget_e->attacks++;

	/* AT + 1 */
	g_spelltarget_e->at += 1;

	/* PA + 1 */
	g_spelltarget_e->pa += 1;

	/* BP * 2 */
	g_spelltarget_e->bp = 2 * g_spelltarget_e->bp;

}

void mspell_balsam(void)
{
	dsa_trace_enter(949, "seg102:mspell_balsam");
	signed int le;

	/* set pointer to an enemy target */
	g_spelltarget_e = &g_enemy_sheets[g_spelluser_e->target_object_id - 10];

#if !FIX_0036
	/* Original-Bug:
	 * very strange behavior.
	 * If LE loss is less then 14, 7 LE will be healed, price AE = LE.
	 * If not enouh AE available, number of healed LE is lowered accordingly.
	 *
	 * Problem 1: For LE loss < 7, LE may be healed above max.
	 * Problem 2: For LE loss >=14, no effect. No healing.
	 *
	 * Hard to guess what the intended behavior was. */

	g_mspell_ae_cost = 0;

	le = (g_spelltarget_e->le_orig - g_spelltarget_e->le) / 2; /* half of the missing LE */

	if (le) {
		if (le < 7) {
			/* AE costs are at least 7 */
			g_mspell_ae_cost = 7;
		}
		if (g_spelluser_e->ae < g_mspell_ae_cost) {
			/* not enough AE: heal only that many LE as the spellcaster has AE available */
			g_mspell_ae_cost = g_spelluser_e->ae;
		}
		g_spelltarget_e->le += g_mspell_ae_cost;
	}
#else
	/* Fix 36: halben Verlust, mindestens 7, hoechstens bis zum Maximum heilen (Bright-Eyes-Fix)
	 * Let's do it this way:
	 * Heal (missing LE)/2 LE, but at least 7, as long as it won't be healed above max.
	 * If not enouh AE available, number of healed LE is lowered accordingly. */
	le = g_spelltarget_e->le_orig - g_spelltarget_e->le; /* missing LE */
	if (le >= 16) {
		le /= 2;
	} else if (le > 7) {
		le = 7;
	}
	if (g_spelluser_e->ae < le) {
		le = g_spelluser_e->ae;
	}

	g_mspell_ae_cost = le;
	g_spelltarget_e->le += le;
#endif
}

void mspell_blitz(void)
{
	dsa_trace_enter(950, "seg102:mspell_blitz");
	if (g_spelluser_e->target_object_id < 10) {
		/* target is a hero */

		/* set the pointer to the target */
		g_spelltarget = get_hero(g_spelluser_e->target_object_id - 1);

		/* set blitz timer to 3 rounds */
		get_spelltarget()->blind_timer = 3;

		/* prepare message */
		sprintf(g_dtp2, get_tx(86), get_spelltarget()->alias); /* "%s IST GEBLENDET." */
	} else {
		/* target is an enemy */

		/* set the pointer to the target */
		g_spelltarget_e = &g_enemy_sheets[g_spelluser_e->target_object_id - 10];

		/* set blitz timer to 3 rounds */
		g_spelltarget_e->blind = 3;

		/* prepare message */
		sprintf(g_dtp2,	get_tx(85), (uint8_t*)GUI_name_inflect_with_article( /* "%s IST GEBLENDET." */
			INFLECT_DEFINITE_ARTICLE | INFLECT_SINGULAR | INFLECT_1ST_CASE,
			g_spelltarget_e->monster_id,
			INFLECT_NAME_TYPE_MONSTER
		));
	}
}

#if FIX_0390
/* Fix 390: unzerbrechliche Waffen (Zauberstab, Hexenbesen, magische Orknase, magisches Kurzschwert, Grimring) zerbrechen
 * nicht durch Eisenrost, ein falscher Bruchfaktor (Curians Stab: bf 5) wird dabei auf -99 berichtigt */
static signed int fix_unbreakable_weapon(struct inventory *p)
{
	dsa_trace_enter(951, "seg102:fix_unbreakable_weapon");
	signed int item_id = p->item_id;

	if ((item_id == ITEM_ID_ZAUBERSTAB) || (item_id == ITEM_ID_HEXENBESEN) || (item_id == ITEM_ID_ORKNASE__MAGIC) ||
		(item_id == ITEM_ID_KURZSCHWERT__MAGIC) || (item_id == ITEM_ID_DAS_SCHWERT_GRIMRING))
	{
		p->bf = -99;
		return 1;
	}

	return 0;
}
#endif

void mspell_eisenrost(void)
{
	dsa_trace_enter(952, "seg102:mspell_eisenrost");
	signed int item_id;

	if (g_spelluser_e->target_object_id < 10) {
		/* target is a hero */

		/* set the pointer to the target */
		g_spelltarget = get_hero(g_spelluser_e->target_object_id - 1);

		item_id = get_spelltarget()->inventory[HERO_INVENTORY_SLOT_RIGHT_HAND].item_id;

		if (!item_id) {

			/* target hero has no weapon */
			g_mspell_ae_cost = 2;

		} else if (!get_spelltarget()->inventory[HERO_INVENTORY_SLOT_RIGHT_HAND].flags.broken) {

#if !FIX_0390
			if (get_spelltarget()->inventory[HERO_INVENTORY_SLOT_RIGHT_HAND].bf > 0) {
#else
			/* Fix 390: unzerbrechliche Waffen zerbrechen nicht (bf > 0 bleibt Bedingung) */
			if ((get_spelltarget()->inventory[HERO_INVENTORY_SLOT_RIGHT_HAND].bf > 0) &&
				!fix_unbreakable_weapon(&get_spelltarget()->inventory[HERO_INVENTORY_SLOT_RIGHT_HAND])) {
#endif

				get_spelltarget()->inventory[HERO_INVENTORY_SLOT_RIGHT_HAND].flags.broken = 1;

				/* prepare message */
				sprintf(g_dtp2,	get_tx(92), (uint8_t*)GUI_name_inflect_with_article( /* "%s VON %s IST ZERBROCHEN!" */
					INFLECT_DEFINITE_ARTICLE | INFLECT_SINGULAR | INFLECT_1ST_CASE,
					item_id,
					INFLECT_NAME_TYPE_ITEM
				), get_spelltarget()->alias);

			} else {
				g_mspell_ae_cost = -2;
			}
		}

	} else {
		/* target is an enemy */

		/* set the pointer to the target */
		g_spelltarget_e = &g_enemy_sheets[g_spelluser_e->target_object_id - 10];

		/* if weapon is not broken */
		if (!g_spelltarget_e->weapon_broken) {

			/* set weapon broken */
			g_spelltarget_e->weapon_broken = 1;

			/* prepare message */
			sprintf(g_dtp2,	get_tx(91), (uint8_t*)GUI_name_inflect_with_article( /* "%s MUSS AB JETZT MIT BLOSSEN HÄNDEN KÄMPFEN!" */
				INFLECT_DEFINITE_ARTICLE | INFLECT_SINGULAR | INFLECT_1ST_CASE,
				g_spelltarget_e->monster_id,
				INFLECT_NAME_TYPE_MONSTER
			));
		}
	}
}

#if FIX_0192 || FIX_0213
/* Fix 192/213: Schutz eines Helden gegen feindliche Fulminictus/Ignifaxius.
 * Feuerbann: halbiert den Feuerschaden (Loesungsbuch, so auch in Sternenschweif); Gardianum: der Schild der Gruppe faengt Schaden ab, bis er verbraucht ist. */
static signed int fix_hero_spell_protect(signed int damage, const signed int fire)
{
	dsa_trace_enter(953, "seg102:fix_hero_spell_protect");
	if (g_spelluser_e->target_object_id < 10) {
#if FIX_0213
		if (fire && get_hero(g_spelluser_e->target_object_id - 1)->fireban) {
#if FIX_PROBENLOG
			PLOG_MSPELL[17] = damage - (damage / 2);
#endif
			damage /= 2;
		}
#endif
#if FIX_0192
		if (gs_gardianum_used_ae > 0) {
			if (gs_gardianum_used_ae >= damage) {
#if FIX_PROBENLOG
				PLOG_MSPELL[18] = damage;
#endif
				gs_gardianum_used_ae -= damage;
				damage = 0;
			} else {
#if FIX_PROBENLOG
				PLOG_MSPELL[18] = gs_gardianum_used_ae;
#endif
				damage -= gs_gardianum_used_ae;
				gs_gardianum_used_ae = 0;
			}
#if FIX_PROBENLOG
			PLOG_MSPELL[19] = gs_gardianum_used_ae;
#endif
		}
#endif
	}
#if FIX_PROBENLOG
	PLOG_MSPELL[16] = damage;
#endif
	return damage;
}
#endif

void mspell_fulminictus(void)
{
	dsa_trace_enter(954, "seg102:mspell_fulminictus");
	signed int damage;

	/* roll 3W6 */
	damage = dice_roll(3, 6, 0);

	/* add the level of the spelluser */
	damage += g_spelluser_e->level;

	/* adjust damage */
	if (g_spelluser_e->ae < damage) {
		damage = g_spelluser_e->ae;
	}

#if FIX_PROBENLOG
	PLOG_MSPELL[15] = PLOG_MSPELL[16] = damage;
#endif
	/* do the damage */
#if !FIX_0192
	MON_do_spell_damage(damage);
#else
	/* Fix 192: der Gardianum-Schild faengt ab, die AE zahlt der Gegner trotzdem */
	MON_do_spell_damage(fix_hero_spell_protect(damage, 0));
#endif

	/* set the cost */
	g_mspell_ae_cost = damage;
}

void mspell_ignifaxius(void)
{
	dsa_trace_enter(955, "seg102:mspell_ignifaxius");
	signed int damage;
	signed int level;
	signed int rs_malus;
	signed int hero_pos;
	signed int mod_slot;
	struct inventory *p_armor;

	/* get the level of the spelluser */
	level = g_spelluser_e->level;

	/* roll the damage: damage = level * W6 */
	damage = dice_roll(level, 6, 0);

	/* damage must not exceed AE of the spelluser */
	if (g_spelluser_e->ae < damage) {
		damage = g_spelluser_e->ae;
	}

#if FIX_PROBENLOG
	PLOG_MSPELL[15] = PLOG_MSPELL[16] = damage;
#endif
#if !(FIX_0192 || FIX_0213)
	/* do the damage */
	MON_do_spell_damage(damage);

	/* calc RS malus */
	rs_malus = damage / 10;
#else
	/* Fix 192/213: Feuerbann oder Gardianum schuetzen; ganz abgewehrt -> keine Nebenwirkungen, AE zahlt der Gegner trotzdem */
	g_mspell_ae_cost = damage;
	rs_malus = fix_hero_spell_protect(damage, 1);
	if ((rs_malus == 0) && (damage > 0)) {
#if FIX_PROBENLOG
		/* ganz abgefangen: MON_do_spell_damage() wird nicht aufgerufen, darum die Zeile Typ 16 hier */
		fix_probenlog_mschaden(0);
#endif
		*g_dtp2 = '\0';
		return;
	}
	MON_do_spell_damage(rs_malus);
	rs_malus = rs_malus / 10;
#endif

	if (g_spelluser_e->target_object_id < 10) {
		/* target is a hero */

		/* get the position of the target hero */
		hero_pos = g_spelluser_e->target_object_id - 1;

		/* set the pointer to the target */
		g_spelltarget = get_hero(hero_pos);

		/* pointer to the armor of the target hero */
		p_armor = (struct inventory*)&get_spelltarget()->inventory[HERO_INVENTORY_SLOT_BODY];

		if ((p_armor->item_id != ITEM_ID_NONE) && (rs_malus != 0)) {

			/* adjust rs_malus such that the RS of the worn body armor won't be negative */
			if ((p_armor->rs_lost + rs_malus) > g_armor_stats_table[g_itemsdat[p_armor->item_id].item_type_stats_id].rs)
			{
				rs_malus = g_armor_stats_table[g_itemsdat[p_armor->item_id].item_type_stats_id].rs - p_armor->rs_lost;
			}

			p_armor->rs_lost = p_armor->rs_lost + rs_malus;

			get_spelltarget()->rs_bonus = get_spelltarget()->rs_bonus - rs_malus;
		}

		/* AT - level / 2 */
		mod_slot = get_free_mod_slot();
		set_mod_slot(mod_slot, HOURS(1), (uint8_t*)&get_spelltarget()->at_talent_bonus[ATPA_TYPE(get_spelltarget())], -level / 2, (signed char)hero_pos);

		/* PA - level / 2 */
		mod_slot = get_free_mod_slot();
		set_mod_slot(mod_slot, HOURS(1), (uint8_t*)&get_spelltarget()->pa_talent_bonus[ATPA_TYPE(get_spelltarget())], -level / 2, (signed char)hero_pos);

	} else {
		/* target is an enemy */

		/* set the pointer to the target */
		g_spelltarget_e = &g_enemy_sheets[g_spelluser_e->target_object_id - 10];

		/* subtract RS malus */
		g_spelltarget_e->rs = g_spelltarget_e->rs - rs_malus;

		/* AT - level / 2 */
		g_spelltarget_e->at = g_spelltarget_e->at - level / 2;

		/* PA - level / 2 */
		g_spelltarget_e->pa = g_spelltarget_e->pa - level / 2;
	}

	/* terminate output string */
	*g_dtp2 = '\0';
	g_mspell_ae_cost = damage;
}

void mspell_plumbumbarum(void)
{
	dsa_trace_enter(956, "seg102:mspell_plumbumbarum");
	signed int mod_slot;
	signed int hero_pos;

	if (g_spelluser_e->target_object_id < 10) {
		/* target is a hero */

		/* get the position of the target hero */
		hero_pos = g_spelluser_e->target_object_id - 1;

		/* set the pointer to the target */
		g_spelltarget = get_hero(hero_pos);

		/* AT - 3 for 1 hour (der Heldenzauber wirkt nur 5 Kampfrunden) */
		mod_slot = get_free_mod_slot();
		set_mod_slot(mod_slot, HOURS(1), (uint8_t*)&get_spelltarget()->at_talent_bonus[ATPA_TYPE(get_spelltarget())], -3, (signed char)hero_pos);

		/* prepare message */
		sprintf(g_dtp2, get_tx(94), get_spelltarget()->alias); /* "%sS ATTACKE SINKT UM 3 PUNKTE!" */
	} else {
		/* target is an enemy */

		/* set the pointer to the target */
		g_spelltarget_e = &g_enemy_sheets[g_spelluser_e->target_object_id - 10];

		/* AT - 3 */
		g_spelltarget_e->at = g_spelltarget_e->at - 3;

		/* prepare message */
		sprintf(g_dtp2,	get_tx(95), (uint8_t*)GUI_name_inflect_with_article( /* "DIE ATTACKE %s SINKT UM 3 PUNKTE!" */
			INFLECT_DEFINITE_ARTICLE | INFLECT_SINGULAR | INFLECT_2ND_CASE,
			g_spelltarget_e->monster_id,
			INFLECT_NAME_TYPE_MONSTER
		));
	}
}

void mspell_saft_kraft(void)
{
	dsa_trace_enter(957, "seg102:mspell_saft_kraft");
	/* set the pointer to the target */
	g_spelltarget_e = &g_enemy_sheets[g_spelluser_e->target_object_id - 10];

	/* AT + 5 */
	g_spelltarget_e->at = g_spelltarget_e->at + 5;

	/* PA - 5 */
	g_spelltarget_e->pa = g_spelltarget_e->pa - 5;

	/* damage + 5 */
	g_spelltarget_e->saftkraft = g_spelltarget_e->saftkraft + 5;

	/* set spellcost */
	g_mspell_ae_cost = random_schick(20);
}

void mspell_armatrutz(void)
{
	dsa_trace_enter(958, "seg102:mspell_armatrutz");
	signed int i;
	signed int rs_bonus;

	/* Original-Fehler (wie Armatrutz der Helden, seg101): i ist die kleinste Zahl mit
	 * i * i >= AE, der Bonus bis i kann also mehr AE kosten, als der Gegner hat;
	 * MON_sub_ae() kappt dann bei 0. */
	i = 0;
#if FIX_0207
	/* Fix 207: groesster Bonus, dessen Quadrat die AE nicht uebersteigt */
	while ((i * i) <= g_spelluser_e->ae) {
		i++;
	}
	--i;
#else
	while ((i * i) < g_spelluser_e->ae) {
		i++;
	}
#endif

	rs_bonus = random_interval(1, i);

	/* set spellcost */
	g_mspell_ae_cost = rs_bonus * rs_bonus;

	/* RS + rs_bonus */
	g_spelluser_e->rs = g_spelluser_e->rs + rs_bonus;
#if FIX_PROBENLOG
	PLOG_MSPELL[15] = rs_bonus;
	PLOG_MSPELL[16] = g_mspell_ae_cost;
#endif
}

void mspell_paralue(void)
{
	dsa_trace_enter(959, "seg102:mspell_paralue");
	if (g_spelluser_e->target_object_id >= 10) {
		/* target is an enemy */

		/* set the pointer to the target */
		g_spelltarget_e = &g_enemy_sheets[g_spelluser_e->target_object_id - 10];

		/* set 'petrified' flag */
		g_spelltarget_e->flags.petrified = 1;

		/* prepare message */
		sprintf(g_dtp2,	get_tx(103), (uint8_t*)GUI_name_inflect_with_article( /* "%s IST VERSTEINERT!" */
			INFLECT_DEFINITE_ARTICLE | INFLECT_SINGULAR | INFLECT_1ST_CASE,
			g_spelltarget_e->monster_id,
			INFLECT_NAME_TYPE_MONSTER
		));
	} else {
		/* target is a hero */

		/* set the pointer to the target */
		g_spelltarget = get_hero(g_spelluser_e->target_object_id - 1);

		/* set the flag */
		get_spelltarget()->flags.petrified = 1;

		/* prepare message */
		sprintf(g_dtp2, get_tx(103), get_spelltarget()->alias); /* "%s IST VERSTEINERT!" */
	}
}
