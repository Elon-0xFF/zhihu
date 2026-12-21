/*
 * Fast base64 encoder (counterpart to base64d.c).
 *
 * Same structure as the decoder, with the lookup table inverted:
 *   1. A 64-byte alphabet table: each 6-bit group becomes one indexed load.
 *   2. Bulk input: read 64 KiB chunks with fread() rather than calling
 *      getchar() once per byte.
 *   3. A 3-input-bytes -> 4-output-bytes fast path that packs the three
 *      bytes into one 32-bit word and extracts the four 6-bit indices.
 *   4. Bulk output: accumulate into a 64 KiB buffer and fwrite() it.
 *
 * Leftover bytes that do not fill a 3-byte group are carried over to the
 * next chunk so the fast path always sees whole groups; at EOF the tail
 * is padded with one or two '=' characters.
 *
 * Output is not line-wrapped.  base64d.c skips whitespace, so the two
 * programs still round-trip; add a newline every 76 characters in the
 * fast path if you need MIME-style output.
 */

#include <stdio.h>

#ifdef _WIN32
# include <fcntl.h>
# include <io.h>
#endif

static const char b64chr[] =
    "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/";

#define IN_SIZE  (1u << 16)
#define OUT_SIZE (1u << 16)

int main(void)
{
    static unsigned char in[IN_SIZE];
    static unsigned char out[OUT_SIZE];
    size_t n, i, o = 0;
    unsigned char carry[3];     /* 0..2 bytes of an unfinished group */
    int ncarry = 0;

#ifdef _WIN32
    /* No CR/LF translation: it changes sizes and slows the write path. */
    _setmode(_fileno(stdin), _O_BINARY);
    _setmode(_fileno(stdout), _O_BINARY);
#endif

    while ((n = fread(in, 1, sizeof in, stdin)) > 0) {
        i = 0;

        /* Top up a group carried over from the previous chunk. */
        while (ncarry > 0 && ncarry < 3 && i < n)
            carry[ncarry++] = in[i++];

        if (ncarry == 3) {
            unsigned int v = ((unsigned int)carry[0] << 16) |
                             ((unsigned int)carry[1] <<  8) |
                              (unsigned int)carry[2];

            if (o + 4 > sizeof out) {
                fwrite(out, 1, o, stdout);
                o = 0;
            }
            out[o++] = b64chr[(v >> 18) & 63];
            out[o++] = b64chr[(v >> 12) & 63];
            out[o++] = b64chr[(v >>  6) & 63];
            out[o++] = b64chr[ v        & 63];
            ncarry = 0;
        }

        /* Fast path: three input bytes -> four characters. */
        for (; i + 3 <= n; i += 3) {
            unsigned int v = ((unsigned int)in[i]     << 16) |
                             ((unsigned int)in[i + 1] <<  8) |
                              (unsigned int)in[i + 2];

            if (o + 4 > sizeof out) {
                fwrite(out, 1, o, stdout);
                o = 0;
            }
            out[o++] = b64chr[(v >> 18) & 63];
            out[o++] = b64chr[(v >> 12) & 63];
            out[o++] = b64chr[(v >>  6) & 63];
            out[o++] = b64chr[ v        & 63];
        }

        /* Keep the trailing 0..2 bytes for the next chunk. */
        while (i < n)
            carry[ncarry++] = in[i++];
    }

    /* Tail: 1 byte -> "XX==", 2 bytes -> "XXX=". */
    if (ncarry > 0) {
        unsigned int v = (unsigned int)carry[0] << 16;
        if (ncarry > 1)
            v |= (unsigned int)carry[1] << 8;

        if (o + 4 > sizeof out) {
            fwrite(out, 1, o, stdout);
            o = 0;
        }
        out[o++] = b64chr[(v >> 18) & 63];
        out[o++] = b64chr[(v >> 12) & 63];
        out[o++] = ncarry > 1 ? b64chr[(v >> 6) & 63] : '=';
        out[o++] = '=';
    }

    if (o > 0)
        fwrite(out, 1, o, stdout);

    return 0;
}
