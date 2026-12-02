#include "gui_internal.h"

bool nacrtaj_slajder(gui_prozor_t *p,
                     int x, int y, int x1, int y1,
                     float min, float *vrednost, float max, float korak,
                     gui_boja_t boja_linije, gui_boja_t boja_klizaca)
{
    if (!p || !vrednost) return false;

    nk_layout_space_push(&p->ctx, nk_rect((float)x, (float)y, (float)(x1 - x), (float)(y1 - y)));

    struct nk_style_slider stari = p->ctx.style.slider;
    p->ctx.style.slider.bar_normal = gui_u_nk_boju(boja_linije);
    p->ctx.style.slider.bar_hover  = gui_u_nk_boju(boja_linije);
    p->ctx.style.slider.bar_active = gui_u_nk_boju(boja_linije);
    p->ctx.style.slider.cursor_normal = nk_style_item_color(gui_u_nk_boju(boja_klizaca));
    p->ctx.style.slider.cursor_hover  = nk_style_item_color(gui_u_nk_boju(boja_klizaca));
    p->ctx.style.slider.cursor_active = nk_style_item_color(gui_u_nk_boju(boja_klizaca));

    bool promenjeno = nk_slider_float(&p->ctx, min, vrednost, max, korak);

       p->ctx.style.slider = stari;
    return (p->dijalog_aktivan || p->meni_otvoren)? false : promenjeno;
}
