/* tighten.c - squeeze whitespace out of text.
 *
 * Usage:
 *   tighten        collapse all whitespace runs (incl. newlines) to one space
 *   tighten -l     keep line structure: collapse spaces/tabs, drop blank lines
 *
 * Build: cc -O2 -o tighten tighten.c
 */
#include <stdio.h>
#include <string.h>

int main(int argc, char **argv)
{
    int keep_lines = (argc > 1 && strcmp(argv[1], "-l") == 0);
    static char buf[1 << 16];          /* 64 KiB read buffer */
    size_t n, i;
    int prev_ws = 1;                   /* start "in whitespace" -> trims leading */

    while ((n = fread(buf, 1, sizeof buf, stdin)) > 0) {
        for (i = 0; i < n; i++) {
            unsigned char c = (unsigned char)buf[i];
            if (c == ' ' || c == '\t' || c == '\r' ||
                c == '\n' || c == '\v' || c == '\f') {
                if (keep_lines && c == '\n') {
                    if (!prev_ws) putchar('\n');   /* skip blank lines */
                        prev_ws = 1;
                } else if (!prev_ws) {
                    putchar(' ');                  /* collapse run -> one space */
                    prev_ws = 1;
                }
                /* else: swallow extra whitespace */
                } else {
                    putchar(c);
                    prev_ws = 0;
                }
        }
    }
    if (!prev_ws) putchar('\n');       /* ensure trailing newline */
        return 0;
}
