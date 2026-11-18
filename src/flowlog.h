/*
 * flowlog.h — records what happens inside the server for every request (Owner: Yuri)
 *
 * While a request is handled, any C function can call  flow("…")  to add a
 * step, e.g.  flow("db_append: +1 line → data/attempts.txt").  The steps are
 * printed in the terminal and shown live on the Behind the scenes page, so you
 * can follow the data from the browser, through the C code, into the files.
 */
#ifndef FLOWLOG_H
#define FLOWLOG_H
#include "http.h"

#define LOG_KEEP   80     /* how many recent requests to remember */
#define LOG_STEPS  24     /* steps kept per request               */

typedef struct {
    int       id;
    long long time;
    char      method[8];
    char      path[400];
    char      fields[700];           /* form fields received (passwords hidden) */
    char      handler[64];           /* which C function answered               */
    char      user[64];
    int       status;
    char      result[300];           /* e.g. "303 → /dashboard" or "200, 14 KB" */
    double    ms;
    int       nsteps;
    char      steps[LOG_STEPS][220];
} LogEntry;

void flow_begin(const Request *req);                     /* start a new entry      */
void flow_handler(const char *function_name);            /* "handle_test_check()"  */
void flow_user(const char *name);
void flow(const char *fmt, ...);                         /* add one step           */
void flow_end(const Response *res, double ms);           /* finish + print         */

/* For the Behind the scenes page: newest first. */
int  flow_entries(const LogEntry **out, int max);
int  flow_total(void);

#endif
