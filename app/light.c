/* SPDX-License-Identifier: MIT
 * Copyright (C) 2026 Patrick Kellogg (aikellogg.com). Built on fm1-base by Charles Vestal (MPL-2.0). */
/* BIG SCREEN DEEP LIGHT's sound engine (light.h). The audio path runs from RAM (PLAT_RAM_CODE): it calls nothing in
 * the flash (it only reads the scores there); fastmath is forced inline; no memcpy, no % . The reverb is BIG SCREEN
 * BIRDS OF THE WORLD's: eight delay lines through a Hadamard matrix, a pre-delay and an echo, here tuned long and dark
 * for the deep sea. */
#include "light.h"
#include "scores.h"
#include "plat.h"

#define AI __attribute__((always_inline))
#include <stdint.h>
static inline AI float fm_fabsf(float x);
static inline AI float fm_minf(float a, float b);
static inline AI float fm_maxf(float a, float b);
static inline AI float fm_clampf(float x, float lo, float hi);
static inline AI float fm_floorf(float x);
static inline AI float fm_exp2_nf(int32_t n, float f);
static inline AI float fm_exp2f(float x);
static inline AI float fm_expf(float x);
static inline AI float fm_log2f(float x);
static inline AI float fm_tanhf(float x);
static inline AI float fm_sin_pi(float x);
static inline AI float fm_wrap_pi(float x);
static inline AI float fm_sinf(float x);
static inline AI float fm_cosf(float x);
static inline AI float fm_tanf(float x);
static inline AI float fm_sqrtf(float x);
#include "fastmath.h"

#define SR L_SR
#define CR 16u                           /* samples a control step */
#define TWO_PI 6.2831853f
#define PING_RATIO 3.98f                 /* the glass partial: a little under two octaves up (a struck glass) */

#define SIN_N 1024u
static float SIN_T[SIN_N + 1u];
static inline AI float sin_t(float ph)   /* ph in cycles (any) */
{
    float f = (ph - (float)(int32_t)ph) * (float)SIN_N;
    uint32_t i;
    float fr;
    if (f < 0.0f)
        f += (float)SIN_N;
    i = (uint32_t)f;
    fr = f - (float)i;
    i &= SIN_N - 1u;
    return SIN_T[i] + (SIN_T[i + 1u] - SIN_T[i]) * fr;
}

const char *const SPACE_NAME[NSPACE] = {"REEF", "TWILIGHT ZONE", "MIDNIGHT ZONE", "ABYSS"};
typedef struct { float verb, rt60, size, damp, pre_ms, echo_ms, echo_fb, echo_mix; } space_t;
static const space_t SPACE[NSPACE] = {
    {0.26f, 1.8f, 1.0f, 7000.0f, 12.0f, 0.0f, 0.0f, 0.0f},         /* reef: shallow, bright, short */
    {0.38f, 3.6f, 1.3f, 4600.0f, 28.0f, 0.0f, 0.0f, 0.0f},         /* twilight zone: 200-1000 m, long and soft */
    {0.48f, 6.0f, 1.5f, 3200.0f, 45.0f, 430.0f, 0.24f, 0.10f},     /* midnight zone: dark, a far echo */
    {0.58f, 9.5f, 1.6f, 2300.0f, 70.0f, 690.0f, 0.30f, 0.13f},     /* abyss: very long, very dark */
};

/* ----------------------------------------------------------------- voices --- */
typedef struct {
    uint8_t on, pl, rel, kill;
    float ph, ph2, inc, inc2;            /* the tone's and the glass partial's phases (cycles) and steps */
    float ab, ap, ix;                    /* now: the body's and the glass's loudness, the FM index (cycles) */
    float kb_hold, kb_rel, kp, ki;       /* each control step: their decays */
    float sus, att, att_step;            /* the floor while held (long notes ring on), the attack ramp */
    int32_t left;                        /* samples until it is let go */
    float g, gl, gr;
} voice_t;
static voice_t vo[L_NV];

typedef struct {
    uint8_t on, cre;
    uint16_t ni;                         /* the next note */
    float t, gain;                       /* ms into the score */
} player_t;
static player_t pl[L_NP];
static volatile int32_t pl_time[L_NP], pl_cre[L_NP];

typedef struct { uint8_t p, v, led, pl; float d_ms, gain; } pend_t;   /* notes waiting for a voice (one was stolen) */
#define NPEND 8u
static pend_t pend[NPEND];
static uint32_t npend;

enum { CMD_PLAY = 1, CMD_STOP, CMD_ALLOFF };
typedef struct { uint8_t type, pl, cre; float gain; } cmd_t;
#define NCMD 32u
static cmd_t cq[NCMD];
static volatile uint32_t cq_w, cq_r;
static light_conf_t conf, conf_q;
static volatile uint32_t conf_seq, conf_seen;
static uint32_t level_out, nvoices;

static void push(uint8_t type, uint32_t p, uint32_t cre, float gain)
{
    cmd_t *c;
    if (cq_w - cq_r >= NCMD)
        return;
    c = &cq[cq_w & (NCMD - 1u)];
    c->type = type; c->pl = (uint8_t)p; c->cre = (uint8_t)cre; c->gain = gain;
    __asm__ volatile("" ::: "memory");
    cq_w++;
}
void lt_play(uint32_t p, uint32_t cre, float gain) { push(CMD_PLAY, p, cre, gain); }
void lt_stop(uint32_t p) { push(CMD_STOP, p, 0, 0.0f); }
void lt_all_off(void) { push(CMD_ALLOFF, 0, 0, 0.0f); }
void lt_set(const light_conf_t *c) { conf_q = *c; __asm__ volatile("" ::: "memory"); conf_seq++; }
int32_t lt_time(uint32_t p) { return p < L_NP ? pl_time[p] : -1; }
int32_t lt_cre(uint32_t p) { return p < L_NP ? pl_cre[p] : -1; }
uint32_t lt_level(void) { return level_out; }
uint32_t lt_voices(void) { return nvoices; }

/* ------------------------------------------------------------- the place --- */
#define FDN_N 8u
static const uint16_t FDN_BASE[FDN_N] = {1427, 1637, 1871, 2063, 2287, 2531, 2803, 3109};
#define FDN_MAXSZ 1.6f
#define FDN_CAP(i) ((uint32_t)(FDN_BASE[i] * FDN_MAXSZ) + 2u)
#define FDN_TOTAL 28800u
static int16_t fdn_buf[FDN_TOTAL] PLAT_POOL;
static uint32_t fdn_off[FDN_N], fdn_cap[FDN_N], fdn_len[FDN_N], fdn_w[FDN_N];
static float fdn_g[FDN_N], fdn_lp[FDN_N], fdn_damp;
#define PRE_N 3200u
static int16_t pre_buf[PRE_N] PLAT_POOL;
static uint32_t pre_w, pre_d;
#define ECHO_N 31000u
static int16_t echo_buf[ECHO_N] PLAT_POOL;
static uint32_t echo_w, echo_d;
static float echo_lp, bus_l[256], bus_r[256], gain_now, level_pk;

static PLAT_RAM_CODE void space_apply(void)
{
    const space_t *p = &SPACE[conf.space];
    uint32_t i;
    for (i = 0; i < FDN_N; i++) {
        uint32_t len = (uint32_t)((float)FDN_BASE[i] * fm_clampf(p->size, 0.2f, FDN_MAXSZ));
        if (len >= fdn_cap[i])
            len = fdn_cap[i] - 1u;
        fdn_len[i] = len;
        fdn_g[i] = fm_exp2f(-9.966f * (float)len / (fm_maxf(p->rt60, 0.1f) * SR));
    }
    fdn_damp = 1.0f - fm_expf(-TWO_PI * p->damp / SR);
    pre_d = (uint32_t)(p->pre_ms * SR / 1000.0f) + 1u;
    if (pre_d >= PRE_N)
        pre_d = PRE_N - 1u;
    echo_d = (uint32_t)(p->echo_ms * SR / 1000.0f);
    if (echo_d >= ECHO_N)
        echo_d = ECHO_N - 1u;
}

void lt_init(void)
{
    uint32_t i, off = 0;
    for (i = 0; i < FDN_N; i++) {
        fdn_off[i] = off;
        fdn_cap[i] = FDN_CAP(i);
        off += fdn_cap[i];
    }
    for (i = 0; i <= SIN_N; i++)
        SIN_T[i] = fm_sinf(TWO_PI * (float)i / (float)SIN_N);
    for (i = 0; i < L_NP; i++) {
        pl_time[i] = -1;
        pl_cre[i] = -1;
    }
    conf.space = SP_MIDNIGHT;
    conf.verb = 10;
    conf.tone = 10;
    conf_q = conf;
    PLAT_FAR(space_apply)();
}

void lt_panic(void)
{
    uint32_t i;
    for (i = 0; i < L_NV; i++)
        vo[i].on = 0;
    for (i = 0; i < L_NP; i++)
        pl[i].on = 0;
    npend = 0;
}

/* a bell: MIDI note p, velocity v, held d_ms of real time, at ring light led (its place left to right) */
static PLAT_RAM_CODE int bell_start(uint32_t p, uint32_t v, float d_ms, uint32_t led, uint32_t who, float gain)
{
    voice_t *w = 0, *quiet = 0;
    float qa = 1e9f, f, vel, tone, tb, tp, pan, a;
    uint32_t i;
    for (i = 0; i < L_NV; i++)
        if (!vo[i].on) { w = &vo[i]; break; }
    if (!w) {                            /* all ringing: the quietest makes way (a fast fade), the note waits a block */
        for (i = 0; i < L_NV; i++) {
            a = vo[i].ab * vo[i].g * (vo[i].rel ? 0.5f : 1.0f);
            if (!vo[i].kill && a < qa) { qa = a; quiet = &vo[i]; }
        }
        if (quiet)
            quiet->kill = 1;
        return 0;
    }
    f = 440.0f * fm_exp2f(((float)p - 69.0f - 12.0f * (float)(conf.down > 2u ? 2u : conf.down)) * (1.0f / 12.0f));
    vel = (float)(v > 127u ? 127u : v) * (1.0f / 127.0f);
    tone = (float)conf.tone * 0.1f;      /* 0 .. 2 */
    w->on = 1; w->pl = (uint8_t)who; w->rel = 0; w->kill = 0;
    w->ph = 0.0f; w->ph2 = 0.25f;
    w->inc = f * (1.0f / SR);
    w->inc2 = w->inc * PING_RATIO;
    if (w->inc2 > 0.42f)                 /* (never above the top of the band) */
        w->inc2 = 0.0f;
    /* the body rings longer low down; the glass is a short shine on top */
    tb = 2.4f * fm_exp2f(-((float)p - 60.0f) * (1.0f / 30.0f));
    tp = 0.30f * fm_exp2f(-((float)p - 60.0f) * (1.0f / 36.0f));
    w->kb_hold = fm_expf(-(float)CR / (tb * SR));
    w->kb_rel = fm_expf(-(float)CR / (fm_minf(tb, 1.1f) * SR));
    w->kp = fm_expf(-(float)CR / (tp * SR));
    w->ki = fm_expf(-(float)CR / (0.32f * SR));
    w->ab = 1.0f;
    w->ap = 0.30f * tone * (0.5f + 0.5f * vel);
    w->ix = (0.08f + 0.20f * tone) * (0.6f + 0.4f * vel);
    w->sus = d_ms > 420.0f ? 0.34f : 0.0f;
    w->att = 0.0f;
    w->att_step = (float)CR / ((0.003f + 0.016f * (1.0f - vel)) * SR);
    w->left = (int32_t)(d_ms * (SR / 1000.0f));
    w->g = gain * 0.42f * (0.18f + 0.82f * vel * vel);
    pan = 0.72f * fm_sinf(TWO_PI * (float)led / (float)NLED);
    w->gl = fm_sqrtf(0.5f * (1.0f - pan));
    w->gr = fm_sqrtf(0.5f * (1.0f + pan));
    return 1;
}

static PLAT_RAM_CODE void take_commands(void)
{
    while (cq_r != cq_w) {
        cmd_t *c = &cq[cq_r & (NCMD - 1u)];
        uint32_t i;
        if (c->type == CMD_PLAY && c->pl < L_NP && c->cre < NCRE) {
            player_t *p = &pl[c->pl];
            for (i = 0; i < L_NV; i++)   /* the same player again: its old bells ring out */
                if (vo[i].on && vo[i].pl == c->pl)
                    vo[i].rel = 1;
            p->on = 1; p->cre = c->cre; p->ni = 0; p->t = 0.0f; p->gain = c->gain;
        } else if (c->type == CMD_STOP && c->pl < L_NP) {
            pl[c->pl].on = 0;
            for (i = 0; i < L_NV; i++)
                if (vo[i].on && vo[i].pl == c->pl)
                    vo[i].rel = 1;
        } else if (c->type == CMD_ALLOFF) {
            for (i = 0; i < L_NP; i++)
                pl[i].on = 0;
            for (i = 0; i < L_NV; i++)
                vo[i].rel = 1;
            npend = 0;
        }
        __asm__ volatile("" ::: "memory");
        cq_r++;
    }
}

static inline AI int16_t s16(float x)
{
    int32_t v = (int32_t)(x * 8192.0f);
    return (int16_t)(v > 32767 ? 32767 : v < -32768 ? -32768 : v);
}

/* the players: each one's clock on by a block; the notes it reaches, rung */
static PLAT_RAM_CODE void players_run(uint32_t n, float slow)
{
    uint32_t k, i, left = 0;
    for (i = 0; i < npend; i++) {        /* the notes that waited for a voice */
        pend_t *q = &pend[i];
        if (!bell_start(q->p, q->v, q->d_ms, q->led, q->pl, q->gain)) {
            pend_t *t = &pend[left++];   /* (field by field: a struct copy could call memcpy, in the flash) */
            t->p = q->p; t->v = q->v; t->led = q->led; t->pl = q->pl; t->d_ms = q->d_ms; t->gain = q->gain;
        }
    }
    npend = left;
    for (k = 0; k < L_NP; k++) {
        player_t *p = &pl[k];
        const creature_t *c;
        if (!p->on) {
            pl_time[k] = -1;
            pl_cre[k] = -1;
            continue;
        }
        c = &CRE[p->cre];
        while (p->ni < c->nno && (float)c->no[p->ni].t <= p->t) {
            const note_t *no = &c->no[p->ni];
            float d = (float)no->d * slow;
            if (!bell_start(no->p, no->v, d, no->led, k, p->gain) && npend < NPEND) {
                pend_t *q = &pend[npend++];
                q->p = no->p; q->v = no->v; q->led = no->led; q->pl = (uint8_t)k; q->d_ms = d; q->gain = p->gain;
            }
            p->ni++;
        }
        pl_time[k] = (int32_t)p->t;
        pl_cre[k] = p->cre;
        p->t += (float)n * (1000.0f / SR) / slow;
        if (p->t >= (float)c->len) {
            if (conf.loop && k == 0) { p->t = 0.0f; p->ni = 0; }
            else p->on = 0;
        }
    }
}

/* one control step of a bell: CR samples (or fewer) onto the bus */
static PLAT_RAM_CODE void voice_run(voice_t *v, float *bl, float *br, uint32_t n)
{
    float ab0 = v->ab, ap0 = v->ap, ix0 = v->ix, att0 = v->att, ab1, ap1, ix1, att1, dab, dap, dix, dat, a, b, x, m;
    uint32_t k;
    if (v->left > 0) {
        v->left -= (int32_t)n;
        if (v->left <= 0)
            v->rel = 1;
    }
    ab1 = v->rel ? ab0 * v->kb_rel : v->sus + (ab0 - v->sus) * v->kb_hold;
    ap1 = ap0 * v->kp;
    ix1 = 0.03f + (ix0 - 0.03f) * v->ki;
    att1 = att0 + v->att_step;
    if (att1 > 1.0f) att1 = 1.0f;
    if (v->kill) {                       /* stolen: gone within the step */
        ab1 = 0.0f; ap1 = 0.0f;
    }
    dab = (ab1 - ab0) / (float)n; dap = (ap1 - ap0) / (float)n; dix = (ix1 - ix0) / (float)n; dat = (att1 - att0) / (float)n;
    a = ab0; b = ap0; m = ix0;
    {
        float at = att0;
        for (k = 0; k < n; k++) {
            float env;
            v->ph += v->inc;
            if (v->ph >= 1.0f) v->ph -= 1.0f;
            v->ph2 += v->inc2;
            if (v->ph2 >= 1.0f) v->ph2 -= 1.0f;
            env = at * v->g;
            x = sin_t(v->ph + m * sin_t(v->ph)) * a      /* the body: a soft FM tone (its own harmonics, warm) */
              + sin_t(v->ph2) * b;                     /* the glass */
            x *= env;
            bl[k] += x * v->gl;
            br[k] += x * v->gr;
            a += dab; b += dap; m += dix; at += dat;
        }
    }
    v->ab = ab1; v->ap = ap1; v->ix = ix1; v->att = att1;
    if (v->kill || (v->rel && ab1 < 0.001f && ap1 < 0.001f))   /* -60 dB: gone */
        v->on = 0;
}

PLAT_RAM_CODE void lt_render(int32_t *lr, uint32_t n, uint32_t master_q12)
{
    uint32_t i, k, c0, nv = 0;
    float gain = (float)master_q12 / 4096.0f * 8300000.0f * 0.9f;
    const space_t *sp;
    float slow, send;
    if (conf_seq != conf_seen) {
        uint8_t old = conf.space;
        conf_seen = conf_seq;
        {                                /* (byte by byte: a struct copy would call memcpy, in the flash) */
            const volatile uint8_t *f = (const volatile uint8_t *)&conf_q;
            uint8_t *t = (uint8_t *)&conf;
            uint32_t b;
            for (b = 0; b < sizeof conf; b++)
                t[b] = f[b];
        }
        if (conf.space >= NSPACE)
            conf.space = SP_MIDNIGHT;
        if (conf.space != old)
            space_apply();
    }
    take_commands();
    if (n > 256u)
        n = 256u;
    sp = &SPACE[conf.space];
    slow = (float)(1u << (conf.speed > 2u ? 2u : conf.speed));
    send = sp->verb * (float)conf.verb * 0.1f;
    players_run(n, slow);
    for (i = 0; i < n; i++)
        bus_l[i] = bus_r[i] = 0.0f;
    for (k = 0; k < L_NV; k++) {
        voice_t *v = &vo[k];
        if (!v->on)
            continue;
        nv++;
        for (c0 = 0; c0 < n && v->on; c0 += CR)
            voice_run(v, bus_l + c0, bus_r + c0, n - c0 < CR ? n - c0 : CR);
    }
    nvoices = nv;
    for (i = 0; i < n; i++) {
        float l = bus_l[i], r = bus_r[i], wl = 0.0f, wr = 0.0f, m;
        if (echo_d) {                    /* the echo */
            uint32_t rd = echo_w >= echo_d ? echo_w - echo_d : echo_w + ECHO_N - echo_d;
            float y = (float)echo_buf[rd] / 8192.0f;
            echo_lp += (y - echo_lp) * 0.25f;
            echo_buf[echo_w] = s16((l + r) * 0.5f + echo_lp * sp->echo_fb);
            l += echo_lp * sp->echo_mix;
            r += echo_lp * sp->echo_mix * 0.85f;
        } else
            echo_buf[echo_w] = 0;
        if (++echo_w >= ECHO_N)
            echo_w = 0;
        if (send > 0.0f) {               /* the place: pre-delay, then 8 lines through a Hadamard matrix */
            float in, y[FDN_N], a0, a1, a2, a3, b0, b1, b2, b3;
            pre_buf[pre_w] = s16((l + r) * 0.5f * send);
            in = (float)pre_buf[pre_w >= pre_d ? pre_w - pre_d : pre_w + PRE_N - pre_d] * (1.0f / 8192.0f);
            for (k = 0; k < FDN_N; k++) {
                uint32_t rd = fdn_w[k] >= fdn_len[k] ? fdn_w[k] - fdn_len[k] : fdn_w[k] + fdn_cap[k] - fdn_len[k];
                float x = (float)fdn_buf[fdn_off[k] + rd] / 8192.0f;
                fdn_lp[k] += (x - fdn_lp[k]) * fdn_damp;
                y[k] = fdn_lp[k];
            }
            wl = (y[0] + y[2] + y[4] + y[6]) * 0.5f;
            wr = (y[1] + y[3] + y[5] + y[7]) * 0.5f;
            a0 = y[0] + y[1]; a1 = y[0] - y[1]; a2 = y[2] + y[3]; a3 = y[2] - y[3];
            b0 = y[4] + y[5]; b1 = y[4] - y[5]; b2 = y[6] + y[7]; b3 = y[6] - y[7];
            y[0] = a0 + a2; y[2] = a0 - a2; y[1] = a1 + a3; y[3] = a1 - a3;
            y[4] = b0 + b2; y[6] = b0 - b2; y[5] = b1 + b3; y[7] = b1 - b3;
            for (k = 0; k < 4u; k++) {
                float p = y[k], q = y[k + 4u];
                y[k] = (p + q) * 0.35355339f;
                y[k + 4u] = (p - q) * 0.35355339f;
            }
            for (k = 0; k < FDN_N; k++) {
                fdn_buf[fdn_off[k] + fdn_w[k]] = s16(y[k] * fdn_g[k] + in * ((k & 1u) ? -0.5f : 0.5f));
                if (++fdn_w[k] >= fdn_cap[k])
                    fdn_w[k] = 0;
            }
        } else
            pre_buf[pre_w] = 0;
        if (++pre_w >= PRE_N)
            pre_w = 0;
        l += wl;
        r += wr;
        l = fm_tanhf(l * 1.15f);         /* a soft limiter: never a hard clip */
        r = fm_tanhf(r * 1.15f);
        m = fm_fabsf(l) > fm_fabsf(r) ? fm_fabsf(l) : fm_fabsf(r);
        if (m > level_pk)
            level_pk = m;
        gain_now += (gain - gain_now) * 0.004f;
        lr[2 * i] = (int32_t)(l * gain_now);
        lr[2 * i + 1] = (int32_t)(r * gain_now);
    }
    level_out = (uint32_t)(fm_clampf(level_pk, 0.0f, 1.0f) * 255.0f);
    level_pk *= 0.85f;
}
