/*
 * pages_auth.c — Sign up, Log in, Log out (Owner: Yuri)
 *
 * Passwords are never saved. We save a random "salt" and the SHA-256 hash of
 * salt + password (sha256.c). To log in we hash what was typed the same way
 * and compare. A successful login creates a random token, saves it in
 * data/sessions.txt and gives it to the browser as the cookie "sid".
 */
#include "pages.h"
#include "sha256.h"

#define LOGIN_DAYS 30

/* Only allow redirects to our own pages ("/dashboard"), never to other sites. */
static const char *safe_next(const char *next) {
    if (!next || next[0] != '/' || next[1] == '/' || next[1] == '\\') return "/dashboard";
    return next;
}

static void start_session(Response *res, const User *u) {
    Session s;
    memset(&s, 0, sizeof s);
    random_hex(s.token, 32);
    copy_field(s.user_id, sizeof s.user_id, u->id);
    s.created = now_s();
    db_add_session(&s);
    res_cookie(res, "sid", s.token, LOGIN_DAYS * 86400);
    flow("auth: new login token %.8s… saved, sent to the browser as cookie \"sid\"", s.token);
}

static void auth_form(Request *req, Response *res, int is_register, const char *error, const char *name, const char *email) {
    Me *me = me_load(req);
    Buf *b = &res->body;
    b->len = 0; b->s[0] = '\0';
    page_start(b, req, res, is_register ? "Sign up" : "Log in", "", me);
    const char *next = param(req, "next");
    buf_add(b, "<div class=\"wrap page\"><div class=\"auth\"><div class=\"panel\">"
               "<img class=\"auth-logo\" src=\"/assets/kmutt-logo.jpg\" alt=\"KMUTT logo\" width=\"2278\" height=\"2576\">");
    buf_add(b, is_register ? "<h1>Create your account</h1><p class=\"muted\">Free for KMUTT students. Your progress is saved to your account.</p>"
                           : "<h1>Log in</h1><p class=\"muted\">Welcome back. Your XP and streak are waiting.</p>");
    if (error) { buf_add(b, "<p class=\"form-error\" role=\"alert\">"); buf_html(b, error); buf_add(b, "</p>"); }
    buf_printf(b, "<form method=\"post\" action=\"%s\" class=\"stack\">", is_register ? "/register" : "/login");
    if (next) { buf_add(b, "<input type=\"hidden\" name=\"next\" value=\""); buf_html(b, next); buf_add(b, "\">"); }
    if (is_register) {
        buf_add(b, "<div class=\"field\"><label for=\"name\">Your name</label><input class=\"input\" id=\"name\" name=\"name\" required maxlength=\"40\" autocomplete=\"nickname\" value=\"");
        buf_html(b, name ? name : ""); buf_add(b, "\"></div>");
    }
    buf_add(b, "<div class=\"field\"><label for=\"email\">Email</label><input class=\"input\" id=\"email\" name=\"email\" type=\"email\" required maxlength=\"100\" autocomplete=\"email\" value=\"");
    buf_html(b, email ? email : "");
    buf_printf(b, "\"></div><div class=\"field\"><label for=\"password\">Password</label>"
                  "<input class=\"input\" id=\"password\" name=\"password\" type=\"password\" required minlength=\"%d\" autocomplete=\"%s\">%s</div>"
                  "<button class=\"btn btn-primary\">%s</button></form><p class=\"small\" style=\"margin-top:18px\">%s</p></div></div></div>",
               is_register ? 6 : 1, is_register ? "new-password" : "current-password",
               is_register ? "<p class=\"small muted\">At least 6 characters.</p>" : "",
               is_register ? "Create account" : "Log in",
               is_register ? "Already have an account? <a href=\"/login\">Log in</a>" : "New here? <a href=\"/register\">Create an account</a>");
    page_end(b, NULL);
}

void handle_login_page(Request *req, Response *res)    { flow_handler("handle_login_page()");    auth_form(req, res, 0, NULL, NULL, NULL); }
void handle_register_page(Request *req, Response *res) { flow_handler("handle_register_page()"); auth_form(req, res, 1, NULL, NULL, NULL); }

void handle_register(Request *req, Response *res) {
    flow_handler("handle_register()");
    char name[64] = "", email[128] = "";
    copy_field(name, sizeof name, f_get(req, "name"));
    copy_field(email, sizeof email, f_get(req, "email"));
    str_trim(name); str_trim(email); str_lower(email);
    const char *password = f_get(req, "password");
    flow("check: name, email and password were filled in correctly?");
    const char *error = NULL;
    if (!name[0]) error = "Please type your name.";
    else if (!strchr(email, '@') || !strchr(email, '.')) error = "Please type a real email address.";
    else if (!password || strlen(password) < 6) error = "Your password needs at least 6 characters.";
    else if (db_user_by_email(email)) error = "That email already has an account. Log in instead.";
    if (error) {
        flow("check failed: %s", error);
        res->status = 400;
        auth_form(req, res, 1, error, name, email);
        return;
    }
    User u;
    memset(&u, 0, sizeof u);
    snprintf(u.id, sizeof u.id, "u%d", nusers + 1);
    while (db_user_by_id(u.id)) { char r[9]; random_hex(r, 4); snprintf(u.id, sizeof u.id, "u%s", r); }
    copy_field(u.name, sizeof u.name, name);
    copy_field(u.email, sizeof u.email, email);
    random_hex(u.salt, 16);
    password_hash(u.salt, password, u.hash);
    u.created = now_s();
    flow("sha256: password → salt %.6s… + 10,000 rounds of SHA-256 → %.10s… (the password itself is not saved)", u.salt, u.hash);
    User *saved = db_add_user(&u);
    start_session(res, saved);
    res_flash(res, "Welcome! Your account is ready. Try a practice test to earn your first XP.");
    res_redirect(res, safe_next(param(req, "next")));
}

void handle_login(Request *req, Response *res) {
    flow_handler("handle_login()");
    char email[128] = "";
    copy_field(email, sizeof email, f_get(req, "email"));
    str_trim(email); str_lower(email);
    const char *password = f_get(req, "password");
    User *u = db_user_by_email(email);
    flow("db: look for email \"%s\" in data/users.txt → %s", email, u ? "found" : "not found");
    int ok = 0;
    if (u && password) {
        char hash[65];
        password_hash(u->salt, password, hash);
        ok = streq(hash, u->hash);
        flow("sha256: hash the typed password with this user's salt → %.10s… %s saved %.10s…", hash, ok ? "matches" : "does NOT match", u->hash);
    }
    if (!ok) {
        res->status = 401;
        auth_form(req, res, 0, "That email and password don't match an account. Check them and try again.", NULL, email);
        return;
    }
    start_session(res, u);
    char msg[120]; snprintf(msg, sizeof msg, "Welcome back, %s!", u->name);
    res_flash(res, msg);
    res_redirect(res, safe_next(param(req, "next")));
}

void handle_logout(Request *req, Response *res) {
    flow_handler("handle_logout()");
    if (req->cookie_sid[0]) db_delete_session(req->cookie_sid);
    res_cookie(res, "sid", "", 0);
    res_flash(res, "You're logged out. See you next time!");
    res_redirect(res, "/");
}
