#include "gui_internal.h"
#include <string.h>

static void nacrtaj_tekst_vise_redova(struct nk_command_buffer *canvas,
                                      struct nk_rect oblast,
                                      const char *poruka,
                                      const struct nk_user_font *font,
                                      struct nk_color pozadina,
                                      struct nk_color boja_teksta)
{
    if (!poruka) return;

    struct nk_text txt;
    txt.padding = nk_vec2(0, 0);
    txt.background = pozadina;
    txt.text = boja_teksta;

    const char *pocetak = poruka;
    float y = oblast.y;
    float visina_reda = font->height + 6.0f;

    while (*pocetak && y + visina_reda <= oblast.y + oblast.h + 4.0f) {
        const char *kraj = strchr(pocetak, '\n');
        int duzina = kraj ? (int)(kraj - pocetak) : (int)strlen(pocetak);

        struct nk_rect red_rect = nk_rect(oblast.x, y, oblast.w, visina_reda);
        nk_widget_text(canvas, red_rect, pocetak, duzina, &txt, NK_TEXT_CENTERED, font);

        if (!kraj) break;
        pocetak = kraj + 1;
        y += visina_reda;
    }
}

int nacrtaj_dijalog(gui_prozor_t *p,
                    bool *otvoren,
                    const char *naslov, const char *poruka,
                    int tip_dugmadi)
{
    if (!p || !otvoren || !(*otvoren)) {
        if (p) p->dijalog_aktivan = false;
        return GUI_ODGOVOR_NISTA;
    }

    struct nk_command_buffer *canvas = nk_window_get_canvas(&p->ctx);
    struct nk_rect ceo_prozor = nk_rect(0.0f, 0.0f, (float)p->sirina, (float)p->visina);

    /* Poluprovidno zatamnjenje pozadine */
    nk_fill_rect(canvas, ceo_prozor, 0.0f, nk_rgba(5, 10, 18, 170));

    /* Dimenzije i centriranje kutije dijaloga */
    int dw = 320;
    int dh = 165;
    if (dw > p->sirina - 24) dw = p->sirina - 24;
    if (dh > p->visina - 40) dh = p->visina - 40;

    int radna_visina = p->naslovna_traka ? (p->visina - 30) : p->visina;
    int dx = (p->sirina - dw) / 2;
    int dy = (radna_visina - dh) / 2;
    if (dy < 10) dy = 10;

    struct nk_rect kutija_lokalno = nk_rect((float)dx, (float)dy, (float)dw, (float)dh);
    struct nk_rect kutija_ekran = nk_layout_space_rect_to_screen(&p->ctx, kutija_lokalno);

    struct nk_color bg_kutije = nk_rgb(22, 36, 52);
    struct nk_color bg_zaglavlja = nk_rgb(14, 24, 36);
    struct nk_color okvir = nk_rgb(100, 160, 220);

    /* Senka i telo dijaloga */
    nk_fill_rect(canvas, nk_rect(kutija_ekran.x + 4, kutija_ekran.y + 4, kutija_ekran.w, kutija_ekran.h), 0.0f, nk_rgba(0, 0, 0, 140));
    nk_fill_rect(canvas, kutija_ekran, 0.0f, bg_kutije);
    nk_stroke_rect(canvas, kutija_ekran, 0.0f, 2.0f, okvir);

    /* Naslovna traka dijaloga */
    struct nk_rect zaglavlje_ekran = nk_rect(kutija_ekran.x, kutija_ekran.y, kutija_ekran.w, 28.0f);
    nk_fill_rect(canvas, zaglavlje_ekran, 0.0f, bg_zaglavlja);

    struct nk_text naslov_txt = { nk_vec2(8, 0), bg_zaglavlja, nk_rgb(255, 255, 255) };
    const char *txt_naslov = naslov ? naslov : "Poruka";
    nk_widget_text(canvas, zaglavlje_ekran, txt_naslov, (int)strlen(txt_naslov), &naslov_txt, NK_TEXT_LEFT, p->ctx.style.font);

    /* Tekst poruke u sredini */
    struct nk_rect tekst_oblast = nk_rect(
        kutija_ekran.x + 12.0f,
        kutija_ekran.y + 38.0f,
        kutija_ekran.w - 24.0f,
        kutija_ekran.h - 86.0f
    );
    nacrtaj_tekst_vise_redova(canvas, tekst_oblast, poruka, p->ctx.style.font, bg_kutije, nk_rgb(235, 245, 255));

    /* Privremeno spustamo dijalog_aktivan SAMO dok nacrtamo dugmad samog dijaloga */
    p->dijalog_aktivan = false;

    int odgovor = GUI_ODGOVOR_NISTA;
    int btn_w = 95;
    int btn_h = 30;
    int btn_y = dy + dh - btn_h - 12;

    if (tip_dugmadi == GUI_DIJALOG_OK) {
        int bx = dx + (dw - btn_w) / 2;
        if (nacrtaj_dugme(p, bx, btn_y, bx + btn_w, btn_y + btn_h,
                          "OK", GUI_BOJA(0, 120, 215), GUI_BOJA(0, 160, 255), NULL, true)) {
            odgovor = GUI_ODGOVOR_OK;
        }
    } else if (tip_dugmadi == GUI_DIJALOG_OK_OTKAZI) {
        int razmak = 16;
        int start_x = dx + (dw - (2 * btn_w + razmak)) / 2;
        if (nacrtaj_dugme(p, start_x, btn_y, start_x + btn_w, btn_y + btn_h,
                          "OK", GUI_BOJA(0, 120, 215), GUI_BOJA(0, 160, 255), NULL, true)) {
            odgovor = GUI_ODGOVOR_OK;
        }
        int bx2 = start_x + btn_w + razmak;
        if (nacrtaj_dugme(p, bx2, btn_y, bx2 + btn_w, btn_y + btn_h,
                          "Otkazi", GUI_BOJA(60, 80, 100), GUI_BOJA(90, 115, 140), NULL, true)) {
            odgovor = GUI_ODGOVOR_OTKAZI;
        }
    } else if (tip_dugmadi == GUI_DIJALOG_DA_NE) {
        int razmak = 16;
        int start_x = dx + (dw - (2 * btn_w + razmak)) / 2;
        if (nacrtaj_dugme(p, start_x, btn_y, start_x + btn_w, btn_y + btn_h,
                          "Da", GUI_BOJA(0, 140, 110), GUI_BOJA(0, 175, 140), NULL, true)) {
            odgovor = GUI_ODGOVOR_DA;
        }
        int bx2 = start_x + btn_w + razmak;
        if (nacrtaj_dugme(p, bx2, btn_y, bx2 + btn_w, btn_y + btn_h,
                          "Ne", GUI_BOJA(160, 55, 55), GUI_BOJA(200, 75, 75), NULL, true)) {
            odgovor = GUI_ODGOVOR_NE;
        }
    }

    if (odgovor != GUI_ODGOVOR_NISTA) {
        *otvoren = false;
        p->dijalog_aktivan = false;
    } else {
        p->dijalog_aktivan = true;
    }

    return odgovor;
}

int prikazi_poruku(gui_prozor_t *p,
                   const char *naslov, const char *poruka,
                   int tip_dugmadi)
{
    if (!p) return GUI_ODGOVOR_NISTA;

    if (p->ctx.current != NULL) {
        gui_zavrsi_crtanje(p);
    }

    bool otvoren = true;
    int rezultat = GUI_ODGOVOR_NISTA;

    while (otvoren && gui_aktivan(p)) {
        if (gui_pocni_crtanje(p)) {
            rezultat = nacrtaj_dijalog(p, &otvoren, naslov, poruka, tip_dugmadi);
            gui_zavrsi_crtanje(p);
        }
    }

    return rezultat;
}


int nacrtaj_unos_dijalog(gui_prozor_t *p,
                         bool *otvoren,
                         const char *naslov, const char *poruka,
                         char *bafer, int max_duzina)
{
    if (!p || !otvoren || !(*otvoren) || !bafer || max_duzina <= 1) {
        if (p) p->dijalog_aktivan = false;
        return GUI_ODGOVOR_NISTA;
    }

    struct nk_command_buffer *canvas = nk_window_get_canvas(&p->ctx);
    struct nk_rect ceo_prozor = nk_rect(0.0f, 0.0f, (float)p->sirina, (float)p->visina);

    /* Poluprovidno zatamnjenje pozadine */
    nk_fill_rect(canvas, ceo_prozor, 0.0f, nk_rgba(5, 10, 18, 170));

    int dw = 360;
    int dh = 190;
    if (dw > p->sirina - 24) dw = p->sirina - 24;
    if (dh > p->visina - 40) dh = p->visina - 40;

    int radna_visina = p->naslovna_traka ? (p->visina - 30) : p->visina;
    int dx = (p->sirina - dw) / 2;
    int dy = (radna_visina - dh) / 2;
    if (dy < 10) dy = 10;

    struct nk_rect kutija_lokalno = nk_rect((float)dx, (float)dy, (float)dw, (float)dh);
    struct nk_rect kutija_ekran = nk_layout_space_rect_to_screen(&p->ctx, kutija_lokalno);

    struct nk_color bg_kutije = nk_rgb(22, 36, 52);
    struct nk_color bg_zaglavlja = nk_rgb(14, 24, 36);
    struct nk_color okvir = nk_rgb(100, 160, 220);

    nk_fill_rect(canvas, nk_rect(kutija_ekran.x + 4, kutija_ekran.y + 4, kutija_ekran.w, kutija_ekran.h), 0.0f, nk_rgba(0, 0, 0, 140));
    nk_fill_rect(canvas, kutija_ekran, 0.0f, bg_kutije);
    nk_stroke_rect(canvas, kutija_ekran, 0.0f, 2.0f, okvir);

    struct nk_rect zaglavlje_ekran = nk_rect(kutija_ekran.x, kutija_ekran.y, kutija_ekran.w, 28.0f);
    nk_fill_rect(canvas, zaglavlje_ekran, 0.0f, bg_zaglavlja);

    struct nk_text naslov_txt = { nk_vec2(8, 0), bg_zaglavlja, nk_rgb(255, 255, 255) };
    const char *txt_naslov = naslov ? naslov : "Unos";
    nk_widget_text(canvas, zaglavlje_ekran, txt_naslov, (int)strlen(txt_naslov), &naslov_txt, NK_TEXT_LEFT, p->ctx.style.font);

    /* Tekst pitanja/uputstva */
    struct nk_rect tekst_oblast = nk_rect(
        kutija_ekran.x + 14.0f,
        kutija_ekran.y + 36.0f,
        kutija_ekran.w - 28.0f,
        46.0f
    );
    nacrtaj_tekst_vise_redova(canvas, tekst_oblast, poruka, p->ctx.style.font, bg_kutije, nk_rgb(235, 245, 255));

    /* Privremeno spustamo zastavicu da bi polje za unos i dugmad dijaloga radili */
    p->dijalog_aktivan = false;

    int odgovor = GUI_ODGOVOR_NISTA;

    /* Polje za unos teksta (jedna linija, Enter potvrdjuje) */
    int input_y = dy + 88;
    if (nacrtaj_unos(p, dx + 16, input_y, dx + dw - 16, input_y + 32,
                     bafer, max_duzina,
                     GUI_BOJA(12, 20, 30), GUI_BOJA(255, 255, 255), 0)) {
        odgovor = GUI_ODGOVOR_OK;
    }

    /* Dugmad OK i Otkazi */
    int btn_w = 95;
    int btn_h = 30;
    int btn_y = dy + dh - btn_h - 12;
    int razmak = 16;
    int start_x = dx + (dw - (2 * btn_w + razmak)) / 2;

    if (nacrtaj_dugme(p, start_x, btn_y, start_x + btn_w, btn_y + btn_h,
                      "OK", GUI_BOJA(0, 120, 215), GUI_BOJA(0, 160, 255), NULL, true)) {
        odgovor = GUI_ODGOVOR_OK;
    }

    int bx2 = start_x + btn_w + razmak;
    if (nacrtaj_dugme(p, bx2, btn_y, bx2 + btn_w, btn_y + btn_h,
                      "Otkazi", GUI_BOJA(60, 80, 100), GUI_BOJA(90, 115, 140), NULL, true)) {
        odgovor = GUI_ODGOVOR_OTKAZI;
    }

    if (odgovor != GUI_ODGOVOR_NISTA) {
        *otvoren = false;
        p->dijalog_aktivan = false;
    } else {
        p->dijalog_aktivan = true;
    }

    return odgovor;
}

int prikazi_unos_dijalog(gui_prozor_t *p,
                         const char *naslov, const char *poruka,
                         char *bafer, int max_duzina)
{
    if (!p || !bafer || max_duzina <= 1) return GUI_ODGOVOR_NISTA;

    if (p->ctx.current != NULL) {
        gui_zavrsi_crtanje(p);
    }

    bool otvoren = true;
    int rezultat = GUI_ODGOVOR_NISTA;

    while (otvoren && gui_aktivan(p)) {
        if (gui_pocni_crtanje(p)) {
            rezultat = nacrtaj_unos_dijalog(p, &otvoren, naslov, poruka, bafer, max_duzina);
            gui_zavrsi_crtanje(p);
        }
    }

    return rezultat;
}
