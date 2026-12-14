/*
 * pages_layout.c — the frame around every page: <head>, nav bar, footer,
 * plus shared pieces like the avatar and the level bar (Owner: Zen)
 */
#include "pages.h"

static Me me_data;

/* Who is this? The browser sends the login token in a cookie called "sid". */
Me *me_load(const Request *req) {
    memset(&me_data, 0, sizeof me_data);
    me_data.user = db_user_by_token(req->cookie_sid);
    if (me_data.user) {
        flow("auth: cookie sid=%.8s… → user \"%s\" (found in data/sessions.txt)", req->cookie_sid, me_data.user->name);
        flow_user(me_data.user->name);
        me_reload(&me_data);
    } else if (req->cookie_sid[0]) {
        flow("auth: cookie sid=%.8s… is not a valid login (logged out?)", req->cookie_sid);
    }
    return &me_data;
}

void me_reload(Me *me) {
    if (!me->user) return;
    me->na = db_user_attempts(me->user->id, me->att, MAX_ROWS);
    me->nf = db_user_focus(me->user->id, me->foc, MAX_ROWS);
    profile_compute(&me->profile, me->att, me->na, me->foc, me->nf, now_s());
}

Me *require_login(const Request *req, Response *res) {
    Me *me = me_load(req);
    if (me->user) return me;
    Buf url; buf_init(&url);
    buf_add(&url, "/login?next=");
    Buf next; buf_init(&next);
    buf_add(&next, req->path);
    if (req->query_raw[0]) { buf_add(&next, "?"); buf_add(&next, req->query_raw); }
    buf_url(&url, next.s);
    res_redirect(res, url.s);
    flow("auth: not logged in → send to the login page first");
    buf_free(&url); buf_free(&next);
    return NULL;
}

const char *category_name(const char *cat) {
    if (streq(cat, "past-exam")) return "Past exam";
    if (streq(cat, "quiz")) return "Quiz";
    return "Study guide";
}

static void nav_link(Buf *b, const char *href, const char *label, const char *key, const char *active) {
    buf_printf(b, "<li><a href=\"%s\"%s>%s</a></li>", href, streq(key, active) ? " aria-current=\"page\"" : "", label);
}

void page_start(Buf *b, const Request *req, Response *res, const char *title, const char *nav, Me *me) {
    buf_add(b, "<!DOCTYPE html>\n<html lang=\"en\">\n<head>\n<meta charset=\"utf-8\">\n"
               "<meta name=\"viewport\" content=\"width=device-width, initial-scale=1\">\n<title>");
    if (title && *title) { buf_html(b, title); buf_add(b, " · "); }
    buf_add(b, "KMUTT ITS</title>\n"
               "<link rel=\"icon\" href=\"/assets/kmutt-icon-32.png\" type=\"image/png\" sizes=\"32x32\">\n"
               "<link rel=\"icon\" href=\"/assets/kmutt-icon-192.png\" type=\"image/png\" sizes=\"192x192\">\n"
               "<link rel=\"apple-touch-icon\" href=\"/assets/kmutt-icon-180.png\">\n"
               "<link rel=\"preconnect\" href=\"https://fonts.googleapis.com\">\n"
               "<link rel=\"preconnect\" href=\"https://fonts.gstatic.com\" crossorigin>\n"
               "<link rel=\"stylesheet\" href=\"https://fonts.googleapis.com/css2?family=IBM+Plex+Sans:ital,wght@0,400;0,600;0,700;1,400&family=IBM+Plex+Sans+Thai:wght@400;600;700&family=Caveat:wght@600&display=swap\">\n"
               "<link rel=\"stylesheet\" href=\"/css/site.css\">\n<link rel=\"stylesheet\" href=\"/css/avatar-reveal.css\">\n"
               "</head>\n<body>\n<a class=\"sr-only\" href=\"#main\">Skip to content</a>\n");

    /* Nav bar (the Menu button on phones is a checkbox, so no JavaScript is needed) */
    buf_add(b, "<header class=\"site-header\"><div class=\"wrap\"><nav class=\"nav\" aria-label=\"Main\">"
               "<a class=\"brand\" href=\"/\"><img class=\"brand-mark\" src=\"/assets/kmutt-logo.jpg\" alt=\"\" width=\"2278\" height=\"2576\">KMUTT ITS</a>"
               "<form class=\"nav-search\" role=\"search\" action=\"/search\" method=\"get\">"
               "<label class=\"sr-only\" for=\"site-q\">Search topics and resources</label>"
               "<svg viewBox=\"0 0 24 24\" fill=\"none\" stroke=\"currentColor\" stroke-width=\"2.4\" aria-hidden=\"true\"><circle cx=\"11\" cy=\"11\" r=\"7\"/><path d=\"m20 20-3.5-3.5\"/></svg>"
               "<input id=\"site-q\" class=\"input\" name=\"q\" type=\"search\" placeholder=\"Search topics\" value=\"");
    buf_html(b, streq(req->path, "/search") && q_get(req, "q") ? q_get(req, "q") : "");
    buf_add(b, "\"></form>"
               "<input type=\"checkbox\" id=\"nav-open\" class=\"nav-check\" aria-label=\"Open menu\">"
               "<label class=\"nav-toggle\" for=\"nav-open\">Menu</label><ul class=\"nav-links\">");
    if (me && me->user) {
        nav_link(b, "/", "Home", "home", nav);
        nav_link(b, "/subjects", "Practice", "subjects", nav);
        nav_link(b, "/resources", "Resource Hub", "resources", nav);
        nav_link(b, "/focus", "Focus Mode", "focus", nav);
        nav_link(b, "/dashboard", "My Progress", "dashboard", nav);
    } else {
        nav_link(b, "/", "Home", "home", nav);
        nav_link(b, "/about", "About", "about", nav);
        nav_link(b, "/subjects", "Subjects", "subjects", nav);
        nav_link(b, "/contact", "Contact", "contact", nav);
    }
    buf_add(b, "</ul><div class=\"nav-me\">");
    if (me && me->user) {
        buf_printf(b, "<a class=\"me-chip\" href=\"/dashboard\" title=\"Level %d, %d XP, %d-day streak\"><span class=\"lv\">Lv %d</span>%d XP</a>"
                      "<form method=\"post\" action=\"/logout\"><button class=\"btn btn-quiet btn-sm\">Log out</button></form>",
                   me->profile.level, me->profile.xp, me->profile.streak, me->profile.level, me->profile.xp);
    } else {
        buf_add(b, "<a class=\"btn btn-quiet btn-sm\" href=\"/login\">Log in</a><a class=\"btn btn-primary btn-sm\" href=\"/register\">Sign up</a>");
    }
    buf_add(b, "</div></nav></div></header>\n<main id=\"main\">\n");

    /* One-time message from the previous action ("Session saved! +50 XP") */
    if (req->cookie_flash[0]) {
        buf_add(b, "<div class=\"toast\" role=\"status\">");
        buf_html(b, req->cookie_flash);
        buf_add(b, "</div>");
        res_cookie(res, "flash", "", 0);                    /* show it only once */
    }
}

void page_end(Buf *b, const char *script) {
    buf_add(b, "\n</main>\n<footer class=\"site-footer\"><div class=\"wrap footer-grid\">"
               "<div><img class=\"footer-logo\" src=\"/assets/kmutt-logo.jpg\" alt=\"KMUTT logo\" width=\"2278\" height=\"2576\" loading=\"lazy\">"
               "<h2>KMUTT Intelligent Tutoring System</h2><p class=\"small\">A study companion for Calculus, Discrete Mathematics and C Programming, "
               "built by KMUTT engineering students for KMUTT engineering students. CPE101 final project, 2026. "
               "Every page is built by our C program.</p></div>"
               "<div><h2>Pages</h2><ul><li><a href=\"/about\">About us</a></li><li><a href=\"/subjects\">Subjects</a></li>"
               "<li><a href=\"/resources\">Resource Hub</a></li><li><a href=\"/contact\">Contact</a></li>"
               "<li><a href=\"/admin\">Behind the scenes</a></li></ul></div>"
               "<div><h2>KMUTT Bangmod</h2><p class=\"small\">126 Pracha Uthit Rd., Bang Mod, Thung Khru, Bangkok 10140<br>0 2470 8000</p></div>"
               "</div></footer>\n");
    if (script) buf_printf(b, "<script src=\"%s\"></script>\n", script);
    buf_add(b, "</body>\n</html>\n");
}

/* An avatar picture: sharp when unlocked, big pixels while it is still being revealed. */
void avatar_img(Buf *b, const Avatar *av, int pct, const char *alt) {
    int px = avatar_pixels(pct);
    if (px) buf_printf(b, "<img class=\"px\" src=\"/assets/avatars/px/%s-%d.png\" alt=\"%s\">", av->key, px, alt);
    else buf_printf(b, "<img src=\"/assets/avatars/%s.jpg\" alt=\"%s\">", av->key, alt);
}

/* The student's avatar: one of KMUTT's five O-Ranger mascots (Formula 15).
   Before the first one is unlocked, O-RO shows as pixels that sharpen with XP.
   When animate is on and this test unlocked a new avatar, it pops in. */
void render_avatar(Buf *b, const char *user_id, int xp_before, int xp_after, int animate) {
    if (xp_after > POINT_CAP) xp_after = POINT_CAP;
    if (xp_before > POINT_CAP) xp_before = POINT_CAP;
    int open = avatars_unlocked(xp_after);
    const Avatar *av = avatar_for(user_id ? db_user_avatar(user_id) : NULL, xp_after);
    int pct = open ? 100 : avatar_reveal(av, xp_after);
    int fresh = animate && open > avatars_unlocked(xp_before);
    buf_printf(b, "<div class=\"avatar-reveal%s%s\" role=\"img\" aria-label=\"Avatar: %s, %s%s\">",
               fresh ? " just-unlocked" : "", open == NAVATARS ? " is-unlocked" : "", av->name, av->title, pct < 100 ? " (still being revealed)" : "");
    avatar_img(b, av, pct, "");
    if (pct < 100) buf_printf(b, "<span class=\"avatar-name\">%s · %d%%</span></div>", av->name, pct);
    else buf_printf(b, "<span class=\"avatar-name\">%s</span></div>", av->name);
}

/* "Revealing PI: 37%" with a small pixel picture and a bar. On the test report it
   also says how much this test revealed. */
void render_avatar_next(Buf *b, int xp_before, int xp_after) {
    if (xp_after > POINT_CAP) xp_after = POINT_CAP;
    if (xp_before > POINT_CAP) xp_before = POINT_CAP;
    const Avatar *nx = avatar_next(xp_after);
    if (!nx) { buf_add(b, "<p class=\"avatar-next small\"><b>All 5 avatars revealed!</b></p>"); return; }
    int pct = avatar_reveal(nx, xp_after), was = avatar_reveal(nx, xp_before);
    buf_add(b, "<div class=\"avatar-next\"><div class=\"avatar-next-pic\">");
    avatar_img(b, nx, pct, "");
    buf_printf(b, "</div><div class=\"avatar-next-text\"><span class=\"small\">Revealing <b>%s</b>: %d%%", nx->name, pct);
    if (pct > was) buf_printf(b, " <mark>+%d%%</mark>", pct - was);
    buf_printf(b, "</span><div class=\"avatar-next-bar\"><span style=\"width:%d%%\"></span></div>"
                  "<span class=\"small muted\">%d XP to unlock %s</span></div></div>", pct, nx->xp - xp_after, nx->name);
}

void render_level_bar(Buf *b, const Profile *p) {
    buf_printf(b, "<div class=\"levelbar\" role=\"progressbar\" aria-valuemin=\"0\" aria-valuemax=\"4000\" aria-valuenow=\"%d\" aria-label=\"XP toward the top level\">"
                  "<span style=\"width:%d.%d%%\"></span></div>"
                  "<div class=\"levelbar-labels\"><span>Level %d of 16 · %d / 4,000 XP</span><span>",
               p->xp < POINT_CAP ? p->xp : POINT_CAP, p->pct10 / 10, p->pct10 % 10, p->level, p->xp);
    if (p->unlocked) buf_add(b, "Top level!");
    else buf_printf(b, "%d XP to Level %d", p->to_next, p->level + 1);
    buf_add(b, "</span></div>");
}

void render_empty(Buf *b, const char *title, const char *text, const char *link, const char *link_text) {
    buf_add(b, "<div class=\"empty\"><h2>"); buf_html(b, title); buf_add(b, "</h2><p>"); buf_html(b, text); buf_add(b, "</p>");
    if (link) { buf_printf(b, "<a class=\"btn btn-primary\" href=\"%s\">", link); buf_html(b, link_text); buf_add(b, "</a>"); }
    buf_add(b, "</div>");
}
