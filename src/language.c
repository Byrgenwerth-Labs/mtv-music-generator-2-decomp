// language.c -- the game's texts by number in the chosen language, and the screen where the player chooses it

#include "common.h"

int the_language = 0;
int word[450];
int wordcount;
int video_word[450];
int video_wordcount;
char *language;
char *video_language;
char unknown_word[20];
ALPHAINFO langscreen;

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

    for (i = 0; i < 450; i++) {
        word[i] = 0;
        video_word[i] = 0;
    }

    switch (thelanguage) {
    case 0:
        strcpy(languagefile, "language/english.txt");
        printf("### LANGUAGELOAD: LOADED ENGLISH\n");
        break;
    case 1:
        strcpy(languagefile, "language/french.txt");
        printf("### LANGUAGELOAD: LOADED FRENCH\n");
        break;
    case 2:
        strcpy(languagefile, "language/german.txt");
        printf("### LANGUAGELOAD: LOADED GERMAN\n");
        break;
    case 3:
        strcpy(languagefile, "language/italian.txt");
        printf("### LANGUAGELOAD: LOADED ITALIAN\n");
        break;
    case 4:
        strcpy(languagefile, "language/spanish.txt");
        printf("### LANGUAGELOAD: LOADED SPANISH\n");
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

            if (wordcount >= 450) {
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

            if (video_wordcount >= 450) {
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
init_language_select

Lets the player choose a language, with two sounds that are loaded only for this, and loads its texts. The covermount
demo has its language from its launcher and skips the choice.
================
*/
void init_language_select(void)
{
    int y;

    strcpy(unknown_word, "Unknown Word");

    if (COVERMOUNT_DEMO == 0) {
        AlphaLoad("common/language.alp", &langscreen, 1);
        SS_comms_load_vag("skins/mtv/sfx1.vag", 1, 0);
        SS_comms_load_vag("skins/mtv/sfx2.vag", 2, 0);

        music3procstat = 1;
        while (1) {
            SetAlphaBlend();    // RULE-EXCEPTION: R25, the original calls SetAlphaBlend without its argument
            FrameBegin();

            TransTexturedSprite(&langscreen, 0, 0, 10240, 3840, 128, 128, 128, 0, 0, 10240, 3840, 1);

            y = 115;

            FontColour(&mainfont, 128, 128, 128);
            FontRJustify(&mainfont, "Select language:", 385, y, 10, 1.0f, 0);
            y += 17;

            FontColour(&mainfont, 128, 128, 128);
            if (the_language == 0) {
                FontColour(&mainfont, 128, 128, 0);
            }
            FontRJustify(&mainfont, "English", 385, y, 10, 1.0f, 0);
            y += 12;

            FontColour(&mainfont, 128, 128, 128);
            if (the_language == 1) {
                FontColour(&mainfont, 128, 128, 0);
            }
            FontRJustify(&mainfont, "Français", 385, y, 10, 1.0f, 0);
            y += 12;

            FontColour(&mainfont, 128, 128, 128);
            if (the_language == 2) {
                FontColour(&mainfont, 128, 128, 0);
            }
            FontRJustify(&mainfont, "Deutsch", 385, y, 10, 1.0f, 0);
            y += 12;

            FontColour(&mainfont, 128, 128, 128);
            if (the_language == 3) {
                FontColour(&mainfont, 128, 128, 0);
            }
            FontRJustify(&mainfont, "Italiano", 385, y, 10, 1.0f, 0);
            y += 12;

            FontColour(&mainfont, 128, 128, 128);
            if (the_language == 4) {
                FontColour(&mainfont, 128, 128, 0);
            }
            FontRJustify(&mainfont, "Espanol", 385, y, 10, 1.0f, 0);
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
        SS_delete_sample(1);
        SS_delete_sample(2);

        AlphaFreeVRAM(&langscreen);

        music3procstat = 0;

        memset(&paddata, 0, sizeof(paddata));
    }

    LanguageLoad(the_language);
}
