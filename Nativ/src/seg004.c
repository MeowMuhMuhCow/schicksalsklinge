/*
 * seg004 - Grafik-Grundfunktionen, Timer-Interrupt, Animationen, Statusbalken, Sonnenuhr
 *
 * Inhalt:    Haengt timer_isr() in den Timer-Interrupt (INT 8). Der Interrupt zaehlt die Spielzeit
 *            (do_timers), spielt die Animationen der Ortsbilder ab und aktualisiert LE/AE-Balken,
 *            Reisekarte, Sonnenuhr und Treffer-Splashes. Dazu kommen Linien, Rahmen, Rechtecke,
 *            Bildkopien (do_pic_copy), Mauszeiger zeichnen/sichern, Paletten und das Warten auf
 *            den vertikalen Strahlruecklauf.
 * Aufrufer:  nahezu alle Bildschirm-Module; timer_isr() vom Timer-Interrupt.
 * Daten:     g_wallclock_pos_y (Bahn von Sonne/Mond, 81 Werte), Paletten der Sonnenuhr fuer Tag/Nacht,
 *            Zustand der Animationsbereiche (g_ani_area_*).
 * Besonders: draw_wallclock(): Position bis 84, Tabelle nur 81 Eintraege (Original-Bug, siehe dort).
 *            do_v_line()/do_fill_rect() hatten irrefuehrende Parameternamen (jetzt korrigiert).
 *            unused_ega_set_mode..6 setzen EGA-Register und werden nie aufgerufen.
 *
 * Uebersetzen: BCC.EXE -mlarge -O- -c -1 -Y seg004.c
 */

#include <string.h>

#if defined(__BORLANDC__)
#include <DOS.H>
#else
#include <unistd.h>
#endif

#include "v302de.h"
#include "common.h"

#include "seg002.h"
#include "seg004.h"
#include "seg008.h"
#if !defined(__BORLANDC__)
#include "vgalib.h"
#endif

static int16_t g_ani_busy = 0; // ds:0x4a90
int16_t g_pic_copy_flag = 0; // ds:0x4a92
static uint16_t  g_status_bar_colors[2] = { 0xf0, 0xf9 }; // ds:0x4a94, {le_color, 0, ae_color, 0} (= 2 Woerter: LE-Farbe, AE-Farbe)
static unsigned char g_unkn_035[2] = { 0, 0 }; // ds:0x4a98
static int8_t  g_status_page_hunger_max_counter = 0; // ds:0x4a9a
static int8_t  g_status_page_hunger_max_color = 0; // ds:0x4a9b
static int8_t  g_status_page_thirst_max_counter = 0; // ds:0x4a9c
static int8_t  g_status_page_thirst_max_color = 0; // ds:0x4a9d
static signed int g_wallclock_pos = 0; // ds:0x4a9e, position of sun/moon
int8_t g_wallclock_pos_y[81]; // ds:0x4aa0
static uint8_t g_wallclock_palette_day[3][3] = { { 0x10, 0x14, 0x3c }, { 0x00, 0x08, 0x38 }, { 0x00, 0x08, 0x34 } }; // ds:0x4af1
static uint8_t g_wallclock_palette_night[3][3] = { { 0x00, 0x00, 0x1a }, { 0x00, 0x00, 0x18 }, { 0x00, 0x00, 0x1c } }; // ds:0x4afa
static struct uint8_t_3 g_color_pal_white = { 0x3f, 0x3f, 0x3f }; // ds:0x4b03, {0x3f,0x3f,0x3f}
static struct uint8_t_32_3 g_palette_allblack = { { 0 } }; // ds:0x4b06


int32_t g_timer_tick_counter;			// ds:0xe234, zaehlt die Timer-Ticks (nur fuer unused_gfx_spinlock())
signed int g_ani_change_dir[10];	// ds:0xe238
signed int g_ani_area_status[10];	// ds:0xe24c
signed int g_ani_area_timeout[10]; 	// ds:0xe260
#if defined(__BORLANDC__)
void interrupt far (*g_bc_timer)(__CPPARGS);	// ds:0xe274
#endif


#if defined(__BORLANDC__)
/* static prototype */
void interrupt timer_isr(void);
#endif

/* sichert den alten Timer-Interrupt (INT 8) und haengt timer_isr() ein */
#if !defined(__BORLANDC__)
signed int g_native_timer_active = 0;
#endif

void save_and_set_timer(void)
{
	dsa_trace_enter(143, "seg004:save_and_set_timer");
#if defined(__BORLANDC__)
	g_bc_timer = getvect(8);
	setvect(8, (void interrupt far(*)(__CPPARGS))timer_isr);
#else
	g_native_timer_active = 1;
#endif
}

void set_timer(void)
{
	dsa_trace_enter(144, "seg004:set_timer");
#if defined(__BORLANDC__)
	setvect(8, (void interrupt far(*)(__CPPARGS))timer_isr);
#else
	g_native_timer_active = 1;
#endif
}

void reset_timer(void)
{
	dsa_trace_enter(145, "seg004:reset_timer");
#if defined(__BORLANDC__)
	setvect(8, (void interrupt far(*)(__CPPARGS))g_bc_timer);
#else
	g_native_timer_active = 0;
#endif
}

/**
 * \brief   zeigt das geladene Ortsbild (Animation) und startet die Animation
 *
 * \param   mode        Bits 0..6: 0 = zeichnen und starten, 1 = nur zeichnen, 2 = nur starten;
 *                      Bit 7 gesetzt: g_ani_unknown_flag = 0 (hiess v1)
 */
void init_ani(uint16_t mode)
{
	dsa_trace_enter(146, "seg004:init_ani");
	signed int i;

	if (g_current_ani == -1)
		return;

	if ((mode & 0x7f) != 2) {
		for (i = 0; i < 10; i++) {
			g_ani_area_timeout[i] = 0;
			g_ani_area_status[i] = -1;
			g_ani_change_dir[i] = 1;
		}

		if (mode & 0x80)
			g_ani_unknown_flag = 0;
		else
			g_ani_unknown_flag = 1;

#if !FIX_ZEIGER || !defined(__BORLANDC__)
		call_mouse_bg();
#endif

#if FIX_0492
		/* Fix 492: erst das alte Bild loeschen, sonst steht es kurz mit schwarzem Boden da */
		do_fill_rect(g_vga_memstart, g_ani_posx, g_ani_posy, g_ani_posx + g_ani_width - 1, g_ani_posy + g_ani_height - 1, 0);
#endif
		clear_ani_pal();

		/* set flag for pic_copy() */
		g_pic_copy_flag = 1;

		/* set upper left coordinates */
		g_pic_copy.x1 = g_ani_posx;
		g_pic_copy.y1 = g_ani_posy;

		/* set lower right coordinates */
		g_pic_copy.x2 = g_ani_posx + g_ani_width - 1;
		g_pic_copy.y2 = g_ani_posy + g_ani_height - 1;

		/* copy pointer */
		g_pic_copy.src = g_ani_main_ptr;

		/* copy the main ani picture */
		do_pic_copy(1);

		set_ani_pal((uint8_t*)g_ani_palette);

		/* reset flag for pic_copy() */
		g_pic_copy_flag = 0;

#if !FIX_ZEIGER || !defined(__BORLANDC__)
		call_mouse();
#endif
	}

	if ((mode & 0x7f) != 1) {
		wait_for_vsync();
		g_ani_enabled = 1;
	}

	wait_for_vsync();
}

void disable_ani(void)
{
	dsa_trace_enter(147, "seg004:disable_ani");
	g_ani_enabled = 0;
}

/* startet die Animation und wartet, bis sie einmal durchgelaufen ist (timer_isr() loescht g_ani_busy) */
void init_ani_busy_loop(const signed int mode)
{
	dsa_trace_enter(148, "seg004:init_ani_busy_loop");
	/* set lock */
	g_ani_busy = 1;

	init_ani(mode);

	 while (g_ani_busy) {
#if !defined(__BORLANDC__)
		wait_for_vsync();
#endif
	 }
}

void clear_ani(void)
{
	dsa_trace_enter(149, "seg004:clear_ani");
	signed int i;
	signed int j;

	g_ani_width = 0;
	g_ani_height = 0;
	g_ani_areacount = 0;
	g_ani_main_ptr = NULL;
	g_ani_palette = NULL;

	for (i = 0; i < 10; i++) {

		g_ani_area_table[i].x = 0;
		g_ani_area_table[i].y = 0;
		g_ani_area_table[i].width = 0;
		g_ani_area_table[i].height = 0;
		g_ani_area_table[i].cyclic = 0;
		g_ani_area_table[i].pics = 0;
		g_ani_area_table[i].changes = 0;
		g_ani_area_table[i].name[4] = '\0';

		for (j = 0; j < 20; j++) {
			g_ani_area_table[i].pics_tab[j] = NULL;
		}

		for (j = 0; j < 42; j++) {
			g_ani_area_table[i].changes_tb[j].pic = 0;
			g_ani_area_table[i].changes_tb[j].duration = 0;
		}
	 }
}

#if defined(__BORLANDC__)
void interrupt timer_isr(void)
#else
void timer_isr(void)
#endif
{
	signed int i;
	signed int areacount;
#if !FIX_ZEIGER || !defined(__BORLANDC__)
	signed char flag;
#endif
	struct ani_area *ptr;
	struct struct_pic_copy pic_copy_bak;

	/* TODO: unused feature */
	g_timer_tick_counter += 1;

	g_random_schick_seed2++;

	if (g_random_schick_seed2 < 0) {
		g_random_schick_seed2 = 0;
	}

	if (g_autofight && (bioskey(1) || g_mouse1_event2)) {

		g_autofight = 2;
		g_mouse1_event2 = 0;
	}

#if defined(__BORLANDC__)
	restart_midi_playback_IRQ();
#endif

	if (g_delay_timer) {
		g_delay_timer--;
	}

	/* another timer used in fights */
	/* (Anzeigedauer des Kampfsterns, siehe fight_printer() in seg005) */
	if ((g_fig_star_timer > 0) && g_fig_continue_print && g_fig_star_printed)
	{
		--g_fig_star_timer;
	}

	if (!g_freeze_timers) {
		do_timers();
	}

#if FIX_ZEIGER && defined(__BORLANDC__)
	if (!g_mouse_locked) {
		update_status_bars();
		update_travelmap();
		update_wallclock();
		dec_splash();
	}

	if (g_ani_enabled && !g_mouse_locked) {
#else
	update_status_bars();
	update_travelmap();
	update_wallclock();
	dec_splash();

	if (g_ani_enabled) {
#endif

#if defined(__BORLANDC__)
		/* disable interrupts */
		asm { cli; }
#endif

		g_pic_copy_rect.y1 = g_ani_posy;
		g_pic_copy_rect.x1 = g_ani_posx;
		g_pic_copy_rect.y2 = g_ani_posy + 135;
		g_pic_copy_rect.x2 = g_ani_posx + 208;
		pic_copy_bak = g_pic_copy;

		areacount = g_ani_areacount;

		if (!areacount && g_ani_busy) {

			g_ani_enabled = 0;
			g_ani_busy = 0;
		}

		for (i = 0; i < areacount; i++) {

			ptr = &g_ani_area_table[i];

			if (ptr->changes) {

				g_ani_area_timeout[i] -= 5;

				if (g_ani_area_timeout[i] <= 0) {

					g_ani_area_status[i] += g_ani_change_dir[i];

					if (g_ani_area_status[i] == ptr->changes) {

						if (ptr->cyclic) {
							g_ani_change_dir[i] = -1;
							g_ani_area_status[i]--;
						} else {
							g_ani_area_status[i] = 0;
						}

						if (g_ani_busy) {
							g_ani_enabled = 0;
							g_ani_busy = 0;
							break;
						}
					}

					if (!g_ani_area_status[i] && ptr->cyclic)
					{
						g_ani_change_dir[i] = 1;
					}

					g_ani_area_timeout[i] = 2 * ptr->changes_tb[g_ani_area_status[i]].duration;

#if !FIX_ZEIGER || !defined(__BORLANDC__)
					flag = 0;

					if ((g_mouse_posx >= g_ani_posx) &&
						(g_ani_posx + g_ani_width >= g_mouse_posx) &&
						(g_mouse_posy >= g_ani_posy) &&
						(g_ani_posy + g_ani_height >= g_mouse_posy))
					{
						flag = 1;
						call_mouse_bg();
					}
#endif

					/* set screen coordinates */
					g_pic_copy.x1 = g_ani_posx + ptr->x;
					g_pic_copy.y1 =	g_ani_posy + ptr->y;
					g_pic_copy.x2 = g_ani_posx + ptr->x + ptr->width - 1;
					g_pic_copy.y2 = g_ani_posy + ptr->y + ptr->height - 1;
					g_pic_copy.src = ptr->pics_tab[ptr->changes_tb[g_ani_area_status[i]].pic - 1];

					do_pic_copy(1);

#if !FIX_ZEIGER || !defined(__BORLANDC__)
					if (flag != 0) {
						call_mouse();
						flag = 0;
					}
#endif
				}
			}
		}

		g_pic_copy = pic_copy_bak;
		g_pic_copy_rect.y1 = 0;
		g_pic_copy_rect.x1 = 0;
		g_pic_copy_rect.y2 = 200 - 1;
		g_pic_copy_rect.x2 = 320 - 1;

#if defined(__BORLANDC__)
		/* enable interrupts */
		asm { sti; }
#endif
	}

#if defined(__BORLANDC__)
	/* call the old timer ISR */
	((void interrupt far(*)(__CPPARGS))g_bc_timer)();
#endif
}

#if defined(__BORLANDC__)
#if !FIX_ZEIGER
/* wartet auf den naechsten Timer-Tick; wird nie aufgerufen */
static void unused_gfx_spinlock(void)
{
	int32_t v = g_timer_tick_counter;

	while (v == g_timer_tick_counter) { ; }
}
#endif
#endif

void update_status_bars(void)
{
	dsa_trace_enter(150, "seg004:update_status_bars");
	signed int i;
	struct struct_hero *hero;

	g_unused_spinlock_flag = 0;

	if (g_update_statusline) {

		if (g_pp20_index == ARCHIVE_FILE_ZUSTA_UK) {
			/* in the status menu */

			hero = get_hero(g_status_page_hero);

			/* adjust hunger to 100% */
			if (hero->hunger >= 100) {
				hero->hunger = g_status_page_hunger = 100;
			}

			/* adjust thirst to 100% */
			if (hero->thirst >= 100) {
				hero->thirst = g_status_page_thirst = 100;
			}

			/* hunger and thirst are at 100% */
			if ((g_status_page_hunger == 100) && (g_status_page_thirst == 100)) {
				g_status_page_hunger_max_counter = g_status_page_thirst_max_counter;
				g_status_page_hunger_max_color = g_status_page_thirst_max_color;
			}

#if !defined(__BORLANDC__)
			//CPU_CLI();
#else
			asm { cli };
#endif

			if (g_status_page_hunger == 100) {

				if (g_status_page_hunger_max_counter++ == 25) {

					g_status_page_hunger_max_color ^= 1;

					call_mouse_bg();

					for (i = 0; i < 6; i++) {
						do_h_line(g_vga_memstart, 260, 310, i + 36, g_status_page_hunger_max_color ? 9 : 10);
					}

					call_mouse();

					g_status_page_hunger_max_counter = 0;
				}

			} else if (hero->hunger != g_status_page_hunger) {

				g_status_page_hunger = hero->hunger;

				call_mouse_bg();

				for (i = 0; i < 6; i++) {
						do_h_line(g_vga_memstart, 260, g_status_page_hunger / 2 + 260, i + 36, 9);
						do_h_line(g_vga_memstart, g_status_page_hunger / 2 + 260, 310, i + 36, 10);
				}

				call_mouse();
			}

			if (g_status_page_thirst == 100) {

				if (g_status_page_thirst_max_counter++ == 25) {

					g_status_page_thirst_max_color ^= 1;

					call_mouse_bg();

					for (i = 0; i < 6; i++) {
						do_h_line(g_vga_memstart, 260, 310, i + 43, g_status_page_thirst_max_color ? 11 : 12);
					}

					call_mouse();

					g_status_page_thirst_max_counter = 0;
				}

			} else if (hero->thirst != g_status_page_thirst) {

				g_status_page_thirst = hero->thirst;

				call_mouse_bg();

				for (i = 0; i < 6; i++) {
					do_h_line(g_vga_memstart, 260, g_status_page_thirst / 2 + 260, i + 43, 11);
					do_h_line(g_vga_memstart, g_status_page_thirst / 2 + 260, 310, i + 43, 12);
				}

				call_mouse();
			}

#if !defined(__BORLANDC__)
			//CPU_STI();
#else
			asm { sti };
#endif
		} else if (g_pp20_index == ARCHIVE_FILE_PLAYM_UK) {

			/* in the screen with the playmask */

			for (i = 0; i <= 6; i++) {

				if (get_hero(i)->typus != HERO_TYPE_NONE) {

					hero = get_hero(i);

					/* draw LE bars */
					if ((g_char_status_bars[i][1] != hero->le) ||
						(g_char_status_bars[i][0] != hero->le_max))
					{
						draw_bar(0, i, hero->le, hero->le_max, 0);
						g_char_status_bars[i][0] = hero->le_max;
						g_char_status_bars[i][1] = hero->le;
					}

					/* draw AE bars */
					if ((g_char_status_bars[i][3] != hero->ae) ||
						(g_char_status_bars[i][2] != hero->ae_max))
					{
						draw_bar(1, i, hero->ae, hero->ae_max, 0);
						g_char_status_bars[i][2] = hero->ae_max;
						g_char_status_bars[i][3] = hero->ae;
					}
				} else {
					if (g_char_status_bars[i][0]) {
						draw_bar(0, i, 0, 0, 0);
						g_char_status_bars[i][0] = g_char_status_bars[i][1] = 0;
					}

					if (g_char_status_bars[i][2]) {
						draw_bar(1, i, 0, 0, 0);
						g_char_status_bars[i][2] = g_char_status_bars[i][3] = 0;
					}
				}
			}
		}
	}
}

/**
 * \brief   draws a bar to visualize LE or AE
 *
 * \param   type        type of bar, 0 = LE / 1 = AE
 * \param   hero        number of hero when mode is zero
 * \param   pts_cur     current points
 * \param   pts_max     maximum points
 * \param   mode        0 on game mask, 1 in fight
 */
/* Remark:
	It should be used, either hero or mode is zero,
	since in fight mode only the active hero is shown.
 */
void draw_bar(const signed int type, const signed int hero, const signed int pts_cur, const signed int pts_max, const signed int mode)
{
	dsa_trace_enter(151, "seg004:draw_bar");
	signed int i;
	signed int y_min;
	signed int x;
	signed int filled; /* Hoehe des gefuellten Teils in Pixeln (hiess lost) */
	uint8_t* dst;

#if FIX_ZEIGER && defined(__BORLANDC__)
	signed int hide_mouse = (mode == 0) && zeiger_ueber_rect(0, 158, 319, 188);
	if (hide_mouse)
		call_mouse_bg();
#else
	if (mode == 0)
		call_mouse_bg();
#endif

	if (mode == 0) {
		x = g_hero_pic_posx[hero] + type * 4 + 34;
		y_min = 188;
		dst = g_vga_memstart;
	} else {
		x = type * 4 + 36;
		y_min = 42;
		dst = (uint8_t*)g_renderbuf_ptr;
	}

	if (pts_cur == 0) {
		/* draw 4 black vertical lines */
		/* (es sind 3 Linien, i < 3) */
		for (i = 0; i < 3; i++) {
			do_v_line(dst, x + i, y_min - 30, y_min, 0);
		}
	} else {
		if (pts_cur == pts_max) {
			/* draw 4 full lines in the color of the type */
			/* (es sind 3 Linien, i < 3) */
			for (i = 0; i < 3; i++) {
				do_v_line(dst, x + i, y_min - 30, y_min, g_status_bar_colors[type]);
			}
		} else {
			filled = 30;
			filled *= pts_cur;
			filled /= pts_max;

			if (filled == 0) {
				filled = 1;
			}

			/* draw visible part */
			for (i = 0; i < 3; i++) {
				do_v_line(dst, x + i, y_min - filled, y_min, g_status_bar_colors[type]);
			}

			/* draw black part */
			for (i = 0; i < 3; i++) {
				do_v_line(dst, x + i, y_min - 30, y_min - filled - 1, 0);
			}
		}
	}

#if FIX_ZEIGER && defined(__BORLANDC__)
	if (hide_mouse) {
		call_mouse();
	}
#else
	if (mode == 0) {
		call_mouse();
	}
#endif
}

/**
 * \brief   kopiert ein Bild der Groesse width x height nach (x,y); Farbe 0 ist durchsichtig
 *
 *          (Parameter hiessen n und m)
 */
void restore_rect(uint8_t *dst, uint8_t *src, const signed int x, const signed int y, const signed char width, const signed char height)
{
	dsa_trace_enter(152, "seg004:restore_rect");
	signed int i;
	signed int j;
	signed char c;
	uint8_t* p;

	call_mouse_bg();

	p = dst;
	p += y * 320 + x;

	for (i = 0; i < height; p += 320, i++) {
		for (j = 0; j < width; j++) {
			c = *src++;
			if (c)
				*(p + j) = c;
		}
	}

	call_mouse();
}

/**
 * \brief   entpackt ein RLE-Bild (0x7f, Anzahl, Farbe) nach (x,y)
 *
 * \param   mode        2 = Farbe 0 ist durchsichtig, sonst wird alles gezeichnet (hiess v1)
 */
void restore_rect_rle(uint8_t *dst, uint8_t *src, const signed int x, const signed int y, const signed char width, const signed char height, const signed int mode)
{
	dsa_trace_enter(153, "seg004:restore_rect_rle");
	signed int si;
	signed int di;
	signed int i;
	signed char c;
	unsigned char cnt;
	signed char tmp;
	uint8_t *p = dst;

	p += y * 320 + x;
	call_mouse_bg();

	for (i = 0; i < height; p += 320, i++) {

		si = 0;
		while (si < width) {
			if ((c = *src++) == 0x7f) {
				cnt = *src++;
				tmp = *src++;
				if (tmp || mode != 2)
					for (di = 0; di < cnt; di++)
						*(p + si + di) = tmp;
				si += cnt;
				continue;
			}
			if (c || mode != 2)
				*(p + si) = c;
			si++;
		}
	}

	call_mouse();
}

/* zeichnet die Maske des aktuellen Mauszeigers in Farbe 0xff direkt in den Bildschirmspeicher */
void mouse_cursor_draw(void)
{
	dsa_trace_enter(154, "seg004:mouse_cursor_draw");
	register signed int mask;
	signed int x;
	signed char i;
	signed char j;
	uint8_t *dst;
	uint16_t *mouse_cursor;
	signed int y;
	signed int width;
	signed int height;

	dst = g_vga_memstart;
	mouse_cursor = &g_current_cursor->mask[0];

	x = g_mouse_posx - g_mouse_pointer_offsetx;
	y = g_mouse_posy - g_mouse_pointer_offsety;

	width = height = 16;

	if (x > 304)
		width = 320 - x;

	if (y > 184)
		height = 200 - y;

	dst += y * 320 + x;

	for (i = 0; i < height; dst += 320, i++) {

		mask = *(mouse_cursor++);

		for (j = 0; j < width; j++)
			if ((0x8000 >> j) & mask)
				*(dst + j) = 0xff;
	}
}

void mouse_save_bg(void)
{
	dsa_trace_enter(155, "seg004:mouse_save_bg");
	uint8_t *src;
	signed int realpos_x;
	signed int realpos_y;
	signed int realwidth;
	signed int realheight;
	signed int delta_y;
	signed int delta_x;

	src = g_vga_memstart;

	realpos_x = g_mouse_posx - g_mouse_pointer_offsetx;
	realpos_y = g_mouse_posy - g_mouse_pointer_offsety;

	realwidth = realheight = 16;

	if (realpos_x > 304) {
		realwidth = 320 - realpos_x;
	}

	if (realpos_y > 184) {
		realheight = 200 - realpos_y;
	}

	src += realpos_y * 320 + realpos_x;

	for (delta_y = 0; delta_y < realheight; src += 320, delta_y++) {
		for (delta_x = 0; delta_x < realwidth; delta_x++) {
			g_mouse_bg_bak[delta_y * 16 + delta_x] = *(src + delta_x);
		}
	}
}

void restore_mouse_bg(void)
{
	dsa_trace_enter(156, "seg004:restore_mouse_bg");
	signed int delta_y;
	signed int realpos_x;
	signed int delta_x;

	uint8_t *dst;
	signed int realpos_y;
	signed int realwidth;
	signed int realheight;


	/* gfx memory */
	dst = g_vga_memstart;
	realpos_x = g_mouse_posx_bak - g_mouse_pointer_offsetx_bak;
	realpos_y = g_mouse_posy_bak - g_mouse_pointer_offsety_bak;
	realwidth = realheight = 16;

	if (realpos_x > 320 - 16)
		realwidth = 320 - realpos_x;

	if (realpos_y > 200 - 16)
		realheight = 200 - realpos_y;

	dst += realpos_y * 320 + realpos_x;

	for (delta_y = 0; delta_y < realheight; dst += 320, delta_y++)
		for (delta_x = 0; delta_x < realwidth; delta_x++)
			*(dst + delta_x) = g_mouse_bg_bak[16 * delta_y + delta_x];
}

void load_wallclock_nvf(void)
{
	dsa_trace_enter(157, "seg004:load_wallclock_nvf");
	struct nvf_extract_desc nvf;
	signed int handle; /* REMARK: reused differently */

	handle = load_archive_file(ARCHIVE_FILE_OBJECTS_NVF);
	read_archive_file(handle, g_renderbuf_ptr, 2000);
	close(handle);

	nvf.src = g_renderbuf_ptr;
	nvf.compression_type = 0;
	nvf.width = &handle;
	nvf.height = &handle;

	/* sky background */
	nvf.dst = g_objects_nvf_buf;
	nvf.image_num = 12;
	process_nvf_extraction(&nvf);

	/* mountains */
	nvf.dst = g_objects_nvf_buf + 0x683;
	nvf.image_num = 13;
	process_nvf_extraction(&nvf);

	/* sun */
	nvf.dst = g_objects_nvf_buf + 0xcaf;
	nvf.image_num = 14;
	process_nvf_extraction(&nvf);

	/* moon */
	nvf.dst = g_objects_nvf_buf + 0xcef;
	nvf.image_num = 15;
	process_nvf_extraction(&nvf);

	/* shift palette by 0xe0 */
	array_add(g_objects_nvf_buf, 0xd3f, 0xe0, 2);
}

void update_wallclock(void)
{
	dsa_trace_enter(158, "seg004:update_wallclock");
	signed int night;
	int32_t d;

	if ((g_wallclock_update) && ((g_pp20_index == ARCHIVE_FILE_PLAYM_UK) || (g_pp20_index == ARCHIVE_FILE_KARTE_DAT)) && !g_dialogbox_lock) {

		if ((gs_day_timer >= HOURS(7)) && (gs_day_timer <= HOURS(19))) {
			/* day */
			d = gs_day_timer - HOURS(7);
		} else {
			if (gs_day_timer < HOURS(7)) {
				/* morning */
				d = gs_day_timer + HOURS(5);
			} else {
				/* evening */
				d = gs_day_timer + HOURS(-19);
			}
		}

		/* d ist hoechstens HOURS(12) = 64800, d / 771 also bis 84; g_wallclock_pos_y hat aber nur 81 Werte */
#if FIX_0282
		/* Fix 282: Teiler 810 = HOURS(12) / 80, die Positionen bleiben in 0..80 */
		if (((d / 810L) != g_wallclock_pos) || g_wallclock_redraw) {
#else
		if (((d / 771L) != g_wallclock_pos) || g_wallclock_redraw) {
#endif

			g_wallclock_redraw = 0;
			night = ((gs_day_timer >= HOURS(7)) && (gs_day_timer <= HOURS(19))) ? 0 : 1;
#if FIX_0282
			draw_wallclock((signed int)(d / 810), night);
			g_wallclock_pos = d / 810;
#else
			draw_wallclock((signed int)(d / 771), night);
			g_wallclock_pos = d / 771;
#endif
		}
	}
}

/**
 * \brief   draws the clock in day- or nighttime
 *
 * \param   pos         position of the sun/moon
 * \param   night       0 = day / 1 = night
 *
 */
void draw_wallclock(signed int pos, const signed int night)
{
	dsa_trace_enter(159, "seg004:draw_wallclock");
	signed int y;
	signed int mouse_updated;
	struct struct_rect rect_bak;
	struct struct_pic_copy pic_copy_bak;

	mouse_updated = 0;

	/* make backups */
	pic_copy_bak = g_pic_copy;
	rect_bak = g_pic_copy_rect;

	/* set pointer */
	g_pic_copy.dst = g_vga_memstart;

	/* calculate y value */
	/* Original-Bug: off-by-one with pos > 80 */
	/* Genauer: pos reicht bis 84 (Teiler 771 in update_wallclock() zu klein, richtig waere 810).
	 * Fuer pos 81..84 werden die Bytes von g_wallclock_palette_day gelesen (16, 20, 60, 0):
	 * Sonne/Mond rutschen in der letzten knappen halben Stunde vor 7 bzw. 19 Uhr nach unten, verschwinden und stehen bei 84 kurz ganz oben. */
#if defined(__BORLANDC__)
	y = g_wallclock_y + g_wallclock_pos_y[pos];
#else
	y = g_wallclock_y + g_wallclock_pos_y[pos > 80 ? 80 : (pos < 0 ? 0 : pos)];
#endif

	/* calculate x value */
	pos += g_wallclock_x - 2;

	/* set window */
	g_pic_copy_rect.y1 = g_wallclock_y;
	g_pic_copy_rect.x1 = g_wallclock_x;
	g_pic_copy_rect.y2 = g_wallclock_y + 22;
	g_pic_copy_rect.x2 = g_wallclock_x + 78;

	/* set palette (night/day) */
#if !defined(__BORLANDC__)
	set_palette((uint8_t*)(!night ? &g_wallclock_palette_day : &g_wallclock_palette_night), 0xfa, 3);
#else
	set_palette((uint8_t*)MK_FP(_DS, (!night ? FP_OFF(g_wallclock_palette_day) : FP_OFF(g_wallclock_palette_night))), 0xfa, 3);
#endif

	/* check if mouse is in that window */
	if (is_mouse_in_rect(g_wallclock_x - 6,	g_wallclock_y - 6, g_wallclock_x + 85, g_wallclock_y + 28))
	{
			call_mouse_bg();
			mouse_updated = 1;
	}

	/* set coordinates */
	g_pic_copy.x1 = g_wallclock_x;
	g_pic_copy.y1 = g_wallclock_y;
	g_pic_copy.x2 = g_wallclock_x + 78;
	g_pic_copy.y2 = g_wallclock_y + 20;
	g_pic_copy.src = g_objects_nvf_buf;

	/* draw backgroud */
	do_pic_copy(2);

	/* set coordinates */
	g_pic_copy.x1 = pos;
	g_pic_copy.y1 = y;
	g_pic_copy.x2 = pos + 7;
	g_pic_copy.y2 = y + 6;
	g_pic_copy.src = (!night ? (g_objects_nvf_buf + 0xcaf) : (g_objects_nvf_buf + 0xcef));

	/* draw sun/moon */
	do_pic_copy(2);


	/* set coordinates */
	g_pic_copy.x1 = g_wallclock_x;
	g_pic_copy.y1 = g_wallclock_y + 3;
	g_pic_copy.x2 = g_wallclock_x + 78;
	g_pic_copy.y2 = g_wallclock_y + 22;
	g_pic_copy.src = g_objects_nvf_buf + 0x683;

	/* draw backgroud */
	do_pic_copy(2);

	/* restore structure */
	g_pic_copy_rect = rect_bak;

	/* happens in travel mode */
	if (g_pp20_index == ARCHIVE_FILE_KARTE_DAT) {

		/* set coordinates */
		g_pic_copy.x1 = g_wallclock_x - 5;
		g_pic_copy.y1 = g_wallclock_y - 4;
		g_pic_copy.x2 = g_wallclock_x + 85;
		g_pic_copy.y2 = g_wallclock_y + 28;
		g_pic_copy.src = g_buffer9_ptr + 0x4650L;

		/* draw backgroud */
		do_pic_copy(2);
	}

	if (mouse_updated != 0) {
		call_mouse();
	}

	/* restore gfx */
	g_pic_copy = pic_copy_bak;
}

/**
 * \brief   adds op to each element of an array
 *
 * \param   dst         pointer to array
 * \param   len         length of array
 * \param   op          operator
 * \param   flag        if 2, op will not be added if array element is 0
 */
void array_add(uint8_t *dst, const signed int len, const signed int op, const signed int flag)
{
	dsa_trace_enter(160, "seg004:array_add");
	signed int i;

	for (i = 0; i < len; i++) {

		if (flag == 2) {
			if (dst[i] != 0) {
				dst[i] += op;
			}
		} else {
			dst[i] += op;
		}
	}
}

void schick_set_video(void)
{
	dsa_trace_enter(161, "seg004:schick_set_video");
	struct uint8_t_3 pal_white = g_color_pal_white;

#if defined(__BORLANDC__)
	set_video_mode(0x13);
	set_color((uint8_t*)&pal_white, 0xff);
#else
	sdl_init_video();
	set_color((uint8_t*)&pal_white, 0xff);
#endif
}

void schick_reset_video(void)
{
	dsa_trace_enter(162, "seg004:schick_reset_video");
#if defined(__BORLANDC__)
	set_video_mode(g_video_mode_bak);
	set_video_page(g_video_page_bak);
#else
	sdl_exit_video();
#endif
}

void clear_ani_pal(void)
{
	dsa_trace_enter(163, "seg004:clear_ani_pal");
	struct uint8_t_32_3 pal = g_palette_allblack;

	wait_for_vsync();

	/* REMARK: memset would be better */
	set_palette((uint8_t*)&pal, 0, 0x20);
}

void set_ani_pal(uint8_t *pal)
{
	dsa_trace_enter(164, "seg004:set_ani_pal");
	wait_for_vsync();
	set_palette(pal, 0, 0x20);
}

#if defined(__BORLANDC__) && !FIX_ZEIGER
/* a bunch of EGA routines */
/* alle nie aufgerufen: ega1 = Grafik-Modusregister (3CEh/5), ega2 = Map Mask (3C4h/2),
 * ega3 = Set/Reset (3CEh/0), ega4 = Enable Set/Reset (3CEh/1), ega5 = Read Map Select (3CEh/4),
 * ega6 = Bit Mask (3CEh/8) */

void unused_ega_set_mode(unsigned char a)
{
	dsa_trace_enter(165, "seg004:unused_ega_set_mode");
	outportb(0x3ce, 5);
	outportb(0x3cf, a);
}

void unused_ega_map_mask(unsigned char a)
{
	dsa_trace_enter(166, "seg004:unused_ega_map_mask");
	outportb(0x3c4, 2);
	outportb(0x3c5, a);
}

void unused_ega_set_reset(unsigned char a)
{
	dsa_trace_enter(167, "seg004:unused_ega_set_reset");
	outportb(0x3ce, 0);
	outportb(0x3cf, a);
}

void unused_ega_enable_set_reset(unsigned char a)
{
	dsa_trace_enter(168, "seg004:unused_ega_enable_set_reset");
	outportb(0x3ce, 1);
	outportb(0x3cf, a);
}

void unused_ega_read_map(unsigned char a)
{
	dsa_trace_enter(169, "seg004:unused_ega_read_map");
	outportb(0x3ce, 4);
	outportb(0x3cf, a);
}

void unused_ega_bit_mask(unsigned char a)
{
	dsa_trace_enter(170, "seg004:unused_ega_bit_mask");
	outportb(0x3ce, 8);
	outportb(0x3cf, a);
}

#endif

void do_h_line(uint8_t* ptr, signed int x1, signed int x2, const signed int y, const signed char color)
{
	dsa_trace_enter(171, "seg004:do_h_line");
	signed int tmp;
	signed int count;
	uint8_t* dst;

	if (x1 == x2)
		return;

	if (x1 > x2) {
		tmp = x1;
		x1 = x2;
		x2 = tmp;
	}

	count = x2 - x1 + 1;
	dst = y * 320 + x1 + ptr;

	draw_h_line(dst, count, color);
}

/**
 * \brief   zeichnet eine senkrechte Linie
 *
 *          (Parameter hiessen y, x1, x2; tatsaechlich sind es die Spalte und die Zeilen)
 *
 * \param   x           Spalte
 * \param   y1          erste Zeile
 * \param   y2          letzte Zeile
 */
void do_v_line(uint8_t* ptr, const signed int x, signed int y1, signed int y2, const signed char color)
{
	dsa_trace_enter(172, "seg004:do_v_line");
	signed int tmp;
	signed int count;
	uint8_t* dst;

	if (y1 == y2)
		return;

	if (y1 > y2) {
		tmp = y2;
		y2 = y1;
		y1 = tmp;
	}

	count = y2 - y1 + 1;
	dst = y1 * 320 + x + ptr;

#if defined(__BORLANDC__)
	draw_h_spaced_dots(dst, count, color, 320);
#else
	{
		const int off = y1 * 320 + x;
		if ((off < 0) || (off >= 320 * 200)) return;
		draw_h_spaced_dots(dst, count, color, 320);
		sdl_forced_update();
	}
#endif
}

void do_border(uint8_t* dst, const signed int x1, const signed int y1, const signed int x2, const signed int y2, const signed char color)
{
	dsa_trace_enter(173, "seg004:do_border");
	call_mouse_bg();
	do_h_line(dst, x1, x2, y1, color);
	do_h_line(dst, x1, x2, y2, color);
	do_v_line(dst, x1, y1, y2, color);
	do_v_line(dst, x2, y1, y2, color);
	call_mouse();
}

/**
 * \brief   kopiert g_pic_copy.src nach g_pic_copy.dst in das Rechteck (x1,y1)-(x2,y2), beschnitten auf g_pic_copy_rect
 *
 * \param   mode        0 = einfach kopieren, 1 = Animationsmodus (Farben ab 0xc8 bleiben stehen),
 *                      2 = Farbe 0 durchsichtig, 3 = Quelle ist ein 320 Pixel breites Bild ab (v1, v2)
 *          (v3, v4 werden von pic_copy() nicht benutzt)
 */
void do_pic_copy(const signed int mode)
{
	dsa_trace_enter(174, "seg004:do_pic_copy");
	signed int x1;
	signed int y1;
	signed int x2;
	signed int y2;
	signed int v1;
	signed int v2;
	signed int v3;
	signed int v4;
	signed int width;
	signed int height;
	uint8_t *src;
	uint8_t* dst;
#if FIX_ZEIGER && defined(__BORLANDC__)
	signed int active;
	uint8_t bak[256];
#endif

	x1 = g_pic_copy.x1;
	y1 = g_pic_copy.y1;
	x2 = g_pic_copy.x2;
	y2 = g_pic_copy.y2;

	v1 = g_pic_copy.v1;
	v2 = g_pic_copy.v2;
	v3 = g_pic_copy.v3;
	v4 = g_pic_copy.v4;

	width = x2 - x1 + 1;
	height = y2 - y1 + 1;

	src = g_pic_copy.src;
	dst = g_pic_copy.dst;

#if FIX_ZEIGER && defined(__BORLANDC__)
	active = zeiger_puffer(mode, bak, 0);
#endif
	pic_copy(dst, x1, y1, x2, y2, v1, v2, v3, v4, width, height, src, mode);
#if FIX_ZEIGER && defined(__BORLANDC__)
	if (active) {
		zeiger_puffer(mode, bak, 1);
	}
#endif
#if !defined(__BORLANDC__)
	sdl_forced_update();
#endif
}

/* kopiert das Rechteck (x1,y1)-(x2,y2) aus g_pic_copy.dst (Bildschirm) nach g_pic_copy.src (Gegenrichtung zu do_pic_copy) */
void do_save_rect(void)
{
	dsa_trace_enter(175, "seg004:do_save_rect");
	signed int x1,y1;
	signed int width,height;
	signed int x2,y2;
	uint8_t* src;
	uint8_t* dst;

	x1 = g_pic_copy.x1;
	y1 = g_pic_copy.y1;

	x2 = g_pic_copy.x2;
	y2 = g_pic_copy.y2;

	src = g_pic_copy.src;
	dst = g_pic_copy.dst;

	dst += y1 * 320 + x1;
	width = x2 - x1 + 1;
	height = y2 - y1 + 1;

#if defined(__BORLANDC__)
	save_rect(FP_SEG(dst), FP_OFF(dst), src, width, height);
#else
	save_rect(dst, src, width, height);
#endif
}

/* fuellt das Rechteck (x,y)-(x2,y2) mit color (x2/y2 hiessen w/h, sind aber Koordinaten, keine Masse) */
void do_fill_rect(uint8_t* dst, const signed int x, const signed int y, const signed int x2, const signed int y2, const signed int color)
{
	dsa_trace_enter(176, "seg004:do_fill_rect");
	signed int width = x2 - x + 1;
	signed int height = y2 - y + 1;
#if FIX_ZEIGER && defined(__BORLANDC__)
	signed int hide_mouse = (FP_SEG(dst) == FP_SEG(g_vga_memstart)) && zeiger_ueber_rect(x, y, x2, y2);
#endif

	dst += y * 320 + x;

#if FIX_ZEIGER && defined(__BORLANDC__)
	if (hide_mouse) call_mouse_bg();
	fill_rect(FP_SEG(dst), FP_OFF(dst), color, width, height);
	if (hide_mouse) call_mouse();
#else
	call_mouse_bg();
#if defined(__BORLANDC__)
	fill_rect(FP_SEG(dst), FP_OFF(dst), color, width, height);
#else
	vgalib_fill_rect(dst, color, width, height);
	sdl_forced_update();
#endif
	call_mouse();
#endif
}

/* wartet auf den Beginn des naechsten vertikalen Strahlruecklaufs (VGA-Status 3DAh) */
void wait_for_vsync(void)
{
	dsa_trace_enter(177, "seg004:wait_for_vsync");
#if defined(__BORLANDC__)
	signed int tmp;

	outportb(0x3d4, 0x11);

	tmp = inportb(0x3d5);
	tmp &= 0xffdf;

	outportb(0x3d4, 0x11);
	outportb(0x3d5, tmp);

	do {
		tmp = inportb(0x3da);

	} while ((tmp & 0x8) || (tmp & 0x1));

	do {
		tmp = inportb(0x3da);

	} while (!(tmp & 0x8) || !(tmp & 0x1));
#else
	sdl_wait_vsync();
#endif
}

/**
 * \brief   the snow effect for the map screen
 *
 *          Ueberblendung: die 64000 Pixel werden in pseudozufaelliger Reihenfolge
 *          (seed = seed * 17 + 87) vom Bild src auf den Bildschirm kopiert.
 *
 * \param   src         pointer to a picture
 */
void map_effect(uint8_t *src)
{
	dsa_trace_enter(178, "seg004:map_effect");
	unsigned int si;
	unsigned int i;
	signed int seed;
	signed int wallclock_update_bak;

	seed = 0;

	wallclock_update_bak = g_wallclock_update;
	g_wallclock_update = 0;

	wait_for_vsync();

	call_mouse_bg();

	for (i = 0; i < 64000; i++) {

		do {
			si = (seed * 17 + 87) & 0xffff;

			seed = si;

		} while (si >= 64000);


		*(g_vga_memstart + si) = *(src + si);

		/* REMARK: SPEEDFIX
		 * enter emulation mode frequently, that the timer can reset this variable
		if ((i & 0x1ff) == 0x1ff)
			wait_for_vsync();
		 **/
	}

	call_mouse();

	g_wallclock_update = wallclock_update_bak;
}
