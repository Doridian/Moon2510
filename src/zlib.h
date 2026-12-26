// zlib 1.1.3's interface, as far as the streams use it: the game links
// zlib 1.1.3, compiled /Gz, so its functions are __stdcall (make zlib-check;
// docs/DECOMPILING.md). The names are zlib's own (zlib.h); the functions
// stay the original's, bound by config/symbols.tsv.
#ifndef E2150_ZLIB_H
#define E2150_ZLIB_H

// ZLIB_VERSION, "1.1.3": the game's callers pass its one copy of the text
extern "C" const char g_zlib_version[];
#define ZLIB_VERSION g_zlib_version

#define Z_NO_FLUSH 0
#define Z_FINISH 4
#define Z_OK 0
#define Z_STREAM_END 1
#define Z_STREAM_ERROR (-2)
#define Z_BUF_ERROR (-5)

struct internal_state;

// zlib's z_stream (0x38 bytes)
struct z_stream_s {
    unsigned char *next_in;
    unsigned avail_in;
    unsigned long total_in;
    unsigned char *next_out;
    unsigned avail_out;
    unsigned long total_out;
    char *msg;
    internal_state *state;
    void *(__stdcall *zalloc)(void *opaque, unsigned items, unsigned size);
    void (__stdcall *zfree)(void *opaque, void *address);
    void *opaque;
    int data_type;
    unsigned long adler;
    unsigned long reserved;
};
typedef z_stream_s z_stream;

extern "C" {
int __stdcall inflateInit_(z_stream *strm, const char *version, int stream_size);
int __stdcall inflate(z_stream *strm, int flush);
int __stdcall inflateEnd(z_stream *strm);
int __stdcall deflateInit_(z_stream *strm, int level, const char *version, int stream_size);
int __stdcall deflate(z_stream *strm, int flush);
int __stdcall deflateEnd(z_stream *strm);
}

#define inflateInit(strm) inflateInit_((strm), ZLIB_VERSION, sizeof(z_stream))
#define deflateInit(strm, level) deflateInit_((strm), (level), ZLIB_VERSION, sizeof(z_stream))

#endif
