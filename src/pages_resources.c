/*
 * pages_resources.c — the Resource Hub (Owner: Yuri)
 *
 *   GET  /resources            list + search filters + upload form
 *   POST /resources/upload     a file (multipart form) or a web link
 *   GET  /resources/file?id=   download a file from data/uploads/
 *   POST /resources/delete     only the person who shared it can delete it
 */
#include "pages.h"

#define MAX_UPLOAD (15 * 1024 * 1024)

static int ends_with(const char *s, const char *end) {
    size_t a = strlen(s), b = strlen(end);
    if (a < b) return 0;
    for (size_t i = 0; i < b; i++) if (tolower((unsigned char)s[a - b + i]) != end[i]) return 0;
    return 1;
}
static const char *file_label(const Resource *r) {
    if (streq(r->kind, "link")) return "Link";
    const char *t = r->target;
    if (ends_with(t, ".pdf")) return "PDF";
    if (ends_with(t, ".png") || ends_with(t, ".jpg") || ends_with(t, ".jpeg")) return "Image";
    if (ends_with(t, ".doc") || ends_with(t, ".docx")) return "Word";
    if (ends_with(t, ".ppt") || ends_with(t, ".pptx")) return "Slides";
    if (ends_with(t, ".txt")) return "Text";
    return "File";
}
static void size_text(long long n, char *out, size_t sz) {
    if (n >= 1024 * 1024) snprintf(out, sz, "%.1f MB", n / 1048576.0);
    else if (n >= 1024) snprintf(out, sz, "%lld KB", n / 1024);
    else snprintf(out, sz, "%lld bytes", n);
}
static void option(Buf *b, const char *value, const char *label, const char *current) {
    buf_printf(b, "<option value=\"%s\"%s>%s</option>", value, streq(value, current ? current : "") ? " selected" : "", label);
}

static void resources_page(Request *req, Response *res, Me *me, const char *error) {
    const char *q = q_get(req, "q"), *subject = q_get(req, "subject"), *cat = q_get(req, "cat");
    const char *confirm = q_get(req, "confirm");
    if (!q) q = "";
    Buf *b = &res->body;
    b->len = 0; b->s[0] = '\0';
    page_start(b, req, res, "Resource Hub", "resources", me);
    buf_add(b, "<div class=\"wrap page\"><div class=\"page-head\"><h1>Resource Hub</h1><p class=\"lead\">Past exams, old quizzes and study guides shared by students. "
               "Search by title or course code, like CALC101.</p></div>");

    /* Filters (a normal GET form, so the filters show up in the address bar) */
    buf_add(b, "<form class=\"filters\" method=\"get\" action=\"/resources\" role=\"search\"><div class=\"field\"><label for=\"rq\">Search</label><input class=\"input\" id=\"rq\" name=\"q\" value=\"");
    buf_html(b, q);
    buf_add(b, "\" placeholder=\"Title or course code\"></div><div class=\"field\"><label for=\"rs\">Subject</label><select class=\"input\" id=\"rs\" name=\"subject\">");
    option(b, "", "All subjects", subject); option(b, "calculus", "Calculus", subject); option(b, "discrete", "Discrete Mathematics", subject); option(b, "programming", "Programming (C)", subject);
    buf_add(b, "</select></div><div class=\"field\"><label for=\"rc\">Type</label><select class=\"input\" id=\"rc\" name=\"cat\">");
    option(b, "", "All types", cat); option(b, "past-exam", "Past exams", cat); option(b, "quiz", "Quizzes", cat); option(b, "guide", "Study guides", cat);
    buf_add(b, "</select></div><div class=\"field\"><label>&nbsp;</label><button class=\"btn btn-secondary\">Search</button></div></form>");

    /* The list, newest first */
    int shown = 0;
    buf_add(b, "<div class=\"res-list\">");
    for (int i = nresources - 1; i >= 0; i--) {
        Resource *r = &resources[i];
        if (subject && *subject && !streq(r->subject, subject)) continue;
        if (cat && *cat && !streq(r->category, cat)) continue;
        if (*q && !str_icontains(r->title, q) && !str_icontains(r->course_code, q)) continue;
        shown++;
        char when[40], sz[32]; date_str(r->created, when, sizeof when); size_text(r->file_size, sz, sizeof sz);
        int mine = me->user && streq(r->uploaded_by, me->user->id);
        buf_printf(b, "<article class=\"res\"><svg class=\"ico\" viewBox=\"0 0 44 52\" aria-hidden=\"true\"><path d=\"M4 2h26l10 10v38H4z\" fill=\"#fff\" stroke=\"#353a40\" stroke-width=\"2\"/>"
                      "<text x=\"22\" y=\"36\" text-anchor=\"middle\" font-size=\"10\" font-weight=\"700\" fill=\"#4e5fa7\">%s</text></svg><div><h3>", file_label(r));
        buf_html(b, r->title);
        buf_printf(b, "</h3><div class=\"meta\"><span class=\"pill\">%s</span><span class=\"pill\">", category_name(r->category));
        buf_html(b, r->course_code);
        buf_add(b, "</span><span>"); buf_html(b, streq(r->kind, "link") ? "Web link" : sz); buf_add(b, " · shared by "); buf_html(b, r->uploader_name);
        buf_printf(b, " · %s</span></div></div><div class=\"btn-row\">", when);
        if (streq(r->kind, "link")) { buf_add(b, "<a class=\"btn btn-secondary btn-sm\" target=\"_blank\" rel=\"noopener noreferrer\" href=\""); buf_html(b, r->target); buf_add(b, "\">Open link</a>"); }
        else buf_printf(b, "<a class=\"btn btn-secondary btn-sm\" href=\"/resources/file?id=%s\">Download</a>", r->id);
        if (mine) {
            if (streq(confirm, r->id))
                buf_printf(b, "<form method=\"post\" action=\"/resources/delete\" class=\"inline-form\"><input type=\"hidden\" name=\"id\" value=\"%s\">"
                              "<button class=\"btn btn-danger btn-sm\">Yes, delete</button></form><a class=\"btn btn-quiet btn-sm\" href=\"/resources\">Cancel</a>", r->id);
            else buf_printf(b, "<a class=\"btn btn-quiet btn-sm\" href=\"/resources?confirm=%s#r-%s\" id=\"r-%s\">Delete</a>", r->id, r->id, r->id);
        }
        buf_add(b, "</div></article>");
    }
    buf_add(b, "</div>");
    if (!shown) render_empty(b, "Nothing found", "No resources match those filters. Try another search, or share the first one below.", "/resources", "Clear filters");
    flow("resources: %d of %d rows match the filters", shown, nresources);

    /* Upload */
    buf_add(b, "<section class=\"panel\" id=\"share\" style=\"margin-top:28px\"><h2>Share a resource</h2>");
    if (!me->user) {
        buf_add(b, "<p><a href=\"/login?next=/resources\">Log in</a> to share a file or a link.</p></section></div>");
        page_end(b, NULL);
        return;
    }
    if (error) { buf_add(b, "<p class=\"form-error\" role=\"alert\">"); buf_html(b, error); buf_add(b, "</p>"); }
    const char *t = f_get(req, "title"), *code = f_get(req, "course_code"), *fs = f_get(req, "subject"), *fc = f_get(req, "category"), *url = f_get(req, "url");
    buf_add(b, "<form method=\"post\" action=\"/resources/upload\" enctype=\"multipart/form-data\" class=\"stack\"><div class=\"grid-2\">"
               "<div class=\"field\"><label for=\"ut\">Title</label><input class=\"input\" id=\"ut\" name=\"title\" required maxlength=\"120\" placeholder=\"e.g. Midterm 2025 with answers\" value=\"");
    buf_html(b, t ? t : "");
    buf_add(b, "\"></div><div class=\"field\"><label for=\"uc\">Course code</label><input class=\"input\" id=\"uc\" name=\"course_code\" required maxlength=\"16\" placeholder=\"CALC101 or CPE101\" value=\"");
    buf_html(b, code ? code : "");
    buf_add(b, "\"></div><div class=\"field\"><label for=\"us\">Subject</label><select class=\"input\" id=\"us\" name=\"subject\">");
    option(b, "calculus", "Calculus", fs); option(b, "discrete", "Discrete Mathematics", fs); option(b, "programming", "Programming (C)", fs);
    buf_add(b, "</select></div><div class=\"field\"><label for=\"ucat\">Type</label><select class=\"input\" id=\"ucat\" name=\"category\">");
    option(b, "past-exam", "Past exam", fc); option(b, "quiz", "Quiz", fc); option(b, "guide", "Study guide", fc);
    buf_add(b, "</select></div><div class=\"field\"><label for=\"uf\">File (PDF, image, Word, slides or text, up to 15 MB)</label>"
               "<input class=\"input\" id=\"uf\" name=\"file\" type=\"file\" accept=\".pdf,.png,.jpg,.jpeg,.doc,.docx,.ppt,.pptx,.txt\"></div>"
               "<div class=\"field\"><label for=\"uu\">…or a web link instead</label><input class=\"input\" id=\"uu\" name=\"url\" type=\"url\" placeholder=\"https://\" value=\"");
    buf_html(b, url ? url : "");
    buf_add(b, "\"></div></div><div><button class=\"btn btn-primary\">Share resource</button></div></form></section></div>");
    page_end(b, NULL);
}

void handle_resources(Request *req, Response *res) {
    flow_handler("handle_resources()");
    resources_page(req, res, me_load(req), NULL);
}

void handle_resource_upload(Request *req, Response *res) {
    flow_handler("handle_resource_upload()");
    Me *me = require_login(req, res);
    if (!me) return;
    char title[160] = "", code[24] = "", url[512] = "";
    copy_field(title, sizeof title, f_get(req, "title")); str_trim(title);
    copy_field(code, sizeof code, f_get(req, "course_code")); str_trim(code); str_upper(code);
    copy_field(url, sizeof url, f_get(req, "url")); str_trim(url);
    const char *subject = f_get(req, "subject"), *cat = f_get(req, "category");
    int has_file = req->file_len > 0;
    if (has_file) flow("upload: received file \"%s\" (%zu bytes, %s)", req->file_name, req->file_len, req->file_type);
    const char *err = NULL;
    if (!title[0]) err = "Please give the resource a title.";
    else if (!code[0]) err = "Please add the course code, like CALC101.";
    else if (!subject_by_id(subject)) err = "Please choose a subject.";
    else if (!streq(cat, "past-exam") && !streq(cat, "quiz") && !streq(cat, "guide")) err = "Please choose a type.";
    else if (!has_file && !url[0]) err = "Choose a file to upload, or paste a web link.";
    else if (has_file && url[0]) err = "Share either a file or a link, not both.";
    else if (has_file && req->file_len > MAX_UPLOAD) err = "That file is bigger than 15 MB. Try compressing it, or share a link instead.";
    else if (!has_file && strncmp(url, "https://", 8) != 0 && strncmp(url, "http://", 7) != 0) err = "Links must start with https:// or http://";
    if (err) {
        flow("check failed: %s", err);
        res->status = 400;
        resources_page(req, res, me, err);
        return;
    }
    Resource r; memset(&r, 0, sizeof r);
    r.id[0] = 'r'; random_hex(r.id + 1, 8);
    copy_field(r.title, sizeof r.title, title);
    copy_field(r.subject, sizeof r.subject, subject);
    copy_field(r.course_code, sizeof r.course_code, code);
    copy_field(r.category, sizeof r.category, cat);
    copy_field(r.uploaded_by, sizeof r.uploaded_by, me->user->id);
    copy_field(r.uploader_name, sizeof r.uploader_name, me->user->name);
    r.created = now_s();
    if (has_file) {
        char path[80]; db_upload_path(r.id, path, sizeof path);
        FILE *fp = fopen(path, "wb");
        if (!fp || fwrite(req->file_data, 1, req->file_len, fp) != req->file_len) {
            if (fp) fclose(fp);
            resources_page(req, res, me, "The file couldn't be saved on the server. Please try again.");
            return;
        }
        fclose(fp);
        flow("upload: wrote %zu bytes → %s", req->file_len, path);
        copy_field(r.kind, sizeof r.kind, "file");
        copy_field(r.target, sizeof r.target, req->file_name);
        copy_field(r.file_type, sizeof r.file_type, req->file_type);
        r.file_size = (long long)req->file_len;
    } else {
        copy_field(r.kind, sizeof r.kind, "link");
        copy_field(r.target, sizeof r.target, url);
    }
    db_add_resource(&r);
    res_flash(res, "Thanks for sharing! Your resource is now in the hub.");
    res_redirect(res, "/resources");
}

void handle_resource_file(Request *req, Response *res) {
    flow_handler("handle_resource_file()");
    Resource *r = db_resource_by_id(q_get(req, "id"));
    if (!r || !streq(r->kind, "file")) { handle_not_found(req, res); return; }
    db_upload_path(r->id, res->file_path, sizeof res->file_path);
    copy_field(res->download_name, sizeof res->download_name, r->target);
    /* Only a few safe types are labelled as what they are; everything else is a plain download */
    const char *t = "application/octet-stream";
    if (ends_with(r->target, ".pdf")) t = "application/pdf";
    else if (ends_with(r->target, ".txt")) t = "text/plain; charset=utf-8";
    else if (ends_with(r->target, ".png")) t = "image/png";
    else if (ends_with(r->target, ".jpg") || ends_with(r->target, ".jpeg")) t = "image/jpeg";
    copy_field(res->content_type, sizeof res->content_type, t);
    flow("file: send %s as \"%s\"", res->file_path, r->target);
}

void handle_resource_delete(Request *req, Response *res) {
    flow_handler("handle_resource_delete()");
    Me *me = require_login(req, res);
    if (!me) return;
    Resource *r = db_resource_by_id(f_get(req, "id"));
    if (!r) { res_flash(res, "That resource was already deleted."); res_redirect(res, "/resources"); return; }
    if (!streq(r->uploaded_by, me->user->id)) {
        flow("check failed: %s didn't share this resource, so they can't delete it", me->user->name);
        res_text(res, 403, "text/plain; charset=utf-8", "Only the person who shared this can delete it.");
        return;
    }
    char id[32]; copy_field(id, sizeof id, r->id);
    db_delete_resource(id);
    res_flash(res, "Resource deleted.");
    res_redirect(res, "/resources");
}
