#include "gui_internal.h"
#include <string.h>
#include <time.h>

#define DVOKLIK_MAX_MS 350ULL
#define MAX_LISTA_STANJA 16



static uint64_t uzmi_vreme_ms(void)
{
    struct timespec ts;
    getuptime(&ts);
    return (uint64_t)ts.tv_sec * 1000ULL + (uint64_t)(ts.tv_nsec / 1000000L);
}

static float *uzmi_skrol_x(gui_prozor_t *p, nk_hash id)
{
    for (int i = 0; i < p->broj_lista_stanja; i++) {
        if (p->lista_stanja[i].id == id) return &p->lista_stanja[i].skrol_x;
    }
    if (p->broj_lista_stanja < GUI_MAX_KONTROLA_STANJA) {
        p->lista_stanja[p->broj_lista_stanja].id = id;
        p->lista_stanja[p->broj_lista_stanja].skrol_x = 0.0f;
        return &p->lista_stanja[p->broj_lista_stanja++].skrol_x;
    }
    return &p->lista_stanja[0].skrol_x;
}


int nacrtaj_listu(gui_prozor_t *p,
                  int x, int y, int x1, int y1,
                  const char *const *stavke, int broj_stavki,
                  int *izabrani_indeks, int *skrol_indeks,
                  gui_boja_t boja_pozadine, gui_boja_t boja_selekcije,
                  gui_boja_t boja_teksta)
{
    if (!p || !stavke || broj_stavki < 0 || !izabrani_indeks || !skrol_indeks)
        return 0;

    uint64_t sada_ms = uzmi_vreme_ms();

    float w = (float)(x1 - x);
    float h = (float)(y1 - y);
    if (w <= 16.0f || h <= 16.0f) return 0;

    int kljuc[2] = { x, y };
    nk_hash moj_id = nk_murmur_hash(kljuc, sizeof(kljuc), 0x7B21);
    float *skrol_x = uzmi_skrol_x(p,moj_id);

    /* Pronalazimo najduzu stavku u pikselima */
    float max_tekst_w = 0.0f;
    for (int i = 0; i < broj_stavki; i++) {
        if (stavke[i]) {
            float tw = p->nk_font.width(p->nk_font.userdata, p->nk_font.height, stavke[i], (int)strlen(stavke[i]));
            if (tw > max_tekst_w) max_tekst_w = tw;
        }
    }
    max_tekst_w += 16.0f;

    int visina_reda = 24;
    float sb_debljina = 14.0f;

    /* Provera da li su potrebni vertikalni i horizontalni skrolbar */
    bool ima_h_skrol = (max_tekst_w > (w - 4.0f));
    float visina_bez_h = h - 4.0f - (ima_h_skrol ? sb_debljina : 0.0f);
    int vidljivo_redova = (int)visina_bez_h / visina_reda;
    if (vidljivo_redova < 1) vidljivo_redova = 1;

    bool ima_v_skrol = (broj_stavki > vidljivo_redova);

    /* Ponovna provera horizontalnog skrola ako vertikalni zauzme 14px sirine */
    float sirina_prikaza = w - 4.0f - (ima_v_skrol ? sb_debljina : 0.0f);
    if (!ima_h_skrol && max_tekst_w > sirina_prikaza) {
        ima_h_skrol = true;
        visina_bez_h = h - 4.0f - sb_debljina;
        vidljivo_redova = (int)visina_bez_h / visina_reda;
        if (vidljivo_redova < 1) vidljivo_redova = 1;
        ima_v_skrol = (broj_stavki > vidljivo_redova);
        sirina_prikaza = w - 4.0f - (ima_v_skrol ? sb_debljina : 0.0f);
    }

    int max_skrol_y = broj_stavki - vidljivo_redova;
    if (max_skrol_y < 0) max_skrol_y = 0;

    float max_skrol_x = max_tekst_w - sirina_prikaza;
    if (max_skrol_x < 0.0f) max_skrol_x = 0.0f;

    struct nk_rect lista_lokalno = nk_rect((float)x, (float)y, w, h);
    struct nk_rect lista_ekran = nk_layout_space_rect_to_screen(&p->ctx, lista_lokalno);

    /* Tockic misa skroluje vertikalno kada je kursor iznad liste */
    if (!p->dijalog_aktivan && !p->meni_otvoren && ima_v_skrol &&
        nk_input_is_mouse_hovering_rect(&p->ctx.input, lista_ekran)) {
        if (p->ctx.input.mouse.scroll_delta.y > 0.0f) {
            *skrol_indeks -= 1;
            p->ctx.input.mouse.scroll_delta.y = 0.0f;
        } else if (p->ctx.input.mouse.scroll_delta.y < 0.0f) {
            *skrol_indeks += 1;
            p->ctx.input.mouse.scroll_delta.y = 0.0f;
        }
    }

    if (*skrol_indeks < 0) *skrol_indeks = 0;
    if (*skrol_indeks > max_skrol_y) *skrol_indeks = max_skrol_y;
    if (*skrol_x < 0.0f) *skrol_x = 0.0f;
    if (*skrol_x > max_skrol_x) *skrol_x = max_skrol_x;

    struct nk_color bg = gui_u_nk_boju(boja_pozadine);
    struct nk_color sel = gui_u_nk_boju(boja_selekcije);
    struct nk_color fg = gui_u_nk_boju(boja_teksta);
    struct nk_color hover_bg = nk_rgb(
        NK_MIN(255, bg.r + 22),
        NK_MIN(255, bg.g + 22),
        NK_MIN(255, bg.b + 22)
    );

    struct nk_command_buffer *canvas = nk_window_get_canvas(&p->ctx);
    nk_fill_rect(canvas, lista_ekran, 0.0f, bg);
    nk_stroke_rect(canvas, lista_ekran, 0.0f, 1.0f, nk_rgb(90, 140, 190));

    struct nk_rect stari_clip = canvas->clip;
    struct nk_rect sadrzaj_clip = nk_rect(lista_ekran.x + 2.0f, lista_ekran.y + 2.0f, sirina_prikaza, visina_bez_h);
    nk_push_scissor(canvas, sadrzaj_clip);

    struct nk_style_button stari_btn = p->ctx.style.button;
    p->ctx.style.button.rounding       = 0.0f;
    p->ctx.style.button.border         = 0.0f;
    p->ctx.style.button.text_alignment = NK_TEXT_LEFT;
    p->ctx.style.button.padding        = nk_vec2(6.0f, 2.0f);
    p->ctx.style.button.text_normal    = fg;
    p->ctx.style.button.text_hover     = fg;
    p->ctx.style.button.text_active    = nk_rgb(255, 255, 255);

    int rezultat = 0;
    bool kliknuto_u_ovom_frejmu = false;
    bool blokirano = (p->dijalog_aktivan || p->meni_otvoren);
    int kraj = *skrol_indeks + vidljivo_redova;
    if (kraj > broj_stavki) kraj = broj_stavki;

    float sirina_dugmeta_reda = NK_MAX(sirina_prikaza, max_tekst_w);

    for (int i = *skrol_indeks; i < kraj; i++) {
        int red_na_ekranu = i - *skrol_indeks;
        float ry = (float)(y + 2 + red_na_ekranu * visina_reda);

        nk_layout_space_push(&p->ctx, nk_rect((float)(x + 2) - *skrol_x, ry, sirina_dugmeta_reda, (float)visina_reda));

        if (i == *izabrani_indeks) {
            p->ctx.style.button.normal = nk_style_item_color(sel);
            p->ctx.style.button.hover  = nk_style_item_color(sel);
            p->ctx.style.button.active = nk_style_item_color(sel);
            p->ctx.style.button.text_normal = nk_rgb(255, 255, 255);
        } else {
            p->ctx.style.button.normal = nk_style_item_color(bg);
            p->ctx.style.button.hover  = nk_style_item_color(hover_bg);
            p->ctx.style.button.active = nk_style_item_color(sel);
            p->ctx.style.button.text_normal = fg;
        }

        if (nk_button_label(&p->ctx, stavke[i]) && !blokirano) {
            if (nk_input_is_mouse_hovering_rect(&p->ctx.input, sadrzaj_clip)) {
                kliknuto_u_ovom_frejmu = true;
                *izabrani_indeks = i;

                if (p->lista_ceka_klik_id == moj_id &&
                    p->lista_ceka_klik_indeks == i &&
                    (sada_ms - p->lista_ceka_klik_ms) <= DVOKLIK_MAX_MS) {
                    rezultat = 2;
                    p->lista_ceka_klik_id = 0;
                    p->lista_ceka_klik_indeks = -1;
                } else {
                    if (p->lista_ceka_klik_id == moj_id && p->lista_ceka_klik_indeks >= 0) {
                        rezultat = 1;
                    }
                    p->lista_ceka_klik_id = moj_id;
                    p->lista_ceka_klik_indeks = i;
                    p->lista_ceka_klik_ms = sada_ms;
                }
            }
        }
    }

    nk_push_scissor(canvas, stari_clip);

    if (!blokirano &&
        !kliknuto_u_ovom_frejmu &&
        p->lista_ceka_klik_id == moj_id &&
        p->lista_ceka_klik_indeks >= 0 &&
        (sada_ms - p->lista_ceka_klik_ms) > DVOKLIK_MAX_MS) {
        rezultat = 1;
        p->lista_ceka_klik_id = 0;
        p->lista_ceka_klik_indeks = -1;
    }

    if (blokirano || !nk_input_is_mouse_down(&p->ctx.input, NK_BUTTON_LEFT)) {
        if (p->lista_vuce_v_id == moj_id) p->lista_vuce_v_id = 0;
        if (p->lista_vuce_h_id == moj_id) p->lista_vuce_h_id = 0;
    }

    /* 1. VERTIKALNI SKROLBAR (desno) */
    if (ima_v_skrol) {
        struct nk_rect traka_v = nk_rect(
            lista_ekran.x + w - sb_debljina - 2.0f,
            lista_ekran.y + 2.0f,
            sb_debljina,
            visina_bez_h
        );
        nk_fill_rect(canvas, traka_v, 0.0f, nk_rgb(15, 24, 36));

        float palac_h = visina_bez_h * ((float)vidljivo_redova / (float)broj_stavki);
        if (palac_h < 20.0f) palac_h = 20.0f;

        if (!blokirano && p->lista_vuce_h_id == 0 &&
            nk_input_is_mouse_pressed(&p->ctx.input, NK_BUTTON_LEFT) &&
            nk_input_is_mouse_hovering_rect(&p->ctx.input, traka_v)) {
            p->lista_vuce_v_id = moj_id;
        }

        if (p->lista_vuce_v_id == moj_id) {
            float rel_y = p->ctx.input.mouse.pos.y - traka_v.y - (palac_h * 0.5f);
            float raspon = visina_bez_h - palac_h;
            if (raspon > 0.0f) {
                float odnos = NK_CLAMP(0.0f, rel_y / raspon, 1.0f);
                *skrol_indeks = (int)(odnos * (float)max_skrol_y + 0.5f);
            }
        }

        float odnos_v = (max_skrol_y > 0) ? ((float)(*skrol_indeks) / (float)max_skrol_y) : 0.0f;
        float palac_y = traka_v.y + (visina_bez_h - palac_h) * odnos_v;
        nk_fill_rect(canvas, nk_rect(traka_v.x + 1.0f, palac_y, sb_debljina - 2.0f, palac_h), 0.0f, nk_rgb(90, 140, 190));
    }

    /* 2. HORIZONTALNI SKROLBAR (dole) */
    if (ima_h_skrol) {
        struct nk_rect traka_h = nk_rect(
            lista_ekran.x + 2.0f,
            lista_ekran.y + h - sb_debljina - 2.0f,
            sirina_prikaza,
            sb_debljina
        );
        nk_fill_rect(canvas, traka_h, 0.0f, nk_rgb(15, 24, 36));

        float palac_w = sirina_prikaza * (sirina_prikaza / max_tekst_w);
        if (palac_w < 24.0f) palac_w = 24.0f;

        if (!blokirano && p->lista_vuce_v_id == 0 &&
            nk_input_is_mouse_pressed(&p->ctx.input, NK_BUTTON_LEFT) &&
            nk_input_is_mouse_hovering_rect(&p->ctx.input, traka_h)) {
            p->lista_vuce_h_id = moj_id;
        }

      if (p->lista_vuce_h_id == moj_id) {
        float rel_x = p->ctx.input.mouse.pos.x - traka_h.x - (palac_w * 0.5f);
        float raspon = sirina_prikaza - palac_w;
      if (raspon > 0.0f) {
        float odnos = NK_CLAMP(0.0f, rel_x / raspon, 1.0f);
      *skrol_x = odnos * max_skrol_x;
      }
     }
     
    float odnos_h = (max_skrol_x > 0.0f) ? (*skrol_x / max_skrol_x) : 0.0f;
     float palac_x = traka_h.x + (sirina_prikaza - palac_w) * odnos_h;
     
     nk_fill_rect(canvas, nk_rect(palac_x, traka_h.y + 1.0f, palac_w, sb_debljina - 2.0f), 0.0f, nk_rgb(90, 140, 190));
      }
      
     p->ctx.style.button = stari_btn;
     return blokirano ? 0 : rezultat;
      }