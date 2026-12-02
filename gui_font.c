#define STB_TRUETYPE_IMPLEMENTATION
#include "gui_internal.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static gui_kes_glif_t *gui_nadji_ili_napravi_glif(gui_ttf_font_t *f, uint32_t cp)
{
    uint32_t idx = cp % GUI_GLIF_KES_VELICINA;
    for (int i = 0; i < GUI_GLIF_KES_VELICINA; i++) {
        uint32_t slot = (idx + i) % GUI_GLIF_KES_VELICINA;
        if (f->kes[slot].popunjen && f->kes[slot].codepoint == cp) {
            return &f->kes[slot];
        }
        if (!f->kes[slot].popunjen) {
            gui_kes_glif_t *g = &f->kes[slot];
            int adv, lsb;
            stbtt_GetCodepointHMetrics(&f->info, (int)cp, &adv, &lsb);
            g->advance = (int)(adv * f->skala + 0.5f);
            g->alfa_mapa = stbtt_GetCodepointBitmap(&f->info, 0, f->skala, (int)cp,
                                                    &g->sirina, &g->visina, &g->xoff, &g->yoff);
            g->codepoint = cp;
            g->popunjen = true;
            return g;
        }
    }
    return NULL;
}

bool gui_font_ucitaj(gui_prozor_t *p, const char *putanja, float visina_px)
{
    FILE *fp = fopen(putanja, "rb");
    if (!fp) {
        printf("[SRBIN GUI] Greska: Ne mogu da otvorim font %s\n", putanja);
        return false;
    }

    fseek(fp, 0, SEEK_END);
    long velicina = ftell(fp);
    fseek(fp, 0, SEEK_SET);

    if (velicina <= 0) {
        fclose(fp);
        return false;
    }

    p->ttf.ttf_podaci = malloc((size_t)velicina);
    if (!p->ttf.ttf_podaci) {
        fclose(fp);
        return false;
    }

    if (fread(p->ttf.ttf_podaci, 1, (size_t)velicina, fp) != (size_t)velicina) {
        free(p->ttf.ttf_podaci);
        p->ttf.ttf_podaci = NULL;
        fclose(fp);
        return false;
    }
    fclose(fp);

    if (!stbtt_InitFont(&p->ttf.info, p->ttf.ttf_podaci, 0)) {
        free(p->ttf.ttf_podaci);
        p->ttf.ttf_podaci = NULL;
        return false;
    }

    p->ttf.skala = stbtt_ScaleForPixelHeight(&p->ttf.info, visina_px);
    stbtt_GetFontVMetrics(&p->ttf.info, &p->ttf.ascent, &p->ttf.descent, &p->ttf.line_gap);
    p->ttf.ucitano = true;
    return true;
}

void gui_font_oslobodi(gui_prozor_t *p)
{
    for (int i = 0; i < GUI_GLIF_KES_VELICINA; i++) {
        if (p->ttf.kes[i].popunjen && p->ttf.kes[i].alfa_mapa) {
            stbtt_FreeBitmap(p->ttf.kes[i].alfa_mapa, NULL);
            p->ttf.kes[i].alfa_mapa = NULL;
            p->ttf.kes[i].popunjen = false;
        }
    }
    if (p->ttf.ttf_podaci) {
        free(p->ttf.ttf_podaci);
        p->ttf.ttf_podaci = NULL;
    }
    p->ttf.ucitano = false;
}

float gui_font_sirina_teksta(nk_handle handle, float height, const char *text, int len)
{
    (void)height;
    gui_prozor_t *p = (gui_prozor_t *)handle.ptr;
    if (!p || !p->ttf.ucitano || !text || len <= 0)
        return (float)len * 8.0f;

    float ukupno = 0.0f;
    int offset = 0;
    while (offset < len) {
        nk_rune cp = 0;
        int glif_bajtova = nk_utf_decode(text + offset, &cp, len - offset);
        if (glif_bajtova <= 0) break;
        offset += glif_bajtova;

        gui_kes_glif_t *g = gui_nadji_ili_napravi_glif(&p->ttf, (uint32_t)cp);
        if (g) ukupno += (float)g->advance;
    }
    return ukupno;
}

void gui_font_nacrtaj_tekst(gui_prozor_t *p, int x, int y, const char *tekst, int duzina, struct nk_color boja, struct nk_rect clip)
{
    if (!p || !p->ttf.ucitano || !tekst || duzina <= 0) return;

    int baseline = y + (int)(p->ttf.ascent * p->ttf.skala);
    int kursor_x = x;
    int offset = 0;

    while (offset < duzina) {
        nk_rune cp = 0;
        int glif_bajtova = nk_utf_decode(tekst + offset, &cp, duzina - offset);
        if (glif_bajtova <= 0) break;
        offset += glif_bajtova;

        gui_kes_glif_t *g = gui_nadji_ili_napravi_glif(&p->ttf, (uint32_t)cp);
        if (!g) continue;

        if (g->alfa_mapa) {
            for (int gy = 0; gy < g->visina; gy++) {
                int py = baseline + g->yoff + gy;
                if (py < 0 || py >= p->visina || py < (int)clip.y || py >= (int)(clip.y + clip.h))
                    continue;

                for (int gx = 0; gx < g->sirina; gx++) {
                    int px = kursor_x + g->xoff + gx;
                    if (px < 0 || px >= p->sirina || px < (int)clip.x || px >= (int)(clip.x + clip.w))
                        continue;

                    uint8_t alpha = g->alfa_mapa[gy * g->sirina + gx];
                    if (alpha == 0) continue;

                    uint32_t a = (alpha * boja.a) / 255;
                    uint32_t ia = 255 - a;
                    uint32_t dst = p->pikseli[py * p->sirina + px];

                    uint32_t r = (boja.r * a + ((dst >> 16) & 0xFF) * ia) / 255;
                    uint32_t gr = (boja.g * a + ((dst >> 8) & 0xFF) * ia) / 255;
                    uint32_t b = (boja.b * a + (dst & 0xFF) * ia) / 255;

                    p->pikseli[py * p->sirina + px] = (0xFFU << 24) | (r << 16) | (gr << 8) | b;
                }
            }
        }
        kursor_x += g->advance;
    }
}
