#include "gui_internal.h"

void nacrtaj_sliku(gui_prozor_t *p,
                   int x, int y, int x1, int y1,
                   gui_slika_t *slika, bool zadrzi_odnos)
{
    if (!p || !slika || !slika->pikseli || slika->sirina <= 0 || slika->visina <= 0)
        return;

    float w = (float)(x1 - x);
    float h = (float)(y1 - y);
    if (w <= 0.0f || h <= 0.0f) return;

    float crtaj_x = (float)x;
    float crtaj_y = (float)y;
    float crtaj_w = w;
    float crtaj_h = h;

    if (zadrzi_odnos) {
        float skala_x = w / (float)slika->sirina;
        float skala_y = h / (float)slika->visina;
        float skala = (skala_x < skala_y) ? skala_x : skala_y;

        crtaj_w = (float)slika->sirina * skala;
        crtaj_h = (float)slika->visina * skala;
        crtaj_x = (float)x + (w - crtaj_w) * 0.5f;
        crtaj_y = (float)y + (h - crtaj_h) * 0.5f;
    }

    struct nk_rect lokalno = nk_rect(crtaj_x, crtaj_y, crtaj_w, crtaj_h);
    struct nk_rect ekran = nk_layout_space_rect_to_screen(&p->ctx, lokalno);
    struct nk_command_buffer *canvas = nk_window_get_canvas(&p->ctx);

    struct nk_image img = nk_image_ptr(slika);
    nk_draw_image(canvas, ekran, &img, nk_white);
}
