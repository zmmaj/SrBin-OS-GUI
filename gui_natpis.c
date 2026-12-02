#include "gui_internal.h"

void nacrtaj_natpis(gui_prozor_t *p,
                    int x, int y, int x1, int y1,
                    const char *tekst, gui_boja_t boja, int poravnanje)
{
    if (!p || !tekst) return;

    nk_layout_space_push(&p->ctx, nk_rect((float)x, (float)y, (float)(x1 - x), (float)(y1 - y)));

    nk_flags align = NK_TEXT_LEFT;
    if (poravnanje == GUI_TEKST_SREDINA) align = NK_TEXT_CENTERED;
    else if (poravnanje == GUI_TEKST_DESNO) align = NK_TEXT_RIGHT;

    nk_label_colored(&p->ctx, tekst, align, gui_u_nk_boju(boja));
}
