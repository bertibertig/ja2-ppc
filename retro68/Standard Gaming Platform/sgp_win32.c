#include "sgp_win32.h"

#include <ctype.h>
#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#if defined(macintosh)
#include <Files.h>
#include <Memory.h>
#include <Script.h>
#include <Timer.h>
void DebugLog(const char *format, ...);
#else
#include <dirent.h>
#include <sys/stat.h>
#include <sys/types.h>
#include <time.h>
#include <unistd.h>
#endif

#define SGP_MAX_COMPONENTS 32
#define SGP_COMPONENT_LENGTH 64
#define SGP_HOST_PATH 512
/* Files are read through their own buffer instead of stdio's (Retro68's
   stdio refills 1 KB per File Manager call; a fixed 64 KB stdio buffer
   instead refilled 64 KB after every seek, ~90 MB of reads for the item
   texts at startup). A read right after an open or seek fetches
   SGP_READ_SMALL bytes; reads that continue where the buffer ended fetch
   SGP_READ_LARGE (SLF directories, music streams, movies); requests of
   that size or more go straight to the caller. */
#define SGP_READ_SMALL (4 * 1024)
#define SGP_READ_LARGE (64 * 1024)

typedef struct {
    FILE *file;
    unsigned char *buffer;  /* SGP_READ_LARGE bytes, allocated on first read */
    long bufferStart;       /* file offset of buffer[0] */
    size_t bufferLength;    /* valid bytes in buffer */
    long position;          /* the Win32 file pointer */
    int parkable;           /* read-only: CloseHandle parks it (below) */
    char path[SGP_HOST_PATH];
} SGPFile;

typedef struct {
    char components[SGP_MAX_COMPONENTS][SGP_COMPONENT_LENGTH];
    int count;
} SGPPath;

static SGPPath gCurrentDirectory;
static DWORD gLastError;

/* sgp_sdl.c (tools/host/sgp_host.c on the host): lets other processes run
   during long loads. */
void SGPPlatformLoadYield(void);
static void FileCacheInvalidate(void);

/* ------------------------------------------------------------------------
   Memory touched at interrupt time (sgp_win32.h) */

#if defined(macintosh)
#include <Gestalt.h>

extern char _text[], _etext[], _data[], _end[];

static int gHoldMemory = -1; /* -1: not checked yet */

static int HoldNeeded(void)
{
    if (gHoldMemory < 0) {
        long vm = 0;

        gHoldMemory = Gestalt(gestaltVMAttr, &vm) == noErr && (vm & (1L << gestaltVMPresent)) != 0;
    }
    return gHoldMemory;
}

void SGPHoldApplication(void)
{
    static int done;
    OSErr code, data;

    if (done || !HoldNeeded())
        return;
    done = 1;
    code = HoldMemory(_text, (unsigned long)(_etext - _text));
    data = HoldMemory(_data, (unsigned long)(_end - _data));
    DebugLog("SGP: virtual memory on; code %lu KB (%d) and data %lu KB (%d) held",
             (unsigned long)(_etext - _text) / 1024, (int)code,
             (unsigned long)(_end - _data) / 1024, (int)data);
}
#else
void SGPHoldApplication(void)
{
}
#endif

/* A 16-byte header keeps the block's size (and the alignment). */
#define SGP_HELD_HEADER 16

void *SGPHeldMalloc(size_t size)
{
    unsigned char *block = (unsigned char *)malloc(size + SGP_HELD_HEADER);

    if (block == NULL)
        return NULL;
    *(size_t *)block = size;
#if defined(macintosh)
    if (HoldNeeded())
        HoldMemory(block, (unsigned long)(size + SGP_HELD_HEADER));
#endif
    return block + SGP_HELD_HEADER;
}

void SGPHeldFree(void *pointer)
{
    unsigned char *block;

    if (pointer == NULL)
        return;
    block = (unsigned char *)pointer - SGP_HELD_HEADER;
#if defined(macintosh)
    if (HoldNeeded())
        UnholdMemory(block, (unsigned long)(*(size_t *)block + SGP_HELD_HEADER));
#endif
    free(block);
}

/* ------------------------------------------------------------------------
   MSVC runtime rand() (see sgp_platform.h) */

static unsigned long gRandSeed = 1;

int SGPRand(void)
{
    gRandSeed = gRandSeed * 214013UL + 2531011UL;
    return (int)((gRandSeed >> 16) & 0x7fff);
}

void SGPSrand(unsigned int seed)
{
    gRandSeed = seed;
}

/* ------------------------------------------------------------------------
   MSVC runtime qsort() (see sgp_platform.h): quicksort with the middle
   element as pivot, an explicit stack, and a selection sort for
   partitions of up to 8 elements, as in the Visual C++ 6 runtime. */

#define SGP_QSORT_CUTOFF 8
#define SGP_QSORT_STACK 30

static void QsortSwap(char *a, char *b, size_t width)
{
    char tmp;

    if (a != b) {
        while (width--) {
            tmp = *a;
            *a++ = *b;
            *b++ = tmp;
        }
    }
}

static void QsortShort(char *lo, char *hi, size_t width,
                       int (*compare)(const void *, const void *))
{
    char *p, *max;

    while (hi > lo) {
        max = lo;
        for (p = lo + width; p <= hi; p += width) {
            if (compare(p, max) > 0)
                max = p;
        }
        QsortSwap(max, hi, width);
        hi -= width;
    }
}

void SGPQsort(void *base, size_t count, size_t width,
              int (*compare)(const void *, const void *))
{
    char *lo, *hi, *mid, *loguy, *higuy;
    char *lostk[SGP_QSORT_STACK], *histk[SGP_QSORT_STACK];
    size_t size;
    int stkptr;

    if (count < 2 || width == 0)
        return;

    stkptr = 0;
    lo = (char *)base;
    hi = (char *)base + width * (count - 1);

recurse:
    size = (size_t)(hi - lo) / width + 1;
    if (size <= SGP_QSORT_CUTOFF) {
        QsortShort(lo, hi, width, compare);
    } else {
        mid = lo + (size / 2) * width;
        QsortSwap(mid, lo, width);

        loguy = lo;
        higuy = hi + width;
        for (;;) {
            do {
                loguy += width;
            } while (loguy <= hi && compare(loguy, lo) <= 0);
            do {
                higuy -= width;
            } while (higuy > lo && compare(higuy, lo) >= 0);
            if (higuy < loguy)
                break;
            QsortSwap(loguy, higuy, width);
        }
        QsortSwap(lo, higuy, width);

        /* Recurse into the smaller partition first, stack the larger. */
        if (higuy - 1 - lo >= hi - loguy) {
            if (lo + width < higuy) {
                lostk[stkptr] = lo;
                histk[stkptr] = higuy - width;
                ++stkptr;
            }
            if (loguy < hi) {
                lo = loguy;
                goto recurse;
            }
        } else {
            if (loguy < hi) {
                lostk[stkptr] = loguy;
                histk[stkptr] = hi;
                ++stkptr;
            }
            if (lo + width < higuy) {
                hi = higuy - width;
                goto recurse;
            }
        }
    }

    --stkptr;
    if (stkptr >= 0) {
        lo = lostk[stkptr];
        hi = histk[stkptr];
        goto recurse;
    }
}

/* ------------------------------------------------------------------------
   Strings */

int _stricmp(const char *left, const char *right)
{
    while (*left && tolower((unsigned char)*left) == tolower((unsigned char)*right)) {
        ++left;
        ++right;
    }
    return tolower((unsigned char)*left) - tolower((unsigned char)*right);
}

int _strnicmp(const char *left, const char *right, size_t count)
{
    while (count > 0 && *left &&
           tolower((unsigned char)*left) == tolower((unsigned char)*right)) {
        ++left;
        ++right;
        --count;
    }
    return count == 0 ? 0 : tolower((unsigned char)*left) - tolower((unsigned char)*right);
}

char *_strupr(char *text)
{
    char *cursor;

    for (cursor = text; *cursor; ++cursor) {
        *cursor = (char)toupper((unsigned char)*cursor);
    }
    return text;
}

char *_strlwr(char *text)
{
    char *cursor;

    for (cursor = text; *cursor; ++cursor) {
        *cursor = (char)tolower((unsigned char)*cursor);
    }
    return text;
}

void _splitpath(const char *path, char *drive, char *directory, char *name, char *extension)
{
    const char *start = path;
    const char *slash = NULL;
    const char *dot = NULL;
    const char *cursor;

    if (path[0] && path[1] == ':') {
        if (drive) {
            drive[0] = path[0];
            drive[1] = ':';
            drive[2] = 0;
        }
        start += 2;
    } else if (drive) {
        drive[0] = 0;
    }
    for (cursor = start; *cursor; ++cursor) {
        if (*cursor == '\\' || *cursor == '/') {
            slash = cursor;
            dot = NULL;
        } else if (*cursor == '.') {
            dot = cursor;
        }
    }
    if (directory) {
        size_t length = slash ? (size_t)(slash - start + 1) : 0;

        memcpy(directory, start, length);
        directory[length] = 0;
    }
    start = slash ? slash + 1 : start;
    if (!dot) {
        dot = cursor;
    }
    if (name) {
        memcpy(name, start, (size_t)(dot - start));
        name[dot - start] = 0;
    }
    if (extension) {
        strcpy(extension, dot);
    }
}

/* ------------------------------------------------------------------------
   Paths: Windows path -> component list below the virtual root */

static int ParsePath(LPCSTR windowsPath, SGPPath *path)
{
    const char *cursor = windowsPath;

    if (cursor[0] && cursor[1] == ':') {
        /* Drive letters name the virtual root. */
        cursor += 2;
        path->count = 0;
    } else if (*cursor == '\\' || *cursor == '/') {
        path->count = 0;
    } else {
        *path = gCurrentDirectory;
    }
    while (*cursor) {
        char component[SGP_COMPONENT_LENGTH];
        size_t length = 0;

        while (*cursor == '\\' || *cursor == '/') {
            ++cursor;
        }
        while (*cursor && *cursor != '\\' && *cursor != '/') {
            if (length + 1 >= sizeof(component)) {
                return 0;
            }
            component[length++] = *cursor++;
        }
        component[length] = 0;
        if (length == 0 || strcmp(component, ".") == 0) {
            continue;
        }
        if (strcmp(component, "..") == 0) {
            if (path->count > 0) {
                --path->count;
            }
            continue;
        }
        if (path->count >= SGP_MAX_COMPONENTS) {
            return 0;
        }
        strcpy(path->components[path->count++], component);
    }
    return 1;
}

static void FormatWindowsPath(const SGPPath *path, char *output, size_t outputSize)
{
    int index;

    output[0] = 0;
    for (index = 0; index < path->count; ++index) {
        if (strlen(output) + strlen(path->components[index]) + 2 >= outputSize) {
            break;
        }
        strcat(output, "\\");
        strcat(output, path->components[index]);
    }
    if (output[0] == 0 && outputSize > 1) {
        strcpy(output, "\\");
    }
}

#if defined(macintosh)

static int HostPath(const SGPPath *path, char *output, size_t outputSize)
{
    int index;
    size_t length = 1;

    output[0] = ':';
    output[1] = 0;
    for (index = 0; index < path->count; ++index) {
        size_t part = strlen(path->components[index]);

        if (length + part + 2 >= outputSize || part > 31) {
            return 0;
        }
        if (index > 0) {
            output[length++] = ':';
        }
        memcpy(output + length, path->components[index], part);
        length += part;
        output[length] = 0;
    }
    return 1;
}

#else

static int HostPath(const SGPPath *path, char *output, size_t outputSize)
{
    const char *root = getenv("SGP_ROOT");
    int index;

    snprintf(output, outputSize, "%s", root && *root ? root : ".");
    for (index = 0; index < path->count; ++index) {
        char candidate[SGP_HOST_PATH];
        DIR *directory;
        struct dirent *entry;

        snprintf(candidate, sizeof(candidate), "%s/%s", output, path->components[index]);
        if (access(candidate, F_OK) != 0 && (directory = opendir(output)) != NULL) {
            /* Host file systems are case-sensitive; match like HFS. */
            while ((entry = readdir(directory)) != NULL) {
                if (_stricmp(entry->d_name, path->components[index]) == 0) {
                    snprintf(candidate, sizeof(candidate), "%s/%s", output, entry->d_name);
                    break;
                }
            }
            closedir(directory);
        }
        if (strlen(candidate) + 1 >= outputSize) {
            return 0;
        }
        strcpy(output, candidate);
    }
    return 1;
}

#endif

int SGPTranslatePath(LPCSTR windowsPath, char *output, size_t outputSize)
{
    SGPPath path;

    return ParsePath(windowsPath, &path) && HostPath(&path, output, outputSize);
}

/* Opens a file for reading (from RA2 PPC win32_file.c). Retro68's open()
   asks the File Manager for read/write permission whatever the mode says,
   and the File Manager grants that to one path of a file only: a second
   open of a file that is already open (an SLF library the game holds, an
   existence probe on it) fails with opWrErr. fsRdPerm may be shared by any
   number of paths; the stdio stream sits on its refNum (fd = refNum + 10,
   Retro68's libretro/syscalls.c). */
static FILE *OpenRead(const char *hostPath)
{
#if defined(macintosh)
    Str255 name;
    short refNum;
    size_t length = strlen(hostPath);
    FILE *file;

    if (length > 255)
        return NULL;
    name[0] = (unsigned char)length;
    memcpy(name + 1, hostPath, length);
    if (HOpenDF(0, 0, name, fsRdPerm, &refNum) != noErr &&
        HOpen(0, 0, name, fsRdPerm, &refNum) != noErr)
        return NULL;
    file = fdopen(refNum + 10, "rb");
    if (file == NULL)
        FSClose(refNum);
    return file;
#else
    return fopen(hostPath, "rb");
#endif
}

static FILE *ProbeRead(const char *hostPath, int parked);

static int IsReadMode(const char *mode)
{
    return mode[0] == 'r' && strchr(mode, '+') == NULL;
}

FILE *SGPFOpen(const char *windowsPath, const char *mode)
{
    char hostPath[SGP_HOST_PATH];

    if (!SGPTranslatePath(windowsPath, hostPath, sizeof(hostPath))) {
        return NULL;
    }
    SGPPlatformLoadYield();
    if (IsReadMode(mode))
        return ProbeRead(hostPath, 0);
    FileCacheInvalidate();
    return fopen(hostPath, mode);
}

/* ------------------------------------------------------------------------
   File probe cache (from RA2 PPC win32_file.c, docs/plan.md m3.4)

   The SGP probes for files a lot (FileExistsNoDB, CreateFile's existence
   check, the same name first as a loose file, then in the libraries):
   ~4,100 opens before the main menu (findings.md "Loading times"), each a
   catalog lookup on Mac OS 9 (RA2 measured ~0.4 ms for a missing name and
   ~1.8 ms for a present one on the PowerBook). Three caches keep the
   results the same and skip the File Manager:
   - on the Mac, listings of the folders probed (ListedMissing): a name not
     in its folder is missing without a lookup;
   - the host paths found missing for reading;
   - the last SGP_PARKED read-only files CloseHandle closed: still open,
     taken again by the next read-only CreateFile of the same path.
   Every write, create, delete, move, copy or attribute change through this
   layer empties all three. */
#define SGP_MISS_SLOTS 4096 /* power of two; filled to 3/4 at most */
#define SGP_PARKED 8

static char *gMissing[SGP_MISS_SLOTS];
static int gMissingCount;

typedef struct {
    FILE *file;
    char path[SGP_HOST_PATH];
} SGPParked;

static SGPParked gParked[SGP_PARKED];
static int gParkedCount;

static unsigned long HashPath(const char *path)
{
    unsigned long hash = 0x811C9DC5UL;

    for (; *path; ++path)
        hash = ((hash ^ (unsigned char)tolower((unsigned char)*path)) * 0x01000193UL) & 0xFFFFFFFFUL;
    return hash;
}

static int IsMissing(const char *path)
{
    unsigned long slot = HashPath(path) & (SGP_MISS_SLOTS - 1);

    while (gMissing[slot] != NULL) {
        if (strcmp(gMissing[slot], path) == 0)
            return 1;
        slot = (slot + 1) & (SGP_MISS_SLOTS - 1);
    }
    return 0;
}

static void ClearMissing(void)
{
    int slot;

    if (gMissingCount == 0)
        return;
    for (slot = 0; slot < SGP_MISS_SLOTS; ++slot) {
        free(gMissing[slot]);
        gMissing[slot] = NULL;
    }
    gMissingCount = 0;
}

static void AddMissing(const char *path)
{
    unsigned long slot;
    size_t length = strlen(path);

    if (gMissingCount >= SGP_MISS_SLOTS * 3 / 4)
        ClearMissing();
    slot = HashPath(path) & (SGP_MISS_SLOTS - 1);
    while (gMissing[slot] != NULL) {
        if (strcmp(gMissing[slot], path) == 0)
            return;
        slot = (slot + 1) & (SGP_MISS_SLOTS - 1);
    }
    gMissing[slot] = (char *)malloc(length + 1);
    if (gMissing[slot] != NULL) {
        memcpy(gMissing[slot], path, length + 1);
        ++gMissingCount;
    }
}

static FILE *TakeParked(const char *path)
{
    int index;

    for (index = 0; index < gParkedCount; ++index) {
        if (strcmp(gParked[index].path, path) == 0) {
            FILE *file = gParked[index].file;

            memmove(&gParked[index], &gParked[index + 1],
                    (size_t)(gParkedCount - index - 1) * sizeof(gParked[0]));
            --gParkedCount;
            clearerr(file);
            return file;
        }
    }
    return NULL;
}

static void Park(FILE *file, const char *path)
{
    if (gParkedCount == SGP_PARKED) {
        fclose(gParked[SGP_PARKED - 1].file);
        --gParkedCount;
    }
    memmove(&gParked[1], &gParked[0], (size_t)gParkedCount * sizeof(gParked[0]));
    gParked[0].file = file;
    strcpy(gParked[0].path, path);
    ++gParkedCount;
}

#if defined(macintosh)
static int ListedMissing(const char *hostPath);
static void ClearListings(void);
#endif

static void FileCacheInvalidate(void)
{
#if defined(macintosh)
    ClearListings();
#endif
    ClearMissing();
    while (gParkedCount > 0)
        fclose(gParked[--gParkedCount].file);
}

/* OpenRead through the caches; `parked` allows taking a parked file
   (unbuffered: only for CreateFile's handles, not for stdio callers). */
static FILE *ProbeRead(const char *hostPath, int parked)
{
    FILE *file;

    if (IsMissing(hostPath))
        return NULL;
#if defined(macintosh)
    if (ListedMissing(hostPath))
        return NULL;
#endif
    if (parked && (file = TakeParked(hostPath)) != NULL)
        return file;
    file = OpenRead(hostPath);
    if (file == NULL)
        AddMissing(hostPath);
    return file;
}

/* ------------------------------------------------------------------------
   Files */

static int Exists(const char *hostPath)
{
    FILE *file = OpenRead(hostPath);

    if (file != NULL) {
        fclose(file);
        return 1;
    }
    return 0;
}

HANDLE CreateFile(LPCSTR name, DWORD access, DWORD share, void *security,
                  DWORD creation, DWORD flags, HANDLE templateFile)
{
    char hostPath[SGP_HOST_PATH];
    const char *mode;
    SGPFile *handle;
    FILE *file;
    int exists;

    (void)share;
    (void)security;
    (void)flags;
    (void)templateFile;
    SGPPlatformLoadYield();
    if (!SGPTranslatePath(name, hostPath, sizeof(hostPath))) {
        gLastError = ERROR_PATH_NOT_FOUND;
        return INVALID_HANDLE_VALUE;
    }
    if (!(access & GENERIC_WRITE) && creation == OPEN_EXISTING) {
        /* Read-only: one (cached) open is the existence test as well. */
        file = ProbeRead(hostPath, 1);
        if (file == NULL) {
            gLastError = ERROR_FILE_NOT_FOUND;
            return INVALID_HANDLE_VALUE;
        }
        setvbuf(file, NULL, _IONBF, 0);
        handle = (SGPFile *)calloc(1, sizeof(*handle));
        if (handle == NULL) {
            fclose(file);
            return INVALID_HANDLE_VALUE;
        }
        handle->file = file;
        handle->parkable = 1;
        strcpy(handle->path, hostPath);
        gLastError = ERROR_SUCCESS;
        return (HANDLE)handle;
    }
    FileCacheInvalidate();
    exists = Exists(hostPath);
    switch (creation) {
    case CREATE_NEW:
        if (exists) {
            gLastError = ERROR_FILE_EXISTS;
            return INVALID_HANDLE_VALUE;
        }
        mode = "w+b";
        break;
    case CREATE_ALWAYS:
        mode = "w+b";
        break;
    case OPEN_ALWAYS:
        mode = exists ? ((access & GENERIC_WRITE) ? "r+b" : "rb") : "w+b";
        break;
    case TRUNCATE_EXISTING:
        if (!exists) {
            gLastError = ERROR_FILE_NOT_FOUND;
            return INVALID_HANDLE_VALUE;
        }
        mode = "w+b";
        break;
    case OPEN_EXISTING:
    default:
        if (!exists) {
            gLastError = ERROR_FILE_NOT_FOUND;
            return INVALID_HANDLE_VALUE;
        }
        mode = (access & GENERIC_WRITE) ? "r+b" : "rb";
        break;
    }
    file = IsReadMode(mode) ? OpenRead(hostPath) : fopen(hostPath, mode);
    if (file == NULL) {
        gLastError = ERROR_ACCESS_DENIED;
        return INVALID_HANDLE_VALUE;
    }
    setvbuf(file, NULL, _IONBF, 0);
    handle = (SGPFile *)calloc(1, sizeof(*handle));
    if (handle == NULL) {
        fclose(file);
        return INVALID_HANDLE_VALUE;
    }
    handle->file = file;
    gLastError = ERROR_SUCCESS;
    return (HANDLE)handle;
}

static SGPFile *FileFromHandle(HANDLE handle)
{
    if (handle == NULL || handle == INVALID_HANDLE_VALUE) {
        gLastError = ERROR_INVALID_HANDLE;
        return NULL;
    }
    return (SGPFile *)handle;
}

/* Reads count bytes at the file pointer through the file's buffer. */
static size_t BufferedRead(SGPFile *file, unsigned char *destination, size_t count)
{
    size_t done = 0;

    while (done < count) {
        size_t wanted = count - done;
        size_t fill;
        size_t got;

        if (file->bufferLength > 0 && file->position >= file->bufferStart &&
            file->position < file->bufferStart + (long)file->bufferLength) {
            size_t offset = (size_t)(file->position - file->bufferStart);
            size_t available = file->bufferLength - offset;
            size_t part = wanted < available ? wanted : available;

            memcpy(destination + done, file->buffer + offset, part);
            done += part;
            file->position += (long)part;
            continue;
        }
        if (fseek(file->file, file->position, SEEK_SET) != 0) {
            break;
        }
        if (wanted >= SGP_READ_LARGE) {
            got = fread(destination + done, 1, wanted, file->file);
            done += got;
            file->position += (long)got;
            break;
        }
        if (file->buffer == NULL && (file->buffer = (unsigned char *)malloc(SGP_READ_LARGE)) == NULL) {
            got = fread(destination + done, 1, wanted, file->file);
            done += got;
            file->position += (long)got;
            break;
        }
        /* Sequential: this read starts where the buffer ended. */
        fill = file->bufferLength > 0 && file->position == file->bufferStart + (long)file->bufferLength
                   ? SGP_READ_LARGE : SGP_READ_SMALL;
        if (fill < wanted) {
            fill = wanted;
        }
        got = fread(file->buffer, 1, fill, file->file);
        file->bufferStart = file->position;
        file->bufferLength = got;
        if (got == 0) {
            break;
        }
    }
    return done;
}

BOOL ReadFile(HANDLE handle, void *buffer, DWORD count, LPDWORD bytesRead, void *overlapped)
{
    SGPFile *file = FileFromHandle(handle);
    size_t done;

    (void)overlapped;
    if (file == NULL) {
        return FALSE;
    }
    SGPPlatformLoadYield();
    done = BufferedRead(file, (unsigned char *)buffer, count);
    if (bytesRead) {
        *bytesRead = (DWORD)done;
    }
    /* Like Win32, reading at end of file succeeds with fewer bytes. */
    return done == count || !ferror(file->file);
}

BOOL WriteFile(HANDLE handle, const void *buffer, DWORD count, LPDWORD bytesWritten,
               void *overlapped)
{
    SGPFile *file = FileFromHandle(handle);
    size_t done;

    (void)overlapped;
    if (file == NULL) {
        return FALSE;
    }
    file->bufferLength = 0;
    if (fseek(file->file, file->position, SEEK_SET) != 0) {
        return FALSE;
    }
    done = fwrite(buffer, 1, count, file->file);
    file->position += (long)done;
    if (bytesWritten) {
        *bytesWritten = (DWORD)done;
    }
    return done == count;
}

static long FileLength(SGPFile *file)
{
    if (fseek(file->file, 0, SEEK_END) != 0) {
        return -1;
    }
    return ftell(file->file);
}

DWORD SetFilePointer(HANDLE handle, LONG distance, PLONG distanceHigh, DWORD method)
{
    SGPFile *file = FileFromHandle(handle);
    long position;

    if (distanceHigh) {
        *distanceHigh = 0;
    }
    if (file == NULL) {
        return INVALID_FILE_SIZE;
    }
    if (method == FILE_CURRENT) {
        position = file->position + distance;
    } else if (method == FILE_END) {
        long length = FileLength(file);

        if (length < 0) {
            return INVALID_FILE_SIZE;
        }
        position = length + distance;
    } else {
        position = distance;
    }
    if (position < 0) {
        return INVALID_FILE_SIZE;
    }
    file->position = position;
    return (DWORD)position;
}

DWORD GetFileSize(HANDLE handle, LPDWORD sizeHigh)
{
    SGPFile *file = FileFromHandle(handle);
    long size;

    if (sizeHigh) {
        *sizeHigh = 0;
    }
    if (file == NULL || (size = FileLength(file)) < 0) {
        return INVALID_FILE_SIZE;
    }
    return (DWORD)size;
}

BOOL CloseHandle(HANDLE handle)
{
    SGPFile *file = FileFromHandle(handle);

    if (file == NULL) {
        return FALSE;
    }
    if (file->parkable)
        Park(file->file, file->path);
    else
        fclose(file->file);
    free(file->buffer);
    free(file);
    return TRUE;
}

BOOL CopyFile(LPCSTR source, LPCSTR destination, BOOL failIfExists)
{
    char from[SGP_HOST_PATH];
    char to[SGP_HOST_PATH];
    char buffer[4096];
    FILE *input;
    FILE *output;
    size_t count;
    BOOL ok = TRUE;

    FileCacheInvalidate();
    if (!SGPTranslatePath(source, from, sizeof(from)) ||
        !SGPTranslatePath(destination, to, sizeof(to))) {
        return FALSE;
    }
    if (failIfExists && Exists(to)) {
        gLastError = ERROR_FILE_EXISTS;
        return FALSE;
    }
    input = OpenRead(from);
    if (input == NULL) {
        gLastError = ERROR_FILE_NOT_FOUND;
        return FALSE;
    }
    output = fopen(to, "wb");
    if (output == NULL) {
        fclose(input);
        gLastError = ERROR_ACCESS_DENIED;
        return FALSE;
    }
    while ((count = fread(buffer, 1, sizeof(buffer), input)) > 0) {
        if (fwrite(buffer, 1, count, output) != count) {
            ok = FALSE;
            break;
        }
    }
    fclose(input);
    fclose(output);
    return ok;
}

/* ------------------------------------------------------------------------
   Time */

/* FILETIME counts 100 ns units since 1601-01-01. */
static void SecondsToFileTime(unsigned long long secondsSince1601, FILETIME *time)
{
    unsigned long long ticks = secondsSince1601 * 10000000ULL;

    time->dwLowDateTime = (DWORD)(ticks & 0xffffffffUL);
    time->dwHighDateTime = (DWORD)(ticks >> 32);
}

BOOL FileTimeToLocalFileTime(const FILETIME *fileTime, FILETIME *localTime)
{
    /* Mac OS file dates are already local time. */
    *localTime = *fileTime;
    return TRUE;
}

LONG CompareFileTime(const FILETIME *first, const FILETIME *second)
{
    if (first->dwHighDateTime != second->dwHighDateTime) {
        return first->dwHighDateTime < second->dwHighDateTime ? -1 : 1;
    }
    if (first->dwLowDateTime != second->dwLowDateTime) {
        return first->dwLowDateTime < second->dwLowDateTime ? -1 : 1;
    }
    return 0;
}

/* ------------------------------------------------------------------------
   Directories, attributes, find: File Manager on the Mac, POSIX on hosts */

typedef struct {
    char directory[SGP_HOST_PATH];
    char pattern[SGP_COMPONENT_LENGTH];
#if defined(macintosh)
    short vRefNum;
    long dirID;
    short index;
#else
    DIR *dir;
#endif
} SGPFind;

static int WildcardMatch(const char *pattern, const char *name)
{
    if (*pattern == 0) {
        return *name == 0;
    }
    if (*pattern == '*') {
        /* "*.*" matches names without a dot too, as on Windows. */
        if (strcmp(pattern, "*.*") == 0) {
            return 1;
        }
        do {
            if (WildcardMatch(pattern + 1, name)) {
                return 1;
            }
        } while (*name++);
        return 0;
    }
    if (*name == 0) {
        return 0;
    }
    if (*pattern == '?' || tolower((unsigned char)*pattern) == tolower((unsigned char)*name)) {
        return WildcardMatch(pattern + 1, name + 1);
    }
    return 0;
}

static int SplitPattern(LPCSTR pattern, SGPPath *directory, char *filePattern)
{
    if (!ParsePath(pattern, directory) || directory->count == 0) {
        return 0;
    }
    --directory->count;
    strcpy(filePattern, directory->components[directory->count]);
    return 1;
}

#if defined(macintosh)

static void ToPascal(const char *text, Str255 pascalName)
{
    size_t length = strlen(text);

    if (length > 255) {
        length = 255;
    }
    pascalName[0] = (unsigned char)length;
    memcpy(pascalName + 1, text, length);
}

static OSErr MakeSpec(const char *hostPath, FSSpec *spec)
{
    Str255 pascalName;

    ToPascal(hostPath, pascalName);
    return FSMakeFSSpec(0, 0, pascalName, spec);
}

static OSErr CatInfo(const FSSpec *spec, CInfoPBRec *info)
{
    Str255 name;

    memcpy(name, spec->name, (size_t)spec->name[0] + 1);
    memset(info, 0, sizeof(*info));
    info->hFileInfo.ioNamePtr = name;
    info->hFileInfo.ioVRefNum = spec->vRefNum;
    info->hFileInfo.ioDirID = spec->parID;
    return PBGetCatInfoSync(info);
}

/* The directory listings behind ProbeRead's missing-file answers (Mac
   only): the first probe in a folder reads its names (one indexed
   PBGetCatInfo each), and a name that is not among them is missing
   without a File Manager lookup. ASCII names compare case-insensitively
   like HFS; a name with other characters is always looked up. */
#define SGP_LISTINGS 8

typedef struct {
    char directory[SGP_HOST_PATH];
    char **names;   /* lower case, sorted */
    int count;
    int complete;   /* 0: reading failed, the listing answers nothing */
} SGPListing;

static SGPListing gListings[SGP_LISTINGS];
static int gListingCount;

static void ClearListings(void)
{
    while (gListingCount > 0) {
        SGPListing *listing = &gListings[--gListingCount];
        int index;

        for (index = 0; index < listing->count; ++index)
            free(listing->names[index]);
        free(listing->names);
        memset(listing, 0, sizeof(*listing));
    }
}

static int CompareListed(const void *first, const void *second)
{
    return strcmp(*(char *const *)first, *(char *const *)second);
}

static void LowerAscii(char *text)
{
    for (; *text; ++text)
        if (*text >= 'A' && *text <= 'Z')
            *text = (char)(*text + 0x20);
}

/* Reads a folder's names; a folder that does not exist lists none. */
static void ReadListing(SGPListing *listing)
{
    long dirID = 0;
    short vRefNum = 0;
    int room = 0;
    short index;

    if (strcmp(listing->directory, ":") != 0) {
        FSSpec spec;
        CInfoPBRec info;

        if (MakeSpec(listing->directory, &spec) != noErr || CatInfo(&spec, &info) != noErr ||
            (info.hFileInfo.ioFlAttrib & ioDirMask) == 0) {
            listing->complete = 1;
            return;
        }
        vRefNum = spec.vRefNum;
        dirID = info.dirInfo.ioDrDirID;
    }
    for (index = 1;; ++index) {
        CInfoPBRec info;
        Str255 name;
        char text[64];

        memset(&info, 0, sizeof(info));
        name[0] = 0;
        info.hFileInfo.ioNamePtr = name;
        info.hFileInfo.ioVRefNum = vRefNum;
        info.hFileInfo.ioDirID = dirID;
        info.hFileInfo.ioFDirIndex = index;
        if (PBGetCatInfoSync(&info) != noErr) {
            listing->complete = 1;
            break;
        }
        if (listing->count == room) {
            char **names;

            room = room ? room * 2 : 64;
            names = (char **)realloc(listing->names, (size_t)room * sizeof(char *));
            if (names == NULL)
                break;
            listing->names = names;
        }
        memcpy(text, name + 1, name[0]);
        text[name[0]] = 0;
        LowerAscii(text);
        listing->names[listing->count] = (char *)malloc(strlen(text) + 1);
        if (listing->names[listing->count] == NULL)
            break;
        strcpy(listing->names[listing->count++], text);
    }
    if (listing->count > 1)
        qsort(listing->names, (size_t)listing->count, sizeof(char *), CompareListed);
}

static int ListedMissing(const char *hostPath)
{
    const char *colon = strrchr(hostPath, ':');
    char leaf[64];
    const char *key = leaf;
    const unsigned char *byte;
    size_t directoryLength;
    SGPListing *listing = NULL;
    int index;

    if (colon == NULL || strlen(colon + 1) >= sizeof(leaf) || colon[1] == 0)
        return 0;
    for (byte = (const unsigned char *)colon + 1; *byte; ++byte)
        if (*byte >= 0x80)
            return 0;
    strcpy(leaf, colon + 1);
    LowerAscii(leaf);
    directoryLength = (size_t)(colon - hostPath) + 1;
    if (directoryLength >= SGP_HOST_PATH)
        return 0;
    for (index = 0; index < gListingCount; ++index) {
        if (strlen(gListings[index].directory) == (directoryLength == 1 ? 1 : directoryLength - 1) &&
            strncmp(gListings[index].directory, hostPath, directoryLength == 1 ? 1 : directoryLength - 1) == 0) {
            listing = &gListings[index];
            break;
        }
    }
    if (listing == NULL) {
        if (gListingCount == SGP_LISTINGS)
            ClearListings();
        listing = &gListings[gListingCount++];
        /* ":" for the application's folder, else ":a:b" without the last colon. */
        if (directoryLength == 1) {
            strcpy(listing->directory, ":");
        } else {
            memcpy(listing->directory, hostPath, directoryLength - 1);
            listing->directory[directoryLength - 1] = 0;
        }
        ReadListing(listing);
    }
    if (!listing->complete)
        return 0;
    return bsearch(&key, listing->names, (size_t)listing->count, sizeof(char *), CompareListed) == NULL;
}

static void FillFindData(const CInfoPBRec *info, const char *name, WIN32_FIND_DATA *data)
{
    Boolean isDirectory = (info->hFileInfo.ioFlAttrib & ioDirMask) != 0;
    unsigned long modified = isDirectory ? info->dirInfo.ioDrMdDat : info->hFileInfo.ioFlMdDat;

    memset(data, 0, sizeof(*data));
    data->dwFileAttributes = isDirectory ? FILE_ATTRIBUTE_DIRECTORY : FILE_ATTRIBUTE_NORMAL;
    if (!isDirectory && (info->hFileInfo.ioFlAttrib & 0x01)) {
        data->dwFileAttributes = FILE_ATTRIBUTE_READONLY;
    }
    data->nFileSizeLow = isDirectory ? 0 : (DWORD)info->hFileInfo.ioFlLgLen;
    /* Mac dates count seconds since 1904-01-01; 1601 -> 1904 is 9561628800 s. */
    SecondsToFileTime((unsigned long long)modified + 9561628800ULL, &data->ftLastWriteTime);
    data->ftCreationTime = data->ftLastWriteTime;
    data->ftLastAccessTime = data->ftLastWriteTime;
    strncpy(data->cFileName, name, sizeof(data->cFileName) - 1);
}

DWORD GetFileAttributes(LPCSTR name)
{
    char hostPath[SGP_HOST_PATH];
    FSSpec spec;
    CInfoPBRec info;
    WIN32_FIND_DATA data;

    if (!SGPTranslatePath(name, hostPath, sizeof(hostPath)) || MakeSpec(hostPath, &spec) != noErr ||
        CatInfo(&spec, &info) != noErr) {
        gLastError = ERROR_FILE_NOT_FOUND;
        return INVALID_FILE_SIZE;
    }
    FillFindData(&info, "", &data);
    return data.dwFileAttributes;
}

BOOL SetFileAttributes(LPCSTR name, DWORD attributes)
{
    char hostPath[SGP_HOST_PATH];
    FSSpec spec;

    FileCacheInvalidate();
    if (!SGPTranslatePath(name, hostPath, sizeof(hostPath)) || MakeSpec(hostPath, &spec) != noErr) {
        return FALSE;
    }
    if (attributes & FILE_ATTRIBUTE_READONLY) {
        return FSpSetFLock(&spec) == noErr;
    }
    FSpRstFLock(&spec);
    return TRUE;
}

BOOL GetFileTime(HANDLE handle, FILETIME *creation, FILETIME *access, FILETIME *write)
{
    /* stdio handles carry no catalog information; report the current
       time so comparisons stay well defined. Save games store their own
       time stamps, the original only uses this for editor tools. */
    unsigned long now;
    FILETIME time;

    if (FileFromHandle(handle) == NULL) {
        return FALSE;
    }
    GetDateTime(&now);
    SecondsToFileTime((unsigned long long)now + 9561628800ULL, &time);
    if (creation) *creation = time;
    if (access) *access = time;
    if (write) *write = time;
    return TRUE;
}

BOOL DeleteFile(LPCSTR name)
{
    char hostPath[SGP_HOST_PATH];
    FSSpec spec;

    FileCacheInvalidate();
    if (!SGPTranslatePath(name, hostPath, sizeof(hostPath)) || MakeSpec(hostPath, &spec) != noErr ||
        FSpDelete(&spec) != noErr) {
        gLastError = ERROR_FILE_NOT_FOUND;
        return FALSE;
    }
    return TRUE;
}

BOOL MoveFile(LPCSTR source, LPCSTR destination)
{
    char from[SGP_HOST_PATH];
    char to[SGP_HOST_PATH];

    FileCacheInvalidate();
    if (!SGPTranslatePath(source, from, sizeof(from)) ||
        !SGPTranslatePath(destination, to, sizeof(to))) {
        return FALSE;
    }
    if (rename(from, to) == 0) {
        return TRUE;
    }
    return CopyFile(source, destination, TRUE) && DeleteFile(source);
}

BOOL CreateDirectory(LPCSTR name, void *security)
{
    char hostPath[SGP_HOST_PATH];
    FSSpec spec;
    long newDirID;
    OSErr error;

    FileCacheInvalidate();
    (void)security;
    if (!SGPTranslatePath(name, hostPath, sizeof(hostPath))) {
        return FALSE;
    }
    error = MakeSpec(hostPath, &spec);
    if (error == noErr) {
        gLastError = ERROR_ALREADY_EXISTS;
        return FALSE;
    }
    return error == fnfErr && FSpDirCreate(&spec, smSystemScript, &newDirID) == noErr;
}

BOOL RemoveDirectory(LPCSTR name)
{
    FileCacheInvalidate();
    return DeleteFile(name);
}

HANDLE FindFirstFile(LPCSTR pattern, WIN32_FIND_DATA *data)
{
    SGPPath directory;
    SGPFind *find;
    FSSpec spec;
    CInfoPBRec info;

    find = (SGPFind *)calloc(1, sizeof(*find));
    if (find == NULL) {
        return INVALID_HANDLE_VALUE;
    }
    if (!SplitPattern(pattern, &directory, find->pattern) ||
        !HostPath(&directory, find->directory, sizeof(find->directory))) {
        free(find);
        gLastError = ERROR_PATH_NOT_FOUND;
        return INVALID_HANDLE_VALUE;
    }
    if (directory.count == 0) {
        /* The virtual root is the application's default directory. */
        WDPBRec working;

        memset(&working, 0, sizeof(working));
        if (PBHGetVolSync(&working) != noErr) {
            free(find);
            return INVALID_HANDLE_VALUE;
        }
        find->vRefNum = working.ioWDVRefNum;
        find->dirID = working.ioWDDirID;
    } else if (MakeSpec(find->directory, &spec) != noErr || CatInfo(&spec, &info) != noErr ||
               (info.hFileInfo.ioFlAttrib & ioDirMask) == 0) {
        free(find);
        gLastError = ERROR_PATH_NOT_FOUND;
        return INVALID_HANDLE_VALUE;
    } else {
        find->vRefNum = spec.vRefNum;
        find->dirID = info.dirInfo.ioDrDirID;
    }
    if (!FindNextFile((HANDLE)find, data)) {
        free(find);
        gLastError = ERROR_FILE_NOT_FOUND;
        return INVALID_HANDLE_VALUE;
    }
    return (HANDLE)find;
}

BOOL FindNextFile(HANDLE handle, WIN32_FIND_DATA *data)
{
    SGPFind *find = (SGPFind *)handle;

    if (find == NULL || handle == INVALID_HANDLE_VALUE) {
        return FALSE;
    }
    for (;;) {
        CInfoPBRec info;
        Str255 name;
        char cName[256];

        memset(&info, 0, sizeof(info));
        name[0] = 0;
        info.hFileInfo.ioNamePtr = name;
        info.hFileInfo.ioVRefNum = find->vRefNum;
        info.hFileInfo.ioDirID = find->dirID;
        info.hFileInfo.ioFDirIndex = ++find->index;
        if (PBGetCatInfoSync(&info) != noErr) {
            gLastError = ERROR_NO_MORE_FILES;
            return FALSE;
        }
        memcpy(cName, name + 1, name[0]);
        cName[name[0]] = 0;
        if (WildcardMatch(find->pattern, cName)) {
            FillFindData(&info, cName, data);
            return TRUE;
        }
    }
}

BOOL FindClose(HANDLE handle)
{
    if (handle == NULL || handle == INVALID_HANDLE_VALUE) {
        return FALSE;
    }
    free(handle);
    return TRUE;
}

BOOL GetDiskFreeSpace(LPCSTR root, LPDWORD sectorsPerCluster, LPDWORD bytesPerSector,
                      LPDWORD freeClusters, LPDWORD totalClusters)
{
    HParamBlockRec volume;

    (void)root;
    memset(&volume, 0, sizeof(volume));
    volume.volumeParam.ioVolIndex = 0;
    if (PBHGetVInfoSync(&volume) != noErr) {
        return FALSE;
    }
    if (sectorsPerCluster) *sectorsPerCluster = 1;
    if (bytesPerSector) *bytesPerSector = (DWORD)volume.volumeParam.ioVAlBlkSiz;
    if (freeClusters) *freeClusters = (DWORD)volume.volumeParam.ioVFrBlk;
    if (totalClusters) *totalClusters = (DWORD)volume.volumeParam.ioVNmAlBlks;
    return TRUE;
}

DWORD GetTickCount(void)
{
    UnsignedWide now;

    Microseconds(&now);
    return (DWORD)((((unsigned long long)now.hi << 32) | now.lo) / 1000ULL);
}

void GlobalMemoryStatus(MEMORYSTATUS *status)
{
    memset(status, 0, sizeof(*status));
    status->dwLength = sizeof(*status);
    status->dwAvailPhys = (DWORD)FreeMem();
    status->dwTotalPhys = status->dwAvailPhys;
    status->dwAvailVirtual = status->dwAvailPhys;
    status->dwTotalVirtual = status->dwAvailPhys;
}

void OutputDebugString(LPCSTR text)
{
    DebugLog("SGP: %s", text);
}

int MessageBox(HWND window, LPCSTR text, LPCSTR caption, UINT type)
{
    (void)window;
    (void)type;
    DebugLog("SGP MessageBox: %s: %s", caption ? caption : "", text ? text : "");
    return 1;
}

#else /* POSIX host build for tests */

static void FillFindDataPosix(const char *path, const char *name, WIN32_FIND_DATA *data)
{
    struct stat info;

    memset(data, 0, sizeof(*data));
    if (stat(path, &info) == 0) {
        data->dwFileAttributes = S_ISDIR(info.st_mode) ? FILE_ATTRIBUTE_DIRECTORY
                                                       : FILE_ATTRIBUTE_NORMAL;
        data->nFileSizeLow = S_ISDIR(info.st_mode) ? 0 : (DWORD)info.st_size;
        /* 1601 -> 1970 is 11644473600 s. */
        SecondsToFileTime((unsigned long long)info.st_mtime + 11644473600ULL,
                          &data->ftLastWriteTime);
    }
    strncpy(data->cFileName, name, sizeof(data->cFileName) - 1);
}

DWORD GetFileAttributes(LPCSTR name)
{
    char hostPath[SGP_HOST_PATH];
    WIN32_FIND_DATA data;

    if (!SGPTranslatePath(name, hostPath, sizeof(hostPath)) || access(hostPath, F_OK) != 0) {
        gLastError = ERROR_FILE_NOT_FOUND;
        return INVALID_FILE_SIZE;
    }
    FillFindDataPosix(hostPath, "", &data);
    return data.dwFileAttributes;
}

BOOL SetFileAttributes(LPCSTR name, DWORD attributes)
{
    FileCacheInvalidate();
    (void)name;
    (void)attributes;
    return TRUE;
}

BOOL GetFileTime(HANDLE handle, FILETIME *creation, FILETIME *access, FILETIME *write)
{
    FILETIME stamp;

    if (FileFromHandle(handle) == NULL) {
        return FALSE;
    }
    SecondsToFileTime((unsigned long long)time(NULL) + 11644473600ULL, &stamp);
    if (creation) *creation = stamp;
    if (access) *access = stamp;
    if (write) *write = stamp;
    return TRUE;
}

BOOL DeleteFile(LPCSTR name)
{
    char hostPath[SGP_HOST_PATH];

    FileCacheInvalidate();
    return SGPTranslatePath(name, hostPath, sizeof(hostPath)) && remove(hostPath) == 0;
}

BOOL MoveFile(LPCSTR source, LPCSTR destination)
{
    char from[SGP_HOST_PATH];
    char to[SGP_HOST_PATH];

    FileCacheInvalidate();
    return SGPTranslatePath(source, from, sizeof(from)) &&
           SGPTranslatePath(destination, to, sizeof(to)) && rename(from, to) == 0;
}

BOOL CreateDirectory(LPCSTR name, void *security)
{
    char hostPath[SGP_HOST_PATH];

    FileCacheInvalidate();
    (void)security;
    return SGPTranslatePath(name, hostPath, sizeof(hostPath)) && mkdir(hostPath, 0777) == 0;
}

BOOL RemoveDirectory(LPCSTR name)
{
    char hostPath[SGP_HOST_PATH];

    FileCacheInvalidate();
    return SGPTranslatePath(name, hostPath, sizeof(hostPath)) && rmdir(hostPath) == 0;
}

HANDLE FindFirstFile(LPCSTR pattern, WIN32_FIND_DATA *data)
{
    SGPPath directory;
    SGPFind *find = (SGPFind *)calloc(1, sizeof(*find));

    if (find == NULL) {
        return INVALID_HANDLE_VALUE;
    }
    if (!SplitPattern(pattern, &directory, find->pattern) ||
        !HostPath(&directory, find->directory, sizeof(find->directory)) ||
        (find->dir = opendir(find->directory)) == NULL) {
        free(find);
        gLastError = ERROR_PATH_NOT_FOUND;
        return INVALID_HANDLE_VALUE;
    }
    if (!FindNextFile((HANDLE)find, data)) {
        closedir(find->dir);
        free(find);
        gLastError = ERROR_FILE_NOT_FOUND;
        return INVALID_HANDLE_VALUE;
    }
    return (HANDLE)find;
}

BOOL FindNextFile(HANDLE handle, WIN32_FIND_DATA *data)
{
    SGPFind *find = (SGPFind *)handle;
    struct dirent *entry;

    if (find == NULL || handle == INVALID_HANDLE_VALUE) {
        return FALSE;
    }
    while ((entry = readdir(find->dir)) != NULL) {
        if (WildcardMatch(find->pattern, entry->d_name)) {
            char path[SGP_HOST_PATH];

            snprintf(path, sizeof(path), "%s/%s", find->directory, entry->d_name);
            FillFindDataPosix(path, entry->d_name, data);
            return TRUE;
        }
    }
    gLastError = ERROR_NO_MORE_FILES;
    return FALSE;
}

BOOL FindClose(HANDLE handle)
{
    SGPFind *find = (SGPFind *)handle;

    if (find == NULL || handle == INVALID_HANDLE_VALUE) {
        return FALSE;
    }
    closedir(find->dir);
    free(find);
    return TRUE;
}

BOOL GetDiskFreeSpace(LPCSTR root, LPDWORD sectorsPerCluster, LPDWORD bytesPerSector,
                      LPDWORD freeClusters, LPDWORD totalClusters)
{
    (void)root;
    if (sectorsPerCluster) *sectorsPerCluster = 1;
    if (bytesPerSector) *bytesPerSector = 4096;
    if (freeClusters) *freeClusters = 262144;
    if (totalClusters) *totalClusters = 262144;
    return TRUE;
}

DWORD GetTickCount(void)
{
    struct timespec now;

    clock_gettime(CLOCK_MONOTONIC, &now);
    return (DWORD)(now.tv_sec * 1000UL + now.tv_nsec / 1000000UL);
}

void GlobalMemoryStatus(MEMORYSTATUS *status)
{
    memset(status, 0, sizeof(*status));
    status->dwLength = sizeof(*status);
    status->dwTotalPhys = status->dwAvailPhys = 64UL * 1024UL * 1024UL;
    status->dwTotalVirtual = status->dwAvailVirtual = status->dwTotalPhys;
}

void OutputDebugString(LPCSTR text)
{
    fprintf(stderr, "SGP: %s\n", text);
}

int MessageBox(HWND window, LPCSTR text, LPCSTR caption, UINT type)
{
    (void)window;
    (void)type;
    fprintf(stderr, "SGP MessageBox: %s: %s\n", caption ? caption : "", text ? text : "");
    return 1;
}

#endif

/* ------------------------------------------------------------------------
   Mouse */

SGPCursorPosProc gpSGPGetCursorPos;

BOOL GetCursorPos(LPPOINT point)
{
    point->x = 0;
    point->y = 0;
    if (gpSGPGetCursorPos) {
        gpSGPGetCursorPos(&point->x, &point->y);
    }
    return TRUE;
}

/* ------------------------------------------------------------------------
   Process state */

BOOL SetCurrentDirectory(LPCSTR name)
{
    SGPPath previous = gCurrentDirectory;
    SGPPath path;
    DWORD attributes;

    if (!ParsePath(name, &path)) {
        return FALSE;
    }
    gCurrentDirectory = path;
    attributes = GetFileAttributes(".");
    if (attributes == INVALID_FILE_SIZE || (attributes & FILE_ATTRIBUTE_DIRECTORY) == 0) {
        gCurrentDirectory = previous;
        gLastError = ERROR_PATH_NOT_FOUND;
        return FALSE;
    }
    return TRUE;
}

DWORD GetCurrentDirectory(DWORD length, LPSTR buffer)
{
    char path[SGP_HOST_PATH];

    FormatWindowsPath(&gCurrentDirectory, path, sizeof(path));
    if (strlen(path) + 1 > length) {
        return (DWORD)strlen(path) + 1;
    }
    strcpy(buffer, path);
    return (DWORD)strlen(path);
}

char *_getcwd(char *buffer, int length)
{
    return GetCurrentDirectory((DWORD)length, buffer) < (DWORD)length ? buffer : NULL;
}

DWORD GetModuleFileName(HINSTANCE module, LPSTR buffer, DWORD length)
{
    /* The application sits in the virtual root. */
    static const char name[] = "\\JA2PPC";

    (void)module;
    if (length < sizeof(name)) {
        return 0;
    }
    strcpy(buffer, name);
    return (DWORD)strlen(name);
}

/* Mac OS has no process environment; the original only used it to add
   a directory to PATH for DLL loading. */
DWORD GetEnvironmentVariable(LPCSTR name, LPSTR buffer, DWORD size)
{
    (void)name;
    if (buffer && size) {
        buffer[0] = 0;
    }
    return 0;
}

BOOL SetEnvironmentVariable(LPCSTR name, LPCSTR value)
{
    (void)name;
    (void)value;
    return TRUE;
}

LPSTR CharLower(LPSTR text)
{
    return _strlwr(text);
}

DWORD GetLastError(void)
{
    return gLastError;
}

DWORD FormatMessage(DWORD flags, const void *source, DWORD messageId, DWORD languageId,
                    LPSTR buffer, DWORD size, va_list *arguments)
{
    (void)flags;
    (void)source;
    (void)languageId;
    (void)arguments;
    if (buffer == NULL || size == 0) {
        return 0;
    }
    snprintf(buffer, size, "SGP file error %lu", (unsigned long)messageId);
    return (DWORD)strlen(buffer);
}
