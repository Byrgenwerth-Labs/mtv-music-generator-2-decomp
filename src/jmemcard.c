// jmemcard.c -- memory card access: directories, whole files and the save directory with its icons. Every function
// waits for the card

#include "common.h"

/*
================
MC_get_directory

Reads up to 99 entries of the current directory into directory. Returns their number, 0 on an error too
================
*/
int MC_get_directory(int port, int slot, sceMcTblGetDir *directory)
{
    int ret;

    ret = sceMcGetDir(port, slot, "*", 0, 99, directory);
    if (ret) {
        return 0;
    }
    while (!sceMcSync(0, NULL, &ret)) {
    }
    if (ret < 0) {
        return 0;
    }
    return ret;
}

/*
================
MC_change_Directory

Makes name the current directory of the card. Returns 1, or 0 on an error
================
*/
int MC_change_Directory(int port, int slot, char *name)
{
    int ret;

    ret = sceMcChdir(port, slot, name, NULL);
    if (ret) {
        return 0;
    }
    while (!sceMcSync(0, NULL, &ret)) {
    }
    if (ret < 0) {
        return 0;
    }
    return 1;
}

/*
================
MC_create_directory

Makes a save directory with its icon.sys and the icon files it names, read from the WAD. directory_name must
have room for a file name after it; it is changed. Returns 1, or 0 on an error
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
    if (ret) {
        return 0;
    }
    while (!sceMcSync(0, NULL, &ret)) {
    }
    if (ret < 0) {
        return 0;
    }

    // BUG: an error from here on leaves the file open and the icon's buffer allocated
    len = strlen(directory_name);
    strcpy(directory_name + len, "/icon.sys");

    // 0x203 is SCE_CREAT | SCE_RDWR
    ret = sceMcOpen(port, slot, directory_name, 0x203);
    if (ret) {
        return 0;
    }
    while (!sceMcSync(0, NULL, &ret)) {
    }
    if (ret < 0) {
        return 0;
    }
    fd = ret;

    ret = sceMcWrite(fd, &iconsys, sizeof(iconsys));
    if (ret) {
        return 0;
    }
    while (!sceMcSync(0, NULL, &ret)) {
    }
    if (ret < 0) {
        return 0;
    }
    ret = sceMcClose(fd);
    if (ret) {
        return 0;
    }
    while (!sceMcSync(0, NULL, &ret)) {
    }
    if (ret < 0) {
        return 0;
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
        if (ret) {
            return 0;
        }
        while (!sceMcSync(0, NULL, &ret)) {
        }
        if (ret < 0) {
            return 0;
        }
        fd = ret;

        ret = sceMcWrite(fd, buffer, filesize);
        if (ret) {
            return 0;
        }
        while (!sceMcSync(0, NULL, &ret)) {
        }
        if (ret < 0) {
            return 0;
        }
        ret = sceMcClose(fd);
        if (ret) {
            return 0;
        }
        while (!sceMcSync(0, NULL, &ret)) {
        }
        if (ret < 0) {
            return 0;
        }
        free(buffer);
    }

    return 1;
}

/*
================
MC_write_file

Writes size bytes of data to a file on the card. Returns 1, or 0 on an error
================
*/
int MC_write_file(int port, int slot, char *filename, char *data, int size)
{
    int ret;
    int fd;

    // 0x203 is SCE_CREAT | SCE_RDWR
    ret = sceMcOpen(port, slot, filename, 0x203);
    if (ret) {
        return 0;
    }
    while (!sceMcSync(0, NULL, &ret)) {
    }
    if (ret < 0) {
        return 0;
    }
    fd = ret;

    ret = sceMcWrite(fd, data, size);
    if (ret) {
        return 0;
    }
    while (!sceMcSync(0, NULL, &ret)) {
    }
    if (ret < 0) {
        return 0;
    }
    ret = sceMcClose(fd);
    if (ret) {
        return 0;
    }
    while (!sceMcSync(0, NULL, &ret)) {
    }
    if (ret < 0) {
        return 0;
    }
    return 1;
}

/*
================
MC_read_file

Reads a whole file into new memory, which the caller frees. len gets its size rounded up to 1024. Returns
NULL on an error
================
*/
char *MC_read_file(int port, int slot, char *fname, int *len)
{
    static int ret;
    static int fd;
    char *s;
    static sceMcTblGetDir info;

    *len = 0;

    // BUG: an error after the open leaves the file open, and a failed read also loses s

    ret = sceMcOpen(port, slot, fname, 1);
    if (ret) {
        return NULL;
    }
    while (!sceMcSync(0, NULL, &ret)) {
    }
    if (ret < 0) {
        return NULL;
    }
    fd = ret;

    ret = sceMcGetDir(port, slot, fname, 0, 1, &info);
    if (ret) {
        return NULL;
    }
    while (!sceMcSync(0, NULL, &ret)) {
    }
    if (ret < 0) {
        return NULL;
    }

    *len = info.FileSizeByte;
    *len += 1023;
    *len &= ~0x3FF;
    s = memalign(64, *len);
    memset(s, 0, *len);

    ret = sceMcRead(fd, s, *len);
    if (ret) {
        return NULL;
    }
    while (!sceMcSync(0, NULL, &ret)) {
    }
    if (ret < 0) {
        return NULL;
    }

    ret = sceMcClose(fd);
    if (ret) {
        return NULL;
    }
    while (!sceMcSync(0, NULL, &ret)) {
    }
    if (ret < 0) {
        return NULL;
    }
    return s;
}

/*
================
MC_delete_dir

Deletes a directory of the card and the files in it. Returns 1, or 0 on an error
================
*/
int MC_delete_dir(int port, int slot, char *dirname)
{
    int ret;
    int i;
    int nr_files;
    static sceMcTblGetDir delete_dir[99];
    char delete_file[1024];

    memset(delete_dir, 0, sizeof(delete_dir));

    if (!MC_change_Directory(port, slot, dirname)) {
        return 0;
    }

    nr_files = MC_get_directory(port, slot, delete_dir);

    for (i = 0; i < nr_files; i++) {
        if (!strcmp((char *) delete_dir[i].EntryName, ".")) {
            continue;
        }
        if (!strcmp((char *) delete_dir[i].EntryName, "..")) {
            continue;
        }
        memset(delete_file, 0, sizeof(delete_file));
        strcpy(delete_file, (char *) delete_dir[i].EntryName);

        ret = sceMcDelete(port, slot, delete_file);
        if (ret) {
            return 0;
        }
        while (!sceMcSync(0, NULL, &ret)) {
        }
        if (ret < 0) {
            return 0;
        }
    }

    if (!MC_change_Directory(port, slot, "..")) {
        return 0;
    }

    ret = sceMcDelete(port, slot, dirname);
    if (ret) {
        return 0;
    }
    while (!sceMcSync(0, NULL, &ret)) {
    }
    if (ret < 0) {
        return 0;
    }
    return 1;
}
