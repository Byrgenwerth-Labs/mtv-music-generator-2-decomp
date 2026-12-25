// language.c -- the game's texts by number in the chosen language, and the start screen that looks at the memory cards

#include "common.h"

int the_language = 0;
ALPHAINFO langscreen;
int word[500];
int wordcount;
int video_word[500];
int video_wordcount;
char *language;
char *video_language;
char unknown_word[20];

/*
================
LanguageLoad

Loads the two text files of a language, the menu texts and the video texts, and notes where each line starts.
A line's text starts after its last ':', and the '\r' at its end is replaced by the end of the string.
================
*/
void LanguageLoad(int thelanguage)
{
    int len;
    int i;
    int lasti;
    char languagefile[80];

    for (i = 0; i < 500; i++) {
        word[i] = 0;
        video_word[i] = 0;
    }

    switch (thelanguage) {
    case 0:
        strcpy(languagefile, "language/english.txt");
        break;
    case 1:
        strcpy(languagefile, "language/french.txt");
        break;
    case 2:
        strcpy(languagefile, "language/german.txt");
        break;
    case 3:
        strcpy(languagefile, "language/italian.txt");
        break;
    case 4:
        strcpy(languagefile, "language/spanish.txt");
        break;
    default:
        return;
    }
    wordcount = 0;

    len = WadPositionFile(languagefile);
    language = WadReadAlloc(languagefile);
    if (!language) {
        return;
    }

    lasti = 0;
    for (i = 0; i < len; i++) {
        if (language[i] == ':') {
            lasti = i + 1;
        }
        if (language[i] == '\r') {
            word[wordcount] = lasti;
            wordcount++;

            language[i] = '\0';

            if (wordcount >= 500) {
                break;
            }
            i += 2;
            lasti = i;
        }
    }

    switch (thelanguage) {
    case 0:
        strcpy(languagefile, "language/englishv.txt");
        break;
    case 1:
        strcpy(languagefile, "language/frenchv.txt");
        break;
    case 2:
        strcpy(languagefile, "language/germanv.txt");
        break;
    case 3:
        strcpy(languagefile, "language/italianv.txt");
        break;
    case 4:
        strcpy(languagefile, "language/spanishv.txt");
        break;
    default:
        return;
    }
    video_wordcount = 0;

    len = WadPositionFile(languagefile);
    video_language = WadReadAlloc(languagefile);
    if (!video_language) {
        return;
    }

    lasti = 0;
    for (i = 0; i < len; i++) {
        if (video_language[i] == ':') {
            lasti = i + 1;
        }
        if (video_language[i] == '\r') {
            video_word[video_wordcount] = lasti;
            video_wordcount++;

            video_language[i] = '\0';

            if (video_wordcount >= 500) {
                break;
            }
            i += 2;
            lasti = i;
        }
    }
}

/*
================
VideoTranslate

Returns the video text with this number, or "Unknown Word" past the last one.
================
*/
char *VideoTranslate(int video_wordnr)
{
    if (video_wordnr >= video_wordcount) {
        return unknown_word;
    }
    return video_language + video_word[video_wordnr];
}

/*
================
Translate

Returns the text with this number, or "Unknown Word" past the last one.
================
*/
char *Translate(int wordnr)
{
    if (wordnr >= wordcount) {
        return unknown_word;
    }
    return language + word[wordnr];
}

/*
================
config_loaded_message

Says for 150 frames that the game data was loaded from the memory card in this slot.
================
*/
void config_loaded_message(int card_nr)
{
    int cl_frame;
    char s[256];
    char pad_bodge[10];

    pad_bodge[0] = '\0';
    if (sceMtapGetConnection(card_nr)) {
        strcpy(pad_bodge, "-A");
    }
    cl_frame = 0;

    s[0] = '\0';
    switch (the_language) {
    case 0:
        sprintf(s, "Game data autoloaded from MEMORY CARD slot %d%s", card_nr + 1, pad_bodge);
        break;
    case 1:
        sprintf(s, "Donnees de jeu chargees automatiquement a partir de la fente pour MEMORY CARD (carte mémoire) No %d%s", card_nr + 1, pad_bodge);
        break;
    case 2:
        sprintf(s, "Spieldaten werden automatisch von MEMORY CARD-Steckplatz %d%s geladen", card_nr + 1, pad_bodge);
        break;
    case 3:
        sprintf(s, "Da ti del giocoauto caricati della ingresso MEMORY CARD %d%s", card_nr + 1, pad_bodge);
        break;
    case 4:
        sprintf(s, "Da tos de jeugo cargados automáticamente de la ranura para MEMORY CARD (tarjeta de memoria) %d%s",
                card_nr + 1, pad_bodge);
        break;
    }
    while (1) {
        SetAlphaBlend();    // RULE-EXCEPTION: R25, the original calls SetAlphaBlend without its argument
        FrameBegin();
        TransTexturedSprite(&langscreen, 0, 0, 10240, 3840, 128, 128, 128, 0, 0, 10240, 3840, 1);

        FontBodge(&mainfont, s, 50, 110, 590, 110, 10, 1.0f, 0, 13);

        sceGsSyncV(0);
        FrameEnd();

        cl_frame++;
        if (cl_frame > 150) {
            break;
        }
    }
}

/*
================
check_bomb_date

Does nothing in the release.
================
*/
void check_bomb_date(void)
{
}

/*
================
init_language_select

The start of the game: loads the first sounds, lets the player choose a language, loads its texts and sets the default
configuration. Then it looks at both memory cards: it warns if a card is too full to save on and loads the saved
configuration from the first card that has one. The covermount demo has its language from its launcher and skips the
choice and the cards.
================
*/
void init_language_select(void)
{
    int nr;
    int ng;
    int nb;
    int hr;
    int hg;
    int hb;
    int p;
    int i;
    int size;
    int y;
    int delay_message;
    char s[512];
    char *data;
    char pad_bodge[10];

    strcpy(unknown_word, "Unknown Word");
    nr = ng = nb = 0;
    hr = 195;
    hg = 17;
    hb = 0;

    music3procstat = 1;

    AlphaLoad("common/pallang.alp", &langscreen, 1);

    SS_comms_load_vag("skins/mtv/sfx1.vag", 1, 0);
    SS_comms_load_vag("skins/mtv/sfx2.vag", 2, 0);
    SS_set_master_volume(100);

    if (COVERMOUNT_DEMO == 0) {
        while (1) {
            SetAlphaBlend();    // RULE-EXCEPTION: R25, the original calls SetAlphaBlend without its argument
            FrameBegin();
            TransTexturedSprite(&langscreen, 0, 0, 10240, 3840, 128, 128, 128, 0, 0, 10240, 3840, 1);

            y = 115;
            FontColour(&mainfont, nr, ng, nb);
            FontCentre(&mainfont, "Select language:", 0, 640, y, 10, 1.0f, 0);
            y += 17;

            FontColour(&mainfont, nr, ng, nb);
            if (the_language == 0) {
                FontColour(&mainfont, hr, hg, hb);
            }
            FontCentre(&mainfont, "English", 0, 640, y, 10, 1.0f, 0);
            y += 12;

            FontColour(&mainfont, nr, ng, nb);
            if (the_language == 1) {
                FontColour(&mainfont, hr, hg, hb);
            }
            FontCentre(&mainfont, "Français", 0, 640, y, 10, 1.0f, 0);
            y += 12;

            FontColour(&mainfont, nr, ng, nb);
            if (the_language == 2) {
                FontColour(&mainfont, hr, hg, hb);
            }
            FontCentre(&mainfont, "Deutsch", 0, 640, y, 10, 1.0f, 0);
            y += 12;

            FontColour(&mainfont, nr, ng, nb);
            if (the_language == 3) {
                FontColour(&mainfont, hr, hg, hb);
            }
            FontCentre(&mainfont, "Italiano", 0, 640, y, 10, 1.0f, 0);
            y += 12;

            FontColour(&mainfont, nr, ng, nb);
            if (the_language == 4) {
                FontColour(&mainfont, hr, hg, hb);
            }
            FontCentre(&mainfont, "Espanol", 0, 640, y, 10, 1.0f, 0);
            y += 12;

            sceGsSyncV(0);
            FrameEnd();

            PadReadSpecific(&paddata, 0, 0);
            if (paddata.ONPADLup) {
                the_language--;
                if (the_language < 0) {
                    the_language = 4;
                }
                SS_play_preview_sample(1, 60);
            }
            if (paddata.ONPADLdown) {
                the_language++;
                if (the_language > 4) {
                    the_language = 0;
                }
                SS_play_preview_sample(1, 60);
            }
            if (paddata.ONPADstart || paddata.ONPADRdown) {
                break;
            }
        }
        SS_play_preview_sample(2, 60);
        memset(&paddata, 0, sizeof(paddata));
    }

    LanguageLoad(the_language);

    controler_conf.note_auto_locate = 1;
    controler_conf.time_signature = 4;
    controler_conf.master_volume = 100;
    controler_conf.grav_power = 50;
    controler_conf.pointer_speed = 45;
    controler_conf.gravity_area = 70;
    controler_conf.selected_pointer = 0;
    controler_conf.selected_skin = 5;
    apply_default_conf();
    video_maths = 0;
    allow_jester_skin = 0;
    default_configuration = 1;

    if (COVERMOUNT_DEMO == 0) {
        FontColour(&mainfont, nr, ng, nb);

        for (p = 0; p < 2; p++) {
            Mport = p;
            Mslot = 0;
            Check_Memory_Card();
            if (memcard[Mport].card_present == 0) {
                continue;
            }
            if (memcard[Mport].format == 0) {
                continue;
            }
            if (memcard[Mport].free_space < 132) {
                pad_bodge[0] = '\0';
                if (sceMtapGetConnection(Mport)) {
                    strcpy(pad_bodge, "-A");
                }
                delay_message = 25;

                while (1) {
                    SetAlphaBlend();    // RULE-EXCEPTION: R25, the original calls SetAlphaBlend without its argument
                    FrameBegin();
                    TransTexturedSprite(&langscreen, 0, 0, 10240, 3840, 128, 128, 128, 0, 0, 10240, 3840, 1);

                    // the question comes after 25 frames
                    if (delay_message == 0) {
                        switch (the_language) {
                        case 0:
                            sprintf(s, "The memory card (PS2) in MEMORY CARD slot %d%s has insufficient space.  At least %dKB is needed to save this application data.  Do you want to start?", Mport + 1, pad_bodge, 132);
                            break;
                        case 1:
                            sprintf(s, "La memory card (PS2) dans la fente pour MEMORY CARD (carte mémoire) No %d%s n'a pas assez d'espace libre. Il faut au moins %dKB pour sauvegarder les données de l'application. Voulez-vous commencer?", Mport + 1, pad_bodge, 132);
                            break;
                        case 2:
                            sprintf(s, "Die memory card (PS2) in MEMORY CARD-Steckplatz %d%s hat nicht genügend Speicherplatz. Für diese Anwendung werden mindestens %dKB benötigt. Möchtest Du starten?", Mport + 1, pad_bodge, 132);
                            break;
                        case 3:
                            sprintf(s, "La memory card (PS2) nel ingresso MEMORY CARD %d%s non ha spazio sufficiente. Almeno %dKb è necessario per salvare questi dati di applicazione. Desiderate cominciare?", Mport + 1, pad_bodge, 132);
                            break;
                        case 4:
                            sprintf(s, "La memory card (PS2) en la ranura para MEMORY CARD (tarjeta de memoria) %d%s tiene insuficiente espacio.  Se necesita al menos %dKB para guardar estos datos.  ¿Quieres guardar?", Mport + 1, pad_bodge, 132);
                            break;
                        }
                        AlphaSendToVRAM(&buttons[7]);
                        AlphaSendToVRAM(&buttons[6]);

                        FontBodge(&mainfont, s, 50, 110, 590, 110, 10, 1.0f, 0, 13);
                        TransTexturedSprite(&buttons[7], 2400, 2880, buttons[7].origw << 4, buttons[7].origh << 4, 128,
                                128, 128, 0, 0, buttons[7].origw << 4, buttons[7].origh << 4, 1000);
                        TransTexturedSprite(&buttons[6], 7456, 2880, buttons[6].origw << 4, buttons[6].origh << 4,
                                128, 128, 128, 0, 0, buttons[6].origw << 4, buttons[6].origh << 4, 1000);
                        FontDraw(&mainfont, Translate(194), 180, 178, 10, 1.0f, 0);
                        FontRJustify(&mainfont, Translate(440), 460, 178, 10, 1.0f, 0);

                        AlphaFreeVRAM(&buttons[7]);
                        AlphaFreeVRAM(&buttons[6]);

                        // the cross: go on with this card
                        if (paddata.OFFPADRdown) {
                            SS_play_preview_sample(1, 60);
                            break;
                        }

                        // the triangle: look at the same slot again
                        if (paddata.OFFPADRup) {
                            p--;
                            SS_play_preview_sample(2, 60);
                            break;
                        }
                    } else {
                        delay_message--;
                    }
                    sceGsSyncV(0);
                    FrameEnd();
                    PadReadSpecific(&paddata, 0, 0);
                }
                if (paddata.OFFPADRup) {
                    continue;
                }
            }
            if (default_configuration) {
                sprintf(s, "%s%s/%s%s", LICENCE, "CCONFI3", LICENCE, "CCONFI3");
                data = MC_read_file(Mport, Mslot, s, &size);

                if (data) {
                    if (size > 0) {
                        memcpy(&controler_conf, data, sizeof(controler_conf));
                        for (i = 0; i < 16; i++) {
                            btn_used[i] = 0;
                        }
                        btn_used[controler_conf.pointer] = 1;
                        btn_used[controler_conf.scroll] = 1;
                        btn_used[controler_conf.action] = 1;
                        btn_used[controler_conf.menu] = 1;

                        btn_used[controler_conf.cancel] = 1;
                        btn_used[controler_conf.delete] = 1;
                        btn_used[controler_conf.playsong] = 1;
                        btn_used[controler_conf.area_select] = 1;
                        btn_used[10] = 1;
                        btn_used[11] = 1;
                        btn_used[12] = 1;
                        btn_used[13] = 1;
                        default_configuration = 0;

                        db.disp[0].display.DX = controler_conf.dx;
                        db.disp[0].display.DY = controler_conf.dy;
                        db.disp[1].display.DX = controler_conf.dx;
                        db.disp[1].display.DY = controler_conf.dy;
                        config_loaded_message(Mport);
                    }
                    free(data);
                }
            }
        }
    }

    controler_conf.time_signature = 4;
    // skin 3 is the jester skin
    if (controler_conf.selected_skin == 3) {
        allow_jester_skin = 1;
    }
    SS_set_master_volume(controler_conf.master_volume);

    check_bomb_date();

    AlphaFreeVRAM(&langscreen);
    SS_delete_sample(1);
    SS_delete_sample(2);
    music3procstat = 0;
}
