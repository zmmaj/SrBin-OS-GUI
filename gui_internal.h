#ifndef GUI_INTERNAL_H
#define GUI_INTERNAL_H

#include <display.h>
#include <gfx/bitmap.h>
#include <gfx/context.h>
#include <fibril.h>
#include <fibril_synch.h>
#include <stdbool.h>
#include <stdint.h>

#ifndef SRBIN_NUKLEAR_VEC_UKLJUCEN
#define NK_INCLUDE_FIXED_TYPES
#define NK_INCLUDE_STANDARD_BOOL
#include "nuklear.h"
#endif

#include "srbin_gui.h"

#define GUI_ARENA_SIZE (64 * 1024)
#define GUI_GLIF_KES_VELICINA 512
#define GUI_MAX_TASTER_DOGADJAJA 32
#define GUI_MAX_MIS_DOGADJAJA 16
#define GUI_MAX_KONTROLA_STANJA 16

typedef struct {
    enum nk_keys nk_taster;
    bool dole;
} gui_taster_dogadjaj_t;

typedef struct {
    int dugme;
    int x;
    int y;
    bool dole;
} gui_mis_dogadjaj_t;

typedef struct {
    uint32_t codepoint;
    bool popunjen;
    int sirina;
    int visina;
    int xoff;
    int yoff;
    int advance;
    uint8_t *alfa_mapa;
} gui_kes_glif_t;

typedef struct {
    uint8_t *ttf_podaci;
    stbtt_fontinfo info;
    float skala;
    int ascent;
    int descent;
    int line_gap;
    bool ucitano;
    gui_kes_glif_t kes[GUI_GLIF_KES_VELICINA];
} gui_ttf_font_t;

typedef struct {
    nk_hash id;
    float skrol_x;
} gui_unos_stanje_t;

typedef struct {
    nk_hash id;
    float skrol_x;
} gui_lista_stanje_t;

struct gui_prozor {
    display_window_t *dwnd;
    gfx_context_t *gc;
    gfx_bitmap_t *bitmap;
    uint32_t *pikseli;
    char *naslov;
    int sirina;
    int visina;
    int stara_sirina;
    int stara_visina;
    gfx_rect_t novi_rect;
    bool promenjena_velicina;
    gui_boja_t pozadina;
    bool naslovna_traka;
    bool maksimizovan;
    bool zatvoren;
    bool dijalog_aktivan;
    bool meni_otvoren;

    /* Stanja kontrola po prozoru (za podrsku vise prozora istovremeno) */
    nk_hash aktivni_meni_id;
    int otvoreni_traka_meni;

    gui_unos_stanje_t unos_stanja[GUI_MAX_KONTROLA_STANJA];
    int broj_unos_stanja;
    nk_hash unos_vuce_h_id;

    gui_lista_stanje_t lista_stanja[GUI_MAX_KONTROLA_STANJA];
    int broj_lista_stanja;
    nk_hash lista_vuce_v_id;
    nk_hash lista_vuce_h_id;
    nk_hash lista_ceka_klik_id;
    int lista_ceka_klik_indeks;
    uint64_t lista_ceka_klik_ms;

    struct nk_context ctx;
    struct nk_user_font nk_font;
    gui_ttf_font_t ttf;
    uint8_t arena[GUI_ARENA_SIZE];

    /* Baferovani ulaz sa display servera */
    fibril_mutex_t lock;
    int mis_x;
    int mis_y;
    gui_mis_dogadjaj_t mis_dogadjaji[GUI_MAX_MIS_DOGADJAJA];
    int broj_mis_dogadjaja;
    float scroll_x;
    float scroll_y;

    /* Tastatura sa display servera */
    char unos_teksta[64];
    int unos_teksta_duzina;
    gui_taster_dogadjaj_t tasteri[GUI_MAX_TASTER_DOGADJAJA];
    int broj_tastera;
    bool ctrl_dole;
    char precica_znak;
    bool precica_sa_ctrl;
     /* Kontekstni meni (desni klik) */
    nk_hash aktivni_kontekst_id;
    float kontekst_x;
    float kontekst_y;
};

static inline struct nk_color gui_u_nk_boju(gui_boja_t b)
{
    return nk_rgba((b >> 16) & 0xFF, (b >> 8) & 0xFF, b & 0xFF, (b >> 24) & 0xFF);
}

/* Font modul (gui_font.c) */
bool gui_font_ucitaj(gui_prozor_t *p, const char *putanja, float visina_px);
void gui_font_oslobodi(gui_prozor_t *p);
float gui_font_sirina_teksta(nk_handle handle, float height, const char *text, int len);
void gui_font_nacrtaj_tekst(gui_prozor_t *p, int x, int y, const char *tekst, int duzina, struct nk_color boja, struct nk_rect clip);

/* Rasterizer (gui_render.c) */
void gui_rasterizuj_komande(gui_prozor_t *p);

#endif
