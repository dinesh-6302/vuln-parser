#include "parser.h"

#include <stdio.h>
#include <stdlib.h>

/*
 * Standalone file-driver used for crash replay. Reads a single input file
 * named on the command line and feeds its bytes to parse_record. This is the
 * "cmd" form Mayhem/RLENV replay scripts invoke as `./parse @@` where @@ is a
 * test-case file path.
 */
int main(int argc, char **argv)
{
    if (argc < 2) {
        fprintf(stderr, "usage: %s <input-file>\n", argv[0]);
        return 2;
    }

    FILE *f = fopen(argv[1], "rb");
    if (!f) {
        perror("fopen");
        return 2;
    }

    if (fseek(f, 0, SEEK_END) != 0) {
        perror("fseek");
        fclose(f);
        return 2;
    }
    long len = ftell(f);
    if (len < 0) {
        perror("ftell");
        fclose(f);
        return 2;
    }
    rewind(f);

    unsigned char *buf = (unsigned char *)malloc((size_t)len);
    if (!buf && len > 0) {
        fclose(f);
        return 2;
    }

    size_t got = fread(buf, 1, (size_t)len, f);
    fclose(f);

    parse_record(buf, got);

    free(buf);
    return 0;
}
