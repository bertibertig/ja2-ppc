/* IMA ADPCM check for the Miles layer (retro68/Standard Gaming Platform/
 * sgp_mss.c): decodes a WAVE_FORMAT_IMA_ADPCM file with the port's decoder
 * and writes s16le PCM, to compare with FFmpeg. Must be byte-identical:
 *
 *   P=retro68; gcc -O2 -w -iquote "$P/Standard Gaming Platform" -iquote $P \
 *     -iquote $P/win32-include -idirafter $P/win32-include -DJA2 -DJA2_PPC \
 *     -fshort-wchar -o /tmp/imatest tools/imatest.c
 *   /tmp/imatest X.wav port.raw
 *   ffmpeg -i X.wav -f s16le -acodec pcm_s16le ff.raw && cmp port.raw ff.raw
 *
 * Speech.slf, Npc_Speech.slf and BattleSnds.slf hold such files (mono,
 * 512-byte blocks); ffmpeg -ac 2 -c:a adpcm_ima_wav makes a stereo one. */
#include <stdio.h>
#include <stdarg.h>
void DebugLog(const char *f, ...) { (void)f; }
#include "sgp_mss.c"
DWORD GetTickCount(void) { return 0; }
HANDLE CreateFile(LPCSTR a, DWORD b, DWORD c, void *d, DWORD e, DWORD f, HANDLE g) { return INVALID_HANDLE_VALUE; }
BOOL ReadFile(HANDLE h, void *b, DWORD c, LPDWORD r, void *o) { return 0; }
DWORD SetFilePointer(HANDLE h, LONG d, PLONG hi, DWORD m) { return 0; }
BOOL CloseHandle(HANDLE h) { return 1; }
int main(int argc, char **argv)
{
    FILE *in = fopen(argv[1], "rb"), *out = fopen(argv[2], "wb");
    static unsigned char image[8 << 20];
    long size = (long)fread(image, 1, sizeof(image), in);
    AILSOUNDINFO info;
    short *pcm;
    U32 frames, i;
    if (!ParseWAV(image, (U32)size, &info) || !IsIMA(&info)) { fprintf(stderr, "not IMA\n"); return 1; }
    pcm = malloc(IMAFrames(info.data_len, info.block_size, info.channels) * info.channels * 2 + 2);
    frames = IMADecode(info.data_ptr, info.data_len, info.block_size, info.channels, pcm);
    for (i = 0; i < frames * (U32)info.channels; ++i) { fputc(pcm[i] & 255, out); fputc((pcm[i] >> 8) & 255, out); }
    fprintf(stderr, "%lu frames, %ld ch, block %lu\n", (unsigned long)frames, (long)info.channels, (unsigned long)info.block_size);
    return 0;
}
