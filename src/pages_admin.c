/*
 * pages_admin.c — "Behind the scenes": watch the C backend work live (Owner: Yuri + Huffle)
 *
 *   GET  /admin             architecture, live request log, database tables
 *   GET  /admin/live        just the request log (live.js asks every 2 seconds)
 *   GET  /admin/raw?table=  the real text file from the data/ folder
 *   GET  /api/me, /api/attempts, /api/stats   the same data as JSON
 *
 * Protected by the admin key (printed in the terminal when the server starts).
 */
#include "pages.h"

char ADMIN_KEY[64] = "kmutt-admin";
static char admin_token[33] = "";
extern long long SERVER_STARTED;

int admin_ok(const Request *req) { return admin_token[0] && streq(req->cookie_admin, admin_token); }

void handle_admin_login(Request *req, Response *res) {
    flow_handler("handle_admin_login()");
    const char *key = f_get(req, "key");
    if (!key || !streq(key, ADMIN_KEY)) {
        flow("check failed: wrong admin key");
        res_flash(res, "That admin key isn't right. It is printed in the terminal where the server is running.");
        res_redirect(res, "/admin");
        return;
    }
    if (!admin_token[0]) random_hex(admin_token, 16);
    res_cookie(res, "admin", admin_token, 7 * 86400);
    flow("auth: admin key correct → cookie \"admin\" set for 7 days");
    res_redirect(res, "/admin");
}
void handle_admin_logout(Request *req, Response *res) {
    (void)req;
    flow_handler("handle_admin_logout()");
    res_cookie(res, "admin", "", 0);
    res_redirect(res, "/");
}

/* The request log as HTML. Used inside /admin and alone by /admin/live. */
static void render_log(Buf *b) {
    const LogEntry *list[LOG_KEEP];
    int n = flow_entries(list, 40);
    buf_printf(b, "<p class=\"small muted\"><span class=\"live-dot\"></span>%d requests handled since the server started. Newest first; click one to see every step.</p><div class=\"log\">", flow_total());
    for (int i = 0; i < n; i++) {
        const LogEntry *e = list[i];
        char t[40]; time_str(e->time, t, sizeof t);
        buf_printf(b, "<details data-id=\"%d\"><summary><span class=\"m %s\">%s</span><span class=\"p\">", e->id, e->method, e->method);
        buf_html(b, e->path);
        buf_printf(b, "</span><span class=\"%s\">%d</span><span class=\"s\">%s · %.1f ms", e->status < 400 ? "code-ok" : "code-bad", e->status, t + 13, e->ms);
        if (e->user[0]) { buf_add(b, " · "); buf_html(b, e->user); }
        buf_add(b, "</span></summary>");
        buf_add(b, "<div class=\"fields\">Handled by <b>"); buf_html(b, e->handler[0] ? e->handler : "static file server");
        buf_add(b, "</b>");
        if (e->fields[0]) { buf_add(b, " · form data: <code>"); buf_html(b, e->fields); buf_add(b, "</code>"); }
        buf_add(b, " · answer: "); buf_html(b, e->result); buf_add(b, "</div><ol>");
        for (int s = 0; s < e->nsteps; s++) { buf_add(b, "<li>"); buf_html(b, e->steps[s]); buf_add(b, "</li>"); }
        if (!e->nsteps) buf_add(b, "<li>(no extra steps: the page was built straight from memory)</li>");
        buf_add(b, "</ol></details>");
    }
    if (!n) buf_add(b, "<p class=\"muted\">No requests yet. Open the site in another tab and click around.</p>");
    buf_add(b, "</div>");
}

void handle_admin_live(Request *req, Response *res) {
    if (!admin_ok(req)) { res_text(res, 403, "text/plain; charset=utf-8", "Admin key needed"); return; }
    res->no_store = 1;
    render_log(&res->body);
}

static void admin_key_page(Request *req, Response *res, Me *me) {
    Buf *b = &res->body;
    page_start(b, req, res, "Behind the scenes", "", me);
    buf_add(b, "<div class=\"wrap page\"><div class=\"auth\"><div class=\"panel\"><h1>Behind the scenes</h1>"
               "<p>See every request travel through our C server and into the database, live. Type the admin key to continue.</p>"
               "<form method=\"post\" action=\"/admin/login\" class=\"stack\"><div class=\"field\"><label for=\"key\">Admin key</label>"
               "<input class=\"input\" id=\"key\" name=\"key\" type=\"password\" required autocomplete=\"off\"></div>"
               "<button class=\"btn btn-primary\">Open</button></form>"
               "<p class=\"small muted\" style=\"margin-top:16px\">The key is printed in the terminal when the server starts. "
               "Team members can change it with the ADMIN_KEY setting (see README).</p></div></div></div>");
    page_end(b, NULL);
}

static void table_head(Buf *b, const char *title, const char *table, int count, const char *cols) {
    buf_printf(b, "<section class=\"panel\"><h3>%s <span class=\"pill\">%d rows</span></h3><p class=\"small muted\">File: <code>%s</code> · "
                  "<a href=\"/admin/raw?table=%s\">View the raw file</a></p><div class=\"table-scroll\"><table class=\"data\"><thead><tr>%s</tr></thead><tbody>",
               title, count, db_file_path(table), table, cols);
}
static void table_end(Buf *b, int shown, int total) {
    buf_add(b, "</tbody></table></div>");
    if (total > shown) buf_printf(b, "<p class=\"small muted\">Showing the newest %d of %d.</p>", shown, total);
    buf_add(b, "</section>");
}

void handle_admin(Request *req, Response *res) {
    flow_handler("handle_admin()");
    Me *me = me_load(req);
    if (!admin_ok(req)) { admin_key_page(req, res, me); return; }
    Buf *b = &res->body;
    long long up = now_s() - SERVER_STARTED;
    page_start(b, req, res, "Behind the scenes", "", me);
    buf_add(b, "<div class=\"wrap page\"><div class=\"page-head\"><h1>Behind the scenes</h1><p class=\"lead\">This page shows the backend of our website: "
               "a web server written in C that builds every page, checks every answer and saves everything in plain text files.</p></div>");

    /* 1. How a request travels */
    buf_add(b, "<section class=\"panel\"><h2>How one click travels</h2><div class=\"flow-diagram\">"
               "<div class=\"flow-box\"><b>Browser</b><span>You click a button. The browser sends a request: GET or POST, a path, form fields, cookies.</span></div><div class=\"flow-arrow\" aria-hidden=\"true\">→</div>"
               "<div class=\"flow-box\"><b>http.c</b><span>Our C server reads the request from the network socket and decodes the form fields and cookies.</span></div><div class=\"flow-arrow\" aria-hidden=\"true\">→</div>"
               "<div class=\"flow-box\"><b>main.c → pages_*.c</b><span>The path picks a handler function, e.g. /test/check → handle_test_check().</span></div><div class=\"flow-arrow\" aria-hidden=\"true\">→</div>"
               "<div class=\"flow-box\"><b>quiz.c · gamify.c · tracker.c</b><span>The formulas: grading, XP, level, streak, badges, mastery.</span></div><div class=\"flow-arrow\" aria-hidden=\"true\">→</div>"
               "<div class=\"flow-box\"><b>db.c → data/*.txt</b><span>New records are added as one line in a text file. The C code then sends back HTML.</span></div>"
               "</div>");
    buf_printf(b, "<p class=\"small muted\">Server running for %lldh %02lldm · %d questions loaded from <code>content/questions.txt</code> · "
                  "<a href=\"/admin/logout\">Leave admin view</a></p></section>", up / 3600, (up / 60) % 60, NQ);

    /* 2. Live log */
    buf_add(b, "<section class=\"panel\"><h2>Live request log</h2><p>Open the website in a second tab (or on your phone) and use it. Each request appears here within 2 seconds, "
               "with every step the C code took. The same lines are printed in the terminal.</p><div id=\"live\">");
    render_log(b);
    buf_add(b, "</div></section>");

    /* 3. The database */
    buf_add(b, "<h2 style=\"margin-top:32px\">The database</h2><p class=\"muted\">Each table is a text file with one record per line and TAB between the fields. "
               "Passwords are never stored: only a salt and a SHA-256 hash.</p><div class=\"stack\">");
    int shown = 0;
    table_head(b, "Users", "users", nusers, "<th>id</th><th>name</th><th>email</th><th>salt</th><th>password hash</th><th>joined</th>");
    for (int i = nusers - 1; i >= 0 && shown < 10; i--, shown++) {
        char d[40]; date_str(users[i].created, d, sizeof d);
        buf_add(b, "<tr><td>"); buf_html(b, users[i].id); buf_add(b, "</td><td>"); buf_html(b, users[i].name); buf_add(b, "</td><td>"); buf_html(b, users[i].email);
        buf_printf(b, "</td><td><code>%.8s…</code></td><td><code>%.12s…</code></td><td>%s</td></tr>", users[i].salt, users[i].hash, d);
    }
    table_end(b, shown, nusers);

    shown = 0;
    table_head(b, "Logins (sessions)", "sessions", nsessions, "<th>token</th><th>user id</th><th>logged in</th>");
    for (int i = nsessions - 1; i >= 0 && shown < 8; i--, shown++) {
        char d[40]; time_str(sessions[i].created, d, sizeof d);
        buf_printf(b, "<tr><td><code>%.6s••••••</code></td><td>", sessions[i].token); buf_html(b, sessions[i].user_id); buf_printf(b, "</td><td>%s</td></tr>", d);
    }
    table_end(b, shown, nsessions);

    shown = 0;
    table_head(b, "Test attempts", "attempts", nattempts, "<th>id</th><th>user</th><th>test</th><th>level</th><th class=\"num\">score</th><th class=\"num\">worth</th><th class=\"num\">XP added</th><th>finished</th>");
    for (int i = nattempts - 1; i >= 0 && shown < 12; i--, shown++) {
        const Attempt *a = &attempts[i];
        char d[40]; time_str(a->finished, d, sizeof d);
        buf_printf(b, "<tr><td>%s</td><td>%s</td><td>", a->id, a->user_id);
        if (streq(a->kind, "quiz")) buf_printf(b, "%s quiz %d", a->subject, a->quiz_no); else buf_html(b, a->topic);
        buf_printf(b, "</td><td>%s</td><td class=\"num\">%d/%d</td><td class=\"num\">%d</td><td class=\"num\">+%d</td><td>%s</td></tr>",
                   a->difficulty, a->correct, a->total, a->points_raw, a->points_awarded, d);
    }
    table_end(b, shown, nattempts);

    shown = 0;
    table_head(b, "Focus sessions", "focus", nfocus, "<th>user</th><th class=\"num\">minutes</th><th class=\"num\">XP</th><th>started</th>");
    for (int i = nfocus - 1; i >= 0 && shown < 10; i--, shown++) {
        char d[40]; time_str(focus[i].started, d, sizeof d);
        buf_printf(b, "<tr><td>%s</td><td class=\"num\">%d</td><td class=\"num\">%d</td><td>%s</td></tr>", focus[i].user_id, focus[i].minutes, focus_session_xp(focus[i].minutes), d);
    }
    table_end(b, shown, nfocus);

    shown = 0;
    table_head(b, "Resource Hub", "resources", nresources, "<th>id</th><th>title</th><th>code</th><th>type</th><th>file or link</th><th class=\"num\">bytes</th>");
    for (int i = nresources - 1; i >= 0 && shown < 10; i--, shown++) {
        const Resource *r = &resources[i];
        buf_printf(b, "<tr><td>%s</td><td>", r->id); buf_html(b, r->title); buf_add(b, "</td><td>"); buf_html(b, r->course_code);
        buf_printf(b, "</td><td>%s</td><td>", r->category); buf_html(b, r->target); buf_printf(b, "</td><td class=\"num\">%lld</td></tr>", r->file_size);
    }
    table_end(b, shown, nresources);

    shown = 0;
    table_head(b, "Avatar picks", "avatars", navatar_picks, "<th>user</th><th>avatar</th><th>chosen</th>");
    for (int i = navatar_picks - 1; i >= 0 && shown < 10; i--, shown++) {
        char d[40]; time_str(avatar_picks[i].chosen, d, sizeof d);
        buf_printf(b, "<tr><td>%s</td><td>", avatar_picks[i].user_id); buf_html(b, avatar_picks[i].avatar); buf_printf(b, "</td><td>%s</td></tr>", d);
    }
    table_end(b, shown, navatar_picks);
    buf_add(b, "</div>");

    /* 4. JSON API */
    buf_add(b, "<section class=\"panel\" style=\"margin-top:22px\"><h2>Try the JSON API</h2><p>The same C data can be read as JSON, which is how other programs (or a future mobile app) could use our backend. "
               "Open these in a new tab:</p><ul><li><a href=\"/api/stats\" target=\"_blank\">/api/stats</a>: counts for the whole site</li>"
               "<li><a href=\"/api/me\" target=\"_blank\">/api/me</a>: your XP, level, streak, badges and mastery (log in first)</li>"
               "<li><a href=\"/api/attempts\" target=\"_blank\">/api/attempts</a>: your test attempts</li></ul></section></div>");
    page_end(b, "/js/live.js");
}

/* The real text file, so people can see that the database is just text. */
void handle_admin_raw(Request *req, Response *res) {
    flow_handler("handle_admin_raw()");
    Me *me = me_load(req);
    if (!admin_ok(req)) { admin_key_page(req, res, me); return; }
    const char *table = q_get(req, "table");
    const char *ok[6] = { "users", "sessions", "attempts", "focus", "resources", "avatars" };
    int valid = 0; for (int i = 0; i < 6; i++) if (streq(table, ok[i])) valid = 1;
    if (!valid) { handle_not_found(req, res); return; }
    FILE *fp = fopen(db_file_path(table), "rb");
    Buf text; buf_init(&text);
    long long bytes = 0;
    int lines = 0;
    if (fp) {
        char line[8192];
        while (fgets(line, sizeof line, fp) && lines < 300) {
            bytes += (long long)strlen(line);
            if (streq(table, "sessions") && line[0] != '#') {          /* hide login tokens */
                char *tab = strchr(line, '\t');
                if (tab && tab - line > 6) { memset(line + 6, '*', 10); memmove(line + 16, tab, strlen(tab) + 1); }
            }
            buf_add(&text, line);
            lines++;
        }
        fclose(fp);
    }
    flow("file: read %d lines of %s to show them", lines, db_file_path(table));
    Buf *b = &res->body;
    page_start(b, req, res, "Raw file", "", me);
    buf_printf(b, "<div class=\"wrap page\"><p><a href=\"/admin\">← Behind the scenes</a></p><div class=\"page-head\"><h1><code>%s</code></h1>"
                  "<p class=\"lead\">This is the actual file our C code reads and writes. The first line names the columns; after that, one line is one record, "
                  "with a TAB between fields.%s</p></div><pre class=\"raw\">", db_file_path(table), streq(table, "sessions") ? " Login tokens are partly hidden here." : "");
    buf_html(b, text.s);
    buf_printf(b, "</pre><p class=\"small muted\">%d lines%s.</p></div>", lines, lines >= 300 ? " (first 300 shown)" : "");
    buf_free(&text);
    (void)bytes;
    page_end(b, NULL);
}

/* ── JSON API ────────────────────────────────────────────────────────── */
static void json_start(Response *res) { res->no_store = 1; copy_field(res->content_type, sizeof res->content_type, "application/json; charset=utf-8"); }

void handle_api_stats(Request *req, Response *res) {
    (void)req;
    flow_handler("handle_api_stats()");
    json_start(res);
    buf_printf(&res->body, "{\n  \"server\": \"KMUTT ITS, written in C\",\n  \"uptime_seconds\": %lld,\n  \"requests_handled\": %d,\n  \"questions\": %d,\n"
                           "  \"users\": %d,\n  \"attempts\": %d,\n  \"focus_sessions\": %d,\n  \"resources\": %d\n}\n",
               now_s() - SERVER_STARTED, flow_total(), NQ, nusers, nattempts, nfocus, nresources);
}

void handle_api_me(Request *req, Response *res) {
    flow_handler("handle_api_me()");
    Me *me = me_load(req);
    json_start(res);
    if (!me->user) { res->status = 401; buf_add(&res->body, "{ \"error\": \"Log in first\" }\n"); return; }
    const Profile *p = &me->profile;
    Buf *b = &res->body;
    buf_add(b, "{\n  \"name\": "); buf_json(b, me->user->name);
    buf_printf(b, ",\n  \"xp\": %d,\n  \"test_xp\": %d,\n  \"focus_xp\": %d,\n  \"level\": %d,\n  \"xp_to_next_level\": %d,\n  \"avatar_pieces\": %d,\n"
                  "  \"streak\": %d,\n  \"best_streak\": %d,\n  \"tests_done\": %d,\n  \"focus_sessions\": %d,\n  \"badges\": [",
               p->xp, p->test_xp, p->focus_xp, p->level, p->to_next, p->level, p->streak, p->best_streak, me->na, me->nf);
    Badge bd[NBADGES]; badges_compute(bd, me->att, me->na, me->foc, me->nf);
    for (int i = 0; i < NBADGES; i++)
        buf_printf(b, "%s\n    { \"id\": \"%s\", \"earned\": %s, \"progress\": \"%d/%d\" }", i ? "," : "", bd[i].id, bd[i].earned ? "true" : "false", bd[i].have, bd[i].need);
    buf_add(b, "\n  ],\n  \"mastery\": [");
    TopicStat st[NTOPICS]; topic_stats(st, me->att, me->na);
    for (int i = 0; i < NTOPICS; i++)
        buf_printf(b, "%s\n    { \"topic\": \"%s\", \"answered\": %d, \"mastery\": %d, \"label\": \"%s\" }", i ? "," : "", st[i].topic_id, st[i].answered, st[i].mastery, st[i].label);
    char reason[160]; int r = recommend(st, reason, sizeof reason);
    buf_printf(b, "\n  ],\n  \"recommended_review\": \"%s (%s)\"\n}\n", st[r].subject_name, st[r].topic_name);
}

void handle_api_attempts(Request *req, Response *res) {
    flow_handler("handle_api_attempts()");
    Me *me = me_load(req);
    json_start(res);
    if (!me->user) { res->status = 401; buf_add(&res->body, "{ \"error\": \"Log in first\" }\n"); return; }
    Buf *b = &res->body;
    buf_add(b, "[");
    for (int i = 0; i < me->na; i++) {
        const Attempt *a = me->att[i];
        char d[40]; time_str(a->finished, d, sizeof d);
        buf_printf(b, "%s\n  { \"id\": \"%s\", \"kind\": \"%s\", \"subject\": \"%s\", \"topic\": \"%s\", \"quiz\": %d, \"difficulty\": \"%s\", "
                      "\"correct\": %d, \"total\": %d, \"points\": %d, \"xp_added\": %d, \"finished\": \"%s\" }",
                   i ? "," : "", a->id, a->kind, a->subject, a->topic, a->quiz_no, a->difficulty, a->correct, a->total, a->points_raw, a->points_awarded, d);
    }
    buf_add(b, me->na ? "\n]\n" : "]\n");
}
