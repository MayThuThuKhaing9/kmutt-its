/*
 * sha256.c — the SHA-256 hash, written out in C (Owner: Yuri)
 * A hash turns any text into a fixed 64-character code. The same input always
 * gives the same code, but you can't turn the code back into the input.
 * We store only the hash of each password, never the password itself.
 */
#include "sha256.h"
#include <stdio.h>
#include <string.h>

static const unsigned int K[64] = {
    0x428a2f98,0x71374491,0xb5c0fbcf,0xe9b5dba5,0x3956c25b,0x59f111f1,0x923f82a4,0xab1c5ed5,
    0xd807aa98,0x12835b01,0x243185be,0x550c7dc3,0x72be5d74,0x80deb1fe,0x9bdc06a7,0xc19bf174,
    0xe49b69c1,0xefbe4786,0x0fc19dc6,0x240ca1cc,0x2de92c6f,0x4a7484aa,0x5cb0a9dc,0x76f988da,
    0x983e5152,0xa831c66d,0xb00327c8,0xbf597fc7,0xc6e00bf3,0xd5a79147,0x06ca6351,0x14292967,
    0x27b70a85,0x2e1b2138,0x4d2c6dfc,0x53380d13,0x650a7354,0x766a0abb,0x81c2c92e,0x92722c85,
    0xa2bfe8a1,0xa81a664b,0xc24b8b70,0xc76c51a3,0xd192e819,0xd6990624,0xf40e3585,0x106aa070,
    0x19a4c116,0x1e376c08,0x2748774c,0x34b0bcb5,0x391c0cb3,0x4ed8aa4a,0x5b9cca4f,0x682e6ff3,
    0x748f82ee,0x78a5636f,0x84c87814,0x8cc70208,0x90befffa,0xa4506ceb,0xbef9a3f7,0xc67178f2
};
#define ROR(x, n) (((x) >> (n)) | ((x) << (32 - (n))))

static void block(unsigned int h[8], const unsigned char p[64]) {
    unsigned int w[64], a, b, c, d, e, f, g, hh;
    for (int i = 0; i < 16; i++)
        w[i] = (unsigned int)p[i*4] << 24 | (unsigned int)p[i*4+1] << 16 | (unsigned int)p[i*4+2] << 8 | p[i*4+3];
    for (int i = 16; i < 64; i++) {
        unsigned int s0 = ROR(w[i-15], 7) ^ ROR(w[i-15], 18) ^ (w[i-15] >> 3);
        unsigned int s1 = ROR(w[i-2], 17) ^ ROR(w[i-2], 19) ^ (w[i-2] >> 10);
        w[i] = w[i-16] + s0 + w[i-7] + s1;
    }
    a = h[0]; b = h[1]; c = h[2]; d = h[3]; e = h[4]; f = h[5]; g = h[6]; hh = h[7];
    for (int i = 0; i < 64; i++) {
        unsigned int S1 = ROR(e, 6) ^ ROR(e, 11) ^ ROR(e, 25);
        unsigned int ch = (e & f) ^ (~e & g);
        unsigned int t1 = hh + S1 + ch + K[i] + w[i];
        unsigned int S0 = ROR(a, 2) ^ ROR(a, 13) ^ ROR(a, 22);
        unsigned int mj = (a & b) ^ (a & c) ^ (b & c);
        unsigned int t2 = S0 + mj;
        hh = g; g = f; f = e; e = d + t1; d = c; c = b; b = a; a = t1 + t2;
    }
    h[0] += a; h[1] += b; h[2] += c; h[3] += d; h[4] += e; h[5] += f; h[6] += g; h[7] += hh;
}

void sha256(const unsigned char *data, size_t len, unsigned char out[32]) {
    unsigned int h[8] = { 0x6a09e667,0xbb67ae85,0x3c6ef372,0xa54ff53a,0x510e527f,0x9b05688c,0x1f83d9ab,0x5be0cd19 };
    unsigned char buf[64];
    size_t i = 0;
    for (; i + 64 <= len; i += 64) block(h, data + i);
    size_t rest = len - i;
    memset(buf, 0, 64);
    memcpy(buf, data + i, rest);
    buf[rest] = 0x80;
    if (rest >= 56) { block(h, buf); memset(buf, 0, 64); }
    unsigned long long bits = (unsigned long long)len * 8;
    for (int k = 0; k < 8; k++) buf[63 - k] = (unsigned char)(bits >> (8 * k));
    block(h, buf);
    for (int k = 0; k < 8; k++) {
        out[k*4] = (unsigned char)(h[k] >> 24); out[k*4+1] = (unsigned char)(h[k] >> 16);
        out[k*4+2] = (unsigned char)(h[k] >> 8); out[k*4+3] = (unsigned char)h[k];
    }
}

void sha256_hex(const unsigned char hash[32], char out[65]) {
    for (int i = 0; i < 32; i++) sprintf(out + i * 2, "%02x", hash[i]);
    out[64] = '\0';
}

void password_hash(const char *salt, const char *password, char out[65]) {
    unsigned char h[32];
    char text[600];
    snprintf(text, sizeof text, "%s:%s", salt, password);
    sha256((const unsigned char *)text, strlen(text), h);
    for (int i = 0; i < 9999; i++) sha256(h, 32, h);
    sha256_hex(h, out);
}
