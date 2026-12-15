/* Guru-600 1.9 : OSC A et OSC B en forme continue (P600 > SHAPE : A SHP, B SHP), de la dent de scie au triangle, à la
 * dent de scie + impulsion, puis à l'impulsion ; OFF = A WAV / B WAV comme avant. Gardés avec un son dans une place
 * (SAVE > PLACE), après un renommage et un rallumage ; un son d'usine les remet à OFF ; affichage, verrou par pas, son.
 * Sur le banc d'essai de l'interface (tests/ui_test.c, sa préparation seule) :
 *   cc -O1 -w -DFELUCCA_TEST_ORIG -DFELUCCA_TEST_NO3D -Ibuild/gen -Ifirmware/src -Itests -o build/host/p600_shape_test tests/p600_shape_test.c -lm */
#define UI_PRELUDE_ONLY 1
#include "ui_test.c"
#include "../firmware/src/p600_store.c"
#include <math.h>
static double peak, energy;
static void run(double ms)                         /* the mix, ms of it: its peak (1.0 full scale) and energy */
{
    uint32_t n = (uint32_t)(ms * FS / 1000.0) / CTL, k, i;
    int32_t o[2 * CTL];
    for (k = 0; k < n; k++) {
        memset(o, 0, sizeof o);
        mix_block(o, CTL);
        for (i = 0; i < 2u * CTL; i += 2u) {
            double s = o[i] / 32768.0;                 /* (the mix: 16 bits, soft clipped) */
            if (fabs(s) > peak) peak = fabs(s);
            energy += s * s;
        }
    }
}
static void rallume(void)                          /* (no flash on this bench: the places' object as kept, read
                                                    * back as p600_boot does: version 2, its bytes as they are) */
{
    static p6st_t kept;
    p6st.magic = P6ST_MAGIC; p6st.ver = 2u; p6st.n = P6_NIMP;
    kept = p6st;
    memset(&p6st, 0, sizeof p6st);
    p6st = kept;
    p600_apply();
}
static int bad;
static void verif(const char *what, int ok) { printf("p600 shape: %-70s %s\n", what, ok ? "ok" : "FAIL"); bad |= !ok; }
#define check verif
static int shows(const track_t *t, uint32_t id, int32_t shape, const char *want)
{
    char v[16];
    const char *u;
    param_format(track_desc(t, id), 127 - shape, v, &u);
    return str_eq(v, want) && !u[0];
}
static int showsp(const track_t *t, uint32_t id, int32_t shape, const char *want)   /* (a value in %) */
{
    char v[16];
    const char *u;
    param_format(track_desc(t, id), 127 - shape, v, &u);
    return str_eq(v, want) && str_eq(u, "%");
}
static double chord(track_t *t)
{
    static const uint8_t C[3] = {48, 55, 64};
    uint32_t i;
    peak = energy = 0;
    for (i = 0; i < 3u; i++) trk_note_on(t, C[i], 100);
    run(600);
    for (i = 0; i < 3u; i++) trk_note_off(t, C[i]);
    run(1500);
    return energy;
}
int main(void)
{
    track_t *t = &trk[0];
    const param_desc_t *d;
    uint32_t w0, w1;
    int32_t k, s, ok;
    ui_power_on();
    song.master_q12 = 4096;                            /* (the MASTER knob: 0 on this bench) */
    set_engine_of(t, ENGI_P600);
    apply_preset_to(t, 11);
    check("son d'usine : A SHP et B SHP à OFF (127 rangé)", t->p[P6_ASHP] == 127 && t->p[P6_BSHP] == 127);
    d = track_desc(t, P_LN0);
    check("A SHP : libellé, 0..127, par défaut OFF", str_eq(d->label, "A SHP") && d->min == 0 && d->max == 127 && d->def == 127);
    check("B SHP : libellé", str_eq(track_desc(t, P_LN1)->label, "B SHP"));
    check("affichage : OFF, puis 0 % (SAW), 33 % (TRI), 67 % (SAW+P), 100 % (PLS)",
          shows(t, P_LN0, 0, "OFF") && showsp(t, P_LN0, 1, "0") && showsp(t, P_LN0, 43, "33") && showsp(t, P_LN1, 85, "67") &&
          showsp(t, P_LN1, 127, "100") && showsp(t, P_LN0, 64, "50"));
    k = p6_shape(1, &w0, &w1);
    ok = w0 == 1u && k == 0;
    k = p6_shape(43, &w0, &w1);
    ok &= w0 == 2u && k == 0;
    k = p6_shape(85, &w0, &w1);
    ok &= w0 == 5u && k == 0;
    k = p6_shape(127, &w0, &w1);
    ok &= w1 == 4u && k == 256;
    k = p6_shape(22, &w0, &w1);
    ok &= w0 == 1u && w1 == 2u && k == 128;
    for (s = 1, k = -1; s <= 127; s++) {               /* (always forward, between two neighbours) */
        int32_t x = p6_shape(s, &w0, &w1), g = w0 == 1u ? 0 : w0 == 2u ? 256 : 512;
        ok &= x >= 0 && x <= 256 && g + x >= k;
        k = g + x;
    }
    check("le parcours : SAW 1, TRI 43, SAW+P 85, PLS 127, toujours en avant", ok);
    {   /* SHAPE at a wave's place plays that wave as A WAV does, sample for sample (the oscillator alone) */
        uint32_t ph = 0x12345678u, inc = 0x01234567u, pw = 0x80000000u, i;
        int32_t a, b;
        ok = 1;
        for (i = 0; i < 2000u; i++, ph += inc) {
            k = p6_shape(1, &w0, &w1);   a = p6_osc_m(w0, w1, k, ph, inc, pw); b = p6_osc(1, ph, inc, pw); ok &= a == b;
            k = p6_shape(43, &w0, &w1);  a = p6_osc_m(w0, w1, k, ph, inc, pw); b = p6_osc(2, ph, inc, pw); ok &= a == b;
            k = p6_shape(85, &w0, &w1);  a = p6_osc_m(w0, w1, k, ph, inc, pw); b = p6_osc(5, ph, inc, pw); ok &= a == b;
            k = p6_shape(127, &w0, &w1); a = p6_osc_m(w0, w1, k, ph, inc, pw); b = p6_osc(4, ph, inc, pw); ok &= a == b;
        }
        check("SHAPE à SAW, TRI, SAW+P, PLS = A WAV sur cette onde, échantillon par échantillon", ok);
    }
    {
        double e0, e1, e2, p1, p2;
        uint32_t b;
        t->p[P6_VINT] = 0;
        t->p[P_MUTE] = 0;
        for (b = 0; b < 256u && (t->xf_on || t->eng_req != t->engine); b++) {   /* the engine switch done (its fade) */
            int32_t o[2 * CTL];
            mix_block(o, CTL);
        }
        e0 = chord(t);
        t->p[P6_ASHP] = 127 - 22; t->p[P6_BSHP] = 127 - 106;
        e1 = chord(t); p1 = peak;
        t->p[P6_ASHP] = 127 - 127; t->p[P6_BSHP] = 127 - 1;
        e2 = chord(t); p2 = peak;
        check("le son avec SHAPE : présent, autre qu'OFF, sans saturer", e0 > 0 && e1 > 0 && e2 > 0 && e1 != e0 && e2 != e1 &&
              p1 > 0.05 && p1 < 0.99 && p2 > 0.05 && p2 < 0.99);
        printf("  (énergie OFF %g, SAW~TRI / SAW+P~PLS %g, PLS / SAW %g ; crêtes %g %g)\n", e0, e1, e2, p1, p2);
    }
    check("verrou par pas permis sur A SHP et B SHP (P600)", ev_id_ok(t, P_LN0) && ev_id_ok(t, P_LN1) && !ev_id_ok(t, P_LN2));
    t->p[P6_ASHP] = 127 - 50; t->p[P6_BSHP] = 127 - 100;
    t->p[P6_POLY] = 0; t->p[P6_SUB] = 127 - 30; t->p[P6_L2AMT] = 127 - 70; t->p[P6_L2RATE] = 90; t->p[P6_HPF] = 40;
    t->p[P6_NOIS] = 12; t->p[P6_PMD2] = 5; t->p[P6_SLOPE] = 1; t->p[P6_L2DST] = 3;
    check("SAVE > PLACE 211", (p600_store_track(t, 210) & 0xF00u) == 0x100u);
    apply_preset_to(t, 11);
    check("un son d'usine : SHAPE remis à OFF", t->p[P6_ASHP] == 127 && t->p[P6_BSHP] == 127);
#define GARDE(t) ((t)->p[P6_ASHP] == 127 - 50 && (t)->p[P6_BSHP] == 127 - 100 && (t)->p[P6_POLY] == 0 && \
                  (t)->p[P6_SUB] == 127 - 30 && (t)->p[P6_L2AMT] == 127 - 70 && (t)->p[P6_L2RATE] == 90 && \
                  (t)->p[P6_HPF] == 40 && (t)->p[P6_NOIS] == 12 && (t)->p[P6_PMD2] == 5 && (t)->p[P6_SLOPE] == 1 && \
                  (t)->p[P6_L2DST] == 3)
    apply_preset_to(t, 210);
    check("la place 211 : SHAPE 50 / 100, POLY 8, SUB, LFO B, HPF, NOISE, PM D2, SLOPE gardés", GARDE(t));
    check("renommage", p600_rename(210, (const uint8_t *)"FORME", 5) == 0);
    apply_preset_to(t, 210);
    check("après le renommage : tout gardé", GARDE(t));
    rallume();
    apply_preset_to(t, 210);
    check("après rallumage : tout gardé", GARDE(t));
    {   /* a place of before 1.9 (those bits 0): SHAPE OFF, the rest as it was */
        int32_t at = p6_find(210);
        p6st.x2[at].poly &= 1u; p6st.x2[at].rsv &= 15u; p6st.x2[at].l2rate &= 127u; p6st.x2[at].sub &= 127u;
        p6st.x2[at].l2amt &= 127u;
        apply_preset_to(t, 210);
        check("une place d'avant la 1.9 : SHAPE à OFF, le reste tel quel",
              t->p[P6_ASHP] == 127 && t->p[P6_BSHP] == 127 && t->p[P6_SUB] == 127 - 30 && t->p[P6_L2RATE] == 90);
    }
    printf(bad ? "p600 shape: FAILED\n" : "p600 shape: all passed\n");
    return bad;
}
