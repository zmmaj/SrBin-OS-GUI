#include "gui_internal.h"
#include <stdlib.h>
#include <io/kbd_event.h>
#include <string.h>

static display_t *global_disp = NULL;

static void cb_resize(void *arg, gfx_rect_t *rect)
{
    gui_prozor_t *p = (gui_prozor_t *)arg;
    fibril_mutex_lock(&p->lock);
    p->novi_rect = *rect;
    p->promenjena_velicina = true;
    fibril_mutex_unlock(&p->lock);
}

static void cb_close(void *arg)
{
    gui_prozor_t *p = (gui_prozor_t *)arg;
    fibril_mutex_lock(&p->lock);
    p->zatvoren = true;
    fibril_mutex_unlock(&p->lock);
}


static void dodaj_mis_klik(gui_prozor_t *p, int dugme, int x, int y, bool dole)
{
    if (p->broj_mis_dogadjaja < GUI_MAX_MIS_DOGADJAJA) {
        p->mis_dogadjaji[p->broj_mis_dogadjaja].dugme = dugme;
        p->mis_dogadjaji[p->broj_mis_dogadjaja].x = x;
        p->mis_dogadjaji[p->broj_mis_dogadjaja].y = y;
        p->mis_dogadjaji[p->broj_mis_dogadjaja].dole = dole;
        p->broj_mis_dogadjaja++;
    }
}

static void cb_pos(void *arg, pos_event_t *event)
{
    gui_prozor_t *p = (gui_prozor_t *)arg;
    fibril_mutex_lock(&p->lock);
    p->mis_x = (int)event->hpos;
    p->mis_y = (int)event->vpos;

    if (event->type == POS_PRESS) {
                if (event->btn_num == 1) {
         dodaj_mis_klik(p, NK_BUTTON_LEFT, p->mis_x, p->mis_y, true);
         if (p->naslovna_traka &&
             p->mis_x >= (p->sirina - 16) && p->mis_y >= (p->visina - 16)) {
             gfx_coord2_t pos = { p->mis_x, p->mis_y };
             display_window_resize_req(p->dwnd, display_wr_bottom_right, &pos, event->pos_id);
         } else if (p->naslovna_traka && p->mis_y >= 0 && p->mis_y <= 28 &&
             p->mis_x < (p->sirina - 84)) {
             gfx_coord2_t pos = { p->mis_x, p->mis_y };
             display_window_move_req(p->dwnd, &pos, event->pos_id);
         }
     } else if (event->btn_num == 2) {
            dodaj_mis_klik(p, NK_BUTTON_RIGHT, p->mis_x, p->mis_y, true);
        } else if (event->btn_num == 4) {
            p->scroll_y += 1.0f;
        } else if (event->btn_num == 5) {
            p->scroll_y -= 1.0f;
        }
    } else if (event->type == POS_RELEASE) {
        if (event->btn_num == 1) {
            dodaj_mis_klik(p, NK_BUTTON_LEFT, p->mis_x, p->mis_y, false);
        } else if (event->btn_num == 2) {
            dodaj_mis_klik(p, NK_BUTTON_RIGHT, p->mis_x, p->mis_y, false);
        }
    }
    fibril_mutex_unlock(&p->lock);
}


static void dodaj_taster(gui_prozor_t *p, enum nk_keys k, bool dole)
{
    if (p->broj_tastera < GUI_MAX_TASTER_DOGADJAJA) {
        p->tasteri[p->broj_tastera].nk_taster = k;
        p->tasteri[p->broj_tastera].dole = dole;
        p->broj_tastera++;
    }
}

static void cb_kbd(void *arg, kbd_event_t *event)
{
    gui_prozor_t *p = (gui_prozor_t *)arg;
    bool dole = (event->type == KEY_PRESS);

    fibril_mutex_lock(&p->lock);

    switch (event->key) {
    case KC_BACKSPACE: dodaj_taster(p, NK_KEY_BACKSPACE, dole); break;
    case KC_DELETE:    dodaj_taster(p, NK_KEY_DEL, dole); break;
    case KC_ENTER:     dodaj_taster(p, NK_KEY_ENTER, dole); break;
    case KC_TAB:       dodaj_taster(p, NK_KEY_TAB, dole); break;
    case KC_LEFT:      dodaj_taster(p, NK_KEY_LEFT, dole); break;
    case KC_RIGHT:     dodaj_taster(p, NK_KEY_RIGHT, dole); break;
    case KC_HOME:      dodaj_taster(p, NK_KEY_TEXT_LINE_START, dole); break;
    case KC_END:       dodaj_taster(p, NK_KEY_TEXT_LINE_END, dole); break;
    case KC_LSHIFT:
    case KC_RSHIFT:    dodaj_taster(p, NK_KEY_SHIFT, dole); break;
    case KC_UP:        dodaj_taster(p, NK_KEY_UP, dole); if (dole) p->scroll_y += 1.0f; break;
    case KC_DOWN:      dodaj_taster(p, NK_KEY_DOWN, dole); if (dole) p->scroll_y -= 1.0f; break;
    case KC_LCTRL:
    case KC_RCTRL: p->ctrl_dole = dole;dodaj_taster(p, NK_KEY_CTRL, dole);break;
    default:
        break;
    }

  if (dole) {
        if (event->key == KC_ESCAPE) {
            p->precica_znak = 27;
            p->precica_sa_ctrl = p->ctrl_dole;
        } else if (p->ctrl_dole && event->c >= 1 && event->c <= 26) {
            p->precica_znak = (char)('A' + (event->c - 1));
            p->precica_sa_ctrl = true;
        } else if (p->ctrl_dole && event->c >= 32 && event->c < 127) {
            char ch = (char)event->c;
            if (ch >= 'a' && ch <= 'z') ch = (char)(ch - 'a' + 'A');
            p->precica_znak = ch;
            p->precica_sa_ctrl = true;
        }
    }

    if (dole && !p->ctrl_dole && event->c >= 32) {
        char utf8_znak[4];
        int len = nk_utf_encode((nk_rune)event->c, utf8_znak, sizeof(utf8_znak));
        if (len > 0 && (p->unos_teksta_duzina + len) < (int)sizeof(p->unos_teksta)) {
            memcpy(p->unos_teksta + p->unos_teksta_duzina, utf8_znak, (size_t)len);
            p->unos_teksta_duzina += len;
        }
    }

    fibril_mutex_unlock(&p->lock);
}

static display_wnd_cb_t wnd_callbacks = {
    .close_event = cb_close,
    .pos_event = cb_pos,
    .kbd_event = cb_kbd,
    .resize_event = cb_resize
};

errno_t gui_inicijalizuj(void)
{
    if (global_disp != NULL) return EOK;
    return display_open(DISPLAY_DEFAULT, &global_disp);
}

void gui_ugasi(void)
{
    if (global_disp != NULL) {
        display_close(global_disp);
        global_disp = NULL;
    }
}

gui_prozor_t *gui_kreiraj_prozor(const char *naslov,
                                 int x, int y, int sirina, int visina,
                                 gui_boja_t pozadina,
                                 int naslovna_traka)
{
    if (global_disp == NULL && gui_inicijalizuj() != EOK)
        return NULL;

    gui_prozor_t *p = calloc(1, sizeof(gui_prozor_t));
    if (!p) return NULL;

    p->sirina = sirina;
    p->visina = visina;
    p->pozadina = pozadina;
    p->naslovna_traka = (naslovna_traka != 0);
    p->otvoreni_traka_meni = -1;
    p->lista_ceka_klik_indeks = -1;
    p->naslov = naslov ? strdup(naslov) : strdup("Prozor");
    fibril_mutex_initialize(&p->lock);

    display_wnd_params_t params;
    display_wnd_params_init(&params);
    params.rect.p0.x = 0;
    params.rect.p0.y = 0;
    params.rect.p1.x = sirina;
    params.rect.p1.y = visina;
    params.caption = p->naslov;
    params.flags = wndf_setpos;
    params.pos.x = x;
    params.pos.y = y;

    if (display_window_create(global_disp, &params, &wnd_callbacks, p, &p->dwnd) != EOK) {
        free(p->naslov);
        free(p);
        return NULL;
    }

    if (display_window_get_gc(p->dwnd, &p->gc) != EOK) {
        display_window_destroy(p->dwnd);
        free(p->naslov);
        free(p);
        return NULL;
    }

    gfx_bitmap_params_t bparams;
    gfx_bitmap_params_init(&bparams);
    bparams.rect = params.rect;

    if (gfx_bitmap_create(p->gc, &bparams, NULL, &p->bitmap) != EOK) {
        display_window_destroy(p->dwnd);
        free(p->naslov);
        free(p);
        return NULL;
    }

    gfx_bitmap_alloc_t alloc;
    gfx_bitmap_get_alloc(p->bitmap, &alloc);
    p->pikseli = (uint32_t *)alloc.pixels;

    gui_font_ucitaj(p, "/data/font/DejaVuSans.ttf", 15.0f);
    p->nk_font.userdata = nk_handle_ptr(p);
    p->nk_font.height = 15.0f;
    p->nk_font.width = gui_font_sirina_teksta;

    nk_init_fixed(&p->ctx, p->arena, GUI_ARENA_SIZE, &p->nk_font);
    return p;
}

void gui_unisti_prozor(gui_prozor_t *p)
{
    if (!p) return;
    gui_font_oslobodi(p);
    if (p->bitmap) gfx_bitmap_destroy(p->bitmap);
    if (p->dwnd) display_window_destroy(p->dwnd);
    free(p->naslov);
    free(p);
}

bool gui_aktivan(gui_prozor_t *p)
{
    if (!p) return false;
    fibril_mutex_lock(&p->lock);
    bool akt = !p->zatvoren;
    fibril_mutex_unlock(&p->lock);
    return akt;
}

void gui_uzmi_velicinu(gui_prozor_t *p, int *sirina, int *visina)
{
    if (!p) return;
    if (sirina) *sirina = p->sirina;
    if (visina) *visina = p->visina;
}

bool gui_pritisnuta_precica(gui_prozor_t *p, char znak, bool sa_ctrl)
{
    if (!p || p->dijalog_aktivan) return false;
    if (znak >= 'a' && znak <= 'z') znak = (char)(znak - 'a' + 'A');

    fibril_mutex_lock(&p->lock);
    bool pogodak = (p->precica_znak == znak && p->precica_sa_ctrl == sa_ctrl);
    if (pogodak) {
        p->precica_znak = 0;
        p->precica_sa_ctrl = false;
    }
    fibril_mutex_unlock(&p->lock);
    return pogodak;
}

bool gui_pocni_crtanje(gui_prozor_t *p)
{
    if (!p || p->zatvoren) return false;

            fibril_mutex_lock(&p->lock);
    if (p->promenjena_velicina) {
        gfx_rect_t nrect = p->novi_rect;
        p->promenjena_velicina = false;
        fibril_mutex_unlock(&p->lock);

        int nw = nrect.p1.x - nrect.p0.x;
        int nh = nrect.p1.y - nrect.p0.y;
        if (nw < 160) nw = 160;
        if (nh < 100) nh = 100;

        gfx_coord2_t offs = { 0, 0 };
        gfx_rect_t bmp_rect = { { 0, 0 }, { nw, nh } };
        display_window_resize(p->dwnd, &offs, &bmp_rect);

        gfx_bitmap_params_t bparams;
        gfx_bitmap_params_init(&bparams);
        bparams.rect = bmp_rect;

        gfx_bitmap_t *novi_bmp = NULL;
        if (gfx_bitmap_create(p->gc, &bparams, NULL, &novi_bmp) == EOK) {
            gfx_bitmap_alloc_t alloc;
            if (gfx_bitmap_get_alloc(novi_bmp, &alloc) == EOK && alloc.pixels != NULL) {
                if (p->bitmap) gfx_bitmap_destroy(p->bitmap);
                p->bitmap = novi_bmp;
                p->pikseli = (uint32_t *)alloc.pixels;
                p->sirina = nw;
                p->visina = nh;
                nk_init_fixed(&p->ctx, p->arena, GUI_ARENA_SIZE, &p->nk_font);
            } else {
                gfx_bitmap_destroy(novi_bmp);
            }
        }
    } else {
        fibril_mutex_unlock(&p->lock);
    }


    nk_input_begin(&p->ctx);
    fibril_mutex_lock(&p->lock);
    nk_input_motion(&p->ctx, p->mis_x, p->mis_y);
    if (p->broj_mis_dogadjaja > 0) {
        gui_mis_dogadjaj_t ev = p->mis_dogadjaji[0];
        nk_input_button(&p->ctx, (enum nk_buttons)ev.dugme, ev.x, ev.y, ev.dole ? nk_true : nk_false);
        for (int i = 1; i < p->broj_mis_dogadjaja; i++) {
            p->mis_dogadjaji[i - 1] = p->mis_dogadjaji[i];
        }
        p->broj_mis_dogadjaja--;
    }


    if (p->scroll_x != 0.0f || p->scroll_y != 0.0f) {
        nk_input_scroll(&p->ctx, nk_vec2(p->scroll_x, p->scroll_y));
        p->scroll_x = 0.0f;
        p->scroll_y = 0.0f;
    }
    for (int i = 0; i < p->broj_tastera; i++) {
        nk_input_key(&p->ctx, p->tasteri[i].nk_taster, p->tasteri[i].dole);
    }
    p->broj_tastera = 0;

    if (p->unos_teksta_duzina > 0) {
        int off = 0;
        while (off < p->unos_teksta_duzina) {
            nk_rune cp = 0;
            int n = nk_utf_decode(p->unos_teksta + off, &cp, p->unos_teksta_duzina - off);
            if (n <= 0) break;
            nk_input_unicode(&p->ctx, cp);
            off += n;
        }
        p->unos_teksta_duzina = 0;
    }

    fibril_mutex_unlock(&p->lock);
    nk_input_end(&p->ctx);

    p->ctx.style.window.fixed_background = nk_style_item_color(nk_rgba(0, 0, 0, 0));
    p->ctx.style.window.padding = nk_vec2(0, 0);

   nk_flags zastavice = NK_WINDOW_NO_SCROLLBAR;
    if (p->naslovna_traka) {
        zastavice |= NK_WINDOW_TITLE | NK_WINDOW_BORDER | NK_WINDOW_CLOSABLE;
        p->ctx.style.window.border = 2.0f;
        p->ctx.style.window.border_color = nk_rgb(90, 140, 190);
        p->ctx.style.window.header.normal = nk_style_item_color(nk_rgb(20, 35, 50));
        p->ctx.style.window.header.hover  = nk_style_item_color(nk_rgb(25, 45, 65));
        p->ctx.style.window.header.active = nk_style_item_color(nk_rgb(30, 55, 80));
        p->ctx.style.window.header.label_normal = nk_rgb(255, 255, 255);
        p->ctx.style.window.header.label_hover  = nk_rgb(255, 255, 255);
        p->ctx.style.window.header.label_active = nk_rgb(255, 255, 255);
    }

    const char *id_prozora = p->naslov ? p->naslov : "GlavniProzor";

        if (p->ctx.active) {
        p->ctx.active->bounds = nk_rect(0, 0, (float)p->sirina, (float)p->visina);
    }

    if (nk_begin(&p->ctx, id_prozora, nk_rect(0, 0, (float)p->sirina, (float)p->visina), zastavice)) {
        float radna_visina = p->naslovna_traka ? (float)(p->visina - 30) : (float)p->visina;
        nk_layout_space_begin(&p->ctx, NK_STATIC, radna_visina, 256);
        return true;
    }

    nk_end(&p->ctx);
    nk_clear(&p->ctx);
    p->zatvoren = true;
    return false;
}

void gui_zavrsi_crtanje(gui_prozor_t *p)
{
    if (!p || !p->ctx.current) return;

    if (p->naslovna_traka) {
        struct nk_command_buffer *canvas = nk_window_get_canvas(&p->ctx);

        /* Trouglic za resize u donjem desnom uglu radne povrsine */
        float dno_y = (float)(p->visina - 30);
        nk_fill_triangle(canvas,
                         (float)p->sirina - 2.0f, dno_y - 12.0f,
                         (float)p->sirina - 2.0f, dno_y,
                         (float)p->sirina - 14.0f, dno_y,
                         nk_rgb(100, 160, 220));

        /* Dugmad Maximize i Minimize u naslovnoj traci (desno, levo od X) */
        struct nk_rect stari_clip = canvas->clip;
        nk_push_scissor(canvas, nk_rect(0.0f, 0.0f, (float)p->sirina, 30.0f));

        /* 1. Dugme Maximize / Unmaximize (x: sirina - 52 .. sirina - 30) */
        struct nk_rect max_btn = nk_rect((float)p->sirina - 52.0f, 4.0f, 22.0f, 20.0f);
        bool max_hover = nk_input_is_mouse_hovering_rect(&p->ctx.input, max_btn);
        nk_fill_rect(canvas, max_btn, 0.0f, max_hover ? nk_rgb(45, 75, 110) : nk_rgb(28, 48, 70));
        nk_stroke_rect(canvas, max_btn, 0.0f, 1.0f, nk_rgb(110, 165, 220));
        nk_stroke_rect(canvas, nk_rect(max_btn.x + 5.0f, max_btn.y + 4.0f, 12.0f, 12.0f), 0.0f, 1.5f, nk_rgb(255, 255, 255));

                if (max_hover && nk_input_is_mouse_pressed(&p->ctx.input, NK_BUTTON_LEFT)) {
            if (p->maksimizovan) {
                display_window_unmaximize(p->dwnd);
                p->maksimizovan = false;
                fibril_mutex_lock(&p->lock);
                p->novi_rect.p0.x = 0;
                p->novi_rect.p0.y = 0;
                p->novi_rect.p1.x = (p->stara_sirina > 160) ? p->stara_sirina : 760;
                p->novi_rect.p1.y = (p->stara_visina > 100) ? p->stara_visina : 580;
                p->promenjena_velicina = true;
                fibril_mutex_unlock(&p->lock);
            } else {
                gfx_rect_t max_rect;
                if (display_window_get_max_rect(p->dwnd, &max_rect) == EOK) {
                    p->stara_sirina = p->sirina;
                    p->stara_visina = p->visina;
                    display_window_maximize(p->dwnd);
                    p->maksimizovan = true;
                    fibril_mutex_lock(&p->lock);
                    p->novi_rect = max_rect;
                    p->promenjena_velicina = true;
                    fibril_mutex_unlock(&p->lock);
                }
            }
        }


        /* 2. Dugme Minimize (x: sirina - 78 .. sirina - 56) */
        struct nk_rect min_btn = nk_rect((float)p->sirina - 78.0f, 4.0f, 22.0f, 20.0f);
        bool min_hover = nk_input_is_mouse_hovering_rect(&p->ctx.input, min_btn);
        nk_fill_rect(canvas, min_btn, 0.0f, min_hover ? nk_rgb(45, 75, 110) : nk_rgb(28, 48, 70));
        nk_stroke_rect(canvas, min_btn, 0.0f, 1.0f, nk_rgb(110, 165, 220));
        nk_stroke_line(canvas, min_btn.x + 5.0f, min_btn.y + 14.0f, min_btn.x + 17.0f, min_btn.y + 14.0f, 2.0f, nk_rgb(255, 255, 255));

        if (min_hover && nk_input_is_mouse_pressed(&p->ctx.input, NK_BUTTON_LEFT)) {
            display_window_minimize(p->dwnd);
        }

        nk_push_scissor(canvas, stari_clip);
    }

    nk_layout_space_end(&p->ctx);
    nk_end(&p->ctx);

    const char *id_prozora = p->naslov ? p->naslov : "GlavniProzor";
    if (p->naslovna_traka && nk_window_is_closed(&p->ctx, id_prozora)) {
        nk_clear(&p->ctx);
        p->zatvoren = true;
        return;
    }

    gui_rasterizuj_komande(p);
    nk_clear(&p->ctx);

    fibril_mutex_lock(&p->lock);
    p->precica_znak = 0;
    p->precica_sa_ctrl = false;
    fibril_mutex_unlock(&p->lock);

    gfx_bitmap_render(p->bitmap, NULL, NULL);
    fibril_usleep(16000);
}
