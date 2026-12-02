#include "gui_internal.h"

bool nacrtaj_dugme(gui_prozor_t *p,
                   int x, int y, int x1, int y1,
                   const char *tekst,
                   gui_boja_t boja1, gui_boja_t boja2,
                   gui_slika_t *slika, bool popunjeno)
{
    if (!p) return false;
    float w = (float)(x1 - x);
    float h = (float)(y1 - y);
    struct nk_rect lokalno = nk_rect((float)x, (float)y, w, h);
    struct nk_rect ekran = nk_layout_space_rect_to_screen(&p->ctx, lokalno);

    /* Provera da li je dugme trenutno stisnuto levim klikom misa */
    bool stisnuto = nk_input_is_mouse_hovering_rect(&p->ctx.input, ekran) &&
                    nk_input_is_mouse_down(&p->ctx.input, NK_BUTTON_LEFT);

    /* Ako je dugme stisnuto, pomeramo ga za 2px dole-desno za efekat pritiska */
    if (stisnuto) {
        lokalno.x += 2.0f;
        lokalno.y += 2.0f;
        lokalno.w -= 2.0f;
        lokalno.h -= 2.0f;
    }

    nk_layout_space_push(&p->ctx, lokalno);

    struct nk_style_button stari_stil = p->ctx.style.button;
    struct nk_color c1 = gui_u_nk_boju(boja1);
    struct nk_color c2 = gui_u_nk_boju(boja2);
    struct nk_color c_active = nk_rgb(
        (nk_byte)(c1.r * 0.75f),
        (nk_byte)(c1.g * 0.75f),
        (nk_byte)(c1.b * 0.75f)
    );

    p->ctx.style.button.text_normal = nk_rgb(255, 255, 255);
    p->ctx.style.button.text_hover  = nk_rgb(255, 255, 255);
    p->ctx.style.button.text_active = nk_rgb(230, 240, 255);

    if (popunjeno) {
        p->ctx.style.button.normal = nk_style_item_color(c1);
        p->ctx.style.button.hover  = nk_style_item_color(c2);
        p->ctx.style.button.active = nk_style_item_color(c_active);
        p->ctx.style.button.border = stisnuto ? 2.0f : 1.0f;
        p->ctx.style.button.border_color = stisnuto ? nk_rgb(15, 25, 35) : c2;
    } else {
        p->ctx.style.button.normal = nk_style_item_color(nk_rgba(0, 0, 0, 0));
        p->ctx.style.button.hover  = nk_style_item_color(nk_rgba(c2.r, c2.g, c2.b, 50));
        p->ctx.style.button.active = nk_style_item_color(nk_rgba(c2.r, c2.g, c2.b, 100));
        p->ctx.style.button.border = 2.0f;
        p->ctx.style.button.border_color = stisnuto ? c2 : c1;
    }

    bool kliknuto = false;
    if (slika != NULL && slika->pikseli != NULL) {
        struct nk_image img = nk_image_ptr(slika);
        if (tekst && tekst[0] != '\0')
            kliknuto = nk_button_image_label(&p->ctx, img, tekst, NK_TEXT_CENTERED);
        else
            kliknuto = nk_button_image(&p->ctx, img);
    } else {
        kliknuto = nk_button_label(&p->ctx, tekst ? tekst : "");
    }

    /* Crtamo 3D reljefnu ivicu (svetlo gore/levo kad je pusteno, tamno kad je stisnuto) */
    if (popunjeno) {
        struct nk_command_buffer *canvas = nk_window_get_canvas(&p->ctx);
        struct nk_rect r_crtanje = nk_layout_space_rect_to_screen(&p->ctx, lokalno);
        struct nk_color gornja_ivica = stisnuto ? nk_rgba(0, 0, 0, 140) : nk_rgba(255, 255, 255, 110);
        struct nk_color donja_ivica  = stisnuto ? nk_rgba(255, 255, 255, 70) : nk_rgba(0, 0, 0, 120);

        nk_stroke_line(canvas, r_crtanje.x + 1, r_crtanje.y + 1, r_crtanje.x + r_crtanje.w - 1, r_crtanje.y + 1, 1.5f, gornja_ivica);
        nk_stroke_line(canvas, r_crtanje.x + 1, r_crtanje.y + 1, r_crtanje.x + 1, r_crtanje.y + r_crtanje.h - 1, 1.5f, gornja_ivica);
        nk_stroke_line(canvas, r_crtanje.x + 1, r_crtanje.y + r_crtanje.h - 1, r_crtanje.x + r_crtanje.w - 1, r_crtanje.y + r_crtanje.h - 1, 1.5f, donja_ivica);
        nk_stroke_line(canvas, r_crtanje.x + r_crtanje.w - 1, r_crtanje.y + 1, r_crtanje.x + r_crtanje.w - 1, r_crtanje.y + r_crtanje.h - 1, 1.5f, donja_ivica);
    }

     p->ctx.style.button = stari_stil;
    return (p->dijalog_aktivan || p->meni_otvoren) ? false : kliknuto;
}
