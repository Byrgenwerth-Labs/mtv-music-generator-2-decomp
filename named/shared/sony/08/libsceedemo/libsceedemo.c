/* .mdebug names src/libsceedemo.c. The library directory is our guess. */
#include "libsceedemo.h"
#include "kpriv.h"
#include "eeio.h"

enum { DEMO_LANGUAGE = 1, DEMO_ASPECT, DEMO_PLAYMODE, DEMO_IDLE_TIMEOUT,
       DEMO_GAMEPLAY_TIMEOUT, DEMO_ARGC };

int argc_copy;
char **argv_copy;

/* Save the launch parameters and unpack the demo disc's five numbers. */
void sceeDemoStart(int argc, char **argv, u_short *language, u_short *aspect,
                   u_short *playmode, u_short *idle_timeout, u_short *gameplay_timeout)
{
    /* Convert a decimal argument to a 16-bit value. */
    void simpleatoi(char *text, u_short *value)
    {
        for (*value = 0; *text; text++)
            *value = *value * 10 + *text - '0';
    }

    argc_copy = argc;
    argv_copy = argv;
    if (argc >= DEMO_ARGC) {
        simpleatoi(argv[DEMO_LANGUAGE], language);
        simpleatoi(argv[DEMO_ASPECT], aspect);
        simpleatoi(argv[DEMO_PLAYMODE], playmode);
        simpleatoi(argv[DEMO_IDLE_TIMEOUT], idle_timeout);
        simpleatoi(argv[DEMO_GAMEPLAY_TIMEOUT], gameplay_timeout);
    }
}

/* Blank the GS with two SD port writes and return to the disc launcher. */
void sceeDemoEnd(void)
{
    DPUT_D(GS_BGCOLOR, 0);
    DPUT_D(GS_PMODE, 0);
    LoadExecPS2("cdrom0:\\SCEE_DD\\SCEE_DD.ELF;1", argc_copy, argv_copy);
}
