#include "gui_internal.h"
#include <string.h>


bool nacrtaj_traku_menija(gui_prozor_t *p,
                          int x, int y, int x1, int y1,
                          const gui_meni_grupa_t *meniji, int broj_menija,
                          int *izabrani_meni, int *izabrana_stavka,
                          gui_boja_t boja_trake, gui_boja_t boja_teksta)
{
    if (!p || !meniji || broj_menija <= 0)
        return false;

    float w = (float)(x1 - x);
    float h = (float)(y1 - y);
    if (w <= 10.0f || h <= 10.0f) return false;

    struct nk_color bg = gui_u_nk_boju(boja_trake);
    struct nk_color fg = gui_u_nk_boju(boja_teksta);
    struct nk_color hover_bg = nk_rgb(
        NK_MIN(255, bg.r + 22),
        NK_MIN(255, bg.g + 22),
        NK_MIN(255, bg.b + 22)
    );
    struct nk_color sel_bg = nk_rgb(0, 115, 210);
    struct nk_color okvir  = nk_rgb(90, 140, 190);

    struct nk_rect traka_lokalno = nk_rect((float)x, (float)y, w, h);
    struct nk_rect traka_ekran   = nk_layout_space_rect_to_screen(&p->ctx, traka_lokalno);
    struct nk_command_buffer *canvas = nk_window_get_canvas(&p->ctx);

    /* Pozadina i donja linija trake menija */
    nk_fill_rect(canvas, traka_ekran, 0.0f, bg);
    nk_stroke_line(canvas, traka_ekran.x, traka_ekran.y + traka_ekran.h,
                   traka_ekran.x + traka_ekran.w, traka_ekran.y + traka_ekran.h,
                   1.0f, okvir);

    if (p->dijalog_aktivan) {
        p->otvoreni_traka_meni = -1;
    }

    bool kliknuta_stavka = false;
    bool klik_unutar_menija = false;
    float kursor_x = (float)x + 4.0f;

    /* 1. Crtanje glavnih stavki u traci (Fajl, Izmena, Pomoc...) */
    for (int i = 0; i < broj_menija; i++) {
        const char *naziv = meniji[i].naziv ? meniji[i].naziv : "";
        int len = (int)strlen(naziv);
        float tekst_w = p->nk_font.width(p->nk_font.userdata, p->nk_font.height, naziv, len);
        float dugme_w = tekst_w + 22.0f;

        struct nk_rect btn_lokalno = nk_rect(kursor_x, (float)y + 1.0f, dugme_w, h - 2.0f);
        struct nk_rect btn_ekran   = nk_layout_space_rect_to_screen(&p->ctx, btn_lokalno);

        bool hover = !p->dijalog_aktivan && nk_input_is_mouse_hovering_rect(&p->ctx.input, btn_ekran);
        bool otvoren = (p->otvoreni_traka_meni == i);

        if (hover) {
            klik_unutar_menija = true;
            /* Ako je neki meni vec otvoren, prelazak misem preko drugog ga odmah otvara */
            if (p->otvoreni_traka_meni >= 0 && p->otvoreni_traka_meni != i) {
                p->otvoreni_traka_meni = i;
                otvoren = true;
            }
            if (nk_input_is_mouse_pressed(&p->ctx.input, NK_BUTTON_LEFT)) {
                p->otvoreni_traka_meni = otvoren ? -1 : i;
                otvoren = (p->otvoreni_traka_meni == i);
            }
        }

        struct nk_color boja_btn = otvoren ? sel_bg : (hover ? hover_bg : bg);
        if (otvoren || hover) {
            nk_fill_rect(canvas, btn_ekran, 0.0f, boja_btn);
        }

        struct nk_text txt;
        txt.padding = nk_vec2(0, 0);
        txt.background = boja_btn;
        txt.text = otvoren ? nk_rgb(255, 255, 255) : fg;
        nk_widget_text(canvas, btn_ekran, naziv, len, &txt, NK_TEXT_CENTERED, p->ctx.style.font);

        /* 2. Ako je ovaj glavni meni otvoren, crtamo njegovu padajucu listu */
        if (otvoren && meniji[i].stavke && meniji[i].broj_stavki > 0) {
            int br_stavki = meniji[i].broj_stavki;
            float visina_stavke = 26.0f;

            /* Racunamo sirinu padajuceg okvira prema najduzoj podstavci */
            float max_w = 130.0f;
            for (int s = 0; s < br_stavki; s++) {
                if (meniji[i].stavke[s]) {
                    float sw = p->nk_font.width(p->nk_font.userdata, p->nk_font.height,
                                                meniji[i].stavke[s], (int)strlen(meniji[i].stavke[s]));
                    if (sw + 28.0f > max_w) max_w = sw + 28.0f;
                }
            }

            float popup_h = (float)br_stavki * visina_stavke + 4.0f;
            struct nk_rect popup_lokalno = nk_rect(kursor_x, (float)y1, max_w, popup_h);
            struct nk_rect popup_ekran   = nk_layout_space_rect_to_screen(&p->ctx, popup_lokalno);

            if (nk_input_is_mouse_hovering_rect(&p->ctx.input, popup_ekran)) {
                klik_unutar_menija = true;
            }

            /* Senka, pozadina i okvir padajuce liste */
            nk_fill_rect(canvas, nk_rect(popup_ekran.x + 3.0f, popup_ekran.y + 3.0f, popup_ekran.w, popup_ekran.h),
                         0.0f, nk_rgba(0, 0, 0, 120));
            nk_fill_rect(canvas, popup_ekran, 0.0f, bg);
            nk_stroke_rect(canvas, popup_ekran, 0.0f, 1.0f, okvir);

            for (int s = 0; s < br_stavki; s++) {
                const char *stavka_txt = meniji[i].stavke[s] ? meniji[i].stavke[s] : "";
                struct nk_rect st_ekran = nk_rect(
                    popup_ekran.x + 2.0f,
                    popup_ekran.y + 2.0f + (float)s * visina_stavke,
                    popup_ekran.w - 4.0f,
                    visina_stavke
                );

                bool st_hover = !p->dijalog_aktivan && nk_input_is_mouse_hovering_rect(&p->ctx.input, st_ekran);
                struct nk_color st_bg = st_hover ? sel_bg : bg;

                if (st_hover) {
                    nk_fill_rect(canvas, st_ekran, 0.0f, st_bg);
                }

                struct nk_text st_stil;
                st_stil.padding = nk_vec2(8, 0);
                st_stil.background = st_bg;
                st_stil.text = st_hover ? nk_rgb(255, 255, 255) : fg;
                nk_widget_text(canvas, st_ekran, stavka_txt, (int)strlen(stavka_txt), &st_stil, NK_TEXT_LEFT, p->ctx.style.font);

                if (st_hover && nk_input_is_mouse_pressed(&p->ctx.input, NK_BUTTON_LEFT)) {
                    if (izabrani_meni) *izabrani_meni = i;
                    if (izabrana_stavka) *izabrana_stavka = s;
                    kliknuta_stavka = true;
                    p->otvoreni_traka_meni = -1;
                }
            }
        }

        kursor_x += dugme_w + 2.0f;
    }

    /* Zatvaranje menija ako se klikne bilo gde van trake i padajuce liste */
    if (!kliknuta_stavka && p->otvoreni_traka_meni >= 0 &&
        nk_input_is_mouse_pressed(&p->ctx.input, NK_BUTTON_LEFT) &&
        !klik_unutar_menija) {
        p->otvoreni_traka_meni = -1;
    }

    p->meni_otvoren = (p->otvoreni_traka_meni >= 0);
return kliknuta_stavka;
}
