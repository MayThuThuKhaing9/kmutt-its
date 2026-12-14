/*
 * pages_dashboard.c — My Progress: profile, avatars, charts, badges (Owners: Julia + Huffle)
 *
 * The charts are SVG pictures written by C (no chart library). Each chart is
 * drawn twice, a wide one and a narrow one, and the CSS shows the one that
 * fits the screen. Hover over a bar or point to see its exact value.
 */
#include "pages.h"
static const char *xp_text(int xp, char *out, size_t n);

static const char *label_color(const char *label) {
    if (streq(label, "strong")) return "#1e8e5a";
    if (streq(label, "weak")) return "#c73c32";
    if (streq(label, "okay")) return "#b77d00";
    return "#c9cfdc";
}
static const char *label_text(const char *label) {
    if (streq(label, "strong")) return "Strong";
    if (streq(label, "weak")) return "Weak";
    if (streq(label, "okay")) return "Okay";
    return "Not enough data";
}

/* Shorter names for the chart, so long topic names fit beside their bars. */
static const char *chart_label(const TopicStat *t) {
    if (streq(t->topic_id, "prog-basics")) return "C Fundamentals";
    if (streq(t->topic_id, "prog-func"))   return "Functions & Recursion";
    if (streq(t->topic_id, "prog-arrays")) return "Arrays & Algorithms";
    if (streq(t->topic_id, "dm-sets"))     return "Sets & Functions";
    if (streq(t->topic_id, "dm-count"))    return "Counting";
    if (streq(t->topic_id, "calc-limits")) return "Limits";
    return t->topic_name;
}

/* Topic mastery: one horizontal bar per topic, coloured by strong / okay / weak. */
static void chart_mastery(Buf *b, const TopicStat st[NTOPICS], int w, const char *cls) {
    int label_w = w > 500 ? 170 : 132, right = 54, row = 34, top = 8, h = top + NTOPICS * row + 24;
    int plot = w - label_w - right;
    buf_printf(b, "<svg class=\"%s\" viewBox=\"0 0 %d %d\" role=\"img\" aria-label=\"Mastery by topic\">", cls, w, h);
    for (int g = 0; g <= 100; g += 25) {
        int x = label_w + plot * g / 100;
        buf_printf(b, "<g class=\"grid\"><line x1=\"%d\" y1=\"%d\" x2=\"%d\" y2=\"%d\"/></g><text class=\"lbl\" x=\"%d\" y=\"%d\" text-anchor=\"middle\">%d%%</text>",
                   x, top, x, top + NTOPICS * row, x, h - 6, g);
    }
    for (int i = 0; i < NTOPICS; i++) {
        int y = top + i * row;
        if (i > 0 && i % 3 == 0)                                   /* thin line between subjects */
            buf_printf(b, "<line x1=\"0\" y1=\"%d\" x2=\"%d\" y2=\"%d\" stroke=\"#e3e7ef\"/>", y + 1, w, y + 1);
        buf_printf(b, "<text class=\"lbl lbl-strong\" x=\"%d\" y=\"%d\" text-anchor=\"end\">", label_w - 10, y + 21);
        buf_html(b, chart_label(&st[i])); buf_add(b, "</text>");
        int m = st[i].mastery < 0 ? 0 : st[i].mastery;
        int bw = plot * m / 100;
        int judged = !streq(st[i].label, "not-enough-data");
        if (bw < 4) bw = st[i].answered ? 4 : 0;
        buf_printf(b, "<rect x=\"%d\" y=\"%d\" width=\"%d\" height=\"20\" rx=\"4\" fill=\"%s\"%s><title>", label_w, y + 7, bw > 0 ? bw : 0,
                   label_color(st[i].label), judged ? "" : " opacity=\".9\"");
        buf_html(b, st[i].topic_name);
        if (st[i].answered) buf_printf(b, ": %d%% mastery from %d answered (%s)</title></rect>", m, st[i].answered, label_text(st[i].label));
        else buf_add(b, ": not practised yet</title></rect>");
        if (st[i].answered) buf_printf(b, "<text class=\"lbl\" x=\"%d\" y=\"%d\">%d%%%s</text>", label_w + bw + 6, y + 21, m, judged ? "" : "*");
        else buf_printf(b, "<text class=\"lbl\" x=\"%d\" y=\"%d\">not yet</text>", label_w + 4, y + 21);
    }
    buf_add(b, "</svg>");
}

/* Study time: minutes of focus per day, last 7 days. */
static void chart_study(Buf *b, const int minutes[7], const int days[7], int w, const char *cls) {
    int h = 220, left = 40, bottom = 30, top = 14, max = 60;
    for (int i = 0; i < 7; i++) while (minutes[i] > max) max += 30;
    int plot_h = h - top - bottom, plot_w = w - left - 8, slot = plot_w / 7, bw = slot * 55 / 100;
    buf_printf(b, "<svg class=\"%s\" viewBox=\"0 0 %d %d\" role=\"img\" aria-label=\"Minutes studied per day\">", cls, w, h);
    for (int g = 0; g <= max; g += max / 2) {
        int y = top + plot_h - plot_h * g / max;
        buf_printf(b, "<g class=\"grid\"><line x1=\"%d\" y1=\"%d\" x2=\"%d\" y2=\"%d\"/></g><text class=\"lbl\" x=\"%d\" y=\"%d\" text-anchor=\"end\">%d</text>",
                   left, y, w - 8, y, left - 6, y + 4, g);
    }
    for (int i = 0; i < 7; i++) {
        char lab[32]; day_label(days[i], lab, sizeof lab);
        int x = left + slot * i + (slot - bw) / 2, bh = plot_h * minutes[i] / max, y = top + plot_h - bh;
        if (minutes[i] > 0) {
            buf_printf(b, "<rect x=\"%d\" y=\"%d\" width=\"%d\" height=\"%d\" rx=\"4\" fill=\"#4e5fa7\"><title>%s: %d minutes</title></rect>", x, y, bw, bh, lab, minutes[i]);
            if (w > 500) buf_printf(b, "<text class=\"lbl\" x=\"%d\" y=\"%d\" text-anchor=\"middle\">%d</text>", x + bw / 2, y - 5, minutes[i]);
        }
        char shortlab[8]; snprintf(shortlab, sizeof shortlab, "%.3s", i == 6 ? "Today" : lab);
        buf_printf(b, "<text class=\"lbl\" x=\"%d\" y=\"%d\" text-anchor=\"middle\">%s</text>", x + bw / 2, h - 10, i == 6 ? "Today" : shortlab);
    }
    buf_printf(b, "<line class=\"base\" x1=\"%d\" y1=\"%d\" x2=\"%d\" y2=\"%d\"/></svg>", left, top + plot_h, w - 8, top + plot_h);
}

/* Scores of the last tests, with the 60% pass line. */
static void chart_scores(Buf *b, const Attempt **a, int na, int w, const char *cls) {
    int n = na < 12 ? na : 12, first = na - n;
    int h = 200, left = 40, right = 14, top = 12, bottom = 26, plot_h = h - top - bottom, plot_w = w - left - right;
    buf_printf(b, "<svg class=\"%s\" viewBox=\"0 0 %d %d\" role=\"img\" aria-label=\"Score of each recent test\">", cls, w, h);
    for (int g = 0; g <= 100; g += 50) {
        int y = top + plot_h - plot_h * g / 100;
        buf_printf(b, "<g class=\"grid\"><line x1=\"%d\" y1=\"%d\" x2=\"%d\" y2=\"%d\"/></g><text class=\"lbl\" x=\"%d\" y=\"%d\" text-anchor=\"end\">%d%%</text>",
                   left, y, w - right, y, left - 6, y + 4, g);
    }
    int py = top + plot_h - plot_h * PASS_PCT / 100;
    buf_printf(b, "<line x1=\"%d\" y1=\"%d\" x2=\"%d\" y2=\"%d\" stroke=\"#8a93a6\" stroke-dasharray=\"5 5\"/><text class=\"lbl\" x=\"%d\" y=\"%d\" text-anchor=\"end\">pass</text>",
               left, py, w - right, py, w - right, py - 5);
    Buf pts; buf_init(&pts);
    for (int i = 0; i < n; i++) {
        const Attempt *t = a[first + i];
        int pct = t->total ? t->correct * 100 / t->total : 0;
        int x = left + (n == 1 ? plot_w / 2 : plot_w * i / (n - 1)), y = top + plot_h - plot_h * pct / 100;
        buf_printf(&pts, "%d,%d ", x, y);
    }
    if (n > 1) buf_printf(b, "<polyline points=\"%s\" fill=\"none\" stroke=\"#4e5fa7\" stroke-width=\"2\" stroke-linejoin=\"round\"/>", pts.s);
    buf_free(&pts);
    for (int i = 0; i < n; i++) {
        const Attempt *t = a[first + i];
        int pct = t->total ? t->correct * 100 / t->total : 0;
        int x = left + (n == 1 ? plot_w / 2 : plot_w * i / (n - 1)), y = top + plot_h - plot_h * pct / 100;
        char d[40]; date_str(t->finished, d, sizeof d);
        buf_printf(b, "<circle cx=\"%d\" cy=\"%d\" r=\"5\" fill=\"#4e5fa7\" stroke=\"#fff\" stroke-width=\"2\"><title>%s, %s %s: %d%% (%d/%d)</title></circle>",
                   x, y, d, streq(t->kind, "quiz") ? "quiz" : topic_name(t->topic), t->difficulty, pct, t->correct, t->total);
    }
    buf_printf(b, "<text class=\"lbl\" x=\"%d\" y=\"%d\">older</text><text class=\"lbl\" x=\"%d\" y=\"%d\" text-anchor=\"end\">newest</text></svg>",
               left, h - 6, w - right, h - 6);
}

void handle_dashboard(Request *req, Response *res) {
    flow_handler("handle_dashboard()");
    Me *me = require_login(req, res);
    if (!me) return;
    const Profile *p = &me->profile;
    TopicStat st[NTOPICS];
    topic_stats(st, me->att, me->na);
    char reason[160];
    int rec = recommend(st, reason, sizeof reason);
    int mins[7], days[7];
    study_minutes(mins, days, me->foc, me->nf, now_s());
    Badge badges[NBADGES];
    badges_compute(badges, me->att, me->na, me->foc, me->nf);
    int earned = 0; for (int i = 0; i < NBADGES; i++) earned += badges[i].earned;
    flow("tracker: mastery for 6 topics from %d attempts; recommend %s", me->na, st[rec].topic_name);
    flow("gamify: %d XP (tests %d + focus %d) → Level %d; streak %d; %d of 9 badges", p->xp, p->test_xp, p->focus_xp, p->level, p->streak, earned);

    Buf *b = &res->body;
    page_start(b, req, res, "My progress", "dashboard", me);
    buf_add(b, "<div class=\"wrap page\"><div class=\"page-head\"><h1>My progress</h1></div><div class=\"dash\">");

    /* Left: profile */
    buf_add(b, "<aside class=\"panel profile\">");
    render_avatar(b, me->user->id, p->xp, p->xp, 0);
    buf_add(b, "<p class=\"profile-name\">"); buf_html(b, me->user->name); buf_add(b, "</p>");
    render_avatar_next(b, p->xp, p->xp);
    render_level_bar(b, p);
    buf_printf(b, "<div class=\"stat-row\"><div class=\"stat\"><b>%d</b><span>Total XP</span></div><div class=\"stat\"><b>%d</b><span>Day streak</span></div>"
                  "<div class=\"stat\"><b>%d</b><span>Tests done</span></div></div>", p->xp, p->streak, me->na);
    buf_printf(b, "<p class=\"small muted\">Tests %d XP · Focus %d XP · Best streak %d day%s%s</p>",
               p->test_xp, p->focus_xp, p->best_streak, p->best_streak == 1 ? "" : "s",
               p->studied_today ? " · Studied today ✓" : (p->streak ? " · Study today to keep your streak" : ""));
    if (me->na == 0 && me->nf == 0)
        buf_add(b, "<form method=\"post\" action=\"/dashboard/sample\" style=\"margin-top:14px\"><button class=\"btn btn-quiet btn-sm\">Add a sample week (for demos)</button></form>");
    buf_add(b, "</aside><div class=\"stack\">");

    /* Recommendation */
    const TopicStat *r = &st[rec];
    buf_add(b, "<section class=\"panel rec\"><h2>Recommended Review: "); buf_html(b, r->subject_name); buf_add(b, " ("); buf_html(b, r->topic_name);
    buf_add(b, ")</h2><p>"); buf_html(b, reason);
    buf_printf(b, "</p><a class=\"btn btn-primary\" href=\"/test?kind=practice&amp;subject=%s&amp;topic=%s\">Practise ", r->subject_id, r->topic_id);
    buf_html(b, r->topic_name); buf_add(b, "</a></section>");

    /* Mastery */
    buf_add(b, "<section class=\"panel\"><h2>Strong and weak topics</h2><p class=\"small muted\">Mastery counts Hard questions twice as much as Easy ones. "
               "A topic needs 5 answered questions before it is judged (marked * until then).</p><div class=\"chart\">");
    chart_mastery(b, st, 640, "wide");
    chart_mastery(b, st, 340, "narrow");
    buf_add(b, "</div><div class=\"legend-inline\"><span><i style=\"background:#1e8e5a\"></i>Strong (75%+)</span><span><i style=\"background:#b77d00\"></i>Okay</span>"
               "<span><i style=\"background:#c73c32\"></i>Weak (under 50%)</span><span><i style=\"background:#c9cfdc\"></i>Not enough data</span></div></section>");

    /* Study time + scores */
    int total7 = 0; for (int i = 0; i < 7; i++) total7 += mins[i];
    buf_printf(b, "<div class=\"grid-2\"><section class=\"panel\"><h2>Study time</h2><p class=\"small muted\">Focus Mode minutes, last 7 days: %d in total.</p><div class=\"chart\">", total7);
    chart_study(b, mins, days, 420, "wide");
    chart_study(b, mins, days, 340, "narrow");
    buf_add(b, "</div></section><section class=\"panel\"><h2>Recent scores</h2>");
    if (me->na == 0) buf_add(b, "<p class=\"muted\">Finish a test to see your scores here.</p>");
    else {
        buf_add(b, "<p class=\"small muted\">Your last tests, oldest to newest.</p><div class=\"chart\">");
        chart_scores(b, me->att, me->na, 420, "wide");
        chart_scores(b, me->att, me->na, 340, "narrow");
        buf_add(b, "</div>");
    }
    buf_add(b, "</section></div>");

    /* Badges */
    buf_printf(b, "<section class=\"panel\"><h2>Badges <span class=\"pill\">%d of %d</span></h2><div class=\"badges\">", earned, NBADGES);
    for (int i = 0; i < NBADGES; i++) {
        buf_printf(b, "<div class=\"badge%s\"><b>%s</b><span>%s</span><small>%s", badges[i].earned ? " earned" : "", badges[i].name, badges[i].description,
                   badges[i].earned ? "Earned ✓" : "");
        if (!badges[i].earned) buf_printf(b, "%d / %d", badges[i].have, badges[i].need);
        buf_add(b, "</small></div>");
    }
    buf_add(b, "</div></section>");

    /* Avatars (Formula 15) */
    int axp = p->xp > POINT_CAP ? POINT_CAP : p->xp;
    const Avatar *shown = avatar_for(db_user_avatar(me->user->id), axp);
    if (!avatars_unlocked(axp)) shown = NULL;                       /* nothing unlocked yet */
    buf_printf(b, "<section class=\"panel\" id=\"avatars\"><h2>My avatars <span class=\"pill\">%d of %d</span></h2>"
                  "<p class=\"small muted\">Every avatar starts as a few big pixels and gets sharper with every XP you earn from tests, quizzes and Focus Mode. "
                  "The more answers you get right, the faster it shows. At 100%% it is yours: pick any unlocked avatar to show on your profile.</p><div class=\"avatars\">",
               avatars_unlocked(axp), NAVATARS);
    for (int i = 0; i < NAVATARS; i++) {
        const Avatar *av = &AVATARS[i];
        int pct = avatar_reveal(av, axp), open = pct >= 100, started = pct > 0 || av == avatar_next(axp);
        buf_printf(b, "<div class=\"avatar-card%s%s\"><div class=\"avatar-pic\">", open ? "" : " is-locked", av == shown ? " is-current" : "");
        avatar_img(b, av, pct, open ? av->name : "Avatar still being revealed");
        buf_printf(b, "</div><b>%s</b><span class=\"avatar-title\">%s</span>", open || started ? av->name : "???", av->title);
        if (open) {
            buf_printf(b, "<span class=\"avatar-role\">%s</span>", av->role);
            if (av == shown) buf_add(b, "<span class=\"pill pill-hl\">Your avatar</span>");
            else buf_printf(b, "<form method=\"post\" action=\"/avatar/choose\"><input type=\"hidden\" name=\"avatar\" value=\"%s\">"
                               "<button class=\"btn btn-secondary btn-sm\">Use %s</button></form>", av->key, av->name);
            buf_printf(b, "<a class=\"small\" href=\"/assets/avatars/%s-card.jpg\" target=\"_blank\" rel=\"noopener\">See the full card</a>", av->key);
        } else if (started) {
            char t[16];
            buf_printf(b, "<span class=\"avatar-role\"><b>%d%% revealed.</b> Unlocks at %s XP, %d XP to go.</span>"
                          "<div class=\"avatar-next-bar\"><span style=\"width:%d%%\"></span></div>",
                       pct, xp_text(av->xp, t, sizeof t), av->xp - axp, pct);
        } else {
            char t[16];
            buf_printf(b, "<span class=\"avatar-role\">Starts revealing after %s. Unlocks at %s XP.</span>",
                       AVATARS[i - 1].name, xp_text(av->xp, t, sizeof t));
        }
        buf_add(b, "</div>");
    }
    buf_add(b, "</div></section>");

    /* Recent table */
    buf_add(b, "<section class=\"panel\"><h2>Recent tests</h2>");
    if (me->na == 0) render_empty(b, "No tests yet", "Pick a topic and try a practice test. It takes about 5 minutes.", "/subjects", "Choose a topic");
    else {
        buf_add(b, "<div class=\"table-scroll\"><table class=\"data\"><thead><tr><th>When</th><th>Test</th><th>Level</th><th class=\"num\">Score</th><th class=\"num\">XP earned</th><th></th></tr></thead><tbody>");
        for (int i = me->na - 1; i >= 0 && i >= me->na - 8; i--) {
            const Attempt *t = me->att[i];
            char d[40]; date_str(t->finished, d, sizeof d);
            buf_printf(b, "<tr><td>%s</td><td>", d);
            if (streq(t->kind, "quiz")) { const Subject *s = subject_by_id(t->subject); buf_printf(b, "%s Quiz %d", s ? s->name : t->subject, t->quiz_no); }
            else buf_html(b, topic_name(t->topic));
            buf_printf(b, "</td><td>%c%s</td><td class=\"num\">%d/%d</td><td class=\"num\">+%d</td><td><a href=\"/test/report?id=%s\">Report</a></td></tr>",
                       t->difficulty[0] - 32, t->difficulty + 1, t->correct, t->total, t->points_awarded, t->id);
        }
        buf_add(b, "</tbody></table></div>");
    }
    buf_add(b, "</section></div></div></div>");
    page_end(b, NULL);
}

/* 800 → "800", 1600 → "1,600" */
static const char *xp_text(int xp, char *out, size_t n) {
    if (xp >= 1000) snprintf(out, n, "%d,%03d", xp / 1000, xp % 1000); else snprintf(out, n, "%d", xp);
    return out;
}

/* POST /avatar/choose — save which unlocked avatar the student wants to show. */
void handle_avatar_choose(Request *req, Response *res) {
    flow_handler("handle_avatar_choose()");
    Me *me = require_login(req, res);
    if (!me) return;
    const Avatar *av = avatar_by_key(f_get(req, "avatar"));
    if (!av) { res_flash(res, "That avatar doesn't exist."); res_redirect(res, "/dashboard#avatars"); return; }
    if (me->profile.xp < av->xp) {
        flow("gamify: %s needs %d XP, this student has %d → not saved", av->name, av->xp, me->profile.xp);
        res_flash(res, "That avatar is still locked. Keep earning XP!");
        res_redirect(res, "/dashboard#avatars");
        return;
    }
    AvatarPick pick; memset(&pick, 0, sizeof pick);
    copy_field(pick.user_id, sizeof pick.user_id, me->user->id);
    copy_field(pick.avatar, sizeof pick.avatar, av->key);
    pick.chosen = now_s();
    db_add_avatar_pick(&pick);
    char msg[120]; snprintf(msg, sizeof msg, "%s is now your avatar.", av->name);
    res_flash(res, msg);
    res_redirect(res, "/dashboard#avatars");
}

/* A week of realistic practice, so the dashboard can be shown in a presentation. */
void handle_sample_data(Request *req, Response *res) {
    flow_handler("handle_sample_data()");
    Me *me = require_login(req, res);
    if (!me) return;
    if (me->na || me->nf) { res_flash(res, "Sample data can only be added to a new account."); res_redirect(res, "/dashboard"); return; }
    struct { int ago; const char *kind, *subject, *topic; int quiz; const char *diff; } plan[] = {
        {6, "practice", "calculus", "calc-limits", 0, "easy"}, {6, "practice", "calculus", "calc-deriv", 0, "easy"},
        {5, "practice", "discrete", "dm-logic", 0, "medium"},  {4, "practice", "calculus", "calc-integ", 0, "easy"},
        {4, "practice", "discrete", "dm-count", 0, "easy"},    {3, "practice", "calculus", "calc-deriv", 0, "medium"},
        {2, "practice", "discrete", "dm-sets", 0, "medium"},   {2, "quiz", "calculus", "-", 1, "easy"},
        {1, "practice", "calculus", "calc-integ", 0, "medium"},{1, "practice", "discrete", "dm-count", 0, "medium"},
        {0, "quiz", "discrete", "-", 1, "medium"},             {0, "practice", "calculus", "calc-limits", 0, "hard"},
    };
    const char *topics[6] = { "calc-limits", "calc-deriv", "calc-integ", "dm-logic", "dm-sets", "dm-count" };
    const int skill[6] = { 85, 70, 35, 80, 60, 45 };
    rand_seed(7);
    long long now = now_s();
    char uid[24]; copy_field(uid, sizeof uid, me->user->id);
    for (size_t k = 0; k < sizeof plan / sizeof plan[0]; k++) {
        Attempt a; memset(&a, 0, sizeof a);
        a.id[0] = 'a'; random_hex(a.id + 1, 6);
        copy_field(a.user_id, sizeof a.user_id, uid);
        copy_field(a.kind, sizeof a.kind, plan[k].kind); copy_field(a.subject, sizeof a.subject, plan[k].subject);
        copy_field(a.topic, sizeof a.topic, plan[k].topic); copy_field(a.difficulty, sizeof a.difficulty, plan[k].diff);
        a.quiz_no = plan[k].quiz;
        /* 10:00 Bangkok time on that day (k minutes later for each test), never in the future */
        long long day_start = (long long)(day_of(now) - plan[k].ago) * 86400 - TZ_OFFSET;
        a.finished = day_start + 10 * 3600 + (long long)k * 60;
        if (a.finished > now) {                                         /* early morning today */
            a.finished = now - (long long)(12 - k);
            if (a.finished < day_start) a.finished = day_start + (long long)k;
        }
        a.started = a.finished - 600;
        int idx[MAX_ANSWERS];
        a.nans = build_test(a.kind, a.subject, a.topic, a.quiz_no, a.difficulty, idx, MAX_ANSWERS);
        for (int i = 0; i < a.nans; i++) {
            const Question *q = &QBANK[idx[i]];
            int s = 50; for (int t = 0; t < 6; t++) if (streq(q->topic, topics[t])) s = skill[t];
            copy_field(a.ans[i].qid, sizeof a.ans[i].qid, q->id);
            a.ans[i].chosen = (int)(rand_next() % 100) < s ? q->answer : (q->answer == 'A' ? 'B' : 'A');
        }
        grade_attempt(&a, me->att, me->na);
        db_add_attempt(&a);
        me_reload(me);
    }
    const int fplan[9][2] = { {6, 25}, {5, 25}, {5, 25}, {4, 45}, {3, 25}, {2, 25}, {2, 25}, {1, 50}, {0, 25} };
    for (int i = 0; i < 9; i++) {
        Focus f; memset(&f, 0, sizeof f);
        copy_field(f.user_id, sizeof f.user_id, uid);
        long long day_start = (long long)(day_of(now) - fplan[i][0]) * 86400 - TZ_OFFSET;
        f.started = day_start + 15 * 3600 + i * 3600;                 /* afternoon of that day */
        if (f.started > now - fplan[i][1] * 60) f.started = now - fplan[i][1] * 60 < day_start ? day_start : now - fplan[i][1] * 60;
        f.minutes = fplan[i][1];
        db_add_focus(&f);
    }
    rand_seed((unsigned long)now ^ 0x9e3779b9UL);
    res_flash(res, "Sample week added: 12 tests and 9 focus sessions.");
    res_redirect(res, "/dashboard");
}
