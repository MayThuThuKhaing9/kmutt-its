/*
 * util.h — small helpers used everywhere (Owner: Yuri)
 *   Buf      a text buffer that grows by itself (we build every web page in one)
 *   strings  safe copying, comparing, URL-decoding
 *   time     Bangkok dates for streaks and charts
 */
#ifndef UTIL_H
#define UTIL_H

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdarg.h>
#include <time.h>
#include <ctype.h>

/* ── Growing text buffer ─────────────────────────────────────────────── */
typedef struct {
    char  *s;     /* the text, always ends with '\0'   */
    size_t len;   /* how many bytes are used           */
    size_t cap;   /* how many bytes are allocated      */
} Buf;

void buf_init(Buf *b);
void buf_free(Buf *b);
void buf_add(Buf *b, const char *text);                 /* append text as-is            */
void buf_addn(Buf *b, const char *text, size_t n);      /* append n bytes               */
void buf_printf(Buf *b, const char *fmt, ...);          /* append like printf           */
void buf_html(Buf *b, const char *text);                /* append, escaped for HTML     */
void buf_json(Buf *b, const char *text);                /* append as a "JSON string"    */
void buf_url(Buf *b, const char *text);                 /* append, %-encoded for URLs   */

/* ── Strings ─────────────────────────────────────────────────────────── */
char *xstrdup(const char *s);
void *xmalloc(size_t n);
void *xrealloc(void *p, size_t n);
/* Copy into a fixed-size field. Tabs and new lines become spaces so a
   value can never break the one-record-per-line database files. */
void copy_field(char *dst, size_t size, const char *src);
int  streq(const char *a, const char *b);               /* NULL-safe strcmp == 0        */
int  str_icontains(const char *hay, const char *needle);/* case-insensitive search      */
void str_lower(char *s);
void str_upper(char *s);
void str_trim(char *s);
void url_decode(char *s);                               /* in place: %41 → A, + → space */
int  parse_int(const char *s, int fallback);

/* ── Time (everything is stored as seconds since 1970, UTC) ──────────── */
#define TZ_OFFSET (7 * 3600)                            /* Bangkok is UTC+7             */
long long now_s(void);
int  day_of(long long t);                               /* day number in Bangkok time   */
void day_str(int day, char out[11]);                    /* "2026-11-17"                 */
void day_label(int day, char *out, size_t n);           /* "Mon"                        */
void time_str(long long t, char *out, size_t n);        /* "17 Nov 2026, 14:05"         */
void date_str(long long t, char *out, size_t n);        /* "17 Nov 2026"                */

/* ── Random ──────────────────────────────────────────────────────────── */
void rand_seed(unsigned long seed);
unsigned long rand_next(void);                          /* simple, repeatable generator */
void random_hex(char *out, int nbytes);                 /* hard-to-guess hex string     */

#endif
