// Matching decompilation: ALIBI's CD-ROM drive scan (platform library, /O2 /Oa; orig 0x429120-0x4292BF). It looks for a
// CD-ROM drive whose root holds every file of a list and leaves the root in g_cd_root. ar.bin never calls the scan,
// only Cd_Root (twice, in GameMain), which therefore always gives an empty path. Not a copy-protection check. Visual
// C++ 6.0 SP4, compared with ar.bin by tools/matching/cmpfn.py.
#include <windows.h>
#include <string.h>

char g_cd_root[256];                // 0x5B4D18 the drive found ("D:\"), empty when none

int Cd_HasFiles(const char *root, int count, const char **files);

// orig 0x429120
char *Cd_Root()
{
    return g_cd_root;
}

// orig 0x429130: critical-error boxes off while the drives are tried; 1 when a CD-ROM drive has all the files.
// Original quirk kept: GetLogicalDriveStrings' result is not checked.
int Cd_FindDrive(int count, const char **files)
{
    char drives[256];
    GetLogicalDriveStrings(sizeof drives, drives);
    UINT old_mode = SetErrorMode(SEM_FAILCRITICALERRORS);
    for (char *root = drives; *root; root += strlen(root) + 1) {
        UINT type = GetDriveType(root);
        strcpy(g_cd_root, root);
        if (type == DRIVE_CDROM && Cd_HasFiles(root, count, files)) {
            SetErrorMode(old_mode);
            return 1;
        }
        g_cd_root[0] = 0;
    }
    g_cd_root[0] = 0;
    SetErrorMode(old_mode);
    return 0;
}

// orig 0x429210: 1 if every files[i] exists under root (root + name, no separator added). Original bug kept: no
// length check on the 512-byte path.
int Cd_HasFiles(const char *root, int count, const char **files)
{
    char path[512];
    for (int i = 0; i < count; i++) {
        strcpy(path, root);
        strcat(path, files[i]);
        if (GetFileAttributes(path) == 0xFFFFFFFF) return 0;
    }
    return 1;
}
