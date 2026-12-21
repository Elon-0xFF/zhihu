/*
 * Fast base64 decoder (drop-in replacement for base64Decode.c).
 *
 * Techniques borrowed from gnulib's lib/base64.c:
 *   1. A 256-entry `const signed char` lookup table instead of an
 *      if/else chain per input character.  One indexed load per byte
 *      classifies AND converts it.
 *   2. Bulk input: read 64 KiB chunks with fread() rather than calling
 *      getchar() once per character (getchar/putchar go through the
 *      locked stdio buffer; that locking dominates the old runtime).
 *   3. A 4-input-bytes -> 3-output-bytes fast path that checks all four
 *      table entries at once with a single (a|b|c|d) < 0 test.
 *   4. Bulk output: accumulate into a 64 KiB buffer and fwrite() it.
 *
 * Table values: 0..63 = decoded value, -1 = skip (whitespace/garbage),
 *               -2 = '=' end-of-data marker.
 */

#include <stdio.h>

#ifdef _WIN32
# include <fcntl.h>
# include <io.h>
#endif

static const signed char b64val[256] = {
    -1, -1, -1, -1, -1, -1, -1, -1,
    -1, -1, -1, -1, -1, -1, -1, -1,
    -1, -1, -1, -1, -1, -1, -1, -1,
    -1, -1, -1, -1, -1, -1, -1, -1,
    -1, -1, -1, -1, -1, -1, -1, -1,
    -1, -1, -1, 62, -1, -1, -1, 63,
    52, 53, 54, 55, 56, 57, 58, 59,
    60, 61, -1, -1, -1, -2, -1, -1,
    -1,  0,  1,  2,  3,  4,  5,  6,
     7,  8,  9, 10, 11, 12, 13, 14,
    15, 16, 17, 18, 19, 20, 21, 22,
    23, 24, 25, -1, -1, -1, -1, -1,
    -1, 26, 27, 28, 29, 30, 31, 32,
    33, 34, 35, 36, 37, 38, 39, 40,
    41, 42, 43, 44, 45, 46, 47, 48,
    49, 50, 51, -1, -1, -1, -1, -1,
    -1, -1, -1, -1, -1, -1, -1, -1,
    -1, -1, -1, -1, -1, -1, -1, -1,
    -1, -1, -1, -1, -1, -1, -1, -1,
    -1, -1, -1, -1, -1, -1, -1, -1,
    -1, -1, -1, -1, -1, -1, -1, -1,
    -1, -1, -1, -1, -1, -1, -1, -1,
    -1, -1, -1, -1, -1, -1, -1, -1,
    -1, -1, -1, -1, -1, -1, -1, -1,
    -1, -1, -1, -1, -1, -1, -1, -1,
    -1, -1, -1, -1, -1, -1, -1, -1,
    -1, -1, -1, -1, -1, -1, -1, -1,
    -1, -1, -1, -1, -1, -1, -1, -1,
    -1, -1, -1, -1, -1, -1, -1, -1,
    -1, -1, -1, -1, -1, -1, -1, -1,
    -1, -1, -1, -1, -1, -1, -1, -1,
    -1, -1, -1, -1, -1, -1, -1, -1
};

#define IN_SIZE  (1u << 16)
#define OUT_SIZE (1u << 16)

int main(void)
{
    static unsigned char in[IN_SIZE];
    static unsigned char out[OUT_SIZE];
    size_t n, i, o = 0;
    unsigned int acc = 0;   /* bit accumulator for the slow path */
    int nbits = 0;          /* bits currently held in acc */
    int done = 0;

#ifdef _WIN32
    /* No CR/LF translation: it changes sizes and slows the read path. */
    _setmode(_fileno(stdin), _O_BINARY);
    _setmode(_fileno(stdout), _O_BINARY);
#endif

    while (!done && (n = fread(in, 1, sizeof in, stdin)) > 0) {
        i = 0;

        while (i < n) {
            /*
             * Fast path: four consecutive valid base64 characters.
             * Only usable when we are at a 4-character group boundary
             * (nbits == 0); otherwise the slow path finishes the group.
             */
            if (nbits == 0 && i + 4 <= n) {
                signed char a = b64val[in[i]];
                signed char b = b64val[in[i + 1]];
                signed char c = b64val[in[i + 2]];
                signed char d = b64val[in[i + 3]];

                /* -1 (skip) and -2 ('=') both make this negative. */
                if ((a | b | c | d) >= 0) {
                    if (o + 3 > sizeof out) {
                        fwrite(out, 1, o, stdout);
                        o = 0;
                    }
                    out[o++] = (unsigned char)((a << 2) | (b >> 4));
                    out[o++] = (unsigned char)((b << 4) | (c >> 2));
                    out[o++] = (unsigned char)((c << 6) | d);
                    i += 4;
                    continue;
                }
            }

            /* Slow path: one character at a time (whitespace, '=', tail). */
            {
                int v = b64val[in[i++]];
                if (v == -2) {          /* '=' padding: end of data */
                    done = 1;
                    break;
                }
                if (v < 0)              /* newline / space / garbage */
                    continue;

                acc = (acc << 6) | (unsigned int)v;
                nbits += 6;
                if (nbits >= 8) {
                    nbits -= 8;
                    if (o == sizeof out) {
                        fwrite(out, 1, o, stdout);
                        o = 0;
                    }
                    out[o++] = (unsigned char)(acc >> nbits);
                }
            }
        }
    }

    if (o > 0)
        fwrite(out, 1, o, stdout);

    return 0;
}
