#include "parser.h"

#include <stddef.h>
#include <stdint.h>

/*
 * libFuzzer entry point. Mayhem (and oss-fuzz style harnesses) call this
 * once per generated input. We simply feed the raw bytes into the parser.
 */
int LLVMFuzzerTestOneInput(const uint8_t *data, size_t size)
{
    parse_record((const unsigned char *)data, size);
    return 0;
}
