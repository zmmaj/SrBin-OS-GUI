#include "gui_internal.h"
#include <string.h>

static void postavi_piksel_blend(uint32_t *buf, int w, int h, int x, int y, struct nk_color c, struct nk_rect clip)
{
    if (x < 0 || y < 0 || x >= w || y >= h) return;
    if (x < (int)clip.x || y < (int)clip.y || x >= (int)(clip.x + clip.w) || y >= (int)(clip.y + clip.h)) return;
    if (c.a == 0) return;

    if (c.a == 255) {
        buf[y * w + x] = (0xFFU << 24) | ((uint32_t)c.r << 16) | ((uint32_t)c.g << 8) | (uint32_t)c.b;
        return;
    }

    uint32_t dst = buf[y * w + x];
    uint32_t dr = (dst >> 16) & 0xFF;
    uint32_t dg = (dst >> 8) & 0xFF;
    uint32_t db = dst & 0xFF;
    uint32_t a = c.a;
    uint32_t ia = 255 - a;

    uint32_t r = (c.r * a + dr * ia) / 255;
    uint32_t g = (c.g * a + dg * ia) / 255;
    uint32_t b = (c.b * a + db * ia) / 255;

    buf[y * w + x] = (0xFFU << 24) | (r << 16) | (g << 8) | b;
}

static void popuni_pravougaonik(gui_prozor_t *p, int x, int y, int w, int h, struct nk_color c, struct nk_rect clip)
{
    for (int py = y; py < y + h; py++) {
        for (int px = x; px < x + w; px++) {
            postavi_piksel_blend(p->pikseli, p->sirina, p->visina, px, py, c, clip);
        }
    }
}

static void nacrtaj_okvir(gui_prozor_t *p, int x, int y, int w, int h, int debljina, struct nk_color c, struct nk_rect clip)
{
    if (debljina <= 0) debljina = 1;
    popuni_pravougaonik(p, x, y, w, debljina, c, clip);                 /* Gore */
    popuni_pravougaonik(p, x, y + h - debljina, w, debljina, c, clip);  /* Dole */
    popuni_pravougaonik(p, x, y, debljina, h, c, clip);                 /* Levo */
    popuni_pravougaonik(p, x + w - debljina, y, debljina, h, c, clip);  /* Desno */
}

void gui_rasterizuj_komande(gui_prozor_t *p)
{
    /* Očisti pozadinu prozora */
    for (int i = 0; i < p->sirina * p->visina; i++) {
        p->pikseli[i] = p->pozadina;
    }

    struct nk_rect clip = nk_rect(0, 0, (float)p->sirina, (float)p->visina);
    const struct nk_command *cmd;

    nk_foreach(cmd, &p->ctx) {
        switch (cmd->type) {
        case NK_COMMAND_SCISSOR: {
            const struct nk_command_scissor *s = (const struct nk_command_scissor *)cmd;
            clip = nk_rect(s->x, s->y, s->w, s->h);
            break;
        }
        case NK_COMMAND_RECT_FILLED: {
            const struct nk_command_rect_filled *r = (const struct nk_command_rect_filled *)cmd;
            popuni_pravougaonik(p, r->x, r->y, r->w, r->h, r->color, clip);
            break;
        }
        case NK_COMMAND_RECT: {
            const struct nk_command_rect *r = (const struct nk_command_rect *)cmd;
            nacrtaj_okvir(p, r->x, r->y, r->w, r->h, r->line_thickness, r->color, clip);
            break;
        }
        case NK_COMMAND_LINE: {
            const struct nk_command_line *l = (const struct nk_command_line *)cmd;
            int x0 = l->begin.x, y0 = l->begin.y;
            int x1 = l->end.x, y1 = l->end.y;
            int dx = (x1 > x0) ? (x1 - x0) : (x0 - x1);
            int dy = (y1 > y0) ? (y1 - y0) : (y0 - y1);
            int sx = (x0 < x1) ? 1 : -1;
            int sy = (y0 < y1) ? 1 : -1;
            int err = dx - dy;
            while (true) {
                postavi_piksel_blend(p->pikseli, p->sirina, p->visina, x0, y0, l->color, clip);
                if (x0 == x1 && y0 == y1) break;
                int e2 = 2 * err;
                if (e2 > -dy) { err -= dy; x0 += sx; }
                if (e2 < dx)  { err += dx; y0 += sy; }
            }
            break;
        }
        case NK_COMMAND_IMAGE: {
            const struct nk_command_image *im = (const struct nk_command_image *)cmd;
            gui_slika_t *sl = (gui_slika_t *)im->img.handle.ptr;
            if (sl && sl->pikseli) {
                for (int sy = 0; sy < im->h; sy++) {
                    for (int sx = 0; sx < im->w; sx++) {
                        int tx = (sx * sl->sirina) / im->w;
                        int ty = (sy * sl->visina) / im->h;
                        uint32_t px = sl->pikseli[ty * sl->sirina + tx];
                        struct nk_color col = gui_u_nk_boju(px);
                        postavi_piksel_blend(p->pikseli, p->sirina, p->visina, im->x + sx, im->y + sy, col, clip);
                    }
                }
            }
            break;
        }
        case NK_COMMAND_CIRCLE_FILLED: {
            const struct nk_command_circle_filled *c = (const struct nk_command_circle_filled *)cmd;
            int rx = c->w / 2;
            int ry = c->h / 2;
            int cx = c->x + rx;
            int cy = c->y + ry;
            for (int py = c->y; py < c->y + c->h; py++) {
                for (int px = c->x; px < c->x + c->w; px++) {
                    int dx = px - cx;
                    int dy = py - cy;
                    if (rx > 0 && ry > 0 && (dx * dx * ry * ry + dy * dy * rx * rx) <= (rx * rx * ry * ry)) {
                        postavi_piksel_blend(p->pikseli, p->sirina, p->visina, px, py, c->color, clip);
                    }
                }
            }
            break;
        }
        case NK_COMMAND_TRIANGLE_FILLED: {
            const struct nk_command_triangle_filled *t = (const struct nk_command_triangle_filled *)cmd;
            int min_x = NK_MIN(t->a.x, NK_MIN(t->b.x, t->c.x));
            int max_x = NK_MAX(t->a.x, NK_MAX(t->b.x, t->c.x));
            int min_y = NK_MIN(t->a.y, NK_MIN(t->b.y, t->c.y));
            int max_y = NK_MAX(t->a.y, NK_MAX(t->b.y, t->c.y));

            for (int py = min_y; py <= max_y; py++) {
                for (int px = min_x; px <= max_x; px++) {
                    int w0 = (t->b.x - t->a.x) * (py - t->a.y) - (t->b.y - t->a.y) * (px - t->a.x);
                    int w1 = (t->c.x - t->b.x) * (py - t->b.y) - (t->c.y - t->b.y) * (px - t->b.x);
                    int w2 = (t->a.x - t->c.x) * (py - t->c.y) - (t->a.y - t->c.y) * (px - t->c.x);
                    if ((w0 >= 0 && w1 >= 0 && w2 >= 0) || (w0 <= 0 && w1 <= 0 && w2 <= 0)) {
                        postavi_piksel_blend(p->pikseli, p->sirina, p->visina, px, py, t->color, clip);
                    }
                  }
               }
               break;
            }

        case NK_COMMAND_TEXT: {
            const struct nk_command_text *t = (const struct nk_command_text *)cmd;
            gui_font_nacrtaj_tekst(p, t->x, t->y, (const char *)t->string, t->length, t->foreground, clip);
            break;
        }
        default:
            break;
        }
    }
}
