#ifndef SRBIN_GUI_H
#define SRBIN_GUI_H

#include <stdint.h>
#include <stdbool.h>
#include <errno.h>

/* Boja u formatu 0xAARRGGBB (kompatibilno sa pixel_t u SrBin OS-u) */
typedef uint32_t gui_boja_t;

#define GUI_BOJA(r, g, b)      (0xFF000000U | ((uint32_t)(r) << 16) | ((uint32_t)(g) << 8) | (uint32_t)(b))
#define GUI_BOJA_A(a, r, g, b) (((uint32_t)(a) << 24) | ((uint32_t)(r) << 16) | ((uint32_t)(g) << 8) | (uint32_t)(b))

/* Poravnanje teksta za natpis */
#define GUI_TEKST_LEVO    0
#define GUI_TEKST_SREDINA 1
#define GUI_TEKST_DESNO   2
/* --- 9. DIJALOZI I PORUKE (gui_dijalog.c) --- */
#define GUI_DIJALOG_OK          0
#define GUI_DIJALOG_OK_OTKAZI   1
#define GUI_DIJALOG_DA_NE       2

/* Povratne vrednosti dijaloga */
#define GUI_ODGOVOR_NISTA       0
#define GUI_ODGOVOR_OK          1
#define GUI_ODGOVOR_OTKAZI      2
#define GUI_ODGOVOR_DA          3
#define GUI_ODGOVOR_NE          4

/* Struktura za sliku/ikonicu (npr. na dugmetu) */
typedef struct {
    uint32_t *pikseli;
    int sirina;
    int visina;
} gui_slika_t;

typedef struct gui_prozor gui_prozor_t;

/* --- 1. SISTEM I PROZOR (gui_prozor.c) --- */
errno_t gui_inicijalizuj(void);
void gui_ugasi(void);

gui_prozor_t *gui_kreiraj_prozor(const char *naslov,
                                 int x, int y, int sirina, int visina,
                                 gui_boja_t pozadina,
                                 int naslovna_traka);

void gui_unisti_prozor(gui_prozor_t *prozor);

bool gui_pocni_crtanje(gui_prozor_t *prozor);
void gui_zavrsi_crtanje(gui_prozor_t *prozor);

/* Vraća false kada korisnik zatvori prozor */
bool gui_aktivan(gui_prozor_t *prozor);

/* --- 2. DUGME (gui_dugme.c) --- */
bool nacrtaj_dugme(gui_prozor_t *prozor,
                   int x, int y, int x1, int y1,
                   const char *tekst,
                   gui_boja_t boja1, gui_boja_t boja2,
                   gui_slika_t *slika, bool popunjeno);

/* --- 3. SLAJDER (gui_slajder.c) --- */
bool nacrtaj_slajder(gui_prozor_t *prozor,
                     int x, int y, int x1, int y1,
                     float min, float *vrednost, float max, float korak,
                     gui_boja_t boja_linije, gui_boja_t boja_klizaca);

/* --- 4. TEKST (gui_tekst.c) --- */
void nacrtaj_tekst(gui_prozor_t *prozor,
                   int x, int y, int x1, int y1,
                   const char *tekst, gui_boja_t boja);

/* --- 5. NATPIS (Label - gui_natpis.c) --- */
void nacrtaj_natpis(gui_prozor_t *prozor,
                    int x, int y, int x1, int y1,
                    const char *tekst, gui_boja_t boja, int poravnanje);

/* --- 6. POLJE ZA UNOS TEKSTA (Input Box - gui_unos.c) --- */
/* viseredno: 0 = jedna linija, 1 = vise linija (multiline) */
/* Vraca true ako je pritisnut Enter (u jednolinijskom modu) ili ako se tekst promenio */
bool nacrtaj_unos(gui_prozor_t *prozor,
                  int x, int y, int x1, int y1,
                  char *bafer, int max_duzina,
                  gui_boja_t pozadina, gui_boja_t tekst_boja,
                  int viseredno);

/* --- 7. CHECKBOX I RADIO DUGME (gui_izbor.c) --- */
/* Vraca true ako se stanje promenilo u ovom frejmu */
bool nacrtaj_kvacicu(gui_prozor_t *prozor,
                     int x, int y, int x1, int y1,
                     const char *tekst, bool *stanje,
                     gui_boja_t boja_kvacice, gui_boja_t boja_teksta);

/* Vraca true ako je ova opcija upravo izabrana */
bool nacrtaj_radio(gui_prozor_t *prozor,
                   int x, int y, int x1, int y1,
                   const char *tekst, int vrednost_opcije, int *izabrano,
                   gui_boja_t boja_tacke, gui_boja_t boja_teksta);

/* --- 8. PADAJUCI MENI / COMBO BOX (gui_meni.c) --- */
/* Automatski se otvara na dole ili na gore u zavisnosti od slobodnog prostora u prozoru */
/* Vraca true ako je korisnik izabrao novu stavku */
bool nacrtaj_padajuci_meni(gui_prozor_t *prozor,
                           int x, int y, int x1, int y1,
                           const char *const *stavke, int broj_stavki,
                           int *izabrani_indeks,
                           gui_boja_t boja_pozadine, gui_boja_t boja_teksta);

/* --- 8. SKROLABILNA LISTA STAVKI (gui_lista.c) --- */
/* Vraca: 0 = nista, 1 = klik (izabrana nova stavka), 2 = dvoklik na stavku */
int nacrtaj_listu(gui_prozor_t *prozor,
                  int x, int y, int x1, int y1,
                  const char *const *stavke, int broj_stavki,
                  int *izabrani_indeks, int *skrol_indeks,
                  gui_boja_t boja_pozadine, gui_boja_t boja_selekcije,
                  gui_boja_t boja_teksta);


   // 9.   DIjalozi i poruke

/* Blokirajuci poziv: zaustavlja tok aplikacije dok korisnik ne izabere odgovor */
int prikazi_poruku(gui_prozor_t *prozor,
                   const char *naslov, const char *poruka,
                   int tip_dugmadi);

/* Neblokirajuci poziv unutar while petlje (koristi bool *otvoren) */
int nacrtaj_dijalog(gui_prozor_t *prozor,
                    bool *otvoren,
                    const char *naslov, const char *poruka,
                    int tip_dugmadi);

/* --- 10. TRAKA NAPRETKA / PROGRESS BAR (gui_napredak.c) --- */
void nacrtaj_napredak(gui_prozor_t *prozor,
                      int x, int y, int x1, int y1,
                      int trenutno, int maksimum,
                      gui_boja_t boja_pozadine, gui_boja_t boja_ispune,
                      bool prikazi_procenat);

/* --- 11. PRIKAZ SLIKE (gui_slika.c) --- */
void nacrtaj_sliku(gui_prozor_t *prozor,
                   int x, int y, int x1, int y1,
                   gui_slika_t *slika, bool zadrzi_odnos);

                   
/* --- 12. KARTICE / TABOVI (gui_kartice.c) --- */
/* Crta red tabova na vrhu (x, y, x1, y1) i okvir sadrzaja ispod njih. */
/* Vraca indeks trenutno aktivne kartice (0 .. broj_kartica - 1). */
int nacrtaj_kartice(gui_prozor_t *prozor,
                    int x, int y, int x1, int y1,
                    const char *const *nazivi, int broj_kartica,
                    int *aktivna_kartica,
                    gui_boja_t boja_pozadine, gui_boja_t boja_aktivne,
                    gui_boja_t boja_teksta);


/* --- 13. GLAVNI MENI PROZORA / TRAKA MENIJA (gui_traka_menija.c) --- */
typedef struct {
    const char *naziv;
    const char *const *stavke;
    int broj_stavki;
} gui_meni_grupa_t;

/* Crta traku menija na vrhu prozora (npr. y = 0, visina = 26). */
/* Vraca true ako je korisnik kliknuo na neku stavku iz padajuceg menija, */
/* i upisuje njen indeks u *izabrani_meni i *izabrana_stavka. */
bool nacrtaj_traku_menija(gui_prozor_t *prozor,
                          int x, int y, int x1, int y1,
                          const gui_meni_grupa_t *meniji, int broj_menija,
                          int *izabrani_meni, int *izabrana_stavka,
                          gui_boja_t boja_trake, gui_boja_t boja_teksta);


/* --- 9B. DIJALOG SA POLJEM ZA UNOS TEKSTA (gui_dijalog.c) --- */
/* Blokirajuci poziv: vraca GUI_ODGOVOR_OK ili GUI_ODGOVOR_OTKAZI, a uneti tekst ostaje u 'bafer' */
int prikazi_unos_dijalog(gui_prozor_t *prozor,
                         const char *naslov, const char *poruka,
                         char *bafer, int max_duzina);

/* Neblokirajuci poziv unutar while petlje */
int nacrtaj_unos_dijalog(gui_prozor_t *prozor,
                         bool *otvoren,
                         const char *naslov, const char *poruka,
                         char *bafer, int max_duzina);

/* --- 14. FILE OPEN / SAVE AS DIJALOG (gui_fajl_dijalog.c) --- */
#define GUI_FAJL_OTVORI  0
#define GUI_FAJL_SACUVAJ 1

/* Blokirajuci dijalog za izbor ili cuvanje fajla. */
/* 'pocetni_dir' npr. "/data" ili "/" (ako je NULL, koristi "/"). */
/* Ako korisnik izabere fajl, upisuje punu putanju u 'izabrana_putanja' i vraca true. */
bool prikazi_fajl_dijalog(gui_prozor_t *prozor,
                        const char *naslov,
                        int rezim,
                        const char *pocetni_dir,
                        char *izabrana_putanja, int max_putanja);

/* Vraca trenutnu sirinu i visinu prozora (korisno kad korisnik promeni velicinu prozora) */
void gui_uzmi_velicinu(gui_prozor_t *prozor, int *sirina, int *visina);

/* --- 15. STATUSNA TRAKA (gui_statusna_traka.c) --- */
/* Crta donju statusnu traku na koordinatama (x, y, x1, y1) podeljenu u 'broj_polja' sekcija. */
void nacrtaj_statusnu_traku(gui_prozor_t *prozor,
                            int x, int y, int x1, int y1,
                            const char *const *polja, int broj_polja,
                            gui_boja_t boja_pozadine, gui_boja_t boja_teksta);

/* --- 16. PRECICE NA TASTATURI (gui_prozor.c) --- */
/* Vraca true jednom u frejmu ako je pritisnut zadati znak (npr. 'S', 'O', 'N', ili 27 za ESC). */
/* Ako je 'sa_ctrl == true', zahteva da je pritisnut levi ili desni Ctrl. */
bool gui_pritisnuta_precica(gui_prozor_t *prozor, char znak, bool sa_ctrl);

/* --- 17. KONTEKSTNI MENI NA DESNI KLIK (gui_kontekst_meni.c) --- */
/* Otvara iskakajuci meni na desni klik misa unutar oblasti (x, y, x1, y1). */
/* Vraca true kada korisnik izabere stavku i upisuje njen indeks u *izabrana_stavka. */
bool nacrtaj_kontekst_meni(gui_prozor_t *prozor,
                           int x, int y, int x1, int y1,
                           const char *const *stavke, int broj_stavki,
                           int *izabrana_stavka,
                           gui_boja_t boja_pozadine, gui_boja_t boja_teksta);


 #endif
