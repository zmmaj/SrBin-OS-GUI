#include "gui_internal.h"
#include <dirent.h>
#include <sys/stat.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <str.h>

#define FD_MAX_STAVKI 256
#define FD_MAX_IME    260

typedef struct {
    char prikaz[FD_MAX_IME + 8];
    char ime[FD_MAX_IME];
    bool je_dir;
} fd_stavka_t;

static int fd_uporedi(const void *a, const void *b)
{
    const fd_stavka_t *sa = (const fd_stavka_t *)a;
    const fd_stavka_t *sb = (const fd_stavka_t *)b;
    if (sa->je_dir != sb->je_dir)
        return sa->je_dir ? -1 : 1;
    return strcmp(sa->ime, sb->ime);
}

static int fd_ucitaj_direktorijum(const char *putanja, fd_stavka_t *stavke, const char **prikaz_niz)
{
    DIR *d = opendir(putanja);
    if (!d) return 0;

    int broj = 0;
    struct dirent *ent;
    while ((ent = readdir(d)) != NULL && broj < FD_MAX_STAVKI) {
        if (strcmp(ent->d_name, ".") == 0 || strcmp(ent->d_name, "..") == 0)
            continue;

        char puna[512];
        if (strcmp(putanja, "/") == 0)
            snprintf(puna, sizeof(puna), "/%s", ent->d_name);
        else
            snprintf(puna, sizeof(puna), "%s/%s", putanja, ent->d_name);

        struct stat st;
        bool je_dir = false;
        if (stat(puna, &st) == 0 && S_ISDIR(st.st_mode)) {
            je_dir = true;
        }

        snprintf(stavke[broj].ime, FD_MAX_IME, "%s", ent->d_name);
        stavke[broj].je_dir = je_dir;
        if (je_dir)
            snprintf(stavke[broj].prikaz, sizeof(stavke[broj].prikaz), "[DIR] %s", ent->d_name);
        else
            snprintf(stavke[broj].prikaz, sizeof(stavke[broj].prikaz), "      %s", ent->d_name);

        broj++;
    }
    closedir(d);

    if (broj > 1) {
        qsort(stavke, (size_t)broj, sizeof(fd_stavka_t), fd_uporedi);
    }

    for (int i = 0; i < broj; i++) {
        prikaz_niz[i] = stavke[i].prikaz;
    }

    return broj;
}

static void fd_roditelj_dir(char *putanja)
{
    size_t len = strlen(putanja);
    while (len > 1 && putanja[len - 1] == '/') {
        putanja[--len] = '\0';
    }
    char *poslednja = strrchr(putanja, '/');
    if (!poslednja || poslednja == putanja) {
        strcpy(putanja, "/");
    } else {
        *poslednja = '\0';
    }
}

bool prikazi_fajl_dijalog(gui_prozor_t *p,
                        const char *naslov,
                        int rezim,
                        const char *pocetni_dir,
                        char *izabrana_putanja, int max_putanja)
{
    if (!p || !izabrana_putanja || max_putanja <= 2)
        return false;

    if (p->ctx.current != NULL) {
        gui_zavrsi_crtanje(p);
    }

    char trenutni_dir[512];
    if (pocetni_dir && pocetni_dir[0] != '\0')
        snprintf(trenutni_dir, sizeof(trenutni_dir), "%s", pocetni_dir);
    else
        strcpy(trenutni_dir, "/");

     char ime_fajla[FD_MAX_IME] = "";
    if (rezim == GUI_FAJL_SACUVAJ && izabrana_putanja[0] != '\0') {
        const char *kosa = strrchr(izabrana_putanja, '/');
        snprintf(ime_fajla, sizeof(ime_fajla), "%s", kosa ? (kosa + 1) : izabrana_putanja);
    }

    fd_stavka_t *stavke = calloc(FD_MAX_STAVKI, sizeof(fd_stavka_t));
    const char **prikaz_niz = calloc(FD_MAX_STAVKI, sizeof(const char *));
    if (!stavke || !prikaz_niz) {
        free(stavke);
        free(prikaz_niz);
        return false;
    }

    int broj_stavki = fd_ucitaj_direktorijum(trenutni_dir, stavke, prikaz_niz);
    int izabrani = -1;
    int skrol = 0;

    bool otvoren = true;
    bool uspesno = false;

    int dw = 480;
    int dh = 360;
    if (dw > p->sirina - 20) dw = p->sirina - 20;
    if (dh > p->visina - 36) dh = p->visina - 36;

    int radna_visina = p->naslovna_traka ? (p->visina - 30) : p->visina;
    int dx = (p->sirina - dw) / 2;
    int dy = (radna_visina - dh) / 2;
    if (dy < 8) dy = 8;

    const char *akcija_tekst = (rezim == GUI_FAJL_SACUVAJ) ? "Sacuvaj" : "Otvori";
    const char *podrazumevani_naslov = (rezim == GUI_FAJL_SACUVAJ) ? "Sacuvaj fajl kao..." : "Otvori fajl...";

    while (otvoren && gui_aktivan(p)) {
        if (gui_pocni_crtanje(p)) {
            p->dijalog_aktivan = false;

            struct nk_command_buffer *canvas = nk_window_get_canvas(&p->ctx);
            nk_fill_rect(canvas, nk_rect(0, 0, (float)p->sirina, (float)p->visina), 0.0f, nk_rgba(5, 10, 18, 175));

            struct nk_rect kutija = nk_layout_space_rect_to_screen(&p->ctx, nk_rect((float)dx, (float)dy, (float)dw, (float)dh));
            nk_fill_rect(canvas, nk_rect(kutija.x + 4, kutija.y + 4, kutija.w, kutija.h), 0.0f, nk_rgba(0, 0, 0, 140));
            nk_fill_rect(canvas, kutija, 0.0f, nk_rgb(22, 36, 52));
            nk_stroke_rect(canvas, kutija, 0.0f, 2.0f, nk_rgb(100, 160, 220));

            /* Zaglavlje dijaloga */
            struct nk_rect zaglavlje = nk_rect(kutija.x, kutija.y, kutija.w, 28.0f);
            nk_fill_rect(canvas, zaglavlje, 0.0f, nk_rgb(14, 24, 36));
            struct nk_text ntxt = { nk_vec2(8, 0), nk_rgb(14, 24, 36), nk_rgb(255, 255, 255) };
            const char *t_naslov = naslov ? naslov : podrazumevani_naslov;
            nk_widget_text(canvas, zaglavlje, t_naslov, (int)strlen(t_naslov), &ntxt, NK_TEXT_LEFT, p->ctx.style.font);

            /* Putanja + dugme Nazad (..) */
            if (nacrtaj_dugme(p, dx + 12, dy + 36, dx + 52, dy + 62,
                              "..", GUI_BOJA(50, 75, 100), GUI_BOJA(75, 105, 135), NULL, true)) {
                fd_roditelj_dir(trenutni_dir);
                broj_stavki = fd_ucitaj_direktorijum(trenutni_dir, stavke, prikaz_niz);
                izabrani = -1;
                skrol = 0;
            }

            nacrtaj_natpis(p, dx + 60, dy + 36, dx + dw - 12, dy + 62,
                           trenutni_dir, GUI_BOJA(180, 220, 255), GUI_TEKST_LEVO);

            /* Lista direktorijuma i fajlova */
            int lista_y1 = dy + dh - 88;
            int akcija = nacrtaj_listu(p, dx + 12, dy + 68, dx + dw - 12, lista_y1,
                                       prikaz_niz, broj_stavki,
                                       &izabrani, &skrol,
                                       GUI_BOJA(14, 22, 32), GUI_BOJA(0, 110, 200),
                                       GUI_BOJA(255, 255, 255));

            if (akcija == 1 && izabrani >= 0 && izabrani < broj_stavki) {
                if (!stavke[izabrani].je_dir) {
                    snprintf(ime_fajla, sizeof(ime_fajla), "%s", stavke[izabrani].ime);
                }
            } else if (akcija == 2 && izabrani >= 0 && izabrani < broj_stavki) {
                if (stavke[izabrani].je_dir) {
                    /* Ulazak u poddirektorijum */
                    char novi_dir[512];
                    if (strcmp(trenutni_dir, "/") == 0)
                        snprintf(novi_dir, sizeof(novi_dir), "/%s", stavke[izabrani].ime);
                    else
                        snprintf(novi_dir, sizeof(novi_dir), "%s/%s", trenutni_dir, stavke[izabrani].ime);

                    strcpy(trenutni_dir, novi_dir);
                    broj_stavki = fd_ucitaj_direktorijum(trenutni_dir, stavke, prikaz_niz);
                    izabrani = -1;
                    skrol = 0;
                } else {
                    /* Dvoklik na fajl direktno ga bira i zatvara dijalog */
                    snprintf(ime_fajla, sizeof(ime_fajla), "%s", stavke[izabrani].ime);
                    if (strcmp(trenutni_dir, "/") == 0)
                        snprintf(izabrana_putanja, (size_t)max_putanja, "/%s", ime_fajla);
                    else
                        snprintf(izabrana_putanja, (size_t)max_putanja, "%s/%s", trenutni_dir, ime_fajla);
                    uspesno = true;
                    otvoren = false;
                }
            }

            /* Polje za ime fajla */
            int unos_y = lista_y1 + 8;
            nacrtaj_natpis(p, dx + 12, unos_y, dx + 82, unos_y + 30,
                           "Fajl:", GUI_BOJA(220, 235, 250), GUI_TEKST_LEVO);

            bool enter_potvrda = nacrtaj_unos(p, dx + 65, unos_y, dx + dw - 12, unos_y + 30,
                                              ime_fajla, sizeof(ime_fajla),
                                              GUI_BOJA(12, 20, 30), GUI_BOJA(255, 255, 255), 0);

            /* Dugmad Otvori/Sacuvaj i Otkazi */
            int btn_y = dy + dh - 40;
            if (enter_potvrda ||
                nacrtaj_dugme(p, dx + dw - 216, btn_y, dx + dw - 118, btn_y + 28,
                              akcija_tekst, GUI_BOJA(0, 120, 215), GUI_BOJA(0, 160, 255), NULL, true)) {
                if (ime_fajla[0] != '\0') {
                    if (strcmp(trenutni_dir, "/") == 0)
                        snprintf(izabrana_putanja, (size_t)max_putanja, "/%s", ime_fajla);
                    else
                        snprintf(izabrana_putanja, (size_t)max_putanja, "%s/%s", trenutni_dir, ime_fajla);
                    uspesno = true;
                    otvoren = false;
                }
            }

            if (nacrtaj_dugme(p, dx + dw - 110, btn_y, dx + dw - 12, btn_y + 28,
                              "Otkazi", GUI_BOJA(60, 80, 100), GUI_BOJA(90, 115, 140), NULL, true)) {
                uspesno = false;
                otvoren = false;
            }

            gui_zavrsi_crtanje(p);
        }
    }

    free(stavke);
    free(prikaz_niz);
    p->dijalog_aktivan = false;
    return uspesno;
}
