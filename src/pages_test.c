/*
 * pages_test.c — practice tests, quizzes and the MCQ Test Report (Owner: Huffle)
 *
 * The flow, one request at a time:
 *   GET  /test?kind=…           choose Easy / Medium / Hard
 *   POST /test/start            C picks the questions → a "run" kept in memory
 *   GET  /test/run?id=…&q=3     shows question 3
 *   POST /test/check            saves your choice for one question; you see
 *                               right/wrong and the explanation straight away
 *   POST /test/finish           C grades everything, adds XP, saves 1 line
 *                               to data/attempts.txt
 *   GET  /test/report?id=…      the MCQ Test Report
 *
 * The correct answers never leave the server until you have checked a question,
 * so they can't be read from the page source in advance.
 */
#include "pages.h"

#define MAX_RUNS 200

typedef struct {
    char id[17];
    char user_id[24];
    char kind[10], subject[16], topic[24], difficulty[8];
    int  quiz_no;
    long long started, touched;
    int  n;
    int  q[MAX_ANSWERS];        /* index into QBANK            */
    char chosen[MAX_ANSWERS];   /* 'A'..'D' once checked, 0 before */
} Run;

static Run runs[MAX_RUNS];

/* Question text with `backticks` shown as code (used by the Programming questions). */
static void buf_rich(Buf *b, const char *text) {
    int in_code = 0;
    for (const char *p = text; *p; ) {
        const char *tick = strchr(p, '`');
        size_t len = tick ? (size_t)(tick - p) : strlen(p);
        char *part = xmalloc(len + 1);
        memcpy(part, p, len); part[len] = '\0';
        buf_html(b, part);
        free(part);
        if (!tick) break;
        buf_add(b, in_code ? "</code>" : "<code>");
        in_code = !in_code;
        p = tick + 1;
    }
    if (in_code) buf_add(b, "</code>");
}


static Run *run_find(const char *id, const char *user_id) {
    if (!id || !*id) return NULL;
    for (int i = 0; i < MAX_RUNS; i++)
        if (runs[i].id[0] && streq(runs[i].id, id)) return streq(runs[i].user_id, user_id) ? &runs[i] : NULL;
    return NULL;
}
static Run *run_new(void) {
    int pick = 0;
    for (int i = 0; i < MAX_RUNS; i++) {
        if (!runs[i].id[0]) { pick = i; break; }
        if (runs[i].touched < runs[pick].touched) pick = i;           /* reuse the oldest */
    }
    memset(&runs[pick], 0, sizeof runs[pick]);
    random_hex(runs[pick].id, 8);
    return &runs[pick];
}
static int run_answered(const Run *r) { int c = 0; for (int i = 0; i < r->n; i++) if (r->chosen[i]) c++; return c; }

static void test_title(char *out, size_t n, const char *kind, const char *subject, const char *topic, int quiz_no) {
    const Subject *s = subject_by_id(subject);
    if (streq(kind, "quiz")) snprintf(out, n, "%s · Quiz %d", s ? s->name : subject, quiz_no);
    else snprintf(out, n, "%s practice test", topic_name(topic));
}
static const char *diff_name(const char *d) { return streq(d, "hard") ? "Hard" : streq(d, "medium") ? "Medium" : "Easy"; }

/* Read and check kind/subject/topic/quiz from the request. Returns 0 if something is wrong. */
static int read_test_params(const Request *req, const char **kind, const Subject **sub, const char **topic, int *quiz_no) {
    *kind = param(req, "kind");
    *sub = subject_by_id(param(req, "subject"));
    *topic = param(req, "topic");
    *quiz_no = parse_int(param(req, "quiz"), 0);
    if (!*sub) return 0;
    if (streq(*kind, "quiz")) { *topic = "-"; return *quiz_no == 1 || *quiz_no == 2; }
    if (!streq(*kind, "practice")) return 0;
    const Subject *owner = NULL;
    return topic_by_id(*topic, &owner) && owner == *sub;
}

static void hidden_test_fields(Buf *b, const char *kind, const char *subject, const char *topic, int quiz_no) {
    buf_printf(b, "<input type=\"hidden\" name=\"kind\" value=\"%s\"><input type=\"hidden\" name=\"subject\" value=\"%s\">", kind, subject);
    if (streq(kind, "quiz")) buf_printf(b, "<input type=\"hidden\" name=\"quiz\" value=\"%d\">", quiz_no);
    else { buf_add(b, "<input type=\"hidden\" name=\"topic\" value=\""); buf_html(b, topic); buf_add(b, "\">"); }
}

/* ── 1. Choose a difficulty ──────────────────────────────────────────── */
void handle_test_pick(Request *req, Response *res) {
    flow_handler("handle_test_pick()");
    Me *me = require_login(req, res);
    if (!me) return;
    const char *kind, *topic; const Subject *sub; int quiz_no;
    if (!read_test_params(req, &kind, &sub, &topic, &quiz_no)) { handle_not_found(req, res); return; }
    char title[120]; test_title(title, sizeof title, kind, sub->id, topic, quiz_no);
    Buf *b = &res->body;
    page_start(b, req, res, title, "subjects", me);
    buf_printf(b, "<div class=\"wrap page\"><p><a href=\"/subject?s=%s\">← ", sub->id);
    buf_html(b, sub->name); buf_add(b, "</a></p><div class=\"page-head\"><h1>"); buf_html(b, title); buf_add(b, "</h1><p class=\"lead\">");
    if (streq(kind, "quiz")) buf_add(b, "Questions from all three topics, mixed together. Harder levels are worth more XP.");
    else { const Topic *tp = topic_by_id(topic, NULL); buf_html(b, tp->blurb); buf_add(b, " Harder levels are worth more XP."); }
    buf_add(b, "</p></div><div class=\"diff-grid\">");
    const char *d[3] = { "easy", "medium", "hard" };
    const char *mult[3] = { "× 1 XP", "× 1.5 XP", "× 2 XP" };
    for (int k = 0; k < 3; k++) {
        char key[96]; assessment_key(kind, sub->id, topic, quiz_no, d[k], key, sizeof key);
        int best = best_points(me->att, me->na, key), max = max_points(kind, d[k]);
        buf_add(b, "<form method=\"post\" action=\"/test/start\">");
        hidden_test_fields(b, kind, sub->id, topic, quiz_no);
        buf_printf(b, "<input type=\"hidden\" name=\"difficulty\" value=\"%s\"><button class=\"diff\" style=\"width:100%%\">"
                      "<span class=\"name\">%s</span><span class=\"mult\">%s · up to %d XP</span><span class=\"best\">%s",
                   d[k], diff_name(d[k]), mult[k], max, best ? "Your best: " : "Not tried yet");
        if (best) buf_printf(b, "%d of %d XP", best, max);
        buf_add(b, "</span></button></form>");
    }
    buf_add(b, "</div><p class=\"small muted\" style=\"margin-top:18px\">Retakes are welcome: only your best score for each test and level counts toward your XP.</p></div>");
    page_end(b, NULL);
}

/* ── 2. Start: pick the questions ────────────────────────────────────── */
void handle_test_start(Request *req, Response *res) {
    flow_handler("handle_test_start()");
    Me *me = require_login(req, res);
    if (!me) return;
    const char *kind, *topic; const Subject *sub; int quiz_no;
    const char *diff = f_get(req, "difficulty");
    if (!read_test_params(req, &kind, &sub, &topic, &quiz_no) || !valid_difficulty(diff)) {
        flow("check failed: unknown test or difficulty");
        res_text(res, 400, "text/plain; charset=utf-8", "That test doesn't exist.");
        return;
    }
    Run *r = run_new();
    copy_field(r->user_id, sizeof r->user_id, me->user->id);
    copy_field(r->kind, sizeof r->kind, kind); copy_field(r->subject, sizeof r->subject, sub->id);
    copy_field(r->topic, sizeof r->topic, topic); copy_field(r->difficulty, sizeof r->difficulty, diff);
    r->quiz_no = quiz_no;
    r->started = r->touched = now_s();
    r->n = build_test(kind, sub->id, topic, quiz_no, diff, r->q, MAX_ANSWERS);
    if (r->n == 0) { r->id[0] = '\0'; res_flash(res, "There are no questions for that level yet."); res_redirect(res, "/subjects"); return; }
    flow("memory: new test run %s with %d questions (kept in RAM until you finish)", r->id, r->n);
    char url[80]; snprintf(url, sizeof url, "/test/run?id=%s&q=0", r->id);
    res_redirect(res, url);
}

/* ── 3. Show one question ────────────────────────────────────────────── */
void handle_test_run(Request *req, Response *res) {
    flow_handler("handle_test_run()");
    Me *me = require_login(req, res);
    if (!me) return;
    Run *r = run_find(q_get(req, "id"), me->user->id);
    if (!r) { res_flash(res, "That test has ended. Start a new one any time."); res_redirect(res, "/subjects"); return; }
    int qi = parse_int(q_get(req, "q"), 0);
    if (qi < 0 || qi >= r->n) qi = 0;
    int confirming = q_get(req, "confirm") != NULL;
    const Question *q = &QBANK[r->q[qi]];
    char title[120]; test_title(title, sizeof title, r->kind, r->subject, r->topic, r->quiz_no);
    flow("memory: run %s, question %d of %d (%s)", r->id, qi + 1, r->n, r->chosen[qi] ? "already checked" : "not answered yet");

    Buf *b = &res->body;
    page_start(b, req, res, title, "subjects", me);
    buf_add(b, "<div class=\"wrap page\"><div class=\"page-head\"><h1>"); buf_html(b, title);
    buf_printf(b, " <span class=\"pill\">%s</span></h1></div><div class=\"test-layout\"><section class=\"qcard\" aria-live=\"polite\">", diff_name(r->difficulty));
    buf_printf(b, "<p class=\"qcount\">Question %d of %d", qi + 1, r->n);
    if (streq(r->kind, "quiz")) { buf_add(b, " · "); buf_html(b, topic_name(q->topic)); }
    buf_add(b, "</p><h2 class=\"qtext\">"); buf_rich(b, q->question); buf_add(b, "</h2>");
    if (q->code) { buf_add(b, "<pre class=\"code\"><code>"); buf_html(b, q->code); buf_add(b, "</code></pre>"); }
    buf_add(b, "<div class=\"opts\">");

    char chosen = r->chosen[qi];
    for (int o = 0; o < 4; o++) {
        char letter = (char)('A' + o);
        if (!chosen) {
            /* Not answered: every option is a button that sends your choice to the server */
            buf_printf(b, "<form method=\"post\" action=\"/test/check\"><input type=\"hidden\" name=\"id\" value=\"%s\">"
                          "<input type=\"hidden\" name=\"q\" value=\"%d\"><input type=\"hidden\" name=\"choice\" value=\"%c\">"
                          "<button class=\"opt\"><span class=\"key\">%c</span><span>", r->id, qi, letter, letter);
            buf_rich(b, q->option[o]); buf_add(b, "</span></button></form>");
        } else {
            const char *cls = letter == q->answer ? " right" : letter == chosen ? " wrong" : "";
            const char *tag = letter == q->answer ? "Correct answer" : letter == chosen ? "Your answer" : "";
            buf_printf(b, "<div class=\"opt%s\"><span class=\"key\">%c</span><span>", cls, letter);
            buf_rich(b, q->option[o]); buf_printf(b, "</span><span class=\"tag\">%s</span></div>", tag);
        }
    }
    buf_add(b, "</div>");
    if (chosen) {
        int ok = chosen == q->answer;
        const char *why = q->why[q->answer - 'A'];
        if (strncmp(why, "Correct. ", 9) == 0) why += 9;
        else if (strncmp(why, "Correct.", 8) == 0) why += 8;
        buf_printf(b, "<div class=\"feedback %s\"><b>%s</b>", ok ? "ok" : "no", ok ? "Correct!" : "Not quite.");
        if (!ok) { buf_add(b, "<p>"); buf_rich(b, q->why[chosen - 'A']); buf_add(b, "</p>"); }
        buf_printf(b, "<p><b>Why %c is right:</b> ", q->answer); buf_rich(b, why); buf_add(b, "</p></div>");
    }
    buf_add(b, "<div class=\"qnav\">");
    if (qi > 0) buf_printf(b, "<a class=\"btn btn-quiet\" href=\"/test/run?id=%s&amp;q=%d\">Previous</a>", r->id, qi - 1);
    buf_add(b, "<span class=\"spacer\"></span>");
    if (qi < r->n - 1) buf_printf(b, "<a class=\"btn %s\" href=\"/test/run?id=%s&amp;q=%d\">%s</a>", chosen ? "btn-primary" : "btn-quiet", r->id, qi + 1, chosen ? "Next question" : "Skip for now");
    else buf_printf(b, "<a class=\"btn btn-primary\" href=\"/test/run?id=%s&amp;q=%d&amp;confirm=1\">Finish and see report</a>", r->id, qi);
    buf_add(b, "</div>");

    int answered = run_answered(r);
    if (confirming) {
        buf_printf(b, "<div class=\"confirm-box\" id=\"finish\"><b>Finish this test?</b><p>You answered %d of %d questions.", answered, r->n);
        if (answered < r->n) buf_printf(b, " The %d you skipped will count as wrong.", r->n - answered);
        buf_printf(b, "</p><div class=\"btn-row\"><form method=\"post\" action=\"/test/finish\"><input type=\"hidden\" name=\"id\" value=\"%s\">"
                      "<button class=\"btn btn-primary\">Yes, finish</button></form>"
                      "<a class=\"btn btn-quiet\" href=\"/test/run?id=%s&amp;q=%d\">Keep going</a></div></div>", r->id, r->id, qi);
    }
    buf_add(b, "</section><aside class=\"side\"><b>Your answers</b><div class=\"dots\">");
    int right = 0;
    for (int i = 0; i < r->n; i++) {
        const char *cls = "";
        if (r->chosen[i]) { int ok = r->chosen[i] == QBANK[r->q[i]].answer; right += ok; cls = ok ? " is-right" : " is-wrong"; }
        buf_printf(b, "<a class=\"dot%s%s\" href=\"/test/run?id=%s&amp;q=%d\" aria-label=\"Question %d\">%d</a>",
                   cls, i == qi ? " is-current" : "", r->id, i, i + 1, i + 1);
    }
    buf_printf(b, "</div><p class=\"small\">%d answered · %d right so far</p>"
                  "<a class=\"btn btn-secondary btn-sm\" href=\"/test/run?id=%s&amp;q=%d&amp;confirm=1#finish\">Finish test</a></aside></div></div>",
               answered, right, r->id, qi);
    page_end(b, NULL);
}

/* ── 4. Check one answer ─────────────────────────────────────────────── */
void handle_test_check(Request *req, Response *res) {
    flow_handler("handle_test_check()");
    Me *me = require_login(req, res);
    if (!me) return;
    Run *r = run_find(f_get(req, "id"), me->user->id);
    if (!r) { res_flash(res, "That test has ended. Start a new one any time."); res_redirect(res, "/subjects"); return; }
    int qi = parse_int(f_get(req, "q"), -1);
    const char *c = f_get(req, "choice");
    char url[80];
    if (qi < 0 || qi >= r->n || !c || c[0] < 'A' || c[0] > 'D' || c[1]) {
        flow("check failed: question %d / choice \"%s\" is not valid", qi, c ? c : "");
        res_text(res, 400, "text/plain; charset=utf-8", "That answer isn't valid.");
        return;
    }
    if (r->chosen[qi]) {
        flow("check: question %d was already checked as %c → can't change it (no cheating!)", qi + 1, r->chosen[qi]);
    } else {
        r->chosen[qi] = c[0];
        const Question *q = &QBANK[r->q[qi]];
        flow("quiz: question %d (%s): you chose %c, right answer is %c → %s", qi + 1, q->id, c[0], q->answer, c[0] == q->answer ? "correct" : "wrong");
    }
    r->touched = now_s();
    snprintf(url, sizeof url, "/test/run?id=%s&q=%d", r->id, qi);
    res_redirect(res, url);
}

/* ── 5. Finish: grade, save, add XP ──────────────────────────────────── */
void handle_test_finish(Request *req, Response *res) {
    flow_handler("handle_test_finish()");
    Me *me = require_login(req, res);
    if (!me) return;
    Run *r = run_find(f_get(req, "id"), me->user->id);
    if (!r) { res_flash(res, "That test was already finished."); res_redirect(res, "/dashboard"); return; }
    Attempt a;
    memset(&a, 0, sizeof a);
    a.id[0] = 'a';
    random_hex(a.id + 1, 6);                           /* e.g. "a3f9c01b2e4d7" */
    copy_field(a.user_id, sizeof a.user_id, r->user_id);
    copy_field(a.kind, sizeof a.kind, r->kind); copy_field(a.subject, sizeof a.subject, r->subject);
    copy_field(a.topic, sizeof a.topic, r->topic); copy_field(a.difficulty, sizeof a.difficulty, r->difficulty);
    a.quiz_no = r->quiz_no;
    a.started = r->started;
    a.finished = now_s();
    a.nans = r->n;
    for (int i = 0; i < r->n; i++) {
        copy_field(a.ans[i].qid, sizeof a.ans[i].qid, QBANK[r->q[i]].id);
        a.ans[i].chosen = r->chosen[i] ? r->chosen[i] : '-';
    }
    grade_attempt(&a, me->att, me->na);
    int xp_before = me->profile.xp;
    db_add_attempt(&a);
    me_reload(me);
    flow("gamify: XP %d → %d, Level %d, streak %d", xp_before, me->profile.xp, me->profile.level, me->profile.streak);
    r->id[0] = '\0';                                   /* the run is over */
    char url[80]; snprintf(url, sizeof url, "/test/report?id=%s&new=1", a.id);
    res_redirect(res, url);
}

/* ── 6. MCQ Test Report ──────────────────────────────────────────────── */
void handle_test_report(Request *req, Response *res) {
    flow_handler("handle_test_report()");
    Me *me = require_login(req, res);
    if (!me) return;
    const Attempt *a = db_attempt_by_id(q_get(req, "id"));
    if (!a || !streq(a->user_id, me->user->id)) { handle_not_found(req, res); return; }
    flow("db: found attempt %s in data/attempts.txt", a->id);

    /* What did this attempt change? Compare everything with and without it. */
    const Attempt **without = xmalloc(sizeof *without * (size_t)(me->na + 1));
    int nw = 0, is_latest = me->na > 0 && me->att[me->na - 1] == a;
    for (int i = 0; i < me->na; i++) if (me->att[i] != a) without[nw++] = me->att[i];
    Badge now_b[NBADGES], before_b[NBADGES];
    badges_compute(now_b, me->att, me->na, me->foc, me->nf);
    badges_compute(before_b, without, nw, me->foc, me->nf);
    int xp_before = is_latest ? me->profile.xp - a->points_awarded : me->profile.xp;
    Profile before; level_info(xp_before, &before);
    int animate = is_latest && q_get(req, "new") != NULL;
    free(without);

    char title[120]; test_title(title, sizeof title, a->kind, a->subject, a->topic, a->quiz_no);
    int pct = a->total ? a->correct * 100 / a->total : 0;
    char when[40]; time_str(a->finished, when, sizeof when);
    Buf *b = &res->body;
    page_start(b, req, res, "Test report", "dashboard", me);
    buf_add(b, "<div class=\"wrap page\"><div class=\"page-head\"><h1>MCQ Test Report</h1><p class=\"lead\">");
    buf_html(b, title); buf_printf(b, " · %s · finished %s</p></div>", diff_name(a->difficulty), when);

    buf_add(b, "<section class=\"panel report-top\">");
    render_avatar(b, me->user->id, xp_before, me->profile.xp, animate);
    buf_printf(b, "<div><div class=\"big-score\">%d<small> / %d correct</small></div><p class=\"xp-line\">", a->correct, a->total);
    buf_printf(b, "Score %d%% %s · this attempt is worth <b>%d XP</b>. ", pct, pct >= PASS_PCT ? "(passed)" : "(60% passes)", a->points_raw);
    if (a->points_awarded > 0) buf_printf(b, "You earned <mark>+%d XP</mark>", a->points_awarded);
    else buf_add(b, "No new XP: your best score on this test and level is already this high or higher.");
    buf_add(b, "</p>");
    if (is_latest && me->profile.level > before.level)
        buf_printf(b, "<p class=\"xp-line\"><mark>Level up! Level %d</mark></p>", me->profile.level);
    if (is_latest)
        for (int i = 0; i < NAVATARS; i++)
            if (xp_before < AVATARS[i].xp && me->profile.xp >= AVATARS[i].xp)
                buf_printf(b, "<p class=\"xp-line\"><span class=\"pill pill-hl\">New avatar</span> You unlocked <b>%s</b> (%s). "
                              "<a href=\"/dashboard#avatars\">Choose your avatar</a></p>", AVATARS[i].name, AVATARS[i].title);
    render_level_bar(b, &me->profile);
    render_avatar_next(b, xp_before, me->profile.xp);
    for (int i = 0; i < NBADGES; i++) if (now_b[i].earned && !before_b[i].earned) {
        buf_printf(b, "<p class=\"xp-line\"><span class=\"pill pill-hl\">New badge</span> <b>%s</b>: %s</p>", now_b[i].name, now_b[i].description);
    }
    buf_add(b, "<div class=\"btn-row\" style=\"margin-top:14px\"><form method=\"post\" action=\"/test/start\" class=\"inline-form\">");
    hidden_test_fields(b, a->kind, a->subject, a->topic, a->quiz_no);
    buf_printf(b, "<input type=\"hidden\" name=\"difficulty\" value=\"%s\"><button class=\"btn btn-primary\">Retake</button></form>", a->difficulty);
    buf_printf(b, "<a class=\"btn btn-secondary\" href=\"/test?kind=%s&amp;subject=%s", a->kind, a->subject);
    if (streq(a->kind, "quiz")) buf_printf(b, "&amp;quiz=%d", a->quiz_no); else buf_printf(b, "&amp;topic=%s", a->topic);
    buf_add(b, "\">Other difficulty</a><a class=\"btn btn-quiet\" href=\"/dashboard\">My progress</a></div></div></section>");

    buf_add(b, "<h2 style=\"margin-top:32px\">Every question, explained</h2><p class=\"muted\">Open a question to see why each option is right or wrong.</p>");
    for (int i = 0; i < a->nans; i++) {
        const Question *q = question_by_id(a->ans[i].qid);
        if (!q) continue;
        char ch = a->ans[i].chosen;
        int ok = ch == q->answer;
        buf_printf(b, "<details class=\"item\"%s><summary><span class=\"mark %s\">%s</span><span>%d. ", ok ? "" : " open", ok ? "ok" : "no", ok ? "✓" : "✗", i + 1);
        buf_rich(b, q->question);
        buf_printf(b, " <span class=\"small muted\">(%s)</span></span></summary><div class=\"body\">",
                   ch == '-' ? "skipped" : ok ? "correct" : "wrong");
        if (q->code) { buf_add(b, "<pre class=\"code\"><code>"); buf_html(b, q->code); buf_add(b, "</code></pre>"); }
        for (int o = 0; o < 4; o++) {
            char letter = (char)('A' + o);
            const char *cls = letter == q->answer ? " answer" : letter == ch ? " picked-wrong" : "";
            buf_printf(b, "<div class=\"ex%s\"><span class=\"t\">%c. ", cls, letter);
            buf_rich(b, q->option[o]);
            if (letter == q->answer) buf_add(b, " (correct answer)");
            if (letter == ch && !ok) buf_add(b, " (your answer)");
            buf_add(b, "</span><div class=\"why\">"); buf_rich(b, q->why[o]); buf_add(b, "</div></div>");
        }
        buf_add(b, "</div></details>");
    }
    buf_add(b, "</div>");
    page_end(b, NULL);
}
