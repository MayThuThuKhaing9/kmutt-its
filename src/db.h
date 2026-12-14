/*
 * db.h — our database, written in C (Owner: Yuri)
 *
 * Every table is a plain text file in the data/ folder. One line = one record,
 * and the fields are separated by TAB characters, so you can open any table in
 * a text editor (or on the Behind the scenes page) and read it:
 *
 *   data/users.txt       accounts
 *   data/sessions.txt    who is logged in (login tokens)
 *   data/attempts.txt    every finished test and quiz
 *   data/focus.txt       every finished focus session
 *   data/resources.txt   Resource Hub entries   (the files are in data/uploads/)
 *   data/avatars.txt     which avatar each student picked (the newest line wins)
 *
 * When the server starts, db_load() reads every file into arrays in memory.
 * Adding a record appends one line to the file; deleting rewrites the file.
 */
#ifndef DB_H
#define DB_H
#include "util.h"

#define MAX_ANSWERS 50

typedef struct {
    char id[24];
    char name[64];
    char email[128];
    char salt[33];
    char hash[65];          /* SHA-256 of salt + password, never the password */
    long long created;
} User;

typedef struct {
    char token[65];
    char user_id[24];
    long long created;
} Session;

typedef struct {
    char qid[40];
    char chosen;            /* 'A'..'D', or '-' if not answered */
} Answer;

typedef struct {
    char id[32];
    char user_id[24];
    char kind[10];          /* "practice" or "quiz"      */
    char subject[16];
    char topic[24];         /* "-" for quizzes           */
    int  quiz_no;           /* 0 for practice tests      */
    char difficulty[8];     /* "easy" "medium" "hard"    */
    long long started, finished;
    int  total, correct;
    int  points_raw;        /* what this attempt was worth on its own       */
    int  points_awarded;    /* XP actually added (best-score rule)          */
    int  nans;
    Answer ans[MAX_ANSWERS];
} Attempt;

typedef struct {
    char user_id[24];
    long long started;
    int  minutes;
} Focus;

typedef struct {
    char id[32];
    char title[160];
    char subject[16];
    char course_code[24];
    char category[12];      /* "past-exam" "quiz" "guide" */
    char kind[6];           /* "file" or "link"           */
    char target[512];       /* file name, or the web link  */
    char file_type[100];
    long long file_size;
    char uploaded_by[24];   /* user id, or "-" for the starter files */
    char uploader_name[64];
    long long created;
} Resource;

typedef struct {
    char user_id[24];
    char avatar[16];        /* "o-ro" "pi" "int" "prof" "colly" */
    long long chosen;
} AvatarPick;

/* The tables, loaded in memory. */
extern User     *users;     extern int nusers;
extern Session  *sessions;  extern int nsessions;
extern Attempt  *attempts;  extern int nattempts;
extern Focus    *focus;     extern int nfocus;
extern Resource *resources; extern int nresources;
extern AvatarPick *avatar_picks; extern int navatar_picks;

void db_load(void);                         /* read all files (creates them the first time) */

User    *db_add_user(const User *u);        /* each "add" appends one line to the file */
void     db_add_session(const Session *s);
Attempt *db_add_attempt(const Attempt *a);
void     db_add_focus(const Focus *f);
void     db_add_resource(const Resource *r);
void     db_add_avatar_pick(const AvatarPick *p);
void     db_delete_session(const char *token);
void     db_delete_resource(const char *id);

User     *db_user_by_id(const char *id);
User     *db_user_by_email(const char *email);
User     *db_user_by_token(const char *token);
Attempt  *db_attempt_by_id(const char *id);
Resource *db_resource_by_id(const char *id);
const char *db_user_avatar(const char *user_id);   /* the avatar they picked last, or NULL */

/* One user's rows, oldest first. Returns how many were put in out[]. */
int db_user_attempts(const char *user_id, const Attempt **out, int max);
int db_user_focus(const char *user_id, const Focus **out, int max);

void db_upload_path(const char *resource_id, char *out, size_t n);
const char *db_file_path(const char *table);        /* "attempts" → "data/attempts.txt" */
void db_answers_to_text(const Attempt *a, char *out, size_t n);

#endif
