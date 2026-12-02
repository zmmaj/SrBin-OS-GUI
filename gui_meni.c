#include "gui_internal.h"


bool nacrtaj_padajuci_meni(gui_prozor_t *p,
                           int x, int y, int x1, int y1,
                           const char *const *stavke, int broj_stavki,
                           int *izabrani_indeks,
                           gui_boja_t boja_pozadine, gui_boja_t boja_teksta)
{
    if (!p || !stavke || broj_stavki <= 0 || !izabrani_indeks)
        return false;

    if (*izabrani_indeks >= broj_stavki)
        *izabrani_indeks = -1;

    float w = (float)(x1 - x);
    float h = (float)(y1 - y);
    struct nk_rect zaglavlje_lokalno = nk_rect((float)x, (float)y, w, h);

    /* Jedinstveni ID za ovaj meni na osnovu pozicije */
    int kljuc[2] = { x, y };
    nk_hash moj_id = nk_murmur_hash(kljuc, sizeof(kljuc), 0x5A3C);

    /* Odredjujemo da li se lista otvara na dole ili na gore */
    int visina_stavke = 26;
    float potrebna_visina = (float)(broj_stavki * visina_stavke);
    float radna_visina = p->naslovna_traka ? (float)(p->visina - 32) : (float)p->visina;
    float prostor_dole = radna_visina - (float)y1;
    float prostor_gore = (float)y;

    bool otvori_nagore = false;
    if (prostor_dole < potrebna_visina && prostor_gore > prostor_dole) {
        otvori_nagore = true;
    }

    /* Crtamo glavno dugme (zaglavlje) padajuceg menija */
    nk_layout_space_push(&p->ctx, zaglavlje_lokalno);

    struct nk_style_button stari_btn = p->ctx.style.button;
    struct nk_color bg = gui_u_nk_boju(boja_pozadine);
    struct nk_color fg = gui_u_nk_boju(boja_teksta);
    struct nk_color hover_bg = nk_rgb(
        NK_MIN(255, bg.r + 25),
        NK_MIN(255, bg.g + 25),
        NK_MIN(255, bg.b + 25)
    );
    struct nk_color sel_bg = nk_rgb(0, 110, 200);

    p->ctx.style.button.normal         = nk_style_item_color(bg);
    p->ctx.style.button.hover          = nk_style_item_color(hover_bg);
    p->ctx.style.button.active         = nk_style_item_color(hover_bg);
    p->ctx.style.button.border         = 1.0f;
    p->ctx.style.button.border_color   = nk_rgb(100, 150, 200);
    p->ctx.style.button.text_normal    = fg;
    p->ctx.style.button.text_hover     = fg;
    p->ctx.style.button.text_active    = fg;
    p->ctx.style.button.text_alignment = NK_TEXT_LEFT;
    p->ctx.style.button.padding        = nk_vec2(6.0f, 2.0f);

    /* Ako nista nije izabrano (*izabrani_indeks < 0), polje pored trougla je prazno */
    const char *prikazani_tekst = (*izabrani_indeks >= 0) ? stavke[*izabrani_indeks] : "";
    enum nk_symbol_type strelica = otvori_nagore ? NK_SYMBOL_TRIANGLE_UP : NK_SYMBOL_TRIANGLE_DOWN;

    if (nk_button_symbol_label(&p->ctx, strelica, prikazani_tekst, NK_TEXT_LEFT)) {
        if (p->aktivni_meni_id == moj_id)
            p->aktivni_meni_id = 0;
        else
            p->aktivni_meni_id = moj_id;
    }

    bool promenjeno = false;

    /* Ako je ovaj meni otvoren, crtamo stavke direktno iznad ili ispod zaglavlja */
    if (p->aktivni_meni_id == moj_id) {
        float start_y = otvori_nagore ? ((float)y - potrebna_visina) : (float)y1;
        struct nk_rect lista_lokalno = nk_rect((float)x, start_y, w, potrebna_visina);

        /* Zatvaranje menija ako se klikne van zaglavlja i van liste */
        struct nk_rect zaglavlje_ekran = nk_layout_space_rect_to_screen(&p->ctx, zaglavlje_lokalno);
        struct nk_rect lista_ekran = nk_layout_space_rect_to_screen(&p->ctx, lista_lokalno);

        if (nk_input_is_mouse_pressed(&p->ctx.input, NK_BUTTON_LEFT) &&
            !nk_input_is_mouse_hovering_rect(&p->ctx.input, zaglavlje_ekran) &&
            !nk_input_is_mouse_hovering_rect(&p->ctx.input, lista_ekran)) {
            p->aktivni_meni_id = 0;
            p->ctx.style.button = stari_btn;
            return false;
        }

        p->ctx.style.button.rounding = 0.0f;
        for (int i = 0; i < broj_stavki; i++) {
            float item_y = start_y + (float)(i * visina_stavke);
            nk_layout_space_push(&p->ctx, nk_rect((float)x, item_y, w, (float)visina_stavke));

            if (i == *izabrani_indeks) {
                p->ctx.style.button.normal = nk_style_item_color(sel_bg);
                p->ctx.style.button.hover  = nk_style_item_color(sel_bg);
            } else {
                p->ctx.style.button.normal = nk_style_item_color(bg);
                p->ctx.style.button.hover  = nk_style_item_color(hover_bg);
            }

            if (nk_button_label(&p->ctx, stavke[i])) {
                if (*izabrani_indeks != i) {
                    *izabrani_indeks = i;
                    promenjeno = true;
                }
                p->aktivni_meni_id = 0;
            }
        }
    }

    p->ctx.style.button = stari_btn;
    return (p->dijalog_aktivan || p->meni_otvoren) ? false : promenjeno;
}
