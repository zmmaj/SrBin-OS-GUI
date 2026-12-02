#include <srbin_gui.h>
#include <stdio.h>
#include <stdlib.h>

#include <string.h>

int main(void)
{
    if (gui_inicijalizuj() != EOK) {
        printf("Ne mogu da se povezem na display server.\n");
        return 1;
    }

    gui_prozor_t *prozor = gui_kreiraj_prozor(
        "SrBin OS - Nuklear GUI",
        60, 40, 760, 580,
        GUI_BOJA(20, 34, 48), 1
    );

    if (!prozor) {
        printf("Greska pri kreiranju prozora.\n");
        gui_ugasi();
        return 1;
    }

    /* Kartice (Tabovi) */
    const char *nazivi_tabova[] = {
        "Opste kontrole",
        "Editor i Lista",
        "Grafika i Napredak"
    };
    int aktivni_tab = 0;

    /* Stanja kontrola */
    float vrednost = 50.0f;
    int brojac = 0;
    char jednolinijski_tekst[128] = "Unesi tekst ovde...";
    char viselinijski_tekst[1024] =
        "Prvi red u SrBin OS editoru...\n"
        "Drugi red sa malo duzim tekstom za test horizontalnog skrolbara!\n"
        "Treci red...";
    bool ukljucen_zvuk = true;
    int izabrani_mod = 1; /* 1 = Brzo, 2 = Standardno, 3 = Detaljno */

    const char *opcije_jezika[] = {
        "Srpski (Cirilica)",
        "Srpski (Latinica)",
        "Engleski",
        "Ruski"
    };
    int izabrani_jezik = -1;

    const char *fajlovi[] = {
        "kernel.elf",
        "initrd.img i koka kola i osmeh",
        "nuklear.c",
        "srbin_gui.h",
        "DejaVuSans.ttf",
        "pauk_browser",
        "navigator",
        "lapis",
        "slikovnica",
        "chat_app",
        "config.ini",
        "readme.txt",
        "gui_kartice.c",
        "gui_dijalog.c"
    };
    int broj_fajlova = 14;
    int izabrani_fajl = 0;
    int skrol_fajlova = 0;

    bool prikazi_dijalog = false;

    /* Probna slika 64x64 u memoriji */
    uint32_t test_pikseli[64 * 64];
    for (int py = 0; py < 64; py++) {
        for (int px = 0; px < 64; px++) {
            uint8_t r = (uint8_t)(px * 4);
            uint8_t g = (uint8_t)(py * 4);
            uint8_t b = ((px ^ py) & 8) ? 230 : 60;
            test_pikseli[py * 64 + px] = GUI_BOJA(r, g, b);
        }
    }
    gui_slika_t probna_slika = { test_pikseli, 64, 64 };

    // MENI
     const char *stavke_fajl[]  = { "Novi fajl", "Otvori...", "Sacuvaj", "Izadji" };
    const char *stavke_izmena[] = { "Opozovi (Undo)", "Kopiraj", "Nalepi" };
    const char *stavke_pomoc[]  = { "Uputstvo", "O SrBin OS-u" };

    const gui_meni_grupa_t glavni_meni[] = {
        { "Fajl",   stavke_fajl,   4 },
        { "Izmena", stavke_izmena, 3 },
        { "Pomoc",  stavke_pomoc,  2 }
    };
    int odabrani_meni = -1;
    int odabrana_stavka = -1;
    //============================
// drag uvecanj prozora===========
    while (gui_aktivan(prozor)) {
        if (gui_pocni_crtanje(prozor)) {
//=====================================
                int w, h;
    gui_uzmi_velicinu(prozor, &w, &h);

            /* Glavni panel sa 3 taba */
            int tab = nacrtaj_kartice(prozor, 16, 36, 744, 530,
                                      nazivi_tabova, 3, &aktivni_tab,
                                      GUI_BOJA(14, 24, 36),
                                      GUI_BOJA(26, 42, 58),
                                      GUI_BOJA(180, 210, 240));

            if (tab == 0) {
                /* ================= TAB 0: OPSTE KONTROLE ================= */
                nacrtaj_natpis(prozor, 36, 62, 360, 86,
                               "Osnovna dugmad i slajder:",
                               GUI_BOJA(255, 255, 255), GUI_TEKST_LEVO);

                if (nacrtaj_dugme(prozor, 36, 95, 190, 135,
                                  "Otvori dijalog",
                                  GUI_BOJA(0, 120, 215),
                                  GUI_BOJA(0, 160, 255),
                                  NULL, true)) {
                    brojac++;
                    prikazi_dijalog = true;
                    printf("Dugme kliknuto (%d) -> otvaram dijalog\n", brojac);
                }

                if (nacrtaj_dugme(prozor, 205, 95, 360, 135,
                                  "Resetuj vrednost",
                                  GUI_BOJA(128, 200, 255),
                                  GUI_BOJA(255, 255, 255),
                                  NULL, false)) {
                    vrednost = 50.0f;
                }

                nacrtaj_natpis(prozor, 36, 155, 360, 178,
                               "Podesavanje jacine (povezano sa progres barom):",
                               GUI_BOJA(180, 220, 255), GUI_TEKST_LEVO);

                nacrtaj_slajder(prozor, 36, 185, 360, 212,
                                0.0f, &vrednost, 100.0f, 1.0f,
                                GUI_BOJA(70, 90, 110),
                                GUI_BOJA(128, 200, 255));

                nacrtaj_natpis(prozor, 36, 235, 360, 258,
                               "Jednolinijski unos teksta (Enter za potvrdu):",
                               GUI_BOJA(180, 220, 255), GUI_TEKST_LEVO);

                if (nacrtaj_unos(prozor, 36, 265, 360, 298,
                                 jednolinijski_tekst, sizeof(jednolinijski_tekst),
                                 GUI_BOJA(15, 25, 35), GUI_BOJA(255, 255, 255), 0)) {
                    printf("Potvrdjen unos (Enter): %s\n", jednolinijski_tekst);
                }

                /* Desna polovina prvog taba: izbori i padajuci meni */
                nacrtaj_natpis(prozor, 400, 62, 720, 86,
                               "Opcije i izbori:",
                               GUI_BOJA(255, 255, 255), GUI_TEKST_LEVO);

                if (nacrtaj_kvacicu(prozor, 400, 98, 700, 124,
                                    "Ukljuci sistemski zvuk", &ukljucen_zvuk,
                                    GUI_BOJA(0, 180, 255), GUI_BOJA(255, 255, 255))) {
                    printf("Zvuk: %s\n", ukljucen_zvuk ? "DA" : "NE");
                }

                nacrtaj_radio(prozor, 400, 140, 520, 166, "Brzo", 1, &izabrani_mod,
                              GUI_BOJA(0, 180, 255), GUI_BOJA(255, 255, 255));
                nacrtaj_radio(prozor, 530, 140, 660, 166, "Standardno", 2, &izabrani_mod,
                              GUI_BOJA(0, 180, 255), GUI_BOJA(255, 255, 255));
                nacrtaj_radio(prozor, 400, 175, 550, 201, "Detaljno", 3, &izabrani_mod,
                              GUI_BOJA(0, 180, 255), GUI_BOJA(255, 255, 255));

                nacrtaj_natpis(prozor, 400, 235, 700, 258,
                               "Jezik sistema (padajuci meni):",
                               GUI_BOJA(180, 220, 255), GUI_TEKST_LEVO);

                if (nacrtaj_padajuci_meni(prozor, 400, 265, 700, 298,
                                          opcije_jezika, 4, &izabrani_jezik,
                                          GUI_BOJA(18, 30, 45), GUI_BOJA(255, 255, 255))) {
                    printf("Izabran jezik: %s\n", opcije_jezika[izabrani_jezik]);
                }

            } else if (tab == 1) {
                /* ================= TAB 1: EDITOR I LISTA ================= */
                nacrtaj_natpis(prozor, 36, 60, 380, 84,
                               "Viselinijski editor teksta:",
                               GUI_BOJA(255, 255, 255), GUI_TEKST_LEVO);

                nacrtaj_unos(prozor, 36, 90, 380, 505,
                             viselinijski_tekst, sizeof(viselinijski_tekst),
                             GUI_BOJA(15, 25, 35), GUI_BOJA(255, 255, 255), 1);

                nacrtaj_natpis(prozor, 405, 60, 720, 84,
                               "Lista fajlova (klik, dvoklik, tockic):",
                               GUI_BOJA(255, 255, 255), GUI_TEKST_LEVO);

                int akcija = nacrtaj_listu(prozor, 405, 90, 720, 505,
                                           fajlovi, broj_fajlova,
                                           &izabrani_fajl, &skrol_fajlova,
                                           GUI_BOJA(15, 25, 35), GUI_BOJA(0, 110, 200),
                                           GUI_BOJA(255, 255, 255));
                if (akcija == 1) {
                    printf("Klik na stavku: %s\n", fajlovi[izabrani_fajl]);
                } else if (akcija == 2) {
                    printf("DVOKLIK na stavku: %s\n", fajlovi[izabrani_fajl]);
                    prikazi_dijalog = true;
                }

            } else if (tab == 2) {
                /* ================= TAB 2: GRAFIKA I NAPREDAK ================= */
                nacrtaj_natpis(prozor, 36, 62, 320, 86,
                               "Prikaz slike na platnu (zadrzi odnos):",
                               GUI_BOJA(255, 255, 255), GUI_TEKST_LEVO);

                nacrtaj_sliku(prozor, 36, 98, 228, 290, &probna_slika, true);

                if (nacrtaj_dugme(prozor, 36, 315, 228, 360,
                                  "Dugme sa ikonicom",
                                  GUI_BOJA(0, 120, 215),
                                  GUI_BOJA(0, 160, 255),
                                  &probna_slika, true)) {
                    vrednost += 10.0f;
                    if (vrednost > 100.0f) vrednost = 0.0f;
                }

                nacrtaj_natpis(prozor, 360, 62, 700, 86,
                               "Horizontalni progress bar:",
                               GUI_BOJA(255, 255, 255), GUI_TEKST_LEVO);

                nacrtaj_napredak(prozor, 360, 98, 700, 128,
                                 (int)vrednost, 100,
                                 GUI_BOJA(15, 25, 35), GUI_BOJA(0, 150, 120),
                                 true);

                nacrtaj_natpis(prozor, 360, 155, 700, 178,
                               "Vertikalni progress bar:",
                               GUI_BOJA(255, 255, 255), GUI_TEKST_LEVO);

                nacrtaj_napredak(prozor, 360, 188, 415, 485,
                                 (int)vrednost, 100,
                                 GUI_BOJA(15, 25, 35), GUI_BOJA(0, 140, 215),
                                 true);
            }

            /* Neblokirajuci dijalog (uvek na samom kraju pre gui_zavrsi_crtanje) */
            int odg = nacrtaj_dijalog(prozor, &prikazi_dijalog,
                                      "Potvrda akcije",
                                      "Ostatak programa i dalje radi!\nDa li potvrdjujete ovu akciju?",
                                      GUI_DIJALOG_DA_NE);
            if (odg == GUI_ODGOVOR_DA) {
                printf("Dijalog odgovor: DA\n");
            } else if (odg == GUI_ODGOVOR_NE) {
                printf("Dijalog odgovor: NE\n");
            }

                   if (nacrtaj_traku_menija(prozor, 0, 0, 760, 26,
                                     glavni_meni, 3,
                                     &odabrani_meni, &odabrana_stavka,
                                     GUI_BOJA(14, 24, 36), GUI_BOJA(220, 235, 250))) {
                printf("Meni: %s -> %s\n",
                       glavni_meni[odabrani_meni].naziv,
                       glavni_meni[odabrani_meni].stavke[odabrana_stavka]);

                char putanja_fajla[512] = "";
                if (odabrani_meni == 0 && odabrana_stavka == 1) {
                    /* Fajl -> Otvori... */
                    if (prikazi_fajl_dijalog(prozor, "Otvori fajl", GUI_FAJL_OTVORI, "/data",
                                             putanja_fajla, sizeof(putanja_fajla))) {
                        printf("Izabran fajl za otvaranje: %s\n", putanja_fajla);
                    }
                } else if (odabrani_meni == 0 && odabrana_stavka == 2) {
                    /* Fajl -> Sacuvaj kao... */
                    strcpy(putanja_fajla, "novi_dokument.txt");
                    if (prikazi_fajl_dijalog(prozor, "Sacuvaj fajl kao", GUI_FAJL_SACUVAJ, "/data",
                                             putanja_fajla, sizeof(putanja_fajla))) {
                        printf("Cuvanje fajla na putanji: %s\n", putanja_fajla);
                    }
                } else if (odabrani_meni == 0 && odabrana_stavka == 3) {
                    /* Fajl -> Izadji */
                    break;
                } else if (odabrani_meni == 1 && odabrana_stavka == 0) {
                    /* Izmena -> Opozovi: otvara InputBox dijalog */
                    if (prikazi_unos_dijalog(prozor, "Unos teksta",
                                             "Unesite novi tekst za polje:",
                                             jednolinijski_tekst,
                                             sizeof(jednolinijski_tekst)) == GUI_ODGOVOR_OK) {
                        printf("Korisnik je uneo kroz dijalog: %s\n", jednolinijski_tekst);
                    }
                } else if (odabrani_meni == 2 && odabrana_stavka == 1) {
                    /* Pomoc -> O SrBin OS-u */
                    prikazi_dijalog = true;
                }
            }

// statisna traka 
    const char *status_polja[] = { "SrBin OS v1.0", "Spremno", "UTF-8" };
    nacrtaj_statusnu_traku(prozor, 0, 524, 760, 550,
                           status_polja, 3,
                           GUI_BOJA(14, 24, 36), GUI_BOJA(180, 215, 245));



            gui_zavrsi_crtanje(prozor);
        }
    }

    gui_unisti_prozor(prozor);
    gui_ugasi();
    return 0;
}
