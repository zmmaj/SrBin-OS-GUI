#include "gui_internal.h"

bool nacrtaj_kvacicu(gui_prozor_t *p,
                     int x, int y, int x1, int y1,
                     const char *tekst, bool *stanje,
                     gui_boja_t boja_kvacice, gui_boja_t boja_teksta)
{
    if (!p || !stanje) return false;

    nk_layout_space_push(&p->ctx, nk_rect((float)x, (float)y, (float)(x1 - x), (float)(y1 - y)));

    struct nk_style_toggle stari = p->ctx.style.checkbox;
    struct nk_color ck = gui_u_nk_boju(boja_kvacice);
    struct nk_color tx = gui_u_nk_boju(boja_teksta);

    p->ctx.style.checkbox.normal        = nk_style_item_color(nk_rgb(15, 25, 38));
    p->ctx.style.checkbox.hover         = nk_style_item_color(nk_rgb(25, 40, 60));
    p->ctx.style.checkbox.active        = nk_style_item_color(nk_rgb(15, 25, 38));
    p->ctx.style.checkbox.border        = 1.0f;
    p->ctx.style.checkbox.border_color  = nk_rgb(160, 190, 220);
    p->ctx.style.checkbox.padding       = nk_vec2(3.0f, 3.0f);
    p->ctx.style.checkbox.cursor_normal = nk_style_item_color(ck);
    p->ctx.style.checkbox.cursor_hover  = nk_style_item_color(ck);
    p->ctx.style.checkbox.text_normal   = tx;
    p->ctx.style.checkbox.text_hover    = tx;
    p->ctx.style.checkbox.text_active   = tx;

    nk_bool nk_stanje = *stanje ? nk_true : nk_false;
    bool promenjeno = nk_checkbox_label(&p->ctx, tekst ? tekst : "", &nk_stanje);

    p->ctx.style.checkbox = stari;

    if (p->dijalog_aktivan) return false;

    *stanje = (nk_stanje != nk_false);
    return promenjeno;
}

bool nacrtaj_radio(gui_prozor_t *p,
                   int x, int y, int x1, int y1,
                   const char *tekst, int vrednost_opcije, int *izabrano,
                   gui_boja_t boja_tacke, gui_boja_t boja_teksta)
{
    if (!p || !izabrano) return false;

    nk_layout_space_push(&p->ctx, nk_rect((float)x, (float)y, (float)(x1 - x), (float)(y1 - y)));

    struct nk_style_toggle stari = p->ctx.style.option;
    struct nk_color ck = gui_u_nk_boju(boja_tacke);
    struct nk_color tx = gui_u_nk_boju(boja_teksta);

    p->ctx.style.option.normal        = nk_style_item_color(nk_rgb(15, 25, 38));
    p->ctx.style.option.hover         = nk_style_item_color(nk_rgb(25, 40, 60));
    p->ctx.style.option.active        = nk_style_item_color(nk_rgb(15, 25, 38));
    p->ctx.style.option.border        = 1.0f;
    p->ctx.style.option.border_color  = nk_rgb(160, 190, 220);
    p->ctx.style.option.padding       = nk_vec2(3.0f, 3.0f);
    p->ctx.style.option.cursor_normal = nk_style_item_color(ck);
    p->ctx.style.option.cursor_hover  = nk_style_item_color(ck);
    p->ctx.style.option.text_normal   = tx;
    p->ctx.style.option.text_hover    = tx;
    p->ctx.style.option.text_active   = tx;

    bool bilo_aktivno = (*izabrano == vrednost_opcije);
    nk_bool sada_aktivno = nk_option_label(&p->ctx, tekst ? tekst : "", bilo_aktivno ? nk_true : nk_false);

    p->ctx.style.option = stari;

    if (p->dijalog_aktivan || p->meni_otvoren) return false;

    if (sada_aktivno && !bilo_aktivno) {
        *izabrano = vrednost_opcije;
        return true;
    }
    return false;
}
