#include "gui_internal.h"
#include <string.h>

static float *uzmi_unos_skrol_x(gui_prozor_t *p, nk_hash id)
{
    for (int i = 0; i < p->broj_unos_stanja; i++) {
        if (p->unos_stanja[i].id == id) return &p->unos_stanja[i].skrol_x;
    }
    if (p->broj_unos_stanja < GUI_MAX_KONTROLA_STANJA) {
        p->unos_stanja[p->broj_unos_stanja].id = id;
        p->unos_stanja[p->broj_unos_stanja].skrol_x = 0.0f;
        return &p->unos_stanja[p->broj_unos_stanja++].skrol_x;
    }
    return &p->unos_stanja[0].skrol_x;
}

static float izracunaj_max_sirinu_linije(gui_prozor_t *p, const char *tekst)
{
    if (!p || !tekst) return 0.0f;
    float max_w = 0.0f;
    const char *pocetak = tekst;

    while (*pocetak) {
        const char *kraj = strchr(pocetak, '\n');
        int len = kraj ? (int)(kraj - pocetak) : (int)strlen(pocetak);
        if (len > 0) {
            float w = p->nk_font.width(p->nk_font.userdata, p->nk_font.height, pocetak, len);
            if (w > max_w) max_w = w;
        }
        if (!kraj) break;
        pocetak = kraj + 1;
    }
    return max_w + 16.0f;
}

bool nacrtaj_unos(gui_prozor_t *p,
                  int x, int y, int x1, int y1,
                  char *bafer, int max_duzina,
                  gui_boja_t pozadina, gui_boja_t tekst_boja,
                  int viseredno)
{
    if (!p || !bafer || max_duzina <= 1) return false;

    float w = (float)(x1 - x);
    float h = (float)(y1 - y);
    int kljuc[2] = { x, y };
    nk_hash moj_id = nk_murmur_hash(kljuc, sizeof(kljuc), 0x3E19);

    float *skrol_x = uzmi_unos_skrol_x(p, moj_id);
    float max_linija_w = 0.0f;
    bool ima_h_skrol = false;
    float sb_visina = 12.0f;

    if (viseredno != 0) {
        max_linija_w = izracunaj_max_sirinu_linije(p, bafer);
        float vidljiva_w = w - 20.0f;
        if (max_linija_w > vidljiva_w && h > 40.0f) {
            ima_h_skrol = true;
        }
    }

    float edit_h = ima_h_skrol ? (h - sb_visina) : h;
    struct nk_rect edit_lokalno = nk_rect((float)x, (float)y, w, edit_h);
    nk_layout_space_push(&p->ctx, edit_lokalno);

    struct nk_style_edit stari = p->ctx.style.edit;
    struct nk_color bg = gui_u_nk_boju(pozadina);
    struct nk_color fg = gui_u_nk_boju(tekst_boja);

    p->ctx.style.edit.normal = nk_style_item_color(bg);
    p->ctx.style.edit.hover  = nk_style_item_color(bg);
    p->ctx.style.edit.active = nk_style_item_color(bg);
    p->ctx.style.edit.border = 1.0f;
    p->ctx.style.edit.border_color = nk_rgb(100, 150, 200);
    p->ctx.style.edit.text_normal = fg;
    p->ctx.style.edit.text_hover  = fg;
    p->ctx.style.edit.text_active = fg;
    p->ctx.style.edit.cursor_normal = fg;
    p->ctx.style.edit.cursor_hover  = fg;

    nk_flags zastavice = NK_EDIT_FIELD;
    if (viseredno != 0) {
        zastavice = NK_EDIT_BOX;
    } else {
        zastavice = NK_EDIT_FIELD | NK_EDIT_SIG_ENTER;
    }

    if (p->dijalog_aktivan || p->meni_otvoren) {
        zastavice |= NK_EDIT_READ_ONLY;
    }

    if (viseredno != 0 && ima_h_skrol) {
        p->ctx.text_edit.scrollbar.x = *skrol_x;
    }

    nk_flags dogadjaj = nk_edit_string_zero_terminated(&p->ctx, zastavice, bafer, max_duzina, nk_filter_default);

    if (viseredno != 0 && ima_h_skrol && p->unos_vuce_h_id != moj_id) {
        *skrol_x = p->ctx.text_edit.scrollbar.x;
    }

    if (viseredno != 0 && ima_h_skrol) {
        struct nk_command_buffer *canvas = nk_window_get_canvas(&p->ctx);
        struct nk_rect edit_ekran = nk_layout_space_rect_to_screen(&p->ctx, edit_lokalno);

        float traka_w = w - 12.0f;
        float vidljiva_w = w - 20.0f;
        float max_skrol_x = max_linija_w - vidljiva_w;
        if (max_skrol_x < 0.0f) max_skrol_x = 0.0f;

        struct nk_rect traka_h = nk_rect(
            edit_ekran.x,
            edit_ekran.y + edit_h,
            traka_w,
            sb_visina
        );
        nk_fill_rect(canvas, traka_h, 0.0f, nk_rgb(15, 24, 36));
        nk_stroke_rect(canvas, traka_h, 0.0f, 1.0f, nk_rgb(100, 150, 200));

        float palac_w = traka_w * (vidljiva_w / max_linija_w);
        if (palac_w < 24.0f) palac_w = 24.0f;

        bool blokirano = (p->dijalog_aktivan || p->meni_otvoren);
        if (blokirano || !nk_input_is_mouse_down(&p->ctx.input, NK_BUTTON_LEFT)) {
            if (p->unos_vuce_h_id == moj_id) p->unos_vuce_h_id = 0;
        }

        if (!blokirano &&
            nk_input_is_mouse_pressed(&p->ctx.input, NK_BUTTON_LEFT) &&
            nk_input_is_mouse_hovering_rect(&p->ctx.input, traka_h)) {
            p->unos_vuce_h_id = moj_id;
        }

        if (p->unos_vuce_h_id == moj_id) {
            float rel_x = p->ctx.input.mouse.pos.x - traka_h.x - (palac_w * 0.5f);
            float raspon = traka_w - palac_w;
            if (raspon > 0.0f) {
                float odnos = NK_CLAMP(0.0f, rel_x / raspon, 1.0f);
                *skrol_x = odnos * max_skrol_x;
                p->ctx.text_edit.scrollbar.x = *skrol_x;
            }
        }

        if (*skrol_x < 0.0f) *skrol_x = 0.0f;
        if (*skrol_x > max_skrol_x) *skrol_x = max_skrol_x;

        float odnos_h = (max_skrol_x > 0.0f) ? (*skrol_x / max_skrol_x) : 0.0f;
        float palac_x = traka_h.x + (traka_w - palac_w) * odnos_h;
        nk_fill_rect(canvas, nk_rect(palac_x, traka_h.y + 1.0f, palac_w, sb_visina - 2.0f), 0.0f, nk_rgb(90, 140, 190));
    }

    p->ctx.style.edit = stari;

    if (p->dijalog_aktivan || p->meni_otvoren) return false;

    if (viseredno == 0) {
        return (dogadjaj & NK_EDIT_COMMITED) != 0;
    }
    return (dogadjaj & NK_EDIT_ACTIVE) != 0;
}
