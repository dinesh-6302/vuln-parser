#include "parser.h"

#include <string.h>

/*
 * CWE-121: Stack-based Buffer Overflow.
 *
 * `declared_len` comes straight from the input and can be up to 255, but the
 * destination buffer is only 16 bytes. memcpy with an attacker-controlled
 * length overflows the stack buffer. AddressSanitizer (and Mayhem) will flag
 * this as a stack-buffer-overflow as soon as the fuzzer produces an input with
 * a declared length greater than 16 and enough payload bytes to back it.
 */
int parse_record(const unsigned char *data, size_t size)
{
    if (size < 2) {
        /* Not enough bytes for the 2-byte header. */
        return -1;
    }

    unsigned char type_tag = data[0];
    unsigned char declared_len = data[1];

    char scratch[16];

    /* How many payload bytes are actually available after the header. */
    size_t available = size - 2;

    /*
     * BUG: we trust `declared_len` and never compare it against
     * sizeof(scratch). If declared_len > 16 we overflow `scratch`.
     */
    size_t to_copy = declared_len;
    if (to_copy > available) {
        to_copy = available;
    }

    memcpy(scratch, data + 2, to_copy);

    /* Touch the buffer so the copy is not optimized away. */
    int checksum = 0;
    for (size_t i = 0; i < to_copy; i++) {
        checksum += (unsigned char)scratch[i];
    }

    return (int)type_tag ^ (checksum & 0xff);
}
