/*
 * http.c — the network part of our C web server (Owner: Yuri)
 * Works on Windows (Winsock) and on Mac / Linux / Codespaces (BSD sockets).
 * One request at a time: plenty for a class project.
 */
#include "http.h"
#include <ctype.h>

#ifdef _WIN32
  #include <winsock2.h>
  #include <ws2tcpip.h>
  #include <windows.h>
  typedef SOCKET sock_t;
  #define CLOSE_SOCKET closesocket
  #define BAD_SOCKET INVALID_SOCKET
#else
  #include <sys/types.h>
  #include <sys/socket.h>
  #include <sys/time.h>
  #include <netinet/in.h>
  #include <arpa/inet.h>
  #include <unistd.h>
  #include <signal.h>
  typedef int sock_t;
  #define CLOSE_SOCKET close
  #define BAD_SOCKET (-1)
#endif

#define MAX_HEADER (32 * 1024)
#define MAX_BODY   (20 * 1024 * 1024)     /* 15 MB upload + form overhead */

double now_ms(void) {
#ifdef _WIN32
    LARGE_INTEGER f, c;
    QueryPerformanceFrequency(&f);
    QueryPerformanceCounter(&c);
    return (double)c.QuadPart * 1000.0 / (double)f.QuadPart;
#else
    struct timespec ts;
    clock_gettime(CLOCK_MONOTONIC, &ts);
    return ts.tv_sec * 1000.0 + ts.tv_nsec / 1e6;
#endif
}

/* ── Reading parameters ──────────────────────────────────────────────── */
static const char *find(const Param *p, int n, const char *name) {
    for (int i = 0; i < n; i++) if (strcmp(p[i].name, name) == 0) return p[i].value;
    return NULL;
}
const char *q_get(const Request *r, const char *name) { return find(r->query, r->nquery, name); }
const char *f_get(const Request *r, const char *name) { return find(r->form, r->nform, name); }
const char *param(const Request *r, const char *name) { const char *v = f_get(r, name); return v ? v : q_get(r, name); }

/* "a=1&b=two+words" → [a:1] [b:two words] */
static void parse_pairs(const char *text, size_t len, Param *out, int *n) {
    char *copy = xmalloc(len + 1);
    memcpy(copy, text, len);
    copy[len] = '\0';
    char *save = copy;
    while (save && *save && *n < MAX_PARAMS) {
        char *amp = strchr(save, '&');
        if (amp) *amp = '\0';
        char *eq = strchr(save, '=');
        if (eq) *eq = '\0';
        char *name = xstrdup(save), *value = xstrdup(eq ? eq + 1 : "");
        url_decode(name); url_decode(value);
        if (*name) { out[*n].name = name; out[*n].value = value; (*n)++; }
        else { free(name); free(value); }
        save = amp ? amp + 1 : NULL;
    }
    free(copy);
}

static const char *memfind(const char *hay, size_t hlen, const char *needle, size_t nlen) {
    if (nlen == 0 || hlen < nlen) return NULL;
    for (size_t i = 0; i + nlen <= hlen; i++) if (memcmp(hay + i, needle, nlen) == 0) return hay + i;
    return NULL;
}

/* A file upload arrives as "multipart/form-data": the body is split into parts
   by a boundary line, and each part has its own little headers. */
static void parse_multipart(Request *r) {
    const char *b = strstr(r->content_type, "boundary=");
    if (!b) return;
    char boundary[200];
    snprintf(boundary, sizeof boundary, "--%s", b + 9);
    char *semi = strchr(boundary, ';'); if (semi) *semi = '\0';
    size_t blen = strlen(boundary);
    const char *p = r->body, *end = r->body + r->body_len;
    p = memfind(p, (size_t)(end - p), boundary, blen);
    while (p && p + blen < end && r->nform < MAX_PARAMS) {
        p += blen;
        if (p + 2 <= end && p[0] == '-' && p[1] == '-') break;          /* last boundary */
        if (p + 2 <= end && p[0] == '\r' && p[1] == '\n') p += 2;
        const char *hend = memfind(p, (size_t)(end - p), "\r\n\r\n", 4);
        if (!hend) break;
        char headers[1024];
        size_t hl = (size_t)(hend - p) < sizeof headers - 1 ? (size_t)(hend - p) : sizeof headers - 1;
        memcpy(headers, p, hl); headers[hl] = '\0';
        const char *data = hend + 4;
        const char *next = memfind(data, (size_t)(end - data), boundary, blen);
        if (!next) break;
        size_t dlen = (size_t)(next - data);
        if (dlen >= 2 && data[dlen - 2] == '\r' && data[dlen - 1] == '\n') dlen -= 2;
        char name[64] = "", fname[200] = "", ftype[100] = "";
        const char *n = strstr(headers, "name=\"");
        if (n) { n += 6; const char *q = strchr(n, '"'); if (q) snprintf(name, sizeof name, "%.*s", (int)(q - n), n); }
        const char *f = strstr(headers, "filename=\"");
        if (f) { f += 10; const char *q = strchr(f, '"'); if (q) snprintf(fname, sizeof fname, "%.*s", (int)(q - f), f); }
        const char *ct = strstr(headers, "Content-Type:");
        if (!ct) ct = strstr(headers, "content-type:");
        if (ct) { ct += 13; while (*ct == ' ') ct++; snprintf(ftype, sizeof ftype, "%.*s", (int)strcspn(ct, "\r\n"), ct); }
        if (f) {                                   /* a file field */
            if (fname[0] && dlen > 0) {
                copy_field(r->file_field, sizeof r->file_field, name);
                copy_field(r->file_name, sizeof r->file_name, fname);
                copy_field(r->file_type, sizeof r->file_type, ftype[0] ? ftype : "application/octet-stream");
                r->file_data = data; r->file_len = dlen;
            }
        } else if (name[0]) {                      /* a normal text field */
            char *v = xmalloc(dlen + 1);
            memcpy(v, data, dlen); v[dlen] = '\0';
            r->form[r->nform].name = xstrdup(name);
            r->form[r->nform].value = v;
            r->nform++;
        }
        p = next;
    }
}

static void read_cookie(const char *cookies, const char *name, char *out, size_t size) {
    size_t n = strlen(name);
    const char *c = cookies;
    while (c && *c) {
        while (*c == ' ' || *c == ';') c++;
        if (strncmp(c, name, n) == 0 && c[n] == '=') {
            c += n + 1;
            size_t len = strcspn(c, ";");
            if (len >= size) len = size - 1;
            memcpy(out, c, len); out[len] = '\0';
            url_decode(out);
            return;
        }
        c = strchr(c, ';');
    }
}

/* ── Writing responses ───────────────────────────────────────────────── */
void res_redirect(Response *res, const char *url) {
    res->status = 303;                         /* "See Other": go to this page next */
    copy_field(res->location, sizeof res->location, url);
}
void res_cookie(Response *res, const char *name, const char *value, int max_age_s) {
    if (res->ncookies >= 6) return;
    Buf v; buf_init(&v); buf_url(&v, value);
    snprintf(res->cookies[res->ncookies++], sizeof res->cookies[0],
             "%s=%s; Path=/; Max-Age=%d; HttpOnly; SameSite=Lax", name, v.s, max_age_s);
    buf_free(&v);
}
void res_flash(Response *res, const char *message) { res_cookie(res, "flash", message, 60); }
void res_text(Response *res, int status, const char *type, const char *text) {
    res->status = status;
    copy_field(res->content_type, sizeof res->content_type, type);
    res->body.len = 0; res->body.s[0] = '\0';
    buf_add(&res->body, text);
}

static const char *status_text(int s) {
    switch (s) {
        case 200: return "OK"; case 303: return "See Other"; case 400: return "Bad Request";
        case 401: return "Unauthorized"; case 403: return "Forbidden"; case 404: return "Not Found";
        case 413: return "Payload Too Large"; default: return "Internal Server Error";
    }
}

static void send_all(sock_t s, const char *data, size_t len) {
    while (len > 0) {
        int chunk = len > 65536 ? 65536 : (int)len;
        int sent = (int)send(s, data, chunk, 0);
        if (sent <= 0) return;
        data += sent; len -= (size_t)sent;
    }
}

static void send_response(sock_t s, Response *res) {
    FILE *f = NULL;
    long long flen = 0;
    if (res->file_path[0]) {
        f = fopen(res->file_path, "rb");
        if (!f) { res_text(res, 404, "text/plain; charset=utf-8", "File not found"); res->file_path[0] = '\0'; }
        else { fseek(f, 0, SEEK_END); flen = ftell(f); fseek(f, 0, SEEK_SET); }
    }
    Buf h; buf_init(&h);
    buf_printf(&h, "HTTP/1.1 %d %s\r\n", res->status, status_text(res->status));
    buf_printf(&h, "Content-Type: %s\r\n", res->content_type[0] ? res->content_type : "text/html; charset=utf-8");
    buf_printf(&h, "Content-Length: %lld\r\n", f ? flen : (long long)res->body.len);
    if (res->location[0]) buf_printf(&h, "Location: %s\r\n", res->location);
    for (int i = 0; i < res->ncookies; i++) buf_printf(&h, "Set-Cookie: %s\r\n", res->cookies[i]);
    if (res->download_name[0]) {
        buf_add(&h, "Content-Disposition: attachment; filename=\"");
        for (const char *c = res->download_name; *c; c++) if (*c != '"' && (unsigned char)*c >= 32) buf_addn(&h, c, 1);
        buf_add(&h, "\"\r\n");
    }
    buf_add(&h, res->no_store ? "Cache-Control: no-store\r\n" : "Cache-Control: no-cache\r\n");
    buf_add(&h, "X-Content-Type-Options: nosniff\r\nConnection: close\r\n\r\n");
    send_all(s, h.s, h.len);
    buf_free(&h);
    if (f) {
        char chunk[65536];
        size_t n;
        while ((n = fread(chunk, 1, sizeof chunk, f)) > 0) send_all(s, chunk, n);
        fclose(f);
    } else {
        send_all(s, res->body.s, res->body.len);
    }
}

/* ── Reading one request ─────────────────────────────────────────────── */
static int recv_some(sock_t s, char *buf, size_t n) { return (int)recv(s, buf, (int)n, 0); }

static int read_request(sock_t s, Request *r, Response *res) {
    char *head = xmalloc(MAX_HEADER + 1);
    size_t got = 0;
    char *end = NULL;
    while (got < MAX_HEADER) {
        int n = recv_some(s, head + got, MAX_HEADER - got);
        if (n <= 0) { free(head); return 0; }
        got += (size_t)n;
        head[got] = '\0';
        if ((end = strstr(head, "\r\n\r\n")) != NULL) break;
    }
    if (!end) { free(head); return 0; }
    size_t header_len = (size_t)(end - head) + 4;

    /* Request line: GET /path?query HTTP/1.1 */
    char target[2600] = "";
    if (sscanf(head, "%7s %2599s", r->method, target) != 2) { free(head); return 0; }
    char *qm = strchr(target, '?');
    if (qm) { *qm = '\0'; copy_field(r->query_raw, sizeof r->query_raw, qm + 1); }
    copy_field(r->path, sizeof r->path, target);
    url_decode(r->path);
    if (r->query_raw[0]) parse_pairs(r->query_raw, strlen(r->query_raw), r->query, &r->nquery);

    /* Headers we care about */
    long long content_length = 0;
    char *line = strstr(head, "\r\n") + 2;
    while (line < end) {
        char *eol = strstr(line, "\r\n");
        *eol = '\0';
        char *colon = strchr(line, ':');
        if (colon) {
            *colon = '\0';
            char *v = colon + 1; while (*v == ' ') v++;
            for (char *c = line; *c; c++) *c = (char)tolower((unsigned char)*c);
            if (strcmp(line, "content-length") == 0) content_length = atoll(v);
            else if (strcmp(line, "content-type") == 0) copy_field(r->content_type, sizeof r->content_type, v);
            else if (strcmp(line, "cookie") == 0) {
                read_cookie(v, "sid", r->cookie_sid, sizeof r->cookie_sid);
                read_cookie(v, "admin", r->cookie_admin, sizeof r->cookie_admin);
                read_cookie(v, "flash", r->cookie_flash, sizeof r->cookie_flash);
            }
        }
        line = eol + 2;
    }

    /* Body (form fields or an uploaded file) */
    if (content_length > MAX_BODY) {
        res_text(res, 413, "text/html; charset=utf-8", "<h1>That upload is too big</h1><p>The limit is 15 MB. <a href=\"/resources\">Back to the Resource Hub</a></p>");
        free(head);
        return -1;
    }
    if (content_length > 0) {
        r->body = xmalloc((size_t)content_length + 1);
        size_t have = got - header_len;
        if (have > (size_t)content_length) have = (size_t)content_length;
        memcpy(r->body, head + header_len, have);
        while (have < (size_t)content_length) {
            int n = recv_some(s, r->body + have, (size_t)content_length - have);
            if (n <= 0) break;
            have += (size_t)n;
        }
        r->body_len = have;
        r->body[have] = '\0';
        if (strstr(r->content_type, "application/x-www-form-urlencoded")) parse_pairs(r->body, r->body_len, r->form, &r->nform);
        else if (strstr(r->content_type, "multipart/form-data")) parse_multipart(r);
    }
    free(head);
    return 1;
}

static void free_request(Request *r) {
    for (int i = 0; i < r->nquery; i++) { free(r->query[i].name); free(r->query[i].value); }
    for (int i = 0; i < r->nform; i++) { free(r->form[i].name); free(r->form[i].value); }
    free(r->body);
}

/* The address other devices on the same Wi-Fi can use to reach us. */
void http_local_ip(char *out, size_t n) {
    snprintf(out, n, "%s", "");
#ifdef _WIN32
    WSADATA wsa; WSAStartup(MAKEWORD(2, 2), &wsa);
#endif
    sock_t s = socket(AF_INET, SOCK_DGRAM, 0);
    if (s == BAD_SOCKET) return;
    struct sockaddr_in a; memset(&a, 0, sizeof a);
    a.sin_family = AF_INET; a.sin_port = htons(53);
    a.sin_addr.s_addr = inet_addr("8.8.8.8");          /* nothing is sent: this only picks a route */
    if (connect(s, (struct sockaddr *)&a, sizeof a) == 0) {
        struct sockaddr_in me; socklen_t len = sizeof me;
        if (getsockname(s, (struct sockaddr *)&me, &len) == 0) snprintf(out, n, "%s", inet_ntoa(me.sin_addr));
    }
    CLOSE_SOCKET(s);
}

/* ── The main loop ───────────────────────────────────────────────────── */
int http_serve(int port, Handler handler) {
#ifdef _WIN32
    WSADATA wsa;
    if (WSAStartup(MAKEWORD(2, 2), &wsa) != 0) { fprintf(stderr, "Could not start Windows networking\n"); return 1; }
#else
    signal(SIGPIPE, SIG_IGN);                     /* a closed browser tab must not stop us */
#endif
    sock_t server = socket(AF_INET, SOCK_STREAM, 0);
    if (server == BAD_SOCKET) { fprintf(stderr, "Could not create a socket\n"); return 1; }
    int yes = 1;
    setsockopt(server, SOL_SOCKET, SO_REUSEADDR, (const char *)&yes, sizeof yes);
    struct sockaddr_in addr;
    memset(&addr, 0, sizeof addr);
    addr.sin_family = AF_INET;
    addr.sin_addr.s_addr = htonl(INADDR_ANY);      /* accept visitors from other devices too */
    addr.sin_port = htons((unsigned short)port);
    if (bind(server, (struct sockaddr *)&addr, sizeof addr) != 0) {
        fprintf(stderr, "\n  Port %d is already in use. Is the server already running in another window?\n"
                        "  Stop it there, or start this one on another port:  ./kmutt-server 8081\n\n", port);
        return 1;
    }
    listen(server, 32);

    for (;;) {
        struct sockaddr_in client;
        socklen_t clen = sizeof client;
        sock_t s = accept(server, (struct sockaddr *)&client, &clen);
        if (s == BAD_SOCKET) continue;
#ifdef _WIN32
        DWORD timeout = 15000;
#else
        struct timeval timeout = { 15, 0 };
#endif
        setsockopt(s, SOL_SOCKET, SO_RCVTIMEO, (const char *)&timeout, sizeof timeout);

        Request req; Response res;
        memset(&req, 0, sizeof req);
        memset(&res, 0, sizeof res);
        buf_init(&res.body);
        res.status = 200;
        snprintf(req.client_ip, sizeof req.client_ip, "%s", inet_ntoa(client.sin_addr));
        int ok = read_request(s, &req, &res);
        if (ok == 1) handler(&req, &res);
        if (ok != 0) send_response(s, &res);
        free_request(&req);
        buf_free(&res.body);
        CLOSE_SOCKET(s);
    }
}
