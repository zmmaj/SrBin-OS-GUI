#include "gui_internal.h"
#include <string.h>

void nacrtaj_statusnu_traku(gui_prozor_t *p, int x, int y, int x1, int y1,
                            const char *const *polja, int broj_polja,
                            gui_boja_t boja_pozadine, gui_boja_t boja_teksta)
{
    if (!p || !polja || broj_polja <= 0) return;

    struct nk_rect lokalno = nk_rect((float)x, (float)y, (float)(x1 - x), (float)(y1 - y));
    struct nk_rect ekran = nk_layout_space_rect_to_screen(&p->ctx, lokalno);
    struct nk_command_buffer *canvas = nk_window_get_canvas(&p->ctx);

    nk_fill_rect(canvas, ekran, 0.0f, gui_u_nk_boju(boja_pozadine));
    
    float sirina_polja = ekran.w / (float)broj_polja;
    struct nk_text txt = { .padding = nk_vec2(8, 0), .background = gui_u_nk_boju(boja_pozadine), .text = gui_u_nk_boju(boja_teksta) };

    for (int i = 0; i < broj_polja; i++) {
        float px = ekran.x + (float)i * sirina_polja;
        struct nk_rect polje_rect = nk_rect(px, ekran.y, (i == broj_polja - 1) ? ((ekran.x + ekran.w) - px) : sirina_polja, ekran.h);
        const char *tekst = polja[i] ? polja[i] : "";
        nk_widget_text(canvas, polje_rect, tekst, (int)strlen(tekst), &txt, NK_TEXT_LEFT, p->ctx.style.font);
    }
}
