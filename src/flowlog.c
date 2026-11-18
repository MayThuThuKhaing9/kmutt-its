/* flowlog.c — see flowlog.h (Owner: Yuri) */
#include "flowlog.h"

static LogEntry entries[LOG_KEEP];
static int total = 0;                 /* how many requests have been logged so far */
static LogEntry *cur = NULL;          /* the request being handled right now       */

void flow_begin(const Request *req) {
    cur = &entries[total % LOG_KEEP];
    memset(cur, 0, sizeof *cur);
    cur->id = ++total;
    cur->time = now_s();
    copy_field(cur->method, sizeof cur->method, req->method);
    if (req->query_raw[0]) snprintf(cur->path, sizeof cur->path, "%.200s?%.180s", req->path, req->query_raw);
    else copy_field(cur->path, sizeof cur->path, req->path);

    /* Show which form fields arrived, but never a password. */
    Buf f; buf_init(&f);
    for (int i = 0; i < req->nform; i++) {
        const char *n = req->form[i].name, *v = req->form[i].value;
        int secret = strstr(n, "password") || strcmp(n, "key") == 0;
        buf_printf(&f, "%s%s=", i ? ", " : "", n);
        if (secret) buf_add(&f, "••••••");
        else { char shortv[70]; copy_field(shortv, sizeof shortv, v); buf_add(&f, shortv); if (strlen(v) > 68) buf_add(&f, "…"); }
    }
    if (req->file_len) buf_printf(&f, "%sfile=%s (%zu bytes)", req->nform ? ", " : "", req->file_name, req->file_len);
    copy_field(cur->fields, sizeof cur->fields, f.s);
    buf_free(&f);
}

void flow_handler(const char *name) { if (cur) copy_field(cur->handler, sizeof cur->handler, name); }
void flow_user(const char *name) { if (cur) copy_field(cur->user, sizeof cur->user, name); }

void flow(const char *fmt, ...) {
    if (!cur || cur->nsteps >= LOG_STEPS) return;
    va_list ap;
    va_start(ap, fmt);
    vsnprintf(cur->steps[cur->nsteps++], sizeof cur->steps[0], fmt, ap);
    va_end(ap);
}

void flow_end(const Response *res, double ms) {
    if (!cur) return;
    cur->status = res->status;
    cur->ms = ms;
    if (res->status == 303) snprintf(cur->result, sizeof cur->result, "%d → %.250s", res->status, res->location);
    else if (res->file_path[0]) snprintf(cur->result, sizeof cur->result, "%d, file sent", res->status);
    else snprintf(cur->result, sizeof cur->result, "%d, %.1f KB of %s", res->status, res->body.len / 1024.0,
                  strstr(res->content_type, "json") ? "JSON" : strstr(res->content_type, "plain") ? "text" : "HTML");

    /* Print to the terminal too, so the presenter can show it there. */
    char t[40]; time_str(cur->time, t, sizeof t);
    printf("%s  %-4s %-40.40s %3d  %5.1f ms  %s  %s\n", t + 13, cur->method, cur->path, cur->status, cur->ms,
           cur->handler[0] ? cur->handler : "-", cur->user);
    for (int i = 0; i < cur->nsteps; i++) printf("            · %s\n", cur->steps[i]);
    fflush(stdout);
    cur = NULL;
}

int flow_entries(const LogEntry **out, int max) {
    int n = total < LOG_KEEP ? total : LOG_KEEP;
    if (n > max) n = max;
    for (int i = 0; i < n; i++) out[i] = &entries[(total - 1 - i) % LOG_KEEP];
    return n;
}
int flow_total(void) { return total; }
