/* sha256.h — SHA-256 hashing, used to store passwords safely (Owner: Yuri) */
#ifndef SHA256_H
#define SHA256_H
#include <stddef.h>

void sha256(const unsigned char *data, size_t len, unsigned char out[32]);
void sha256_hex(const unsigned char hash[32], char out[65]);
/* Password hash: SHA-256 of salt + password, repeated 10,000 times so guessing is slow. */
void password_hash(const char *salt, const char *password, char out[65]);

#endif
