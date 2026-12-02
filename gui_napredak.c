#include "gui_internal.h"
#include <stdio.h>
#include <string.h>

void nacrtaj_napredak(gui_prozor_t *p,
                      int x, int y, int x1, int y1,
                      int trenutno, int maksimum,
                      gui_boja_t boja_pozadine, gui_boja_t boja_ispune,
                      bool prikazi_procenat)
{
    if (!p) return;

    float w = (float)(x1 - x);
    float h = (float)(y1 - y);
    if (w <= 4.0f || h <= 4.0f) return;

    if (maksimum <= 0) maksimum = 1;
    if (trenutno < 0) trenutno = 0;
    if (trenutno > maksimum) trenutno = maksimum;

    struct nk_rect lokalno = nk_rect((float)x, (float)y, w, h);
    struct nk_rect ekran = nk_layout_space_rect_to_screen(&p->ctx, lokalno);
    struct nk_command_buffer *canvas = nk_window_get_canvas(&p->ctx);

    struct nk_color bg = gui_u_nk_boju(boja_pozadine);
    struct nk_color fg = gui_u_nk_boju(boja_ispune);

    /* Pozadina i okvir trake */
    nk_fill_rect(canvas, ekran, 0.0f, bg);
    nk_stroke_rect(canvas, ekran, 0.0f, 1.0f, nk_rgb(90, 140, 190));

    float odnos = (float)trenutno / (float)maksimum;
    bool vertikalno = (h > w);

    if (vertikalno) {
        /* Vertikalni progress bar: puni se odozdo nagore */
        float ispuna_h = (h - 4.0f) * odnos;
        if (ispuna_h > 0.0f) {
            float ispuna_y = (ekran.y + h - 2.0f) - ispuna_h;
            struct nk_rect ispuna = nk_rect(ekran.x + 2.0f, ispuna_y, w - 4.0f, ispuna_h);
            nk_fill_rect(canvas, ispuna, 0.0f, fg);
        }
    } else {
        /* Horizontalni progress bar: puni se sleva nadesno */
        float ispuna_w = (w - 4.0f) * odnos;
        if (ispuna_w > 0.0f) {
            struct nk_rect ispuna = nk_rect(ekran.x + 2.0f, ekran.y + 2.0f, ispuna_w, h - 4.0f);
            nk_fill_rect(canvas, ispuna, 0.0f, fg);
        }
    }

    /* Opcioni ispis procenta u sredini */
    if (prikazi_procenat) {
        int procenat = (int)(odnos * 100.0f + 0.5f);
        char tekst[16];
        snprintf(tekst, sizeof(tekst), "%d%%", procenat);

        struct nk_text txt;
        txt.padding = nk_vec2(0, 0);
        txt.background = bg;
        txt.text = nk_rgb(255, 255, 255);
        nk_widget_text(canvas, ekran, tekst, (int)strlen(tekst), &txt, NK_TEXT_CENTERED, p->ctx.style.font);
    }
}
