// shortcut.c -- the functions that the player puts on the L1, L2, R1 and R2 buttons

#include "common.h"

int shortcut_L1 = -1;
int shortcut_L2 = -1;
int shortcut_R1 = -1;
int shortcut_R2 = -1;

/*
================
set_shortcut

Puts a function on a button and takes it off the others. If the button has it already, it is taken off
================
*/
void set_shortcut(int shortcut_key, int shortcut_fnc)
{
    int already;

    already = 0;
    switch (shortcut_key) {
    case 0:
        if (shortcut_L1 == shortcut_fnc) {
            already = 1;
        }
        break;
    case 1:
        if (shortcut_L2 == shortcut_fnc) {
            already = 1;
        }
        break;
    case 2:
        if (shortcut_R1 == shortcut_fnc) {
            already = 1;
        }
        break;
    case 3:
        if (shortcut_R2 == shortcut_fnc) {
            already = 1;
        }
        break;
    default:
        return;
    }

    if (shortcut_L1 == shortcut_fnc) {
        shortcut_L1 = -1;
    }
    if (shortcut_L2 == shortcut_fnc) {
        shortcut_L2 = -1;
    }
    if (shortcut_R1 == shortcut_fnc) {
        shortcut_R1 = -1;
    }
    if (shortcut_R2 == shortcut_fnc) {
        shortcut_R2 = -1;
    }

    if (already == 0) {
        switch (shortcut_key) {
        case 0:
            shortcut_L1 = shortcut_fnc;
            break;
        case 1:
            shortcut_L2 = shortcut_fnc;
            break;
        case 2:
            shortcut_R1 = shortcut_fnc;
            break;
        case 3:
            shortcut_R2 = shortcut_fnc;
            break;
        }
    } else {
        switch (shortcut_key) {
        case 0:
            shortcut_L1 = -1;
            break;
        case 1:
            shortcut_L2 = -1;
            break;
        case 2:
            shortcut_R1 = -1;
            break;
        case 3:
            shortcut_R2 = -1;
            break;
        }
    }
    SoundFXPlay(15);
}

/*
================
get_shortcut

Returns the function of a button, or -1
================
*/
int get_shortcut(int shortcut_key)
{
    if (shortcut_key == 0) {
        return shortcut_L1;
    } else if (shortcut_key == 1) {
        return shortcut_L2;
    } else if (shortcut_key == 2) {
        return shortcut_R1;
    } else if (shortcut_key == 3) {
        return shortcut_R2;
    }
    return -1;
}

/*
================
get_shortcut_key

Returns the button of a function, or -1
================
*/
int get_shortcut_key(int shortcut_fnc)
{
    if (shortcut_L1 == shortcut_fnc) {
        return 0;
    }
    if (shortcut_L2 == shortcut_fnc) {
        return 1;
    }
    if (shortcut_R1 == shortcut_fnc) {
        return 2;
    }
    if (shortcut_R2 == shortcut_fnc) {
        return 3;
    }
    return -1;
}

/*
================
play_shortcut

Runs the function of a button
================
*/
void play_shortcut(int shortcut_key)
{
    int the_func;

    the_func = -1;
    if (shortcut_key == 0) {
        the_func = shortcut_L1;
    } else if (shortcut_key == 1) {
        the_func = shortcut_L2;
    } else if (shortcut_key == 2) {
        the_func = shortcut_R1;
    } else if (shortcut_key == 3) {
        the_func = shortcut_R2;
    }

    if (the_func != -1) {
        diamond_function(the_func);
    }
}
