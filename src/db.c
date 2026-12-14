/* db.c — see db.h (Owner: Yuri) */
#include "db.h"
#include "flowlog.h"
#include <sys/stat.h>
#ifdef _WIN32
  #include <direct.h>
  #define MKDIR(p) _mkdir(p)
#else
  #define MKDIR(p) mkdir(p, 0755)
#endif

User     *users = NULL;     int nusers = 0;     static int cap_users = 0;
Session  *sessions = NULL;  int nsessions = 0;  static int cap_sessions = 0;
Attempt  *attempts = NULL;  int nattempts = 0;  static int cap_attempts = 0;
Focus    *focus = NULL;     int nfocus = 0;     static int cap_focus = 0;
Resource *resources = NULL; int nresources = 0; static int cap_resources = 0;
AvatarPick *avatar_picks = NULL; int navatar_picks = 0; static int cap_avatar_picks = 0;

#define GROW(arr, n, cap) do { if ((n) >= (cap)) { (cap) = (cap) ? (cap) * 2 : 64; (arr) = xrealloc((arr), sizeof *(arr) * (size_t)(cap)); } } while (0)

const char *db_file_path(const char *table) {
    static char path[80];
    snprintf(path, sizeof path, "data/%s.txt", table);
    return path;
}
void db_upload_path(const char *id, char *out, size_t n) {
    char safe[40]; size_t j = 0;
    for (size_t i = 0; id[i] && j + 1 < sizeof safe; i++) {
        char c = id[i];
        if ((c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || (c >= '0' && c <= '9') || c == '_') safe[j++] = c;
    }
    safe[j] = '\0';
    snprintf(out, n, "data/uploads/%s", safe);
}

/* ── Reading a line of TAB-separated fields ──────────────────────────── */
static int split_tabs(char *line, char **fields, int max) {
    int n = 0;
    line[strcspn(line, "\r\n")] = '\0';
    if (!*line || *line == '#') return 0;
    fields[n++] = line;
    for (char *p = line; *p && n < max; p++) if (*p == '\t') { *p = '\0'; fields[n++] = p + 1; }
    return n;
}

/* Each table file starts with a header line naming the columns. */
static const char *HEADER_USERS     = "# id\tname\temail\tsalt\tpassword_hash\tcreated\n";
static const char *HEADER_SESSIONS  = "# token\tuser_id\tcreated\n";
static const char *HEADER_ATTEMPTS  = "# id\tuser_id\tkind\tsubject\ttopic\tquiz_no\tdifficulty\tstarted\tfinished\ttotal\tcorrect\tpoints_raw\tpoints_awarded\tanswers\n";
static const char *HEADER_FOCUS     = "# user_id\tstarted\tminutes\n";
static const char *HEADER_AVATARS   = "# user_id\tavatar\tchosen\n";
static const char *HEADER_RESOURCES = "# id\ttitle\tsubject\tcourse_code\tcategory\tkind\tfile_or_link\tfile_type\tfile_size\tuploaded_by\tuploader_name\tcreated\n";

static void parse_answers(Attempt *a, const char *text) {
    a->nans = 0;
    char copy[MAX_ANSWERS * 44];
    copy_field(copy, sizeof copy, text);
    for (char *tok = strtok(copy, ","); tok && a->nans < MAX_ANSWERS; tok = strtok(NULL, ",")) {
        char *colon = strrchr(tok, ':');
        if (!colon) continue;
        *colon = '\0';
        copy_field(a->ans[a->nans].qid, sizeof a->ans[0].qid, tok);
        a->ans[a->nans].chosen = colon[1] ? colon[1] : '-';
        a->nans++;
    }
}
void db_answers_to_text(const Attempt *a, char *out, size_t n) {
    Buf b; buf_init(&b);
    for (int i = 0; i < a->nans; i++) buf_printf(&b, "%s%s:%c", i ? "," : "", a->ans[i].qid, a->ans[i].chosen);
    copy_field(out, n, b.s);
    buf_free(&b);
}

static FILE *open_table(const char *table, const char *header) {
    const char *path = db_file_path(table);
    FILE *f = fopen(path, "rb");
    if (!f) {                                   /* first run: create it with its header */
        FILE *w = fopen(path, "wb");
        if (w) { fputs(header, w); fclose(w); }
        f = fopen(path, "rb");
    }
    return f;
}

static void seed_resources(void);

void db_load(void) {
    MKDIR("data");
    MKDIR("data/uploads");
    char line[8192]; char *f[16]; FILE *fp;

    if ((fp = open_table("users", HEADER_USERS))) {
        while (fgets(line, sizeof line, fp)) {
            if (split_tabs(line, f, 16) < 6) continue;
            GROW(users, nusers, cap_users);
            User *u = &users[nusers++];
            copy_field(u->id, sizeof u->id, f[0]); copy_field(u->name, sizeof u->name, f[1]);
            copy_field(u->email, sizeof u->email, f[2]); copy_field(u->salt, sizeof u->salt, f[3]);
            copy_field(u->hash, sizeof u->hash, f[4]); u->created = atoll(f[5]);
        }
        fclose(fp);
    }
    if ((fp = open_table("sessions", HEADER_SESSIONS))) {
        while (fgets(line, sizeof line, fp)) {
            if (split_tabs(line, f, 16) < 3) continue;
            GROW(sessions, nsessions, cap_sessions);
            Session *s = &sessions[nsessions++];
            copy_field(s->token, sizeof s->token, f[0]); copy_field(s->user_id, sizeof s->user_id, f[1]); s->created = atoll(f[2]);
        }
        fclose(fp);
    }
    if ((fp = open_table("attempts", HEADER_ATTEMPTS))) {
        while (fgets(line, sizeof line, fp)) {
            if (split_tabs(line, f, 16) < 14) continue;
            GROW(attempts, nattempts, cap_attempts);
            Attempt *a = &attempts[nattempts++];
            memset(a, 0, sizeof *a);
            copy_field(a->id, sizeof a->id, f[0]); copy_field(a->user_id, sizeof a->user_id, f[1]);
            copy_field(a->kind, sizeof a->kind, f[2]); copy_field(a->subject, sizeof a->subject, f[3]);
            copy_field(a->topic, sizeof a->topic, f[4]); a->quiz_no = atoi(f[5]);
            copy_field(a->difficulty, sizeof a->difficulty, f[6]);
            a->started = atoll(f[7]); a->finished = atoll(f[8]);
            a->total = atoi(f[9]); a->correct = atoi(f[10]);
            a->points_raw = atoi(f[11]); a->points_awarded = atoi(f[12]);
            parse_answers(a, f[13]);
        }
        fclose(fp);
    }
    if ((fp = open_table("focus", HEADER_FOCUS))) {
        while (fgets(line, sizeof line, fp)) {
            if (split_tabs(line, f, 16) < 3) continue;
            GROW(focus, nfocus, cap_focus);
            Focus *x = &focus[nfocus++];
            copy_field(x->user_id, sizeof x->user_id, f[0]); x->started = atoll(f[1]); x->minutes = atoi(f[2]);
        }
        fclose(fp);
    }
    int fresh = 0;
    {
        FILE *test = fopen(db_file_path("resources"), "rb");
        if (!test) fresh = 1; else fclose(test);
    }
    if ((fp = open_table("resources", HEADER_RESOURCES))) {
        while (fgets(line, sizeof line, fp)) {
            if (split_tabs(line, f, 16) < 12) continue;
            GROW(resources, nresources, cap_resources);
            Resource *r = &resources[nresources++];
            copy_field(r->id, sizeof r->id, f[0]); copy_field(r->title, sizeof r->title, f[1]);
            copy_field(r->subject, sizeof r->subject, f[2]); copy_field(r->course_code, sizeof r->course_code, f[3]);
            copy_field(r->category, sizeof r->category, f[4]); copy_field(r->kind, sizeof r->kind, f[5]);
            copy_field(r->target, sizeof r->target, f[6]); copy_field(r->file_type, sizeof r->file_type, f[7]);
            r->file_size = atoll(f[8]); copy_field(r->uploaded_by, sizeof r->uploaded_by, f[9]);
            copy_field(r->uploader_name, sizeof r->uploader_name, f[10]); r->created = atoll(f[11]);
        }
        fclose(fp);
    }
    if (fresh) seed_resources();
    if ((fp = open_table("avatars", HEADER_AVATARS))) {
        while (fgets(line, sizeof line, fp)) {
            if (split_tabs(line, f, 16) < 3) continue;
            GROW(avatar_picks, navatar_picks, cap_avatar_picks);
            AvatarPick *x = &avatar_picks[navatar_picks++];
            copy_field(x->user_id, sizeof x->user_id, f[0]); copy_field(x->avatar, sizeof x->avatar, f[1]); x->chosen = atoll(f[2]);
        }
        fclose(fp);
    }
}

/* ── Appending one line ──────────────────────────────────────────────── */
static void append_line(const char *table, const char *line) {
    FILE *fp = fopen(db_file_path(table), "ab");
    if (!fp) { flow("db: could not open %s for writing!", db_file_path(table)); return; }
    fputs(line, fp);
    fclose(fp);
    flow("db: appended 1 line → %s", db_file_path(table));
}

User *db_add_user(const User *u) {
    GROW(users, nusers, cap_users);
    users[nusers] = *u;
    char line[600];
    snprintf(line, sizeof line, "%s\t%s\t%s\t%s\t%s\t%lld\n", u->id, u->name, u->email, u->salt, u->hash, u->created);
    append_line("users", line);
    return &users[nusers++];
}
void db_add_session(const Session *s) {
    GROW(sessions, nsessions, cap_sessions);
    sessions[nsessions++] = *s;
    char line[200];
    snprintf(line, sizeof line, "%s\t%s\t%lld\n", s->token, s->user_id, s->created);
    append_line("sessions", line);
}
Attempt *db_add_attempt(const Attempt *a) {
    GROW(attempts, nattempts, cap_attempts);
    attempts[nattempts] = *a;
    char answers[MAX_ANSWERS * 44];
    db_answers_to_text(a, answers, sizeof answers);
    Buf b; buf_init(&b);
    buf_printf(&b, "%s\t%s\t%s\t%s\t%s\t%d\t%s\t%lld\t%lld\t%d\t%d\t%d\t%d\t%s\n",
               a->id, a->user_id, a->kind, a->subject, a->topic[0] ? a->topic : "-", a->quiz_no, a->difficulty,
               a->started, a->finished, a->total, a->correct, a->points_raw, a->points_awarded, answers);
    append_line("attempts", b.s);
    buf_free(&b);
    return &attempts[nattempts++];
}
void db_add_focus(const Focus *x) {
    GROW(focus, nfocus, cap_focus);
    focus[nfocus++] = *x;
    char line[120];
    snprintf(line, sizeof line, "%s\t%lld\t%d\n", x->user_id, x->started, x->minutes);
    append_line("focus", line);
}
static void resource_line(const Resource *r, Buf *b) {
    buf_printf(b, "%s\t%s\t%s\t%s\t%s\t%s\t%s\t%s\t%lld\t%s\t%s\t%lld\n", r->id, r->title, r->subject, r->course_code,
               r->category, r->kind, r->target, r->file_type[0] ? r->file_type : "-", r->file_size,
               r->uploaded_by[0] ? r->uploaded_by : "-", r->uploader_name, r->created);
}
void db_add_resource(const Resource *r) {
    GROW(resources, nresources, cap_resources);
    resources[nresources++] = *r;
    Buf b; buf_init(&b);
    resource_line(r, &b);
    append_line("resources", b.s);
    buf_free(&b);
}

void db_add_avatar_pick(const AvatarPick *x) {
    GROW(avatar_picks, navatar_picks, cap_avatar_picks);
    avatar_picks[navatar_picks++] = *x;
    char line[120];
    snprintf(line, sizeof line, "%s\t%s\t%lld\n", x->user_id, x->avatar, x->chosen);
    append_line("avatars", line);
}

/* ── Deleting = rewrite the whole file without that line ─────────────── */
void db_delete_session(const char *token) {
    int j = 0;
    for (int i = 0; i < nsessions; i++) if (strcmp(sessions[i].token, token) != 0) sessions[j++] = sessions[i];
    nsessions = j;
    FILE *fp = fopen(db_file_path("sessions"), "wb");
    if (!fp) return;
    fputs(HEADER_SESSIONS, fp);
    for (int i = 0; i < nsessions; i++) fprintf(fp, "%s\t%s\t%lld\n", sessions[i].token, sessions[i].user_id, sessions[i].created);
    fclose(fp);
    flow("db: rewrote %s without that login (%d left)", db_file_path("sessions"), nsessions);
}
void db_delete_resource(const char *id) {
    int j = 0;
    for (int i = 0; i < nresources; i++) if (strcmp(resources[i].id, id) != 0) resources[j++] = resources[i];
    nresources = j;
    FILE *fp = fopen(db_file_path("resources"), "wb");
    if (!fp) return;
    fputs(HEADER_RESOURCES, fp);
    Buf b; buf_init(&b);
    for (int i = 0; i < nresources; i++) resource_line(&resources[i], &b);
    fputs(b.s, fp);
    buf_free(&b);
    fclose(fp);
    char path[80]; db_upload_path(id, path, sizeof path);
    remove(path);
    flow("db: rewrote %s (%d left) and deleted %s", db_file_path("resources"), nresources, path);
}

/* ── Finding rows ────────────────────────────────────────────────────── */
User *db_user_by_id(const char *id) { for (int i = 0; i < nusers; i++) if (streq(users[i].id, id)) return &users[i]; return NULL; }
User *db_user_by_email(const char *e) { for (int i = 0; i < nusers; i++) if (streq(users[i].email, e)) return &users[i]; return NULL; }
User *db_user_by_token(const char *t) {
    if (!t || !*t) return NULL;
    for (int i = 0; i < nsessions; i++) if (streq(sessions[i].token, t)) return db_user_by_id(sessions[i].user_id);
    return NULL;
}
Attempt *db_attempt_by_id(const char *id) { for (int i = nattempts - 1; i >= 0; i--) if (streq(attempts[i].id, id)) return &attempts[i]; return NULL; }
Resource *db_resource_by_id(const char *id) { for (int i = 0; i < nresources; i++) if (streq(resources[i].id, id)) return &resources[i]; return NULL; }
const char *db_user_avatar(const char *uid) {
    for (int i = navatar_picks - 1; i >= 0; i--) if (streq(avatar_picks[i].user_id, uid)) return avatar_picks[i].avatar;
    return NULL;
}

int db_user_attempts(const char *uid, const Attempt **out, int max) {
    int n = 0;
    for (int i = 0; i < nattempts && n < max; i++) if (streq(attempts[i].user_id, uid)) out[n++] = &attempts[i];
    /* sort by finish time (sample data may be added out of order) */
    for (int i = 1; i < n; i++) { const Attempt *k = out[i]; int j = i - 1; while (j >= 0 && out[j]->finished > k->finished) { out[j + 1] = out[j]; j--; } out[j + 1] = k; }
    return n;
}
int db_user_focus(const char *uid, const Focus **out, int max) {
    int n = 0;
    for (int i = 0; i < nfocus && n < max; i++) if (streq(focus[i].user_id, uid)) out[n++] = &focus[i];
    for (int i = 1; i < n; i++) { const Focus *k = out[i]; int j = i - 1; while (j >= 0 && out[j]->started > k->started) { out[j + 1] = out[j]; j--; } out[j + 1] = k; }
    return n;
}

/* ── Three starter study guides for the Resource Hub ─────────────────── */
static void seed_one(const char *id, const char *title, const char *subject, const char *code, const char *fname, const char *text) {
    char path[80]; db_upload_path(id, path, sizeof path);
    FILE *fp = fopen(path, "wb");
    if (fp) { fputs(text, fp); fclose(fp); }
    Resource r; memset(&r, 0, sizeof r);
    copy_field(r.id, sizeof r.id, id); copy_field(r.title, sizeof r.title, title);
    copy_field(r.subject, sizeof r.subject, subject); copy_field(r.course_code, sizeof r.course_code, code);
    copy_field(r.category, sizeof r.category, "guide"); copy_field(r.kind, sizeof r.kind, "file");
    copy_field(r.target, sizeof r.target, fname); copy_field(r.file_type, sizeof r.file_type, "text/plain; charset=utf-8");
    r.file_size = (long long)strlen(text); copy_field(r.uploaded_by, sizeof r.uploaded_by, "-");
    copy_field(r.uploader_name, sizeof r.uploader_name, "Project team"); r.created = now_s();
    db_add_resource(&r);
}
static void seed_resources(void) {
    seed_one("res_seed1", "Derivative rules cheat sheet", "calculus", "CALC101", "derivative-rules.txt",
        "DERIVATIVE RULES\n\nPower rule:      d/dx x^n = n*x^(n-1)\nProduct rule:    (uv)' = u'v + uv'\nQuotient rule:   (u/v)' = (u'v - uv') / v^2\nChain rule:      d/dx f(g(x)) = f'(g(x)) * g'(x)\n\nsin x -> cos x    cos x -> -sin x    e^x -> e^x    ln x -> 1/x\n");
    seed_one("res_seed2", "Integration techniques summary", "calculus", "CALC101", "integration-techniques.txt",
        "INTEGRATION TECHNIQUES\n\nIntegral of x^n dx = x^(n+1)/(n+1) + C   (n != -1)\nIntegral of 1/x dx = ln|x| + C\nSubstitution: u = the inside function\nBy parts: integral of u dv = uv - integral of v du\nDefinite integral: F(b) - F(a)\n");
    seed_one("res_seed3", "Logic laws and proof methods", "discrete", "DM101", "logic-laws.txt",
        "LOGIC LAWS\n\nDe Morgan: not(p and q) = (not p) or (not q)\nImplication: p -> q  =  (not p) or q\nContrapositive: p -> q  =  (not q) -> (not p)\nInduction: prove P(1); assume P(k); prove P(k+1)\n");
}
