#include "gui_internal.h"
#include <string.h>

int nacrtaj_kartice(gui_prozor_t *p,
                    int x, int y, int x1, int y1,
                    const char *const *nazivi, int broj_kartica,
                    int *aktivna_kartica,
                    gui_boja_t boja_pozadine, gui_boja_t boja_aktivne,
                    gui_boja_t boja_teksta)
{
    if (!p || !nazivi || broj_kartica <= 0 || !aktivna_kartica)
        return 0;

    if (*aktivna_kartica < 0 || *aktivna_kartica >= broj_kartica)
        *aktivna_kartica = 0;

    float w = (float)(x1 - x);
    float h = (float)(y1 - y);
    float visina_taba = 30.0f;
    if (w <= 20.0f || h <= visina_taba + 10.0f)
        return *aktivna_kartica;

    struct nk_color bg_neaktivna = gui_u_nk_boju(boja_pozadine);
    struct nk_color bg_aktivna   = gui_u_nk_boju(boja_aktivne);
    struct nk_color fg           = gui_u_nk_boju(boja_teksta);
    struct nk_color okvir_boja   = nk_rgb(90, 140, 190);
    struct nk_color akcenat_boja = nk_rgb(0, 160, 255);
    struct nk_color hover_boja   = nk_rgb(
        NK_MIN(255, bg_neaktivna.r + 18),
        NK_MIN(255, bg_neaktivna.g + 18),
        NK_MIN(255, bg_neaktivna.b + 18)
    );

    struct nk_command_buffer *canvas = nk_window_get_canvas(&p->ctx);

    /* 1. Telo (panel) ispod jezičaka */
    struct nk_rect telo_lokalno = nk_rect((float)x, (float)y + visina_taba - 1.0f, w, h - visina_taba + 1.0f);
    struct nk_rect telo_ekran   = nk_layout_space_rect_to_screen(&p->ctx, telo_lokalno);

    nk_fill_rect(canvas, telo_ekran, 0.0f, bg_aktivna);
    nk_stroke_rect(canvas, telo_ekran, 0.0f, 1.0f, okvir_boja);

    /* 2. Jezicci (tabovi) na vrhu */
    float sirina_taba = w / (float)broj_kartica;

    for (int i = 0; i < broj_kartica; i++) {
        float tx = (float)x + (float)i * sirina_taba;
        float tw = (i == broj_kartica - 1) ? ((float)x1 - tx) : sirina_taba;

        struct nk_rect tab_lokalno = nk_rect(tx, (float)y, tw, visina_taba);
        struct nk_rect tab_ekran   = nk_layout_space_rect_to_screen(&p->ctx, tab_lokalno);

        bool aktivan = (i == *aktivna_kartica);
        bool hover = !p->dijalog_aktivan && nk_input_is_mouse_hovering_rect(&p->ctx.input, tab_ekran);

        /* Klik na neaktivan tab prebacuje aktivnu karticu */
        if (hover && nk_input_is_mouse_pressed(&p->ctx.input, NK_BUTTON_LEFT)) {
            *aktivna_kartica = i;
            aktivan = true;
        }

        struct nk_color boja_taba = aktivan ? bg_aktivna : (hover ? hover_boja : bg_neaktivna);
        nk_fill_rect(canvas, tab_ekran, 0.0f, boja_taba);

        /* Gornja, leva i desna ivica taba */
        nk_stroke_line(canvas, tab_ekran.x, tab_ekran.y, tab_ekran.x + tab_ekran.w, tab_ekran.y, 1.0f, okvir_boja);
        nk_stroke_line(canvas, tab_ekran.x, tab_ekran.y, tab_ekran.x, tab_ekran.y + tab_ekran.h, 1.0f, okvir_boja);
        nk_stroke_line(canvas, tab_ekran.x + tab_ekran.w, tab_ekran.y, tab_ekran.x + tab_ekran.w, tab_ekran.y + tab_ekran.h, 1.0f, okvir_boja);

        if (aktivan) {
            /* Svetla akcentna traka na samom vrhu aktivnog taba i spajanje sa telom dole */
            nk_fill_rect(canvas, nk_rect(tab_ekran.x + 1.0f, tab_ekran.y + 1.0f, tab_ekran.w - 1.0f, 3.0f), 0.0f, akcenat_boja);
            nk_stroke_line(canvas, tab_ekran.x + 1.0f, tab_ekran.y + tab_ekran.h - 1.0f,
                           tab_ekran.x + tab_ekran.w - 1.0f, tab_ekran.y + tab_ekran.h - 1.0f,
                           2.0f, bg_aktivna);
        }

        /* Tekst naziva taba */
        struct nk_text txt;
        txt.padding = nk_vec2(4, 0);
        txt.background = boja_taba;
        txt.text = aktivan ? nk_rgb(255, 255, 255) : fg;

        const char *naziv = nazivi[i] ? nazivi[i] : "";
        nk_widget_text(canvas, tab_ekran, naziv, (int)strlen(naziv), &txt, NK_TEXT_CENTERED, p->ctx.style.font);
    }

    return *aktivna_kartica;
}
