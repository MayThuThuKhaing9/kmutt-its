/*
 * main.c — starts the KMUTT ITS web server and sends each URL to its handler (Owner: Huffle)
 *
 *   make run            → http://localhost:8080
 *   ./kmutt-server 8081 → use another port
 *
 * Every page is built by C code in src/pages_*.c. The data lives in the text
 * files in data/ (see db.h). The only files sent as they are come from public/
 * (CSS, pictures and the JavaScript for the Focus garden and the live log).
 */
#include "pages.h"
#include <sys/stat.h>

long long SERVER_STARTED = 0;

typedef struct { const char *method, *path; Handler fn; } Route;

static const Route ROUTES[] = {
    { "GET",  "/",                  handle_home },
    { "GET",  "/about",             handle_about },
    { "GET",  "/contact",           handle_contact },
    { "GET",  "/subjects",          handle_subjects },
    { "GET",  "/subject",           handle_subject },
    { "GET",  "/search",            handle_search },
    { "GET",  "/login",             handle_login_page },
    { "POST", "/login",             handle_login },
    { "GET",  "/register",          handle_register_page },
    { "POST", "/register",          handle_register },
    { "POST", "/logout",            handle_logout },
    { "GET",  "/test",              handle_test_pick },
    { "POST", "/test/start",        handle_test_start },
    { "GET",  "/test/run",          handle_test_run },
    { "POST", "/test/check",        handle_test_check },
    { "POST", "/test/finish",       handle_test_finish },
    { "GET",  "/test/report",       handle_test_report },
    { "GET",  "/dashboard",         handle_dashboard },
    { "POST", "/dashboard/sample",  handle_sample_data },
    { "POST", "/avatar/choose",     handle_avatar_choose },
    { "GET",  "/focus",             handle_focus },
    { "POST", "/focus/start",       handle_focus_start },
    { "POST", "/focus/complete",    handle_focus_complete },
    { "GET",  "/resources",         handle_resources },
    { "POST", "/resources/upload",  handle_resource_upload },
    { "GET",  "/resources/file",    handle_resource_file },
    { "POST", "/resources/delete",  handle_resource_delete },
    { "GET",  "/admin",             handle_admin },
    { "POST", "/admin/login",       handle_admin_login },
    { "GET",  "/admin/logout",      handle_admin_logout },
    { "GET",  "/admin/live",        handle_admin_live },
    { "GET",  "/admin/raw",         handle_admin_raw },
    { "GET",  "/api/me",            handle_api_me },
    { "GET",  "/api/attempts",      handle_api_attempts },
    { "GET",  "/api/stats",         handle_api_stats },
};

/* ── Files from public/ (CSS, images, JavaScript) ────────────────────── */
static const char *mime_type(const char *path) {
    const char *dot = strrchr(path, '.');
    if (!dot) return "application/octet-stream";
    if (streq(dot, ".css")) return "text/css; charset=utf-8";
    if (streq(dot, ".js")) return "text/javascript; charset=utf-8";
    if (streq(dot, ".svg")) return "image/svg+xml";
    if (streq(dot, ".png")) return "image/png";
    if (streq(dot, ".jpg") || streq(dot, ".jpeg")) return "image/jpeg";
    if (streq(dot, ".ico")) return "image/x-icon";
    if (streq(dot, ".html")) return "text/html; charset=utf-8";
    return "application/octet-stream";
}
static int serve_static(const Request *req, Response *res) {
    if (!streq(req->method, "GET")) return 0;
    const char *p = req->path;
    if (strncmp(p, "/css/", 5) && strncmp(p, "/js/", 4) && strncmp(p, "/assets/", 8) && !streq(p, "/favicon.ico")) return 0;
    if (strstr(p, "..") || strchr(p, '\\') || strchr(p, ':')) return 0;      /* never leave public/ */
    char file[600];
    snprintf(file, sizeof file, "public%s", streq(p, "/favicon.ico") ? "/assets/kmutt-icon-32.png" : p);
    struct stat st;
    if (stat(file, &st) != 0 || !(st.st_mode & S_IFREG)) return 0;
    copy_field(res->file_path, sizeof res->file_path, file);
    copy_field(res->content_type, sizeof res->content_type, mime_type(file));
    return 1;
}

/* ── Every request comes through here ────────────────────────────────── */
static void handle(Request *req, Response *res) {
    if (serve_static(req, res)) return;                         /* not logged: too noisy */
    int quiet = streq(req->path, "/admin/live");                 /* asked every 2 seconds  */
    double t0 = now_ms();
    if (!quiet) flow_begin(req);
    const Route *route = NULL;
    int wrong_method = 0;
    for (size_t i = 0; i < sizeof ROUTES / sizeof ROUTES[0]; i++) {
        if (!streq(ROUTES[i].path, req->path)) continue;
        if (streq(ROUTES[i].method, req->method)) { route = &ROUTES[i]; break; }
        wrong_method = 1;
    }
    if (route) route->fn(req, res);
    else if (wrong_method && streq(req->method, "GET")) res_redirect(res, "/");   /* e.g. reloading a POST page */
    else if (wrong_method) res_text(res, 405, "text/plain; charset=utf-8", "That action isn't allowed here.");
    else handle_not_found(req, res);
    if (!quiet) flow_end(res, now_ms() - t0);
}

int main(int argc, char **argv) {
    int port = 8080;
    const char *env_port = getenv("PORT");
    if (env_port) port = parse_int(env_port, 8080);
    if (argc > 1) port = parse_int(argv[1], 8080);
    const char *key = getenv("ADMIN_KEY");
    if (key && *key) copy_field(ADMIN_KEY, sizeof ADMIN_KEY, key);
    setvbuf(stdout, NULL, _IONBF, 0);           /* show each log line straight away */
    rand_seed((unsigned long)time(NULL) ^ ((unsigned long)clock() << 16));
    SERVER_STARTED = now_s();

    struct stat st;
    if (stat("content/questions.txt", &st) != 0 || stat("public/css/site.css", &st) != 0) {
        fprintf(stderr, "\n  Can't find content/questions.txt or public/.\n"
                        "  Run the server from the project folder (the one with the Makefile), e.g.:\n"
                        "    cd kmutt-its-c\n    make run\n\n");
        return 1;
    }
    char err[300] = "";
    if (questions_load("content/questions.txt", err, sizeof err) != 0) {
        fprintf(stderr, "\n  There is a mistake in content/questions.txt:\n    %s\n  Fix it and start again.\n\n", err);
        return 1;
    }
    db_load();

    char ip[64]; http_local_ip(ip, sizeof ip);
    printf("\n  KMUTT Intelligent Tutoring System (written in C)\n"
           "  ------------------------------------------------\n"
           "  %d questions loaded · %d users · %d attempts · %d focus sessions · %d resources\n\n"
           "  Open the website:     http://localhost:%d\n", NQ, nusers, nattempts, nfocus, nresources, port);
    if (ip[0] && strcmp(ip, "127.0.0.1") != 0) printf("  Same Wi-Fi devices:   http://%s:%d\n", ip, port);
    const char *cs = getenv("CODESPACE_NAME"), *dom = getenv("GITHUB_CODESPACES_PORT_FORWARDING_DOMAIN");
    if (cs && dom) printf("  Codespaces link:      https://%s-%d.%s   (make it Public in the PORTS tab to share)\n", cs, port, dom);
    printf("  Behind the scenes:    /admin   (admin key: %s)\n\n"
           "  Every request is printed below. Press Ctrl+C to stop the server.\n\n", ADMIN_KEY);
    fflush(stdout);
    return http_serve(port, handle);
}
