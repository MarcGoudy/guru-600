/* Guru-600 1.5.0 : POLY MOD > PM D2 et EXTRAS 2 > SLOPE gardés avec un son dans une place (SAVE > PLACE), après un
 * renommage par l'éditeur et après un rallumage ; un son d'usine les remet à 0 ; les libellés et les plages.
 *   cc -O2 -w -I../Felucca/build/gen -I../Felucca/firmware/src -I../Felucca/web/emu -o build/p600_d2_test tests/p600_d2_test.c -lm
 *   build/p600_d2_test */
#include "felucca_web.c"
static void run(double ms)
{
    uint32_t n = (uint32_t)(ms * 44.1 + 0.5), k;
    for (k = 0; k < n; k += 128u)
        web_render(n - k < 128u ? n - k : 128u);
}
static void rallume(void)
{
    memset(p6_imp, 0, sizeof p6_imp);
    p6_booted = 0;
    ENG_P600.presets = P600_PRESETS;
    ENG_P600.npresets = P600_NFIX;
    p600_boot();
}
static int bad;
static void check(const char *what, int ok) { printf("%-62s %s\n", what, ok ? "ok" : "ÉCHEC"); bad |= !ok; }
int main(void)
{
    track_t *t = &trk[0];
    const param_desc_t *d;
    web_nor_erase();
    web_boot();
    run(3000);
    set_engine_of(t, ENGI_P600);
    apply_preset_to(t, 11);
    check("son d'usine : PM D2 0, SLOPE 0", t->p[P6_PMD2] == 0 && t->p[P6_SLOPE] == 0);
    d = track_desc(t, P_ED_FX);
    check("PM D2 : libellé, 0..7, ALL", str_eq(d->label, "PM D2") && d->min == 0 && d->max == 7 && str_eq(d->names[7], "ALL"));
    d = track_desc(t, P_FTYPE);
    check("SLOPE : libellé, 24 dB / 12 dB", str_eq(d->label, "SLOPE") && d->max == 1 && str_eq(d->names[1], "12 dB"));
    t->p[P6_PMD2] = 5; t->p[P6_SLOPE] = 1; t->p[P6_HPF] = 40; t->p[P6_L2DST] = 3;
    check("SAVE > PLACE 210", (p600_store_track(t, 209) & 0xF00u) == 0x100u);
    apply_preset_to(t, 11);
    check("un autre son : remis à 0", t->p[P6_PMD2] == 0 && t->p[P6_SLOPE] == 0);
    apply_preset_to(t, 209);
    check("la place 210 : PM D2 5, SLOPE 12 dB, HPF 40", t->p[P6_PMD2] == 5 && t->p[P6_SLOPE] == 1 && t->p[P6_HPF] == 40);
    check("renommage", p600_rename(209, (const uint8_t *)"MON SON", 7) == 0);
    apply_preset_to(t, 209);
    check("après le renommage : tout gardé (HPF, LFO B, PM D2, SLOPE)",
          t->p[P6_PMD2] == 5 && t->p[P6_SLOPE] == 1 && t->p[P6_HPF] == 40 && t->p[P6_L2DST] == 3);
    run(3000);                                         /* (p600_store_poll: kept in flash) */
    rallume();
    apply_preset_to(t, 209);
    check("après rallumage : tout gardé", t->p[P6_PMD2] == 5 && t->p[P6_SLOPE] == 1 && t->p[P6_HPF] == 40);
    set_engine_of(t, 0);
    check("passage à ANALOG : son filtre en LP (TYPE 0)", t->p[P_FTYPE] == 0);
    printf(bad ? "ÉCHEC\n" : "tout est bon\n");
    return bad;
}
