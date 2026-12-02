#define NK_INCLUDE_FIXED_TYPES
#define NK_INCLUDE_STANDARD_BOOL
#define NK_IMPLEMENTATION
#include "nuklear.h"
#define SRBIN_NUKLEAR_VEC_UKLJUCEN

static double gui_stb_sqrt(double x) {
    if (x <= 0.0) return 0.0;
    double r = x;
    for (int i = 0; i < 16; i++) r = 0.5 * (r + x / r);
    return r;
}

static double gui_stb_pow(double x, double y) {
    /* stbtt__cuberoot koristi STBTT_pow(x, 1.0f/3.0f) */
    if (x <= 0.0) return 0.0;
    if (y > 0.33 && y < 0.34) {
        double r = x;
        for (int i = 0; i < 16; i++) r = (2.0 * r + x / (r * r)) / 3.0;
        return r;
    }
    return 1.0;
}

static double gui_stb_fmod(double x, double y) {
    if (y == 0.0) return 0.0;
    return x - (double)((int)(x / y)) * y;
}

#define STBTT_sqrt(x)   gui_stb_sqrt(x)
#define STBTT_pow(x,y)  gui_stb_pow(x,y)
#define STBTT_fmod(x,y) gui_stb_fmod(x,y)
#define STBTT_cos(x)    ((double)nk_cos((float)(x)))
#define STBTT_acos(x)   (1.5707963 - (x))
#define STBTT_fabs(x)   ((x) < 0.0 ? -(x) : (x))
#define STBTT_ifloor(x) ((int)((x) < (double)(int)(x) ? (int)(x) - 1 : (int)(x)))
#define STBTT_iceil(x)  ((int)((x) > (double)(int)(x) ? (int)(x) + 1 : (int)(x)))
#define STB_TRUETYPE_IMPLEMENTATION
#include "src/stb_truetype.h"

#include "gui_font.c"
#include "gui_render.c"
#include "gui_prozor.c"
#include "gui_dugme.c"
#include "gui_slajder.c"
#include "gui_natpis.c"
#include "gui_unos.c"
#include "gui_izbor.c"
#include "gui_meni.c"
#include "gui_lista.c"
#include "gui_dijalog.c"
#include "gui_napredak.c"
#include "gui_slika.c"
#include "gui_kartice.c"
#include "gui_traka_menija.c"
#include "gui_fajl_dijalog.c"
#include "gui_statusna_traka.c"
#include "gui_kontekst_meni.c"

static void *force_keep_nk_inv_sqrt __attribute__((unused)) = (void *) &nk_inv_sqrt;
