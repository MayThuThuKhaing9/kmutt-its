/*
 * pages_focus.c — Focus Mode: the garden timer and the flower collection (Owner: Zen; XP rules by Huffle)
 *
 *   GET  /focus              the garden, the timer (Focus or Pomodoro) and My flower collection
 *   POST /focus/start        C notes the start time on the server → "ticket"
 *   POST /focus/complete     C checks the focus time against its own clock, then saves
 *                            1 line to data/focus.txt, adds Focus XP and updates the
 *                            flower collection (Formula 14 in gamify.c)
 *
 * The garden, the timer and the collection are drawn by JavaScript in public/js/garden/;
 * public/js/focus.js connects them to these handlers.
 */
#include "pages.h"

#define MAX_TICKETS 200
typedef struct { char id[17]; char user_id[24]; int demo; double started_ms; } Ticket;
static Ticket tickets[MAX_TICKETS];
static int next_ticket = 0;

#define DEMO_SPEED 60          /* presentation mode: 1 hour of focus passes in 1 minute */
#define MAX_SESSION_MIN (12 * 60)

/* A kind word when a session is saved (the same messages as the garden timer). */
static const char *encouragement(int minutes) {
    static const char *MSG_SHORT[] = { "Every small start counts, and you showed up.", "Even a few minutes is a step forward.", "Be gentle with yourself, beginning is the hardest part." };
    static const char *MSG_MID[]   = { "Nice work, you're growing something real.", "Steady effort looks good on you.", "Every minute you gave today is blooming." };
    static const char *MSG_LONG[]  = { "What a focus, your garden is proud of you.", "Look how far you've grown, be proud.", "You're doing beautifully, now rest gently." };
    int k = (int)(rand_next() % 3);
    return minutes < 10 ? MSG_SHORT[k] : minutes < 60 ? MSG_MID[k] : MSG_LONG[k];
}

static void flowers_json(Buf *b, const int counts[NFLOWERS]) {
    int first = 1;
    buf_add(b, "{");
    for (int n = 0; n < NFLOWERS; n++) if (counts[n]) { buf_printf(b, "%s\"%d\":{\"count\":%d}", first ? "" : ",", n + 1, counts[n]); first = 0; }
    buf_add(b, "}");
}

void handle_focus(Request *req, Response *res) {
    flow_handler("handle_focus()");
    Me *me = require_login(req, res);
    if (!me) return;
    int demo = q_get(req, "demo") != NULL;
    int today = day_of(now_s()), today_xp = 0, minutes_today = 0, sessions_today = 0;
    for (int i = 0; i < me->nf; i++) if (day_of(me->foc[i]->started) == today) {
        today_xp += focus_session_xp(me->foc[i]->minutes); minutes_today += me->foc[i]->minutes; sessions_today++;
    }
    if (today_xp > FOCUS_DAY_CAP) today_xp = FOCUS_DAY_CAP;
    int counts[NFLOWERS];
    int kinds = flower_collection(counts, me->foc, me->nf);
    flow("gamify: focus XP today %d / %d; flower collection %d / %d (from %d focus sessions)", today_xp, FOCUS_DAY_CAP, kinds, NFLOWERS, me->nf);

    Buf *b = &res->body;
    page_start(b, req, res, "Focus Mode", "focus", me);
    buf_add(b, "<link rel=\"stylesheet\" href=\"/css/garden.css\">"
               "<div class=\"wrap page\"><div class=\"page-head\"><h1>Focus Mode</h1><p class=\"lead\">Press Start and study while your garden grows. "
               "Every full hour of focus in one session plants a new flower for your collection. Press Stop when you're done to save the session.</p></div>");

    /* The garden: filled in by garden.js, timer.js and focus.js */
    buf_printf(b, "<section class=\"garden gdn\" id=\"focus\" data-demo=\"%d\" aria-label=\"Focus timer and garden\">"
                  "<svg id=\"scene\" viewBox=\"0 -170 1000 870\" preserveAspectRatio=\"xMidYMax meet\" role=\"img\" aria-label=\"Garden that grows as you focus\"></svg>"
                  "<div id=\"timer\" class=\"timer-slot\"></div>"
                  "<p class=\"garden-status\" id=\"garden-status\" role=\"status\"%s>%s</p>"
                  "<a class=\"col-btn\" href=\"#collection\">🌸 My flowers</a>"
                  "<noscript><p class=\"garden-status\">The timer and the garden need JavaScript turned on in your browser.</p></noscript></section>",
               demo, demo ? "" : " hidden", demo ? "Presentation mode: 1 hour of focus passes in 1 minute." : "");
    buf_add(b, "<form id=\"done-form\" method=\"post\" action=\"/focus/complete\" hidden>"
               "<input type=\"hidden\" name=\"ticket\" id=\"f-ticket\"><input type=\"hidden\" name=\"focus_seconds\" id=\"f-seconds\">"
               "<input type=\"hidden\" name=\"mode\" id=\"f-mode\">");
    if (demo) buf_add(b, "<input type=\"hidden\" name=\"demo\" value=\"1\">");
    buf_add(b, "</form>");

    /* XP, today, presentation mode */
    buf_add(b, "<div class=\"grid-3 focus-info\"><section class=\"panel\"><h2>Focus XP</h2>");
    buf_printf(b, "<p class=\"xp-line\">Today so far: <mark>%d / %d XP</mark></p>", today_xp, FOCUS_DAY_CAP);
    buf_printf(b, "<p class=\"small muted\">2 XP per minute of focus. Sessions from %d minutes count, up to %d minutes per session, "
                  "and you can earn up to %d focus XP a day. In Pomodoro mode only the study time counts.</p></section>",
               FOCUS_MIN_MIN, FOCUS_MAX_MIN, FOCUS_DAY_CAP);
    buf_printf(b, "<section class=\"panel\"><h2>Today</h2><p class=\"small muted\">%d session%s · %d minute%s of focus</p><div class=\"session-pills\">",
               sessions_today, sessions_today == 1 ? "" : "s", minutes_today, minutes_today == 1 ? "" : "s");
    for (int i = 0; i < me->nf; i++) if (day_of(me->foc[i]->started) == today) {
        int m = me->foc[i]->minutes;
        if (m >= 60) buf_printf(b, "<span class=\"pill\">%dh %02dm</span>", m / 60, m % 60);
        else buf_printf(b, "<span class=\"pill\">%d min</span>", m);
    }
    if (!sessions_today) buf_add(b, "<span class=\"small muted\">Your sessions from today will show up here.</span>");
    buf_add(b, "</div></section><section class=\"panel\"><h2>Presenting?</h2><p class=\"small\">");
    if (demo) buf_add(b, "Presentation mode is on: the timer runs 60× faster, so a new flower grows every minute. <a href=\"/focus\">Turn it off</a>");
    else buf_add(b, "<a href=\"/focus?demo=1\">Presentation mode</a> runs the timer 60× faster, so a new flower grows every minute.");
    buf_add(b, "</p></section></div>");

    /* My flower collection: collection.js draws the cards from data-flowers */
    buf_add(b, "<section class=\"panel gdn\" id=\"collection\" data-flowers=\"");
    Buf json; buf_init(&json); flowers_json(&json, counts); buf_html(b, json.s); buf_free(&json);
    buf_printf(b, "\"><h2>My flower collection</h2><p class=\"muted\">%d / %d collected. Complete hour 1, 2, 3… of focus in one session to earn each flower.</p><ul class=\"fc-fallback\">",
               kinds, NFLOWERS);
    for (int n = 0; n < NFLOWERS; n++) if (counts[n]) buf_printf(b, "<li class=\"pill\">%s ×%d</li>", FLOWER_NAMES[n], counts[n]);
    buf_add(b, "</ul></section></div>"
               "<script src=\"/js/garden/flowers.js\"></script><script src=\"/js/garden/garden.js\"></script>"
               "<script src=\"/js/garden/timer.js\"></script><script src=\"/js/garden/collection.js\"></script>"
               "<script src=\"/js/focus-start.js\"></script>\n");   /* start screen: waits for the page to load */
    page_end(b, "/js/focus.js");
}

/* Called by focus.js when Start is pressed. Answers with a small JSON text. */
void handle_focus_start(Request *req, Response *res) {
    flow_handler("handle_focus_start()");
    Me *me = me_load(req);
    if (!me->user) { res_text(res, 401, "application/json", "{\"error\":\"Log in first\"}"); return; }
    Ticket *t = &tickets[next_ticket];
    next_ticket = (next_ticket + 1) % MAX_TICKETS;
    memset(t, 0, sizeof *t);
    random_hex(t->id, 8);
    copy_field(t->user_id, sizeof t->user_id, me->user->id);
    t->demo = f_get(req, "demo") && streq(f_get(req, "demo"), "1");
    t->started_ms = now_ms();
    flow("memory: focus ticket %s%s, start time noted on the server", t->id, t->demo ? " (presentation mode, 60x faster)" : "");
    res->no_store = 1;
    res->status = 200;
    copy_field(res->content_type, sizeof res->content_type, "application/json");
    buf_printf(&res->body, "{\"ticket\":\"%s\"}", t->id);
}

/* Called when Stop is pressed (or the page is closed while the timer runs). */
void handle_focus_complete(Request *req, Response *res) {
    flow_handler("handle_focus_complete()");
    Me *me = require_login(req, res);
    if (!me) return;
    const char *id = f_get(req, "ticket");
    Ticket *t = NULL;
    for (int i = 0; i < MAX_TICKETS && id && *id; i++) if (streq(tickets[i].id, id)) t = &tickets[i];
    if (!t || !streq(t->user_id, me->user->id)) {
        flow("check failed: unknown focus ticket (already saved, or the server restarted)");
        res_flash(res, "That session couldn't be saved. Please start a new one.");
        res_redirect(res, "/focus");
        return;
    }
    int demo = t->demo;
    t->id[0] = '\0';                                            /* a ticket can be used once */
    const char *back = demo ? "/focus?demo=1" : "/focus";

    /* The browser says how long you focused. C checks it against the server clock:
       focus time can never be longer than the time that really passed (pauses and
       Pomodoro breaks only make it shorter). */
    double elapsed = (now_ms() - t->started_ms) / 1000.0;
    double allowed = (elapsed + 5) * (demo ? DEMO_SPEED : 1);
    double claimed = (double)parse_int(f_get(req, "focus_seconds"), 0);
    if (claimed < 0) claimed = 0;
    flow("check: browser says %.0f s of focus (%s mode); the server clock allows up to %.0f s%s", claimed,
         streq(f_get(req, "mode"), "pomodoro") ? "Pomodoro" : "Focus", allowed, demo ? " (presentation mode: 60x)" : "");
    if (claimed > allowed) { flow("check: too long → counted as %.0f s", allowed); claimed = allowed; }
    int minutes = (int)(claimed / 60);
    if (minutes > MAX_SESSION_MIN) minutes = MAX_SESSION_MIN;
    if (minutes < 1) {
        flow("check: under 1 minute → not saved");
        res_flash(res, "Sessions shorter than 1 minute aren't saved. Try again when you're ready.");
        res_redirect(res, back);
        return;
    }

    int before[NFLOWERS], after[NFLOWERS];
    flower_collection(before, me->foc, me->nf);
    Focus f; memset(&f, 0, sizeof f);
    copy_field(f.user_id, sizeof f.user_id, me->user->id);
    f.minutes = minutes;
    f.started = now_s() - (demo ? (long long)minutes * 60 : (long long)elapsed);
    int gained = focus_xp_for_new(me->foc, me->nf, &f);
    int xp_before = me->profile.xp;
    db_add_focus(&f);
    me_reload(me);
    flower_collection(after, me->foc, me->nf);
    flow("gamify: +%d focus XP (daily cap %d) → XP %d → %d, Level %d", gained, FOCUS_DAY_CAP, xp_before, me->profile.xp, me->profile.level);

    char msg[280], len[24];
    if (minutes >= 60) snprintf(len, sizeof len, "%dh %02dm", minutes / 60, minutes % 60);
    else snprintf(len, sizeof len, "%d min", minutes);
    if (gained > 0) snprintf(msg, sizeof msg, "Saved: %s of focus, +%d XP. %s", len, gained, encouragement(minutes));
    else snprintf(msg, sizeof msg, "Saved: %s of focus. %s %s", len, minutes < FOCUS_MIN_MIN ? "Sessions under 10 minutes earn no XP." : "Today's 200 focus XP are already yours.", encouragement(minutes));
    int newest = -1;
    for (int n = 0; n < NFLOWERS; n++) if (after[n] > before[n]) {
        flow("garden: %d full hour%s in this session → %s collected (×%d)", n + 1, n ? "s" : "", FLOWER_NAMES[n], after[n]);
        if (!before[n]) newest = n;
    }
    size_t l = strlen(msg);
    if (newest >= 0) snprintf(msg + l, sizeof msg - l, " New flower: %s!", FLOWER_NAMES[newest]);
    l = strlen(msg);
    if (me->profile.level > xp_before / PER_PIECE && xp_before < POINT_CAP) snprintf(msg + l, sizeof msg - l, " Level %d!", me->profile.level);
    res_flash(res, msg);
    res_redirect(res, back);
}
