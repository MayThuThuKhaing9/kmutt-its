/*
 * pages_focus.c — Focus Mode timer (Owner: Zen; XP rules by Huffle)
 *
 *   GET  /focus              the timer page (C draws the tree in every stage)
 *   POST /focus/start        C notes the start time on the server → "ticket"
 *   POST /focus/complete     C checks enough time really passed, then saves
 *                            1 line to data/focus.txt and adds Focus XP
 *
 * The only JavaScript is the countdown itself (public/js/focus.js).
 */
#include "pages.h"

#define MAX_TICKETS 200
typedef struct { char id[17]; char user_id[24]; int minutes; int demo; double started_ms; } Ticket;
static Ticket tickets[MAX_TICKETS];
static int next_ticket = 0;

/* The tree, from seed (0) to full tree (4); stage 5 is the wilted tree. */
static void tree_svg(Buf *b, int stage, int small) {
    if (small) buf_add(b, "<svg viewBox=\"0 0 100 130\" aria-hidden=\"true\">");
    else buf_printf(b, "<svg class=\"tree-stage%s\" data-stage=\"%d\" viewBox=\"0 0 100 130\" aria-hidden=\"true\">", stage == 0 ? " on" : "", stage);
    buf_add(b, "<ellipse cx=\"50\" cy=\"122\" rx=\"34\" ry=\"6\" fill=\"#d9e6cc\"/>");
    if (stage == 0) { buf_add(b, "<ellipse cx=\"50\" cy=\"116\" rx=\"7\" ry=\"5\" fill=\"#8a5a2b\"/></svg>"); return; }
    const char *leaf = stage == 5 ? "#b9a77a" : "#2f8f4e", *leaf2 = stage == 5 ? "#a8956a" : "#4caf6a";
    int trunk_h = stage == 1 ? 18 : stage == 2 ? 36 : stage == 3 ? 52 : 62;
    buf_printf(b, "<rect x=\"47\" y=\"%d\" width=\"6\" height=\"%d\" rx=\"2\" fill=\"#8a5a2b\"/>", 120 - trunk_h, trunk_h);
    if (stage == 1) { buf_printf(b, "<ellipse cx=\"42\" cy=\"100\" rx=\"8\" ry=\"4\" fill=\"%s\" transform=\"rotate(-25 42 100)\"/><ellipse cx=\"58\" cy=\"100\" rx=\"8\" ry=\"4\" fill=\"%s\" transform=\"rotate(25 58 100)\"/></svg>", leaf2, leaf2); return; }
    int r = stage == 2 ? 18 : stage == 3 ? 26 : 32, cy = 120 - trunk_h;
    if (stage == 5) cy += 10;
    buf_printf(b, "<circle cx=\"50\" cy=\"%d\" r=\"%d\" fill=\"%s\"/>", cy, r, leaf);
    if (stage >= 3) buf_printf(b, "<circle cx=\"%d\" cy=\"%d\" r=\"%d\" fill=\"%s\"/><circle cx=\"%d\" cy=\"%d\" r=\"%d\" fill=\"%s\"/>",
                               50 - r * 2 / 3, cy + r / 3, r * 2 / 3, leaf2, 50 + r * 2 / 3, cy + r / 3, r * 2 / 3, leaf2);
    if (stage == 4) buf_printf(b, "<circle cx=\"40\" cy=\"%d\" r=\"3\" fill=\"#ffe45c\"/><circle cx=\"62\" cy=\"%d\" r=\"3\" fill=\"#ffe45c\"/>", cy - 8, cy + 4);
    buf_add(b, "</svg>");
}

static int focus_xp_today(const Me *me, int *minutes_today, int *sessions_today) {
    int today = day_of(now_s()), xp = 0;
    *minutes_today = 0; *sessions_today = 0;
    for (int i = 0; i < me->nf; i++) if (day_of(me->foc[i]->started) == today) {
        xp += focus_session_xp(me->foc[i]->minutes); *minutes_today += me->foc[i]->minutes; (*sessions_today)++;
    }
    return xp < FOCUS_DAY_CAP ? xp : FOCUS_DAY_CAP;
}

void handle_focus(Request *req, Response *res) {
    flow_handler("handle_focus()");
    Me *me = require_login(req, res);
    if (!me) return;
    int minutes = parse_int(q_get(req, "min"), 25);
    if (minutes < 1) minutes = 1;
    if (minutes > 120) minutes = 120;
    int demo = q_get(req, "demo") != NULL;
    int mt, st, today_xp = focus_xp_today(me, &mt, &st);
    int session_xp = focus_session_xp(minutes);
    int would = session_xp < FOCUS_DAY_CAP - today_xp ? session_xp : FOCUS_DAY_CAP - today_xp;
    flow("gamify: focus XP today %d / %d; a %d-minute session would add %d XP", today_xp, FOCUS_DAY_CAP, minutes, would);

    Buf *b = &res->body;
    page_start(b, req, res, "Focus Mode", "focus", me);
    buf_add(b, "<div class=\"wrap page\"><div class=\"page-head\"><h1>Focus Mode</h1><p class=\"lead\">Pick a time, press Start and study until the tree is fully grown. "
               "If you give up early, the tree wilts and the session isn't saved.</p></div><div class=\"focus-grid\">");

    /* Timer card */
    buf_printf(b, "<section class=\"panel timer-card\" id=\"focus\" data-minutes=\"%d\" data-demo=\"%d\">", minutes, demo);
    buf_add(b, "<div class=\"ring-wrap\"><svg viewBox=\"0 0 200 200\" aria-hidden=\"true\"><circle cx=\"100\" cy=\"100\" r=\"92\" fill=\"none\" stroke=\"#e8eefb\" stroke-width=\"10\"/>"
               "<circle id=\"ring\" cx=\"100\" cy=\"100\" r=\"92\" fill=\"none\" stroke=\"#2b4c9b\" stroke-width=\"10\" stroke-linecap=\"round\" "
               "stroke-dasharray=\"578\" stroke-dashoffset=\"578\" transform=\"rotate(-90 100 100)\"/></svg><div class=\"tree-holder\">");
    for (int s = 0; s <= 5; s++) tree_svg(b, s, 0);
    buf_printf(b, "</div></div><div class=\"time-big\" id=\"time\" role=\"timer\">%02d:00</div>", minutes);
    buf_printf(b, "<p class=\"status-line\" id=\"status\" aria-live=\"polite\">%s</p>", demo ? "Presentation mode: 1 minute passes every second." : "Ready when you are.");
    buf_add(b, "<div class=\"presets\" role=\"group\" aria-label=\"Session length\">");
    const int presets[5] = { 15, 25, 45, 60, 90 };
    for (int i = 0; i < 5; i++)
        buf_printf(b, "<a class=\"preset\" href=\"/focus?min=%d%s\" aria-pressed=\"%s\">%d min</a>", presets[i], demo ? "&amp;demo=1" : "", presets[i] == minutes ? "true" : "false", presets[i]);
    buf_add(b, "</div><div class=\"btn-row\" style=\"justify-content:center\"><button class=\"btn btn-primary\" id=\"start\" type=\"button\">Start</button>"
               "<button class=\"btn btn-danger\" id=\"giveup\" type=\"button\" hidden>Give up</button></div>"
               "<noscript><p class=\"warn-line\">The countdown needs JavaScript turned on in your browser.</p></noscript>");
    /* Filled in by focus.js when time is up, then sent to the C server */
    buf_printf(b, "<form id=\"done-form\" method=\"post\" action=\"/focus/complete\" hidden><input type=\"hidden\" name=\"ticket\" id=\"ticket\"></form>");
    buf_printf(b, "<form method=\"get\" action=\"/focus\" class=\"btn-row\" style=\"justify-content:center;margin-top:18px\">"
                  "<label class=\"small\" for=\"custom\">Custom (1–120 min)</label><input class=\"input\" id=\"custom\" name=\"min\" type=\"number\" min=\"1\" max=\"120\" value=\"%d\" style=\"width:90px\">%s"
                  "<button class=\"btn btn-quiet btn-sm\">Set</button></form>", minutes, demo ? "<input type=\"hidden\" name=\"demo\" value=\"1\">" : "");
    buf_add(b, "</section>");

    /* Side: XP and today's forest */
    buf_add(b, "<div class=\"stack\"><section class=\"panel\"><h2>Focus XP</h2>");
    if (minutes < FOCUS_MIN_MIN) buf_printf(b, "<p>Sessions shorter than %d minutes are fine for practice but earn no XP.</p>", FOCUS_MIN_MIN);
    else buf_printf(b, "<p class=\"xp-line\">This session: <mark>+%d XP</mark>%s</p>", would, would < session_xp ? " (today's limit is almost reached)" : "");
    buf_printf(b, "<p class=\"small muted\">2 XP per minute, sessions from 10 to 60 minutes count (longer ones count as 60). "
                  "You can earn up to %d focus XP a day. Today so far: <b>%d / %d XP</b>.</p></section>", FOCUS_DAY_CAP, today_xp, FOCUS_DAY_CAP);
    buf_printf(b, "<section class=\"panel\"><h2>Today's forest</h2><p class=\"small muted\">%d session%s · %d minutes</p><div class=\"forest\">",
               st, st == 1 ? "" : "s", mt);
    int today = day_of(now_s());
    for (int i = 0; i < me->nf; i++) if (day_of(me->foc[i]->started) == today) {
        buf_printf(b, "<span title=\"%d minutes\">", me->foc[i]->minutes); tree_svg(b, 4, 1); buf_add(b, "</span>");
    }
    if (!st) buf_add(b, "<span class=\"small muted\">Your trees from today will grow here.</span>");
    buf_add(b, "</div></section><section class=\"panel panel-tight\"><p class=\"small\">");
    if (demo) buf_add(b, "Presentation mode is on. <a href=\"/focus\">Turn it off</a>");
    else buf_printf(b, "Showing this in class? <a href=\"/focus?min=%d&amp;demo=1\">Presentation mode</a> runs the timer 60× faster.", minutes);
    buf_add(b, "</p></section></div></div></div>");
    page_end(b, "/js/focus.js");
}

/* Called by focus.js when Start is pressed. Answers with a small JSON text. */
void handle_focus_start(Request *req, Response *res) {
    flow_handler("handle_focus_start()");
    Me *me = me_load(req);
    if (!me->user) { res_text(res, 401, "application/json", "{\"error\":\"Log in first\"}"); return; }
    int minutes = parse_int(f_get(req, "minutes"), 0);
    if (minutes < 1 || minutes > 120) { res_text(res, 400, "application/json", "{\"error\":\"Minutes must be 1 to 120\"}"); return; }
    Ticket *t = &tickets[next_ticket];
    next_ticket = (next_ticket + 1) % MAX_TICKETS;
    memset(t, 0, sizeof *t);
    random_hex(t->id, 8);
    copy_field(t->user_id, sizeof t->user_id, me->user->id);
    t->minutes = minutes;
    t->demo = f_get(req, "demo") && streq(f_get(req, "demo"), "1");
    t->started_ms = now_ms();
    flow("memory: focus ticket %s, %d minutes%s, start time noted on the server", t->id, minutes, t->demo ? " (presentation mode)" : "");
    res->no_store = 1;
    res->status = 200;
    copy_field(res->content_type, sizeof res->content_type, "application/json");
    buf_printf(&res->body, "{\"ticket\":\"%s\",\"minutes\":%d}", t->id, minutes);
}

void handle_focus_complete(Request *req, Response *res) {
    flow_handler("handle_focus_complete()");
    Me *me = require_login(req, res);
    if (!me) return;
    const char *id = f_get(req, "ticket");
    Ticket *t = NULL;
    for (int i = 0; i < MAX_TICKETS && id && *id; i++) if (streq(tickets[i].id, id)) t = &tickets[i];
    if (!t || !streq(t->user_id, me->user->id)) {
        flow("check failed: unknown focus ticket");
        res_flash(res, "That session couldn't be saved. Please start a new one.");
        res_redirect(res, "/focus");
        return;
    }
    double elapsed = (now_ms() - t->started_ms) / 1000.0;
    double needed = t->demo ? t->minutes - 2 : t->minutes * 60.0 - 5;
    flow("check: %.0f seconds passed on the server clock, need at least %.0f%s", elapsed, needed, t->demo ? " (presentation mode: 1 s = 1 min)" : "");
    if (elapsed < needed) {
        flow("check failed: the timer finished too early → not saved");
        res_flash(res, "That session ended too early to count.");
        t->id[0] = '\0';
        res_redirect(res, "/focus");
        return;
    }
    Focus f; memset(&f, 0, sizeof f);
    copy_field(f.user_id, sizeof f.user_id, me->user->id);
    f.minutes = t->minutes;
    f.started = now_s() - (t->demo ? t->minutes * 60 : (long long)elapsed);
    int gained = focus_xp_for_new(me->foc, me->nf, &f);
    int xp_before = me->profile.xp;
    db_add_focus(&f);
    me_reload(me);
    flow("gamify: +%d focus XP (daily cap %d) → XP %d → %d, Level %d", gained, FOCUS_DAY_CAP, xp_before, me->profile.xp, me->profile.level);
    char msg[200];
    if (gained > 0) snprintf(msg, sizeof msg, "Session saved! %d minutes, +%d XP. Your tree joined today's forest.", f.minutes, gained);
    else snprintf(msg, sizeof msg, "Session saved! %d minutes. %s", f.minutes, f.minutes < FOCUS_MIN_MIN ? "Sessions under 10 minutes earn no XP." : "You've reached today's 200 focus XP limit.");
    if (me->profile.level > xp_before / PER_PIECE && xp_before < POINT_CAP) { size_t l = strlen(msg); snprintf(msg + l, sizeof msg - l, " Level up: Level %d!", me->profile.level); }
    res_flash(res, msg);
    t->id[0] = '\0';
    char url[60]; snprintf(url, sizeof url, "/focus?min=%d%s", t->minutes, t->demo ? "&demo=1" : "");
    res_redirect(res, url);
}
