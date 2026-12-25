// jmemcard.c -- memory card access: directories, whole files and the save directory with its icons. Every
// function waits for the card

#include "common.h"

// how far MC_write_file and MC_read_file have come with their file. The caller sets them to 0 before each file
char MC_opened = 0;
char MC_written = 0;
char MC_read = 0;

/*
================
MC_get_directory

Reads up to 99 entries of the current directory into directory. Returns their number, or a negative number
after an error.
================
*/
int MC_get_directory(int port, int slot, sceMcTblGetDir *directory)
{
    int ret = 0;

    ret = sceMcGetDir(port, slot, "*", 0, 99, directory);
    if (!sceMcSync(0, NULL, &ret)) {
        return -1;
    }

    return ret;
}

/*
================
MC_change_Directory

Makes name the current directory of the card. Returns 1, or 0 if the card didn't answer. That there is no such
directory isn't noticed.
================
*/
int MC_change_Directory(int port, int slot, char *name)
{
    int ret;

    sceMcChdir(port, slot, name, NULL);
    if (!sceMcSync(0, NULL, &ret)) {
        return 0;
    }
    return 1;
}

/*
================
MC_create_directory

Makes a save directory with its icon.sys and the icon files it names, read from the archive. An icon file may
be NULL. directory_name must have room for a file name after it; it is changed. Returns 1, or 0 if the card
didn't answer.
================
*/
int MC_create_directory(int port, int slot, char *directory_name, sceMcIconSys iconsys, char *iconfile1,
        char *iconfile2, char *iconfile3)
{
    unsigned char *iconName[3] = { iconfile1, iconfile2, iconfile3 };
    char *buffer;
    int i;
    int ret;
    int len;
    int fd;
    int filesize;

    ret = sceMcMkdir(port, slot, directory_name);
    if (!sceMcSync(0, NULL, &ret)) {
        return 0;
    }

    // BUG: here and at the icons, what sceMcOpen and sceMcWrite report in ret isn't looked at
    len = strlen(directory_name);
    strcpy(directory_name + len, "/icon.sys");

    // 0x203 is SCE_CREAT | SCE_RDWR
    ret = sceMcOpen(port, slot, directory_name, 0x203);
    if (!sceMcSync(0, NULL, &ret)) {
        return 0;
    }
    fd = ret;
    ret = sceMcWrite(fd, &iconsys, sizeof(iconsys));
    sceMcSync(0, NULL, &ret);
    sceMcClose(fd);
    while (!sceMcSync(0, NULL, &ret)) {
    }

    for (i = 0; i < 3; i++) {
        if (!iconName[i]) {
            continue;
        }
        filesize = WadPositionFile(iconName[i]);
        buffer = malloc(filesize);
        WadReadFile(buffer, filesize);

        directory_name[len] = '/';
        switch (i) {
        case 0:
            strcpy(&directory_name[len] + 1, iconsys.FnameView);
            break;
        case 1:
            strcpy(&directory_name[len] + 1, iconsys.FnameCopy);
            break;
        case 2:
            strcpy(&directory_name[len] + 1, iconsys.FnameDel);
            break;
        }

        ret = sceMcOpen(port, slot, directory_name, 0x203);
        if (!sceMcSync(0, NULL, &ret)) {
            return 0;
        }

        fd = ret;
        ret = sceMcWrite(fd, buffer, filesize);

        sceMcSync(0, NULL, &ret);
        sceMcClose(fd);
        while (!sceMcSync(0, NULL, &ret)) {
        }
        free(buffer);
    }
    return 1;
}

/*
================
MC_write_file

Writes size bytes of data to a file on the card. MC_opened and MC_written have to be 0. Returns 1, or 0 if the
card didn't answer.
================
*/
int MC_write_file(int port, int slot, char *filename, char *data, int size)
{
    int ret;
    int fd;

    if (MC_opened == 0) {
        ret = fd = 0;

        // 0x203 is SCE_CREAT | SCE_RDWR
        ret = sceMcOpen(port, slot, filename, 0x203);
        if (sceMcSync(0, NULL, &ret)) {
            MC_opened = 1;
        } else {
            return 0;
        }
    }

    // BUG: an error of sceMcOpen in ret isn't noticed, here and in MC_read_file
    fd = ret;
    if (MC_written == 0) {
        ret = sceMcWrite(fd, data, size);
        if (sceMcSync(0, NULL, &ret)) {
            MC_written = 1;
        } else {
            return 0;
        }
    }

    sceMcClose(fd);
    if (!sceMcSync(0, NULL, &ret)) {
        return 0;
    }

    return 1;
}

/*
================
MC_read_file

Reads a whole file into new memory, which the caller frees. len gets its size rounded up to 1024. MC_opened
has to be 0. Returns NULL if the card didn't answer.
================
*/
char *MC_read_file(int port, int slot, char *fname, int *len)
{
    static int ret;
    static int fd;
    char *s;
    static sceMcTblGetDir info;

    if (MC_opened == 0) {
        ret = sceMcOpen(port, slot, fname, 1);
        if (!sceMcSync(0, NULL, &ret)) {
            return NULL;
        }
        MC_opened = 1;
    }
    fd = ret;

    ret = sceMcGetDir(port, slot, fname, 0, 1, &info);
    if (!sceMcSync(0, NULL, &ret)) {
        return NULL;
    }

    // BUG: an error from here on leaves the file open and s allocated
    *len = info.FileSizeByte;
    *len += 1023;
    *len &= ~0x3FF;

    s = memalign(64, *len);
    memset(s, 0, *len);
    MC_read = 0;

    if (MC_read == 0) {
        ret = sceMcRead(fd, s, *len);
        if (!sceMcSync(0, NULL, &ret)) {
            return NULL;
        }
        MC_read = 1;
    }
    sceMcClose(fd);
    if (!sceMcSync(0, NULL, &ret)) {
        return NULL;
    }

    return s;
}

/*
================
MC_delete_dir

Deletes a directory of the card and the files in it. Returns 1, or 0 on an error.
================
*/
int MC_delete_dir(int port, int slot, char *dirname)
{
    int ret;
    int len;
    int i;
    static sceMcTblGetDir delete_dir[99];
    unsigned char path[1024];
    char delete_file[1024];
    int length;
    int nr_files;

    length = 0;
    nr_files = 0;

    memset(path, 0, sizeof(path));
    memset(delete_dir, 0, sizeof(delete_dir));

    ret = MC_change_Directory(port, slot, dirname);
    if (ret == 0) {
        return 0;
    }
    ret = sceMcChdir(port, slot, ".", path);
    sceMcSync(0, NULL, &ret);
    if (ret) {
        return 0;
    }
    nr_files = MC_get_directory(port, slot, delete_dir);

    for (i = 0; i < nr_files; i++) {
        if (strcmp((char *) delete_dir[i].EntryName, ".")
                && strcmp((char *) delete_dir[i].EntryName, "..")) {
            memset(delete_file, 0, sizeof(delete_file));

            strncpy(delete_file, path, strlen(path));
            length = strlen(delete_file);
            delete_file[length] = '/';

            strncpy(&delete_file[length] + 1, (char *) delete_dir[i].EntryName,
                    strlen((char *) delete_dir[i].EntryName));

            ret = sceMcDelete(port, slot, delete_file);
            if (!sceMcSync(0, &len, &ret)) {
                i--;
                continue;
            }
        }
    }
    ret = MC_change_Directory(port, slot, "..");
    if (ret == 0) {
        return 0;
    }
    ret = sceMcDelete(port, slot, dirname);
    if (!sceMcSync(0, &len, &ret)) {
        return 0;
    }
    return 1;
}

/*
================
MC_Check_memory_Card

Returns 1 if the card is the one of the last look, 2 for a new card, 3 for one that is not formatted, and 0
without a card.
================
*/
int MC_Check_memory_Card(int port, int slot)
{
    int result = 0;
    int type = 0;
    int free_space = 0;
    int format = 0;

    sceMcGetInfo(port, slot, NULL, NULL, NULL);
    if (!sceMcSync(0, NULL, &result)) {
        return 0;
    }
    switch (result) {
    case 0:
        return 1;
    case -1:
        sceMcGetInfo(port, slot, &type, &free_space, &format);
        if (!sceMcSync(0, NULL, &result)) {
            return 0;
        }
        return 2;
    case -2:
        sceMcGetInfo(port, slot, &type, &free_space, &format);
        if (!sceMcSync(0, NULL, &result)) {
            return 0;
        }
        return 3;
    }
    return 0;

    return 0;    // never reached, but the original has the code
}
