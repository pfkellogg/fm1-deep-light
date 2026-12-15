/* SPDX-License-Identifier: MIT
 * Copyright (C) 2026 Patrick Kellogg (aikellogg.com). Built on fm1-base by Charles Vestal (MPL-2.0), from its
 * template, and on BIG SCREEN BIRDS OF THE WORLD. The light scores are our own, from facts published by Edith Widder
 * and the other researchers cited in README.md (numbers only: no footage, no figures). */
/* BIG SCREEN DEEP LIGHT: the light displays of 19 sea creatures, one on each key. Pressing a key plays its display:
 * a ring of 24 glowing lights lit exactly from its light score, the creature drawn at its centre, the whole picture
 * pulsing with its glow, the light written as letters at the foot, and its song: every flash a glassy bell (brighter
 * is louder, bluer is higher, round the ring is up the D minor pentatonic), in a deep-sea reverb.
 *
 *   keys      the creatures, key 1 (lowest) to 19 (squids together); keys 20-27 are free for new ones
 *   OCT- / OCT+  the creature before / after, and its display     PRESETS  look through them without a sound
 *   SELECT    turn: its pages (the light, what it means, where it lives, how we know, the source, its names, the
 *             letters); SEL reads them all aloud (screen reader)
 *   ALGORITHM the place: reef, twilight zone, midnight zone, abyss
 *   KNOB 1    speed: x1, x1/2, x1/4 (lights and notes slower, the pitch the same)    KNOB 2  octaves down
 *   KNOB 3    how much of the place                                                  KNOB 4  tone: soft .. glassy .. bright
 *   FX        LOOP      REC  the display again      PLAY  DEEP SEA: creatures glowing and singing around you, slowly
 *   GLO       WHO IS GLOWING? a display without its name: press the creature's key
 *   HOME      the list, then the credits      EDIT  the screen's pulse on / off      LFO  key lights on / off
 *   MIDI in   a note plays the creature of that key (note 53 = key 1); channels 2-4 play more at once
 *   SAVE      keeps the settings
 *
 * Screen: the head (name), the sea (240 x 168: the ring and the creature, drawn only when the light changes, at most
 * every 33 ms), the foot (the letters, the settings). */
#include "fastmath.h"
#include "light.h"
#include "scores.h"

/* ---------------------------------------------------------------- settings --- */
#define SET_MAGIC 0x444C5431u            /* "DLT1" */
typedef struct {
    uint32_t magic;
    uint8_t cre, nopulse, nokeys, rsv;
    light_conf_t c;
} settings_t;
static settings_t set;
static uint8_t set_dirty;

static void settings_defaults(void)
{
    uint32_t i;
    for (i = 0; i < sizeof set; i++)
        ((uint8_t *)&set)[i] = 0;
    set.magic = SET_MAGIC;
    set.c.space = SP_MIDNIGHT;
    set.c.verb = 10;
    set.c.tone = 10;
}
static void settings_load(void)
{
    if (plat_store_load(OBJ_SETTINGS, &set, sizeof set) != (int)sizeof set || set.magic != SET_MAGIC
        || set.cre >= NCRE || set.c.space >= NSPACE || set.c.speed > 2u || set.c.down > 2u || set.c.verb > 20u
        || set.c.tone > 20u || set.c.loop > 1u || set.nopulse > 1u || set.nokeys > 1u)
        settings_defaults();
}

/* ------------------------------------------------------------------- state --- */
#define NPAGE 7u                         /* the light, what it means, where, how we know, source, names, letters */
static uint8_t deep, quiz, quiz_cre, quiz_tries, hidden, list_page, page, shown_pl;
static uint32_t deep_next, quiz_t, page_t;
static uint32_t rs = 0x9E3779B9u;
static uint32_t rnd(uint32_t n) { rs ^= rs << 13; rs ^= rs >> 17; rs ^= rs << 5; return n ? rs % n : 0; }

enum { R_HEAD = 1, R_SEA = 2, R_FOOT = 4, R_ALL = 7 };
static struct {
    char msg[2][30];
    uint32_t msg_until;
    uint32_t keys, btn, sea_t, foot_sig, sea_sig, lit_k, mid_k, lit_b;
    uint8_t redraw, msg_shown;
    int32_t let_n;                       /* letters shown */
} ui;

static void text_cat(char *d, const char *s) { while (*d) d++; while (*s) *d++ = *s++; *d = 0; }
static void int_text(int32_t v, char *b)
{
    char t[12];
    int n = 0;
    uint32_t u = (uint32_t)(v < 0 ? -v : v);
    do
        t[n++] = (char)('0' + u % 10u);
    while ((u /= 10u) && n < 11);
    if (v < 0)
        *b++ = '-';
    while (n)
        *b++ = t[--n];
    *b = 0;
}

void app_say(const char *a, const char *b)
{
    uint32_t i;
    char t[64];
    for (i = 0; i < 29u && a && a[i]; i++)
        ui.msg[0][i] = a[i];
    ui.msg[0][i] = 0;
    for (i = 0; i < 29u && b && b[i]; i++)
        ui.msg[1][i] = b[i];
    ui.msg[1][i] = 0;
    ui.msg_until = plat_ms() + 1600u;
    ui.redraw |= R_HEAD;
    if (ann_on()) {
        t[0] = 0;
        text_cat(t, ui.msg[0]);
        if (ui.msg[1][0]) {
            text_cat(t, " ");
            text_cat(t, ui.msg[1]);
        }
        ann_say(t, 0, ANN_NOW);
    }
}
void app_redraw(void) { ui.redraw = R_ALL; }

static void changed(uint8_t bands)
{
    set_dirty = 1;
    lt_set(&set.c);
    ui.redraw |= bands;
}

static const char *const HOW_NAME[3] = {"MEASURED", "PARTLY MEASURED", "ESTIMATED"};
static const char *const PAGE_NAME[NPAGE] = {"THE LIGHT", "WHAT THE LIGHT MEANS", "WHERE IT LIVES", "HOW WE KNOW",
                                             "THE SOURCE", "ITS NAMES", "THE LIGHT LETTERS"};
static const char LETTERS_HELP[] = "i a blink. a a flash. O a long glow. U a steady glow. X a burst of lights at once. "
                                   "A space: a pause. A slash: a phrase ends.";

static void say_page(void)               /* the page, aloud (the screen reader) */
{
    const creature_t *c = &CRE[set.cre];
    const char *s = 0;
    char t[80];
    if (!ann_on())
        return;
    switch (page) {
    case 1: s = c->light; break;
    case 2: s = c->where; break;
    case 3: s = c->howlong; break;
    case 4: s = c->source; break;
    case 5: s = c->latin; break;
    case 6: s = LETTERS_HELP; break;
    default: break;
    }
    t[0] = 0;
    text_cat(t, PAGE_NAME[page]);
    text_cat(t, ". ");
    if (page == 5u || page == 0u) {
        text_cat(t, c->name);
        text_cat(t, ". ");
    }
    ann_say(t, s, ANN_NOW);
}
static void say_all(void)                /* SEL: everything about it, aloud */
{
    const creature_t *c = &CRE[set.cre];
    char t[64];
    if (!ann_on()) {
        app_say(c->name, HOW_NAME[c->how]);
        return;
    }
    t[0] = 0;
    text_cat(t, c->name);
    text_cat(t, ". ");
    ann_say(t, c->light, ANN_NOW);
    ann_say("Where it lives: ", c->where, 0);
    ann_say("How we know: ", c->howlong, 0);
    ann_say("Source: ", c->source, 0);
}

void app_render(int32_t *lr, uint32_t n, uint32_t master_q12) { PLAT_FAR(lt_render)(lr, n, master_q12); }
void app_panic(void) { lt_panic(); }

void app_init(void)
{
    lt_init();
    settings_load();
    lt_set(&set.c);
}

/* the creature on show, and its display from the start */
static void show(uint32_t k, int play)
{
    if (k >= NCRE)
        return;
    if (k != set.cre || hidden) {
        set.cre = (uint8_t)k;
        ui.redraw = R_ALL;
    }
    hidden = 0;
    shown_pl = 0;
    page_t = plat_ms();
    if (play) {
        page = 0;
        lt_play(0, k, 1.0f);
        ui.let_n = -1;
        ui.redraw = R_ALL;
    }
}
static void say_cre(uint32_t k)
{
    char t[8];
    t[0] = '#';
    int_text((int32_t)k + 1, t + 1);
    app_say(t, CRE[k].name);
}

static void quiz_new(void)
{
    uint32_t k = rnd(NCRE);
    if (k == quiz_cre)
        k = (k + 1u + rnd(NCRE - 1u)) % NCRE;
    quiz_cre = (uint8_t)k;
    quiz_tries = 0;
    hidden = 1;
    page = 0;
    list_page = 0;
    lt_all_off();
    lt_play(0, k, 1.0f);
    shown_pl = 0;
    ui.let_n = -1;
    quiz_t = 0;
    ui.redraw = R_ALL;
    app_say("WHO IS GLOWING?", "PRESS ITS KEY");
}

static void key_down(uint32_t k)
{
    if (k >= NCRE) {
        app_say("A FREE KEY:", "ROOM FOR A NEW CREATURE");
        return;
    }
    if (quiz && hidden) {
        if (k == quiz_cre) {
            hidden = 0;
            set.cre = (uint8_t)k;
            ui.redraw = R_ALL;
            app_say("YES!", CRE[k].name);
            quiz_t = plat_ms() + 4000u;  /* the next one, in a moment */
        } else {
            quiz_tries++;
            app_say("NOT THAT ONE:", CRE[k].name);
            if (quiz_tries >= 3u) {
                hidden = 0;
                set.cre = quiz_cre;
                ui.redraw = R_ALL;
                app_say("IT WAS", CRE[quiz_cre].name);
                quiz_t = plat_ms() + 5000u;
            } else
                lt_play(0, quiz_cre, 1.0f);   /* again */
        }
        return;
    }
    if (deep) {
        deep = 0;
        lt_all_off();
    }
    list_page = 0;
    show(k, 1);
    say_cre(k);
}

static void deep_set(int on)
{
    deep = (uint8_t)on;
    if (deep) {
        quiz = 0;
        hidden = 0;
        list_page = 0;
        page = 0;
        lt_all_off();
        deep_next = plat_ms() + 300u;
    } else
        lt_all_off();
    ui.redraw = R_ALL;
    app_say("DEEP SEA", deep ? "ON: CREATURES GLOWING AROUND YOU" : "OFF");
}

static void input(void)
{
    uint32_t keys = plat_keys(), btn = plat_buttons(), k;
    int32_t e;
    for (k = 0; k < NKEYS; k++) {
        uint32_t bit = 1u << k;
        if ((keys & bit) && !(ui.keys & bit))
            key_down(k);
    }
    for (k = 0; k < NB; k++) {
        uint32_t bit = 1u << k;
        if (!(btn & bit) || (ui.btn & bit))
            continue;
        switch (k) {
        case B_OCTDN:
        case B_OCTUP:
            key_down((set.cre + NCRE + (k == B_OCTUP ? 1u : NCRE - 1u)) % NCRE);
            break;
        case B_FX:
            set.c.loop = (uint8_t)!set.c.loop;
            changed(R_FOOT);
            app_say("LOOP", set.c.loop ? "ON" : "OFF");
            break;
        case B_REC:
            key_down(set.cre);
            break;
        case B_SEL:
            if (!hidden)
                say_all();
            break;
        case B_PLAY: deep_set(!deep); break;
        case B_GLO:
            quiz = (uint8_t)!quiz;
            if (quiz) { deep = 0; quiz_new(); }
            else { hidden = 0; lt_all_off(); ui.redraw = R_ALL; app_say("QUIZ", "OFF"); }
            break;
        case B_HOME:
            list_page = (uint8_t)((list_page + 1u) % 3u);
            ui.redraw = R_ALL;
            if (list_page == 1u)
                app_say("THE CREATURES", "KEY 1 TO 19");
            else if (list_page == 2u) {
                app_say("CREDITS", "");
                if (ann_on())
                    ann_say("Light scores from research by Edith Widder and others. By Patrick Kellogg, aikellogg.com", 0, 0);
            }
            break;
        case B_EDIT:
            set.nopulse = (uint8_t)!set.nopulse;
            changed(R_ALL);
            app_say("SCREEN PULSE", set.nopulse ? "OFF" : "ON");
            break;
        case B_LFO:
            set.nokeys = (uint8_t)!set.nokeys;
            changed(R_FOOT);
            app_say("KEY LIGHTS", set.nokeys ? "OFF" : "ON");
            break;
        case B_SAVE:
            if (plat_store_save(OBJ_SETTINGS, &set, sizeof set) == 0) {
                set_dirty = 0;
                app_say("SAVED", "SETTINGS");
            } else
                app_say("SAVE", "FAILED");
            break;
        default:
            break;
        }
    }
    for (k = 0; k < NE; k++) {
        char t[24];
        if ((e = plat_enc((int)k)) == 0)
            continue;
        switch (k) {
        case EN_PRESET:
            if (quiz && hidden)
                break;
            list_page = 0;
            show((set.cre + NCRE + (e > 0 ? 1u : NCRE - 1u)) % NCRE, 0);
            say_cre(set.cre);
            break;
        case EN_SELECT:
            if (hidden)
                break;
            list_page = 0;
            page = (uint8_t)((page + NPAGE + (e > 0 ? 1u : NPAGE - 1u)) % NPAGE);
            page_t = plat_ms();
            ui.redraw |= R_SEA | R_HEAD;
            say_page();
            break;
        case EN_ALGO:
            set.c.space = (uint8_t)((set.c.space + NSPACE + (e > 0 ? 1u : NSPACE - 1u)) % NSPACE);
            changed(R_FOOT);
            app_say("PLACE", SPACE_NAME[set.c.space]);
            break;
        case EN_K1:
            set.c.speed = (uint8_t)clamp((int32_t)set.c.speed + (e > 0 ? 1 : -1), 0, 2);
            changed(R_FOOT);
            app_say("SPEED", set.c.speed == 0 ? "x1" : set.c.speed == 1 ? "x1/2: SAME PITCH" : "x1/4: SAME PITCH");
            break;
        case EN_K2:
            set.c.down = (uint8_t)clamp((int32_t)set.c.down + (e > 0 ? 1 : -1), 0, 2);
            changed(R_FOOT);
            app_say("PITCH", set.c.down == 0 ? "AS SCORED" : set.c.down == 1 ? "1 OCTAVE DOWN" : "2 OCTAVES DOWN");
            break;
        case EN_K3:
            set.c.verb = (uint8_t)clamp((int32_t)set.c.verb + e, 0, 20);
            changed(R_FOOT);
            int_text((int32_t)set.c.verb * 5, t);
            text_cat(t, "%");
            app_say(SPACE_NAME[set.c.space], t);
            break;
        case EN_K4:
            set.c.tone = (uint8_t)clamp((int32_t)set.c.tone + e, 0, 20);
            changed(R_FOOT);
            app_say("TONE", set.c.tone < 5u ? "SOFT" : set.c.tone < 14u ? "GLASSY" : "BRIGHT");
            break;
        default:
            break;
        }
    }
    {
        uint32_t pkt;
        int port;
        while (plat_midi_in(&pkt, &port)) {   /* MIDI in: a note plays the creature of that key (folded onto the 27);
                                                 channels 2-4 play it beside the one on show, as the deep sea does */
            uint32_t st = (pkt >> 8) & 0xFFu, d1 = (pkt >> 16) & 0x7Fu, d2 = pkt >> 24, ch = st & 0x0Fu;
            uint32_t k = (d1 + 27u * 4u - 53u) % 27u;
            if ((st & 0xF0u) == 0x90u && d2 && ch && ch < L_NP) {
                if (k < NCRE)
                    lt_play(ch, k, 0.8f);
            } else if ((st & 0xF0u) == 0x90u && d2)
                key_down(k);
            else if ((st & 0xF0u) == 0xC0u && d1 < NCRE)
                show(d1, 0);
        }
    }
    ui.keys = keys;
    ui.btn = btn;
}
void app_input_only(void) { input(); }

/* the deep sea: now and then another creature, somewhere around you; the screen follows the newest */
static void deep_tick(uint32_t now)
{
    uint32_t p, free_pl = 0;
    if (!deep || (int32_t)(now - deep_next) < 0)
        return;
    for (p = 1; p < L_NP; p++)
        if (lt_time(p) < 0) { free_pl = p; break; }
    if (free_pl) {
        uint32_t k = rnd(NCRE);
        lt_play(free_pl, k, 0.55f + (float)rnd(30u) * 0.01f);
        set.cre = (uint8_t)k;
        shown_pl = (uint8_t)free_pl;
        ui.let_n = -1;
        ui.redraw = R_ALL;
        if (ann_on())
            ann_later(CRE[k].name, 0, 600u, now);
        deep_next = now + 4500u + rnd(6000u);
    } else
        deep_next = now + 1000u;
}

/* ------------------------------------------------------------------ the light --- */
static float lv[NLED][3], glow;          /* each ring light's colour now (0..1+), the whole glow (0..1) */

/* a creature's lights at t (ms into its score): added to lv; its glow (the brightest light, a little of the rest:
 * deep-light/screen_pulse.py's) into glow */
static void lights_add(const creature_t *c, int32_t t, float gain)
{
    float best = 0.0f, total = 0.0f, g;
    uint32_t i;
    for (i = 0; i < c->nfl; i++) {
        const flash_t *f = &c->fl[i];
        int32_t a = t - (int32_t)f->t;
        float l, lev = (float)f->level * (1.0f / 255.0f) * gain;
        if (a < 0)
            break;
        if (a < (int32_t)f->rise)
            l = lev * (float)a / (float)(f->rise ? f->rise : 1u);
        else if (a < (int32_t)f->rise + (int32_t)f->hold)
            l = lev;
        else {
            int32_t b = a - (int32_t)f->rise - (int32_t)f->hold;
            if (b > 3 * (int32_t)f->decay)
                continue;
            l = lev * fm_expf(-3.0f * (float)b / (float)(f->decay ? f->decay : 1u));
        }
        lv[f->led][0] += l * (float)COL_RGB[f->col][0] * (1.0f / 255.0f);
        lv[f->led][1] += l * (float)COL_RGB[f->col][1] * (1.0f / 255.0f);
        lv[f->led][2] += l * (float)COL_RGB[f->col][2] * (1.0f / 255.0f);
        if (l > best)
            best = l;
        total += l;
    }
    g = best + 0.05f * (total - best);
    if (g > 1.0f)
        g = 1.0f;
    if (g > glow)
        glow = g;
}
static int any_playing(void)
{
    uint32_t p;
    for (p = 0; p < L_NP; p++)
        if (lt_time(p) >= 0)
            return 1;
    return 0;
}
/* every player's lights now; a signature of what the screen would show (to draw only when it changes) */
static uint32_t lights_now(void)
{
    uint32_t p, i, sig = 2166136261u;
    for (i = 0; i < NLED; i++)
        lv[i][0] = lv[i][1] = lv[i][2] = 0.0f;
    glow = 0.0f;
    for (p = 0; p < L_NP; p++) {
        int32_t t = lt_time(p), c = lt_cre(p);
        if (t >= 0 && c >= 0 && c < (int32_t)NCRE)
            lights_add(&CRE[c], t, 1.0f);
    }
    for (i = 0; i < NLED; i++) {
        uint32_t q = (uint32_t)(fm_minf(lv[i][0], 1.0f) * 15.0f) | (uint32_t)(fm_minf(lv[i][1], 1.0f) * 15.0f) << 4
                   | (uint32_t)(fm_minf(lv[i][2], 1.0f) * 15.0f) << 8;
        sig = (sig ^ q) * 16777619u;
    }
    sig = (sig ^ (uint32_t)(glow * 31.0f)) * 16777619u;
    return sig;
}

/* ------------------------------------------------------------------ screen --- */
#define C_BG RGB(2, 6, 16)
#define C_PANEL RGB(8, 18, 36)
#define C_CYAN RGB(110, 210, 255)
#define C_CREAM RGB(236, 240, 245)
#define C_SOFT RGB(130, 150, 170)
#define C_GOLD RGB(240, 200, 90)
static uint16_t rgbf(float r, float g, float b)   /* 0..1 each */
{
    int32_t R = (int32_t)(fm_clampf(r, 0.0f, 1.0f) * 255.0f), G = (int32_t)(fm_clampf(g, 0.0f, 1.0f) * 255.0f),
            B = (int32_t)(fm_clampf(b, 0.0f, 1.0f) * 255.0f);
    return RGB(R, G, B);
}
static uint16_t col_scaled(uint32_t col, float k)
{
    return rgbf((float)COL_RGB[col][0] * k / 255.0f, (float)COL_RGB[col][1] * k / 255.0f, (float)COL_RGB[col][2] * k / 255.0f);
}
static uint16_t how_ink(uint32_t h) { return h == HOW_MEASURED ? RGB(80, 200, 120) : h == HOW_PARTLY ? RGB(210, 200, 70) : RGB(230, 140, 60); }

/* filled shapes, row by row */
static void ellipse(int32_t cx, int32_t cy, int32_t rx, int32_t ry, uint16_t c)
{
    int32_t dy;
    if (rx < 1 || ry < 1)
        return;
    for (dy = -ry; dy <= ry; dy++) {
        float f = 1.0f - (float)(dy * dy) / (float)(ry * ry);
        int32_t w = (int32_t)((float)rx * fm_sqrtf(f > 0.0f ? f : 0.0f) + 0.5f);
        cv_rect(cx - w, cy + dy, 2 * w + 1, 1, c);
    }
}
static void disc(int32_t cx, int32_t cy, int32_t r, uint16_t c) { ellipse(cx, cy, r, r, c); }
static void half_dome(int32_t cx, int32_t cy, int32_t rx, int32_t ry, uint16_t c)   /* the top half */
{
    int32_t dy;
    for (dy = -ry; dy <= 0; dy++) {
        float f = 1.0f - (float)(dy * dy) / (float)(ry * ry);
        int32_t w = (int32_t)((float)rx * fm_sqrtf(f > 0.0f ? f : 0.0f) + 0.5f);
        cv_rect(cx - w, cy + dy, 2 * w + 1, 1, c);
    }
}
static void thick(int32_t x0, int32_t y0, int32_t x1, int32_t y1, int32_t w, uint16_t c)
{
    int32_t i;
    for (i = -(w / 2); i <= w / 2; i++) {
        cv_line(x0 + i, y0, x1 + i, y1, c);
        cv_line(x0, y0 + i, x1, y1 + i, c);
    }
}
static void tri(int32_t x0, int32_t y0, int32_t x1, int32_t y1, int32_t x2, int32_t y2, uint16_t c)
{
    int32_t y, ylo = y0, yhi = y0;
    if (y1 < ylo) ylo = y1;
    if (y2 < ylo) ylo = y2;
    if (y1 > yhi) yhi = y1;
    if (y2 > yhi) yhi = y2;
    for (y = ylo; y <= yhi; y++) {
        int32_t xs[3], n = 0, k, xa, xb;
        int32_t px[3] = {x0, x1, x2}, py[3] = {y0, y1, y2};
        for (k = 0; k < 3; k++) {
            int32_t a = k, b = (k + 1) % 3;
            if ((py[a] <= y && py[b] > y) || (py[b] <= y && py[a] > y))
                xs[n++] = px[a] + (y - py[a]) * (px[b] - px[a]) / (py[b] - py[a]);
        }
        if (n < 2)
            continue;
        xa = xs[0] < xs[1] ? xs[0] : xs[1];
        xb = xs[0] < xs[1] ? xs[1] : xs[0];
        cv_rect(xa, y, xb - xa + 1, 1, c);
    }
}
/* a wavy arm from (x, y), length len, heading down-ish at angle a (radians, 0 = straight down) */
static void arm(int32_t x, int32_t y, float a, int32_t len, float wave, int32_t w, uint16_t c)
{
    int32_t i, px = x, py = y;
    for (i = 1; i <= len; i += 3) {
        float s = (float)i / (float)len, aa = a + 0.35f * fm_sinf(wave + s * 5.0f) * s;
        int32_t nx = x + (int32_t)(fm_sinf(aa) * (float)i), ny = y + (int32_t)(fm_cosf(aa) * (float)i);
        thick(px, py, nx, ny, w > 1 && s > 0.6f ? w - 1 : w, c);
        px = nx; py = ny;
    }
}

#define SEA_H 168
#define CX 120
#define CY 84
#define RING_R 72

/* the creature, simply, in its own colour at brightness k (0..1); wave moves its arms while it plays */
static void draw_creature(uint32_t kind, uint32_t col, float k, float wave)
{
    uint16_t body = col_scaled(col, 0.18f + 0.42f * k), lit = col_scaled(col, 0.35f + 0.65f * k);
    uint16_t pale = rgbf(0.55f * k + 0.25f, 0.65f * k + 0.3f, 0.8f * k + 0.35f), dark = C_BG;
    int32_t i;
    switch (kind) {
    case K_PLANKTON: {                   /* a drift of single cells */
        static const int8_t P[16][3] = {{-30, -20, 4}, {-8, -34, 3}, {14, -26, 5}, {34, -10, 3}, {-38, 6, 3}, {-18, -4, 5},
                                        {6, -8, 3}, {24, 10, 4}, {-28, 26, 4}, {-4, 18, 3}, {16, 32, 3}, {38, 22, 4},
                                        {-12, 38, 3}, {2, 40, 2}, {-44, -14, 2}, {44, -26, 2}};
        for (i = 0; i < 16; i++) {
            float kk = k * (0.5f + 0.5f * fm_sinf(wave * 3.0f + (float)i * 1.7f));
            disc(CX + P[i][0], CY + P[i][1], P[i][2] + 2, col_scaled(col, 0.10f + 0.25f * kk));
            disc(CX + P[i][0], CY + P[i][1], P[i][2], col_scaled(col, 0.3f + 0.7f * kk));
        }
        break;
    }
    case K_CRUST:                        /* a copepod / sea firefly: a teardrop body, long antennae */
        thick(CX - 10, CY - 8, CX - 48, CY - 40, 2, body);
        thick(CX + 10, CY - 8, CX + 48, CY - 40, 2, body);
        ellipse(CX, CY + 2, 16, 26, body);
        for (i = 0; i < 4; i++)
            ellipse(CX, CY + 32 + i * 7, 9 - 2 * i, 4, body);
        thick(CX - 4, CY + 58, CX - 12, CY + 64, 2, body);
        thick(CX + 4, CY + 58, CX + 12, CY + 64, 2, body);
        disc(CX, CY - 12, 4, pale);
        disc(CX, CY + 14, 6, lit);       /* its light organ */
        break;
    case K_JELLY:                        /* a bell and its tentacles */
        for (i = 0; i < 7; i++)
            arm(CX - 30 + i * 10, CY - 2, 0.0f, 46 + (i & 1) * 8, wave + (float)i, 2, body);
        half_dome(CX, CY - 2, 38, 34, body);
        cv_rect(CX - 38, CY - 2, 77, 4, lit);   /* its glowing rim */
        for (i = 0; i < 9; i++)
            disc(CX - 32 + i * 8, CY, 2, pale);
        break;
    case K_FISH:                         /* a hatchetfish: deep body, big eye, lights along the belly */
        tri(CX + 26, CY, CX + 50, CY - 18, CX + 50, CY + 18, body);
        ellipse(CX - 4, CY, 34, 26, body);
        tri(CX - 18, CY - 24, CX + 10, CY - 24, CX - 2, CY - 36, body);
        disc(CX - 22, CY - 6, 9, pale);
        disc(CX - 22, CY - 6, 4, dark);
        for (i = 0; i < 7; i++)
            disc(CX - 26 + i * 8, CY + 22, 3, lit);
        break;
    case K_ANGLER:                       /* a round fish, a wide mouth, a glowing bait on a rod */
        tri(CX + 30, CY + 4, CX + 50, CY - 12, CX + 50, CY + 22, body);
        ellipse(CX + 4, CY + 6, 34, 30, body);
        thick(CX - 6, CY - 22, CX - 22, CY - 44, 2, body);
        thick(CX - 22, CY - 44, CX - 40, CY - 36, 2, body);
        disc(CX - 40, CY - 30, 7 + (int32_t)(5.0f * k), col_scaled(col, 0.12f + 0.3f * k));
        disc(CX - 40, CY - 30, 5, lit);
        thick(CX - 30, CY + 12, CX + 4, CY + 20, 3, dark);   /* its mouth, and teeth */
        for (i = 0; i < 5; i++)
            tri(CX - 26 + i * 7, CY + 12 + i, CX - 22 + i * 7, CY + 13 + i, CX - 24 + i * 7, CY + 6 + i, pale);
        disc(CX - 4, CY - 6, 5, pale);
        break;
    case K_OCTOPUS:                      /* a soft head, eight webbed arms, glowing suckers */
        for (i = 0; i < 8; i++) {
            float a = -1.25f + (float)i * (2.5f / 7.0f);
            arm(CX, CY - 2, a, 58, wave + (float)i * 0.8f, 4, body);
        }
        ellipse(CX, CY - 4, 34, 14, body);   /* the web */
        ellipse(CX, CY - 22, 22, 22, body);
        disc(CX - 9, CY - 22, 4, pale);
        disc(CX + 9, CY - 22, 4, pale);
        for (i = 0; i < 8; i++) {
            float a = -1.25f + (float)i * (2.5f / 7.0f);
            int32_t j;
            for (j = 18; j <= 50; j += 10)
                disc(CX + (int32_t)(fm_sinf(a) * (float)j), CY - 2 + (int32_t)(fm_cosf(a) * (float)j), 2, lit);
        }
        break;
    case K_SQUID:                        /* a long mantle with fins, eyes, eight arms and two tentacles */
        tri(CX, CY - 64, CX - 20, CY - 40, CX + 20, CY - 40, body);
        ellipse(CX, CY - 30, 13, 34, body);
        for (i = 0; i < 8; i++)
            arm(CX - 7 + i * 2, CY + 8, -0.5f + (float)i * (1.0f / 7.0f), 44, wave + (float)i * 0.6f, 2, body);
        arm(CX - 3, CY + 8, -0.15f, 60, wave + 2.0f, 2, body);
        arm(CX + 3, CY + 8, 0.15f, 60, wave + 3.0f, 2, body);
        ellipse(CX, CY + 6, 10, 9, body);
        disc(CX - 8, CY + 4, 4, pale);
        disc(CX + 8, CY + 4, 4, pale);
        for (i = 0; i < 4; i++)
            disc(CX, CY - 48 + i * 12, 2, lit);
        disc(CX - 12, CY + 48, 3, lit);
        disc(CX + 12, CY + 48, 3, lit);
        break;
    case K_BOBTAIL:                      /* a round little squid, big eyes, its light organ glowing */
        for (i = 0; i < 8; i++)
            arm(CX - 10 + i * 3, CY + 18, -0.6f + (float)i * (1.2f / 7.0f), 30, wave + (float)i, 3, body);
        ellipse(CX - 28, CY - 8, 10, 7, body);
        ellipse(CX + 28, CY - 8, 10, 7, body);
        ellipse(CX, CY - 4, 26, 24, body);
        disc(CX - 13, CY + 10, 7, pale);
        disc(CX + 13, CY + 10, 7, pale);
        disc(CX - 13, CY + 10, 3, dark);
        disc(CX + 13, CY + 10, 3, dark);
        disc(CX, CY - 6, 7 + (int32_t)(4.0f * k), col_scaled(col, 0.15f + 0.35f * k));
        disc(CX, CY - 6, 6, lit);
        break;
    case K_VAMPIRE:                      /* a dark cloak of webbed arms, two fins like ears, lights at the arm tips */
        for (i = 0; i < 8; i++) {
            float a = -1.0f + (float)i * (2.0f / 7.0f);
            arm(CX, CY - 4, a, 54, wave + (float)i * 0.7f, 3, body);
        }
        tri(CX - 44, CY + 30, CX + 44, CY + 30, CX, CY - 10, body);
        ellipse(CX, CY - 22, 20, 26, body);
        ellipse(CX - 22, CY - 40, 9, 6, body);
        ellipse(CX + 22, CY - 40, 9, 6, body);
        disc(CX - 8, CY - 18, 5, RGB(200, 40, 40));
        disc(CX + 8, CY - 18, 5, RGB(200, 40, 40));
        for (i = 0; i < 8; i++) {
            float a = -1.0f + (float)i * (2.0f / 7.0f);
            disc(CX + (int32_t)(fm_sinf(a) * 52.0f), CY - 4 + (int32_t)(fm_cosf(a) * 52.0f), 3, lit);
        }
        break;
    default: {                           /* the e-jelly: a ring of lights in a dish, on the camera's frame */
        thick(CX - 40, CY + 50, CX + 40, CY + 50, 4, RGB(60, 60, 70));
        thick(CX, CY + 30, CX, CY + 50, 4, RGB(60, 60, 70));
        disc(CX, CY, 36, RGB(30, 34, 44));
        disc(CX, CY, 30, RGB(14, 16, 22));
        for (i = 0; i < 16; i++) {
            float a = (float)i * (6.2831853f / 16.0f);
            disc(CX + (int32_t)(fm_cosf(a) * 24.0f), CY + (int32_t)(fm_sinf(a) * 24.0f), 3, body);
        }
        disc(CX, CY, 8, RGB(40, 44, 56));
        break;
    }
    }
}

/* words wrapped into a box: lines of at most w px, from y, every lh px, at most n lines; returns the lines used */
static int32_t wrap(int32_t x, int32_t y, int32_t w, int32_t lh, int32_t n, const felucca_font_t *f, const char *s, uint16_t c)
{
    char line[64];
    int32_t used = 0;
    while (*s && used < n) {
        uint32_t len = 0, cut = 0, i;
        while (s[len] && len < 63u) {
            char t[64];
            for (i = 0; i <= len; i++)
                t[i] = s[i];
            t[len + 1u] = 0;
            if (text_w(f, t) > w)
                break;
            if (s[len] == ' ')
                cut = len;
            len++;
        }
        if (s[len] && cut)
            len = cut;
        for (i = 0; i < len; i++)
            line[i] = s[i];
        line[len] = 0;
        cv_text(x, y + used * lh, f, line, c);
        used++;
        s += len;
        while (*s == ' ')
            s++;
    }
    return used;
}

static void draw_head(void)
{
    uint32_t now = plat_ms();
    const creature_t *c = &CRE[set.cre];
    cv_begin(240, 28, C_BG);
    if (now < ui.msg_until) {
        int32_t w = text_w(&FONT_XS, ui.msg[0]) + 6 + text_w(&FONT_XS, ui.msg[1]);
        int32_t x0 = (240 - w) / 2 > 2 ? (240 - w) / 2 : 2;
        x0 = cv_text(x0, 6, &FONT_XS, ui.msg[0], C_CYAN);
        cv_text(x0 + 6, 6, &FONT_XS, ui.msg[1], C_CREAM);
    } else if (list_page == 1u) {
        cv_text(6, 5, &FONT_B, "THE CREATURES", C_CYAN);
    } else if (list_page == 2u) {
        cv_text(6, 5, &FONT_B, "BIG SCREEN DEEP LIGHT", C_CYAN);
    } else if (hidden) {
        cv_text(6, 5, &FONT_B, "WHO IS GLOWING?", C_GOLD);
    } else {
        char t[8];
        t[0] = 0;
        int_text((int32_t)set.cre + 1, t);
        cv_rect(0, 0, 32, 27, col_scaled(c->col, 0.85f));
        cv_text(16 - text_w(&FONT_B, t) / 2, 5, &FONT_B, t, RGB(4, 10, 20));
        if (deep)
            cv_text(38, 6, &FONT_XS, "DEEP SEA:", C_SOFT);
        cv_text(deep ? 104 : 38, 5, text_w(&FONT_B, c->name) <= (deep ? 132 : 198) ? &FONT_B : &FONT_XS, c->name, C_CREAM);
    }
    cv_rect(0, 27, 240, 1, RGB(40, 90, 140));
    cv_blit(0, 0);
}

static void draw_sea(void)
{
    const creature_t *c = &CRE[set.cre];
    float g = set.nopulse ? 0.55f : glow;
    int32_t i;
    float bgr = 0.008f, bgg = set.nopulse ? 0.024f : 0.02f + 0.07f * g, bgb = set.nopulse ? 0.063f : 0.06f + 0.17f * g;
    uint16_t bg = rgbf(bgr, bgg, bgb);
    cv_begin(240, SEA_H, (list_page || page) ? C_PANEL : bg);
    if (list_page == 1u) {               /* the list: two columns, the one on show in its colour */
        for (i = 0; i < (int32_t)NCRE; i++) {
            char t[40];
            int32_t col = i < 10 ? 0 : 1, row = i < 10 ? i : i - 10;
            int_text(i + 1, t);
            text_cat(t, " ");
            text_cat(t, CRE[i].name);
            cv_text(4 + col * 118, 4 + row * 16, text_w(&FONT_XS, t) <= 116 ? &FONT_XS : &FONT_T, t,
                    i == (int32_t)set.cre ? col_scaled(CRE[i].col, 1.0f) : C_CREAM);
        }
        cv_text(122, 4 + 9 * 16, &FONT_T, "20-27: FREE KEYS", C_SOFT);
    } else if (list_page == 2u) {        /* the credits */
        int32_t y = 4;
        y += 16 * wrap(6, y, 228, 16, 4, &FONT_S, "Light scores made from published research by Edith Widder and others: facts and numbers only, no footage.", C_CREAM);
        y += 15 * wrap(6, y + 4, 228, 15, 3, &FONT_XS, "Herring, Latz, Case, Johnsen, Balser, Robison, Burford, Kubodera, Bush, Thomas, Jones, Nishiguchi, Gerrish", C_SOFT);
        y += 8;
        y += 16 * wrap(6, y, 228, 16, 2, &FONT_S, "By Patrick Kellogg, aikellogg.com", C_CYAN);
        wrap(6, y + 4, 228, 15, 2, &FONT_XS, "App MIT. Built on fm1-base by Charles Vestal, MPL-2.0.", C_SOFT);
    } else if (page) {                   /* an info page */
        const char *s = page == 1u ? c->light : page == 2u ? c->where : page == 3u ? c->howlong : page == 4u ? c->source : 0;
        char t[8], n[4];
        cv_text(6, 3, &FONT_XS, PAGE_NAME[page], C_CYAN);
        int_text((int32_t)page + 1, t);
        text_cat(t, "/");
        int_text((int32_t)NPAGE, n);
        text_cat(t, n);
        cv_text(234 - text_w(&FONT_XS, t), 3, &FONT_XS, t, C_SOFT);
        if (page == 3u) {
            cv_rect(6, 22, text_w(&FONT_XS, HOW_NAME[c->how]) + 10, 17, how_ink(c->how));
            cv_text(11, 23, &FONT_XS, HOW_NAME[c->how], RGB(4, 10, 20));
            wrap(6, 46, 228, 17, 7, &FONT_S, s, C_CREAM);
        } else if (page == 5u) {
            wrap(6, 26, 228, 26, 3, &FONT_B, c->name, C_CREAM);
            wrap(6, 86, 228, 18, 3, &FONT_S, c->latin, C_SOFT);
        } else if (page == 6u)
            wrap(6, 24, 228, 18, 8, &FONT_S, LETTERS_HELP, C_CREAM);
        else
            wrap(6, 24, 228, 18, 8, &FONT_S, s, C_CREAM);
    } else {                             /* the light: the creature, its ring of 24 lights */
        float wave = (float)plat_ms() * 0.0015f;
        if (hidden) {
            int32_t w = text_w(&FONT_L, "?");
            disc(CX, CY, 34, rgbf(0.05f + 0.25f * g, 0.08f + 0.35f * g, 0.14f + 0.5f * g));
            cv_text(CX - w / 2, CY - 16, &FONT_L, "?", C_GOLD);
        } else
            draw_creature(c->kind, c->col, g, any_playing() ? wave : 0.0f);
        for (i = 0; i < (int32_t)NLED; i++) {
            float a = -1.5707963f + (float)i * (6.2831853f / (float)NLED);
            int32_t x = CX + (int32_t)(fm_cosf(a) * (float)RING_R), y = CY + (int32_t)(fm_sinf(a) * (float)RING_R);
            float r = fm_minf(lv[i][0], 1.0f), gg = fm_minf(lv[i][1], 1.0f), b = fm_minf(lv[i][2], 1.0f);
            float m = fm_maxf(r, fm_maxf(gg, b));
            disc(x, y, 5, RGB(16, 30, 50));                  /* the ring, dark */
            if (m > 0.02f) {
                disc(x, y, 12, rgbf(bgr + r * 0.22f, bgg + gg * 0.22f, bgb + b * 0.22f));   /* the halo, on the sea */
                disc(x, y, 9, rgbf(bgr + r * 0.5f, bgg + gg * 0.5f, bgb + b * 0.5f));
                disc(x, y, 6, rgbf(0.063f + r, 0.118f + gg, 0.196f + b));   /* the light, on its dark dot */
                if (m > 0.7f)
                    disc(x, y, 2, rgbf(0.6f + 0.4f * r, 0.6f + 0.4f * gg, 0.6f + 0.4f * b));
            }
        }
    }
    cv_blit(0, 28);
}

static void draw_foot(void)
{
    const creature_t *c = &CRE[set.cre];
    char t[48];
    cv_begin(240, 44, C_BG);
    cv_rect(0, 0, 240, 1, RGB(40, 90, 140));
    if (ui.let_n > 0 && !list_page) {    /* the light letters so far: the newest that fit */
        char s[48];
        int32_t from = ui.let_n, i, n = 0;
        while (from > 0 && ui.let_n - from < 40) {
            char tmp[48];
            int32_t k;
            for (k = 0; k < ui.let_n - from + 1; k++)
                tmp[k] = c->let[from - 1 + k];
            tmp[k] = 0;
            if (text_w(&FONT_M, tmp) > 228)
                break;
            from--;
        }
        for (i = from; i < ui.let_n; i++)
            s[n++] = c->let[i];
        s[n] = 0;
        cv_text(6, 3, &FONT_M, s, col_scaled(c->col, 1.0f));
    } else if (!list_page)
        cv_text(6, 7, &FONT_XS, hidden ? "LISTEN AND WATCH" : "PRESS A KEY: A CREATURE GLOWS", C_SOFT);
    t[0] = 0;
    text_cat(t, set.c.speed == 0 ? "x1" : set.c.speed == 1 ? "x1/2" : "x1/4");
    if (set.c.down) text_cat(t, set.c.down == 1 ? "  -1 OCT" : "  -2 OCT");
    text_cat(t, "  ");
    text_cat(t, SPACE_NAME[set.c.space]);
    if (set.c.loop) text_cat(t, "  LOOP");
    if (deep) text_cat(t, "  DEEP SEA");
    if (quiz) text_cat(t, "  QUIZ");
    cv_text(6, 28, &FONT_XS, t, C_SOFT);
    cv_blit(0, 196);
}

/* the keys light with the ring: light i on key i (bright when strong, half when faint) */
static void keys_light(uint32_t btn)
{
    uint32_t lit = 0, mid = 0, i, b;
    if (!set.nokeys)
        for (i = 0; i < NLED && i < NKEYS; i++) {
            float m = fm_maxf(lv[i][0], fm_maxf(lv[i][1], lv[i][2]));
            if (m > 0.45f) lit |= 1u << i;
            else if (m > 0.10f) mid |= 1u << i;
        }
    if (!any_playing() && !hidden)
        lit |= 1u << set.cre;
    b = (set_dirty ? 1u << B_SAVE : 0u) | (set.c.loop ? 1u << B_FX : 0u) | (deep ? 1u << B_PLAY : 0u)
      | (quiz ? 1u << B_GLO : 0u) | (list_page ? 1u << B_HOME : 0u) | (set.nopulse ? 0u : 1u << B_EDIT)
      | (set.nokeys ? 0u : 1u << B_LFO) | btn;
    if (lit != ui.lit_k || mid != ui.mid_k || b != ui.lit_b) {
        ui.lit_k = lit; ui.mid_k = mid; ui.lit_b = b;
        plat_glow(1);
        plat_leds(b, lit);
        plat_lights_mid(0, mid);
    }
}

void app_ui_init(void)
{
    lcd_fill(0, 0, 240, 240, C_BG);
    ui.redraw = R_ALL;
    ui.let_n = -1;
    ui.lit_b = 0xFFFFFFFFu;
    page_t = plat_ms();
}

/* BIG SCREEN: the creature's name for the app's banner (F0 7D 'F' 'S' 02 name F7, as Classical sends its sound),
 * when it changes and every 3 s (a computer plugged in later, the app restarted: it always knows). */
static void say_name(uint32_t now)
{
    static uint32_t named_t;
    static int32_t named = -1;
    int32_t id = hidden ? 1000 : (int32_t)set.cre;
    uint8_t f[48];
    uint32_t n = 0, i;
    const char *s;
    if (id == named && now - named_t < 3000u)
        return;
    named = id;
    named_t = now;
    s = hidden ? "WHO IS GLOWING?" : CRE[set.cre].name;
    f[n++] = 0xF0; f[n++] = 0x7D; f[n++] = 'F'; f[n++] = 'S'; f[n++] = 2;
    for (i = 0; s[i] && n < 46u; i++)
        f[n++] = (uint8_t)(s[i] & 0x7F);
    f[n++] = 0xF7;
    plat_sysex_send(f, n);
}

void app_frame(void)
{
    uint32_t now = plat_ms(), sig;
    int32_t t, n;
    input();
    say_name(now);
    deep_tick(now);
    if (quiz && !hidden && quiz_t && (int32_t)(now - quiz_t) >= 0)
        quiz_new();
    if (ann_on() && ann_where()) {
        char s[96];
        s[0] = 0;
        text_cat(s, "BIG SCREEN DEEP LIGHT. ");
        if (hidden)
            text_cat(s, "Who is glowing? Press its key.");
        else {
            text_cat(s, CRE[set.cre].name);
            text_cat(s, ". ");
            text_cat(s, HOW_NAME[CRE[set.cre].how]);
        }
        ann_say(s, 0, ANN_NOW);
    }
    ann_tick(now);
    if (ui.msg_until && now >= ui.msg_until && ui.msg_shown) {
        ui.msg_shown = 0;
        ui.redraw |= R_HEAD;
    }
    if (now < ui.msg_until)
        ui.msg_shown = 1;
    if (page && now - page_t >= 40000u) {   /* an info page left alone goes back to the light */
        page = 0;
        ui.redraw |= R_SEA;
    }
    /* the letters so far, of the creature on show */
    t = lt_time(shown_pl);
    if (t >= 0 && lt_cre(shown_pl) == (int32_t)set.cre) {
        const creature_t *c = &CRE[set.cre];
        n = 0;
        while (n < (int32_t)c->nlet && (int32_t)c->let_t[n] <= t)
            n++;
        if (n != ui.let_n) {
            ui.let_n = n;
            ui.redraw |= R_FOOT;
        }
    }
    sig = lights_now();
    if (!page && !list_page && ((now - ui.sea_t >= 33u && sig != ui.sea_sig)
                                || (now - ui.sea_t >= 90u && any_playing()))) {   /* (the arms move a little as it plays) */
        ui.sea_sig = sig;
        ui.redraw |= R_SEA;
    }
    if (ui.redraw & R_HEAD)
        draw_head();
    if (ui.redraw & R_SEA) {
        draw_sea();
        ui.sea_t = now;
    }
    if (ui.redraw & R_FOOT)
        draw_foot();
    keys_light(ui.btn);
    ui.redraw = 0;
}

int app_file_busy(void) { return deep; }
void app_file_changed(uint32_t obj)
{
    if (obj == OBJ_SETTINGS) {
        settings_load();
        lt_set(&set.c);
    }
    ui.redraw = R_ALL;
}

int app_expect(const char *what, int *got)
{
    static const char *const N[] = {"cre", "page", "space", "voices", "deep", "quiz", "speed", "letters", "time"};
    int v[9];
    uint32_t i;
    v[0] = set.cre; v[1] = page; v[2] = set.c.space; v[3] = (int)lt_voices();
    v[4] = deep; v[5] = quiz; v[6] = set.c.speed; v[7] = ui.let_n; v[8] = lt_time(0);
    for (i = 0; i < 9u; i++) {
        const char *a = N[i], *b = what;
        while (*a && *a == *b)
            a++, b++;
        if (!*a && !*b) {
            *got = v[i];
            return 1;
        }
    }
    return 0;
}
