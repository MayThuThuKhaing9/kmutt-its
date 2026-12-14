/*
 * pages_public.c — Home, About, Contact, Subjects, one Subject, Search (Owner: Zen)
 */
#include "pages.h"

/* ── Home ────────────────────────────────────────────────────────────── */
void handle_home(Request *req, Response *res) {
    flow_handler("handle_home()");
    Me *me = me_load(req);
    Buf *b = &res->body;
    page_start(b, req, res, NULL, "home", me);
    buf_add(b, "<section class=\"hero\"><div class=\"wrap hero-grid\"><div>");
    if (me->user) {
        const Profile *p = &me->profile;
        buf_add(b, "<h1>Welcome back, "); buf_html(b, me->user->name); buf_add(b, "</h1>");
        buf_printf(b, "<p class=\"lead\">You're on <b>Level %d</b> with <b>%d XP</b>", p->level, p->xp);
        if (p->streak) buf_printf(b, " and a <b>%d-day streak</b>", p->streak);
        buf_add(b, p->studied_today ? ". You have already studied today. Nice.</p>"
                                    : ". Finish one test or focus session today to keep your streak going.</p>");
        buf_add(b, "<div class=\"btn-row\"><a class=\"btn btn-primary\" href=\"/subjects\">Practise now</a>"
                   "<a class=\"btn btn-secondary\" href=\"/dashboard\">See my progress</a></div>");
    } else {
        buf_add(b, "<h1>Practice smarter for Calculus, Discrete Maths and C Programming</h1>"
                   "<p class=\"lead\">Short practice tests with an explanation for every answer, a focus timer that keeps you on task, "
                   "and a progress page that shows exactly which topics to review next.</p>"
                   "<div class=\"btn-row\"><a class=\"btn btn-primary\" href=\"/register\">Get started</a>"
                   "<a class=\"btn btn-secondary\" href=\"/subjects\">Browse subjects</a></div>"
                   "<p class=\"small muted\" style=\"margin-top:14px\">Free for KMUTT students. Made by KMUTT engineering students.</p>");
    }
    buf_add(b, "</div><div class=\"hero-graph\"><span class=\"hero-note\" aria-hidden=\"true\">every test fills a bit more</span>"
               "<img src=\"/assets/hero-graph.svg\" alt=\"Graph of a curve with the area under it shaded in yellow\" width=\"520\" height=\"330\"></div></div></section>"
               "<section class=\"section\"><div class=\"wrap\"><h2>How it works</h2><ol class=\"steps\">"
               "<li><h3>Pick a topic and a level</h3><p>Choose Limits, Derivatives, Logic, Counting, Recursion, Arrays and more, at Easy, Medium or Hard.</p></li>"
               "<li><h3>Check each answer</h3><p>See right away whether you got it, and read why every option is right or wrong.</p></li>"
               "<li><h3>Review your weak spots</h3><p>Your progress page adds up every test and tells you which topic to practise next.</p></li>"
               "</ol></div></section>"
               "<section class=\"section\"><div class=\"wrap\"><h2>Everything in one place</h2><div class=\"feature-rows\">"
               "<div class=\"feature-row\"><h3>Practice tests and quizzes</h3><p>3 topics per subject, plus two mixed quizzes that cover everything.</p><a href=\"/subjects\">See subjects</a></div>"
               "<div class=\"feature-row\"><h3>Focus Mode</h3><p>A study timer that grows a garden while you work. Every full hour of focus adds a new flower to your collection.</p><a href=\"/focus\">Start focusing</a></div>"
               "<div class=\"feature-row\"><h3>Resource Hub</h3><p>Past exams, quizzes and study guides shared by students, searchable by course code.</p><a href=\"/resources\">Open the hub</a></div>"
               "<div class=\"feature-row\"><h3>Levels, avatars and badges</h3><p>Earn XP for every test and focus session, keep a daily streak, and unlock KMUTT's five O-Ranger mascots as your avatar.</p><a href=\"/dashboard\">My progress</a></div>"
               "<div class=\"feature-row\"><h3>See how it works</h3><p>Watch every request travel through our C server and into the database, live.</p><a href=\"/admin\">Behind the scenes</a></div>"
               "</div></div></section>");
    page_end(b, NULL);
}

/* ── About ───────────────────────────────────────────────────────────── */
void handle_about(Request *req, Response *res) {
    flow_handler("handle_about()");
    Me *me = me_load(req);
    Buf *b = &res->body;
    page_start(b, req, res, "About us", "about", me);
    buf_add(b, "<div class=\"wrap page\"><div class=\"page-head\"><h1>About us</h1>"
               "<p class=\"lead\">We are four first-year Computer Engineering students at KMUTT. Like everyone, we found that university portals give you "
               "a pile of PDFs and leave the rest to you. So for our CPE101 final project we built the study tool we wanted, and we wrote it in C: "
               "the server, the database, the quiz engine and every page you see.</p></div>"
               "<h2>Why you should join</h2><div class=\"grid-3\">"
               "<div class=\"why-card\"><h3>Every answer is explained</h3><p>Each option has its own explanation, so a wrong answer tells you which mistake you made, not just that you made one.</p></div>"
               "<div class=\"why-card\"><h3>You know what to study next</h3><p>Your results from every test add up into strong and weak topics, with one clear recommendation for your next session.</p></div>"
               "<div class=\"why-card\"><h3>Studying feels rewarding</h3><p>XP, levels, a daily streak, badges and O-Ranger avatars to unlock make steady practice feel like progress.</p></div>"
               "</div><h2 style=\"margin-top:44px\">The team</h2><div class=\"team\">"
               "<div class=\"member\"><div class=\"initial\" aria-hidden=\"true\">Z</div><h3>Zen</h3><p>Page layout, navigation and the Focus Mode timer.</p></div>"
               "<div class=\"member\"><div class=\"initial\" aria-hidden=\"true\">Y</div><h3>Yuri</h3><p>The C web server, the database, accounts and the Resource Hub.</p></div>"
               "<div class=\"member\"><div class=\"initial\" aria-hidden=\"true\">J</div><h3>Julia</h3><p>Progress tracking, charts and study recommendations.</p></div>"
               "<div class=\"member\"><div class=\"initial\" aria-hidden=\"true\">H</div><h3>Huffle</h3><p>Quizzes, XP, streaks and badges. Group lead and keeper of the GitHub repo.</p></div>"
               "</div></div>");
    page_end(b, NULL);
}

/* ── Contact ─────────────────────────────────────────────────────────── */
void handle_contact(Request *req, Response *res) {
    flow_handler("handle_contact()");
    Me *me = me_load(req);
    Buf *b = &res->body;
    page_start(b, req, res, "Contact", "contact", me);
    buf_add(b, "<div class=\"wrap page\"><div class=\"page-head\"><h1>Contact</h1>"
               "<p class=\"lead\">Questions about your courses go to KMUTT. Questions about this website go to the project team.</p></div>"
               "<div class=\"grid-2\"><section class=\"panel\"><h2>KMUTT Bangmod Campus</h2><ul class=\"contact-list\">"
               "<li><b>Address</b>Office of the President Building, 126 Pracha Uthit Rd., Bang Mod, Thung Khru, Bangkok 10140, Thailand</li>"
               "<li><b>Phone</b>0 2470 8000</li>"
               "<li><b>Office hours</b>Monday to Friday, 8:30 to 16:30 (closed on public holidays)</li>"
               "<li><b>Website</b><a href=\"https://www.kmutt.ac.th/en/\" target=\"_blank\" rel=\"noopener\">www.kmutt.ac.th</a></li>"
               "<li><b>Map</b><a href=\"https://www.google.com/maps/search/?api=1&amp;query=King+Mongkut%27s+University+of+Technology+Thonburi\" target=\"_blank\" rel=\"noopener\">Open KMUTT Bangmod in Google Maps</a></li>"
               "</ul></section><section class=\"panel\"><h2>Department of Computer Engineering</h2><ul class=\"contact-list\">"
               "<li><b>Where</b>Floors 10–11, Wisavawattana Building, KMUTT Bangmod</li><li><b>Phone</b>0 2470 9388</li>"
               "<li><b>Website</b><a href=\"https://web.cpe.kmutt.ac.th/en/\" target=\"_blank\" rel=\"noopener\">web.cpe.kmutt.ac.th</a></li></ul>"
               "<h2 style=\"margin-top:24px\">This website</h2><p>Built by Zen, Yuri, Julia and Huffle for CPE101. Find a mistake in a question or explanation? "
               "Tell any of us in class and we'll fix it.</p><a class=\"btn btn-secondary\" href=\"/about\">Meet the team</a></section></div></div>");
    page_end(b, NULL);
}

/* ── Subjects ────────────────────────────────────────────────────────── */
void handle_subjects(Request *req, Response *res) {
    flow_handler("handle_subjects()");
    Me *me = me_load(req);
    TopicStat st[NTOPICS];
    if (me->user) topic_stats(st, me->att, me->na);
    Buf *b = &res->body;
    page_start(b, req, res, "Subjects", "subjects", me);
    buf_add(b, "<div class=\"wrap page\"><div class=\"page-head\"><h1>Subjects</h1>"
               "<p class=\"lead\">Pick a subject to see its practice tests, mixed quizzes and study resources.</p></div><div class=\"grid-3\">");
    for (int s = 0; s < NSUBJECTS; s++) {
        const Subject *sub = &SUBJECTS[s];
        buf_printf(b, "<article class=\"subject-card\"><div class=\"art\"><img src=\"/assets/%s.svg\" alt=\"\" width=\"560\" height=\"300\"></div><div class=\"body\"><h2>", sub->id);
        buf_html(b, sub->name); buf_add(b, "</h2><p>"); buf_html(b, sub->blurb); buf_add(b, "</p><ul class=\"topic-list\">");
        for (int t = 0; t < 3; t++) { buf_add(b, "<li class=\"pill\">"); buf_html(b, sub->topics[t].name); buf_add(b, "</li>"); }
        buf_add(b, "</ul>");
        if (me->user) {
            int tried = 0;
            for (int t = 0; t < 3; t++) if (st[s * 3 + t].answered > 0) tried++;
            if (tried) buf_printf(b, "<p class=\"small muted\" style=\"flex:0\">%d of 3 topics practised</p>", tried);
        }
        buf_printf(b, "<div><a class=\"btn btn-primary\" href=\"/subject?s=%s\">Get started</a></div></div></article>", sub->id);
    }
    buf_add(b, "</div></div>");
    page_end(b, NULL);
}

/* ── One subject: Resources / Tests / Quiz (as in Zen's layout sketch) ── */
void handle_subject(Request *req, Response *res) {
    flow_handler("handle_subject()");
    Me *me = me_load(req);
    const Subject *sub = subject_by_id(q_get(req, "s"));
    Buf *b = &res->body;
    if (!sub) { handle_not_found(req, res); return; }
    TopicStat st[NTOPICS];
    if (me->user) topic_stats(st, me->att, me->na);
    int counts[3] = {0};
    const char *cats[3] = { "past-exam", "guide", "quiz" };
    for (int i = 0; i < nresources; i++) if (streq(resources[i].subject, sub->id))
        for (int c = 0; c < 3; c++) if (streq(resources[i].category, cats[c])) counts[c]++;

    page_start(b, req, res, sub->name, "subjects", me);
    buf_add(b, "<div class=\"wrap page\"><p><a href=\"/subjects\">← All subjects</a></p><div class=\"page-head\"><h1>");
    buf_html(b, sub->name); buf_add(b, "</h1><p class=\"lead\">"); buf_html(b, sub->blurb);
    buf_add(b, "</p></div><div class=\"subject-cols\"><section class=\"col-card\"><h2>Resources</h2><p>Shared by students in the Resource Hub.</p>");
    const char *labels[3] = { "Past exam papers", "Study guides", "Old quizzes" };
    for (int c = 0; c < 3; c++)
        buf_printf(b, "<a class=\"link-row\" href=\"/resources?subject=%s&amp;cat=%s\">%s <span class=\"meta\">%d file%s</span></a>",
                   sub->id, cats[c], labels[c], counts[c], counts[c] == 1 ? "" : "s");
    buf_add(b, "</section><section class=\"col-card\"><h2>Tests</h2><p>Practise one topic. You choose Easy, Medium or Hard next.</p>");
    for (int t = 0; t < 3; t++) {
        const Topic *tp = &sub->topics[t];
        buf_printf(b, "<a class=\"link-row\" href=\"/test?kind=practice&amp;subject=%s&amp;topic=%s\"><span>", sub->id, tp->id);
        buf_html(b, tp->name); buf_add(b, "<br><span class=\"small muted\" style=\"font-weight:400\">"); buf_html(b, tp->blurb); buf_add(b, "</span></span><span class=\"meta\">");
        if (me->user) {
            const TopicStat *s = NULL;
            for (int k = 0; k < NTOPICS; k++) if (streq(st[k].topic_id, tp->id)) s = &st[k];
            if (!s || s->answered == 0) buf_add(b, "Not tried yet");
            else if (streq(s->label, "not-enough-data")) buf_printf(b, "%d answered", s->answered);
            else buf_printf(b, "Mastery %d%%", s->mastery);
        }
        buf_add(b, "</span></a>");
    }
    buf_add(b, "</section><section class=\"col-card\"><h2>Quiz</h2><p>All three topics mixed together, like a real exam.</p>");
    for (int qn = 1; qn <= 2; qn++) {
        int done = 0;
        const char *d[3] = { "easy", "medium", "hard" };
        for (int k = 0; k < 3 && me->user; k++) { char key[96]; assessment_key("quiz", sub->id, NULL, qn, d[k], key, sizeof key); if (best_points(me->att, me->na, key) > 0) done++; }
        buf_printf(b, "<a class=\"link-row\" href=\"/test?kind=quiz&amp;subject=%s&amp;quiz=%d\">Quiz %d <span class=\"meta\">", sub->id, qn, qn);
        if (done) buf_printf(b, "%d of 3 levels done", done); else buf_add(b, "All 3 topics mixed");
        buf_add(b, "</span></a>");
    }
    buf_printf(b, "</section></div><div class=\"subject-banner\"><img src=\"/assets/%s-wide.svg\" alt=\"\" width=\"1100\" height=\"260\"></div></div>", sub->id);
    page_end(b, NULL);
}

/* ── Search: topics, subjects and Resource Hub titles ────────────────── */
void handle_search(Request *req, Response *res) {
    flow_handler("handle_search()");
    Me *me = me_load(req);
    char q[120] = "";
    copy_field(q, sizeof q, q_get(req, "q"));
    str_trim(q);
    Buf *b = &res->body;
    page_start(b, req, res, "Search", "", me);
    buf_add(b, "<div class=\"wrap page\"><div class=\"page-head\"><h1>");
    if (!q[0]) { buf_add(b, "Search</h1></div><p>Type a topic, like \"derivatives\" or \"logic\", in the search box above.</p></div>"); page_end(b, NULL); return; }
    buf_add(b, "Results for \""); buf_html(b, q); buf_add(b, "\"</h1></div><h2>Topics</h2>");
    int found = 0;
    for (int s = 0; s < NSUBJECTS; s++) {
        const Subject *sub = &SUBJECTS[s];
        if (str_icontains(sub->name, q) || str_icontains(sub->blurb, q)) {
            buf_printf(b, "<a class=\"result\" href=\"/subject?s=%s\"><b>", sub->id); buf_html(b, sub->name); buf_add(b, "</b><span>Subject</span></a>"); found++;
        }
        for (int t = 0; t < 3; t++) {
            const Topic *tp = &sub->topics[t];
            if (str_icontains(tp->name, q) || str_icontains(tp->blurb, q)) {
                buf_printf(b, "<a class=\"result\" href=\"/test?kind=practice&amp;subject=%s&amp;topic=%s\"><b>", sub->id, tp->id);
                buf_html(b, tp->name); buf_add(b, "</b><span>Practice test · "); buf_html(b, sub->name); buf_add(b, "</span></a>"); found++;
            }
        }
    }
    if (!found) buf_add(b, "<p class=\"muted\">No topics match.</p>");
    buf_add(b, "<h2 style=\"margin-top:28px\">Resources</h2>");
    int rf = 0;
    for (int i = nresources - 1; i >= 0; i--) {
        Resource *r = &resources[i];
        if (!str_icontains(r->title, q) && !str_icontains(r->course_code, q)) continue;
        buf_add(b, "<a class=\"result\" href=\"/resources?q="); buf_url(b, r->title); buf_add(b, "\"><b>");
        buf_html(b, r->title); buf_add(b, "</b><span>"); buf_html(b, r->course_code); buf_add(b, " · "); buf_add(b, category_name(r->category)); buf_add(b, "</span></a>");
        rf++;
    }
    if (!rf) buf_add(b, "<p class=\"muted\">No resources match. <a href=\"/resources\">Browse the Resource Hub</a></p>");
    flow("search: \"%s\" matched %d topics and %d resources", q, found, rf);
    buf_add(b, "</div>");
    page_end(b, NULL);
}

void handle_not_found(Request *req, Response *res) {
    flow_handler("handle_not_found()");
    Me *me = me_load(req);
    Buf *b = &res->body;
    res->body.len = 0; res->body.s[0] = '\0';
    res->status = 404;
    page_start(b, req, res, "Not found", "", me);
    buf_add(b, "<div class=\"wrap page\">");
    render_empty(b, "Page not found", "That page doesn't exist. It may have moved.", "/", "Go to the home page");
    buf_add(b, "</div>");
    page_end(b, NULL);
}
