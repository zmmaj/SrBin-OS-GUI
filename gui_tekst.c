#include "gui_internal.h"

void nacrtaj_tekst(gui_prozor_t *p,
                   int x, int y, int x1, int y1,
                   const char *tekst, gui_boja_t boja)
{
    if (!p || !tekst) return;

    nk_layout_space_push(&p->ctx, nk_rect((float)x, (float)y, (float)(x1 - x), (float)(y1 - y)));
    nk_label_colored(&p->ctx, tekst, NK_TEXT_LEFT, gui_u_nk_boju(boja));
}
