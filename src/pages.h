/*
 * pages.h — every web page is built by C code (Owner: Zen, with each page's owner)
 *
 * A page handler receives the browser's Request and fills in the Response,
 * usually by writing HTML into res->body with buf_add / buf_printf / buf_html.
 */
#ifndef PAGES_H
#define PAGES_H
#include "http.h"
#include "db.h"
#include "quiz.h"
#include "gamify.h"
#include "tracker.h"
#include "flowlog.h"

#define MAX_ROWS 4000

/* Everything about the logged-in student, loaded once per request. */
typedef struct {
    User *user;                                   /* NULL when logged out */
    const Attempt *att[MAX_ROWS]; int na;
    const Focus   *foc[MAX_ROWS]; int nf;
    Profile profile;
} Me;

Me   *me_load(const Request *req);                /* reads the login cookie          */
Me   *require_login(const Request *req, Response *res);   /* NULL → redirected to login */
void  me_reload(Me *me);                          /* after saving new rows           */

/* Page frame */
void page_start(Buf *b, const Request *req, Response *res, const char *title, const char *nav, Me *me);
void page_end(Buf *b, const char *script);        /* script: "/js/focus.js" or NULL  */

/* Shared pieces */
void render_avatar(Buf *b, const char *user_id, int xp_before, int xp_after, int animate);
void render_avatar_next(Buf *b, int xp_before, int xp_after);
void avatar_img(Buf *b, const Avatar *av, int pct, const char *alt);
void render_level_bar(Buf *b, const Profile *p);
void render_empty(Buf *b, const char *title, const char *text, const char *link, const char *link_text);
const char *category_name(const char *cat);

/* Page handlers, one per URL (see main.c for the full list) */
void handle_home(Request *req, Response *res);
void handle_about(Request *req, Response *res);
void handle_contact(Request *req, Response *res);
void handle_subjects(Request *req, Response *res);
void handle_subject(Request *req, Response *res);
void handle_search(Request *req, Response *res);
void handle_not_found(Request *req, Response *res);

void handle_login_page(Request *req, Response *res);
void handle_login(Request *req, Response *res);
void handle_register_page(Request *req, Response *res);
void handle_register(Request *req, Response *res);
void handle_logout(Request *req, Response *res);

void handle_test_pick(Request *req, Response *res);
void handle_test_start(Request *req, Response *res);
void handle_test_run(Request *req, Response *res);
void handle_test_check(Request *req, Response *res);
void handle_test_finish(Request *req, Response *res);
void handle_test_report(Request *req, Response *res);
void handle_avatar_choose(Request *req, Response *res);

void handle_dashboard(Request *req, Response *res);
void handle_sample_data(Request *req, Response *res);

void handle_focus(Request *req, Response *res);
void handle_focus_start(Request *req, Response *res);
void handle_focus_complete(Request *req, Response *res);

void handle_resources(Request *req, Response *res);
void handle_resource_upload(Request *req, Response *res);
void handle_resource_file(Request *req, Response *res);
void handle_resource_delete(Request *req, Response *res);

void handle_admin(Request *req, Response *res);
void handle_admin_login(Request *req, Response *res);
void handle_admin_logout(Request *req, Response *res);
void handle_admin_live(Request *req, Response *res);
void handle_admin_raw(Request *req, Response *res);

void handle_api_me(Request *req, Response *res);
void handle_api_attempts(Request *req, Response *res);
void handle_api_stats(Request *req, Response *res);

extern char ADMIN_KEY[64];
int admin_ok(const Request *req);

#endif
