#ifndef VULN_PARSER_H
#define VULN_PARSER_H

#include <stddef.h>

/*
 * Parses a simple length-prefixed "record" out of the input buffer.
 *
 * Wire format (intentionally trivial and intentionally unsafe):
 *   byte 0      : record type tag
 *   byte 1      : declared payload length (attacker-controlled)
 *   byte 2..N   : payload bytes
 *
 * Returns the record type tag on success, or -1 if there is not even a
 * header to read. The function copies the payload into a fixed-size stack
 * buffer using the *declared* length, which is the planted vulnerability.
 */
int parse_record(const unsigned char *data, size_t size);

#endif /* VULN_PARSER_H */
