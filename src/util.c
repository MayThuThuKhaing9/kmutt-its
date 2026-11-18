/* util.c — see util.h (Owner: Yuri) */
#include "util.h"
#include "sha256.h"
#include <ctype.h>

/* ── Buf ─────────────────────────────────────────────────────────────── */
void buf_init(Buf *b) { b->cap = 256; b->len = 0; b->s = xmalloc(b->cap); b->s[0] = '\0'; }
void buf_free(Buf *b) { free(b->s); b->s = NULL; b->len = b->cap = 0; }

static void buf_grow(Buf *b, size_t extra) {
    if (b->len + extra + 1 <= b->cap) return;
    while (b->len + extra + 1 > b->cap) b->cap *= 2;
    b->s = xrealloc(b->s, b->cap);
}
void buf_addn(Buf *b, const char *text, size_t n) {
    buf_grow(b, n);
    memcpy(b->s + b->len, text, n);
    b->len += n;
    b->s[b->len] = '\0';
}
void buf_add(Buf *b, const char *text) { if (text) buf_addn(b, text, strlen(text)); }

void buf_printf(Buf *b, const char *fmt, ...) {
    va_list ap;
    va_start(ap, fmt);
    int need = vsnprintf(NULL, 0, fmt, ap);
    va_end(ap);
    if (need < 0) return;
    buf_grow(b, (size_t)need);
    va_start(ap, fmt);
    vsnprintf(b->s + b->len, (size_t)need + 1, fmt, ap);
    va_end(ap);
    b->len += (size_t)need;
}

void buf_html(Buf *b, const char *t) {
    if (!t) return;
    for (; *t; t++) {
        switch (*t) {
            case '&': buf_add(b, "&amp;"); break;
            case '<': buf_add(b, "&lt;"); break;
            case '>': buf_add(b, "&gt;"); break;
            case '"': buf_add(b, "&quot;"); break;
            case '\'': buf_add(b, "&#39;"); break;
            default: buf_addn(b, t, 1);
        }
    }
}

void buf_json(Buf *b, const char *t) {
    buf_add(b, "\"");
    for (; t && *t; t++) {
        unsigned char c = (unsigned char)*t;
        if (c == '"') buf_add(b, "\\\"");
        else if (c == '\\') buf_add(b, "\\\\");
        else if (c == '\n') buf_add(b, "\\n");
        else if (c == '\r') buf_add(b, "\\r");
        else if (c == '\t') buf_add(b, "\\t");
        else if (c < 0x20) buf_printf(b, "\\u%04x", c);
        else buf_addn(b, (const char *)&c, 1);
    }
    buf_add(b, "\"");
}

void buf_url(Buf *b, const char *t) {
    static const char hex[] = "0123456789ABCDEF";
    for (; t && *t; t++) {
        unsigned char c = (unsigned char)*t;
        if (isalnum(c) || c == '-' || c == '_' || c == '.' || c == '~') buf_addn(b, (const char *)&c, 1);
        else { char e[3] = { '%', hex[c >> 4], hex[c & 15] }; buf_addn(b, e, 3); }
    }
}

/* ── Strings ─────────────────────────────────────────────────────────── */
void *xmalloc(size_t n) {
    void *p = malloc(n ? n : 1);
    if (!p) { fprintf(stderr, "Out of memory\n"); exit(1); }
    return p;
}
void *xrealloc(void *p, size_t n) {
    p = realloc(p, n ? n : 1);
    if (!p) { fprintf(stderr, "Out of memory\n"); exit(1); }
    return p;
}
char *xstrdup(const char *s) {
    size_t n = strlen(s ? s : "");
    char *d = xmalloc(n + 1);
    memcpy(d, s ? s : "", n + 1);
    return d;
}

void copy_field(char *dst, size_t size, const char *src) {
    size_t i = 0;
    if (!src) src = "";
    for (; src[i] && i + 1 < size; i++) dst[i] = (src[i] == '\t' || src[i] == '\n' || src[i] == '\r') ? ' ' : src[i];
    dst[i] = '\0';
    /* don't leave half of a multi-byte UTF-8 character at the end */
    if (i + 1 >= size && i > 0) {
        size_t j = i;
        while (j > 0 && ((unsigned char)dst[j - 1] & 0xC0) == 0x80) j--;
        if (j > 0 && ((unsigned char)dst[j - 1] & 0x80)) dst[j - 1] = '\0';
    }
}

int streq(const char *a, const char *b) { return a && b && strcmp(a, b) == 0; }

int str_icontains(const char *hay, const char *needle) {
    if (!needle || !*needle) return 1;
    if (!hay) return 0;
    size_t n = strlen(needle);
    for (; *hay; hay++) {
        size_t i = 0;
        while (i < n && hay[i] && tolower((unsigned char)hay[i]) == tolower((unsigned char)needle[i])) i++;
        if (i == n) return 1;
    }
    return 0;
}
void str_lower(char *s) { for (; s && *s; s++) *s = (char)tolower((unsigned char)*s); }
void str_upper(char *s) { for (; s && *s; s++) *s = (char)toupper((unsigned char)*s); }
void str_trim(char *s) {
    if (!s) return;
    char *p = s;
    while (*p && isspace((unsigned char)*p)) p++;
    if (p != s) memmove(s, p, strlen(p) + 1);
    size_t n = strlen(s);
    while (n > 0 && isspace((unsigned char)s[n - 1])) s[--n] = '\0';
}

static int hexval(char c) {
    if (c >= '0' && c <= '9') return c - '0';
    if (c >= 'a' && c <= 'f') return c - 'a' + 10;
    if (c >= 'A' && c <= 'F') return c - 'A' + 10;
    return -1;
}
void url_decode(char *s) {
    char *o = s;
    for (; *s; s++) {
        if (*s == '+') *o++ = ' ';
        else if (*s == '%' && hexval(s[1]) >= 0 && hexval(s[2]) >= 0) { *o++ = (char)(hexval(s[1]) * 16 + hexval(s[2])); s += 2; }
        else *o++ = *s;
    }
    *o = '\0';
}
int parse_int(const char *s, int fallback) {
    if (!s || !*s) return fallback;
    char *end;
    long v = strtol(s, &end, 10);
    return (*end == '\0') ? (int)v : fallback;
}

/* ── Time ────────────────────────────────────────────────────────────── */
long long now_s(void) { return (long long)time(NULL); }

int day_of(long long t) {
    long long local = t + TZ_OFFSET;
    return (int)(local >= 0 ? local / 86400 : (local - 86399) / 86400);
}
static struct tm tm_of(long long t) {          /* broken-down time, already shifted */
    time_t tt = (time_t)t;
    struct tm *g = gmtime(&tt);
    struct tm r;
    if (g) r = *g; else memset(&r, 0, sizeof r);
    return r;
}
void day_str(int day, char out[11]) {
    struct tm tm = tm_of((long long)day * 86400);
    strftime(out, 11, "%Y-%m-%d", &tm);
}
void day_label(int day, char *out, size_t n) {
    struct tm tm = tm_of((long long)day * 86400);
    strftime(out, n, "%a", &tm);
}
void time_str(long long t, char *out, size_t n) {
    struct tm tm = tm_of(t + TZ_OFFSET);
    strftime(out, n, "%d %b %Y, %H:%M:%S", &tm);
}
void date_str(long long t, char *out, size_t n) {
    struct tm tm = tm_of(t + TZ_OFFSET);
    strftime(out, n, "%d %b %Y", &tm);
}

/* ── Random ──────────────────────────────────────────────────────────── */
static unsigned long rng_state = 2463534242UL;
void rand_seed(unsigned long seed) { rng_state = seed ? seed : 2463534242UL; }
unsigned long rand_next(void) {                 /* xorshift: small and repeatable */
    unsigned long x = rng_state & 0xFFFFFFFFUL;
    x ^= (x << 13) & 0xFFFFFFFFUL;
    x ^= x >> 17;
    x ^= (x << 5) & 0xFFFFFFFFUL;
    rng_state = x;
    return x;
}

/* Login tokens must be hard to guess: mix the time, the clock, a counter and
   the old state through SHA-256, then use the hash. */
void random_hex(char *out, int nbytes) {
    static unsigned long counter = 0;
    char seed[160];
    unsigned char hash[32];
    char hex[65];
    int done = 0;
    out[0] = '\0';
    while (done < nbytes) {
        snprintf(seed, sizeof seed, "%lld|%ld|%lu|%lu|%p", now_s(), (long)clock(), ++counter, rand_next(), (void *)&seed);
        sha256((const unsigned char *)seed, strlen(seed), hash);
        sha256_hex(hash, hex);
        int take = nbytes - done > 32 ? 32 : nbytes - done;
        memcpy(out + done * 2, hex, (size_t)take * 2);
        done += take;
        out[done * 2] = '\0';
    }
}
