/*
 * http.h — a small web server written in C (Owner: Yuri)
 *
 * A browser talks to us with HTTP: it sends a REQUEST ("GET /dashboard",
 * maybe with form fields) and we send back a RESPONSE (a status code like 200
 * or 404, some headers, and the page). This file reads requests from the
 * network and writes responses; main.c decides what each URL does.
 */
#ifndef HTTP_H
#define HTTP_H
#include "util.h"

#define MAX_PARAMS 64

typedef struct { char *name; char *value; } Param;

typedef struct {
    char   method[8];            /* "GET" or "POST"                         */
    char   path[512];            /* "/test/run"  (no ?query part)           */
    char   query_raw[2048];      /* "id=r_12&q=3"                           */
    Param  query[MAX_PARAMS]; int nquery;   /* decoded ?a=b&c=d             */
    Param  form[MAX_PARAMS];  int nform;    /* decoded POST form fields     */
    char   cookie_sid[96];       /* login token cookie                      */
    char   cookie_admin[96];     /* admin token cookie                      */
    char   cookie_flash[300];    /* one-time message to show                */
    char   content_type[256];
    char  *body;  size_t body_len;
    /* an uploaded file (multipart form), if any */
    char   file_field[64], file_name[200], file_type[100];
    const char *file_data; size_t file_len;
    char   client_ip[64];
} Request;

typedef struct {
    int    status;               /* 200 OK, 303 redirect, 404 not found…    */
    char   content_type[80];
    Buf    body;
    char   location[1200];       /* where to go next (for redirects)        */
    char   cookies[6][400];  int ncookies;
    char   file_path[600];       /* send this file instead of body          */
    char   download_name[220];   /* ask the browser to download it as…      */
    int    no_store;             /* tell the browser not to cache           */
} Response;

const char *q_get(const Request *r, const char *name);   /* from ?query      */
const char *f_get(const Request *r, const char *name);   /* from POST form   */
const char *param(const Request *r, const char *name);   /* form, then query */

void res_redirect(Response *res, const char *url);
void res_cookie(Response *res, const char *name, const char *value, int max_age_s);
void res_flash(Response *res, const char *message);       /* show once on next page */
void res_text(Response *res, int status, const char *type, const char *text);

double now_ms(void);                                        /* for timing requests   */
typedef void (*Handler)(Request *req, Response *res);
void http_local_ip(char *out, size_t n);                    /* Wi-Fi address        */
int  http_serve(int port, Handler handler);                 /* runs forever          */

#endif
