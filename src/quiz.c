/* quiz.c — see quiz.h (Owner: Huffle) */
#include "quiz.h"
#include "flowlog.h"

const Subject SUBJECTS[NSUBJECTS] = {
    { "calculus", "Calculus",
      "Limits, derivatives and integrals: the tools engineers use to describe how things change and add up.",
      { { "calc-limits", "Limits and Continuity", "What a function approaches, and when it is continuous." },
        { "calc-deriv",  "Derivatives",            "Rates of change: power, product, quotient and chain rules." },
        { "calc-integ",  "Integrals",              "Areas and accumulation: substitution and integration by parts." } } },
    { "discrete", "Discrete Mathematics",
      "Logic, sets and counting: the maths behind algorithms, proofs and computer engineering.",
      { { "dm-logic", "Logic and Proofs",              "Truth tables, implications, negation and proof by induction." },
        { "dm-sets",  "Sets, Relations and Functions", "Set operations, relations and one-to-one / onto functions." },
        { "dm-count", "Counting and Combinatorics",    "Permutations, combinations and the pigeonhole principle." } } },
    { "programming", "Programming (C)",
      "The ideas behind C programs: data types, control flow, functions, recursion and arrays, as taught in CPE101.",
      { { "prog-basics", "C Fundamentals and Control Structures", "Data types, operators, type conversion, if/switch and loops." },
        { "prog-func",   "Functions and Recursion",               "Parameters, return values, scope, lifetime and recursive calls." },
        { "prog-arrays", "Arrays and Basic Algorithms",           "Indexing, passing arrays to functions, searching, sorting and 2-D arrays." } } },
};

Question *QBANK = NULL;
int NQ = 0;

const Subject *subject_by_id(const char *id) {
    for (int i = 0; i < NSUBJECTS; i++) if (streq(SUBJECTS[i].id, id)) return &SUBJECTS[i];
    return NULL;
}
const Topic *topic_by_id(const char *id, const Subject **subject_out) {
    for (int i = 0; i < NSUBJECTS; i++)
        for (int t = 0; t < 3; t++)
            if (streq(SUBJECTS[i].topics[t].id, id)) { if (subject_out) *subject_out = &SUBJECTS[i]; return &SUBJECTS[i].topics[t]; }
    return NULL;
}
const char *topic_name(const char *id) { const Topic *t = topic_by_id(id, NULL); return t ? t->name : id; }
int valid_difficulty(const char *d) { return streq(d, "easy") || streq(d, "medium") || streq(d, "hard"); }

/* ── Loading content/questions.txt ───────────────────────────────────── */
static int check_question(const Question *q, char *err, size_t n) {
    const Subject *s = NULL;
    if (!q->id) { snprintf(err, n, "a question has no id"); return 0; }
    if (!subject_by_id(q->subject)) { snprintf(err, n, "%s: unknown subject '%s'", q->id, q->subject ? q->subject : ""); return 0; }
    if (!topic_by_id(q->topic, &s) || !streq(s->id, q->subject)) { snprintf(err, n, "%s: topic '%s' is not in %s", q->id, q->topic ? q->topic : "", q->subject); return 0; }
    if (!valid_difficulty(q->difficulty)) { snprintf(err, n, "%s: difficulty must be easy, medium or hard", q->id); return 0; }
    if (q->quiz_set != 1 && q->quiz_set != 2) { snprintf(err, n, "%s: quiz must be 1 or 2", q->id); return 0; }
    if (!q->question || !*q->question) { snprintf(err, n, "%s: empty question", q->id); return 0; }
    for (int i = 0; i < 4; i++) if (!q->option[i] || !q->why[i]) { snprintf(err, n, "%s: option %c is missing or has no ' || explanation'", q->id, 'A' + i); return 0; }
    if (q->answer < 'A' || q->answer > 'D') { snprintf(err, n, "%s: answer must be A, B, C or D", q->id); return 0; }
    for (int i = 0; i < NQ; i++) if (streq(QBANK[i].id, q->id)) { snprintf(err, n, "%s: this id is used twice", q->id); return 0; }
    return 1;
}

int questions_load(const char *path, char *err, size_t n) {
    FILE *fp = fopen(path, "rb");
    if (!fp) { snprintf(err, n, "could not open %s", path); return 1; }
    int cap = 64;
    QBANK = xrealloc(QBANK, sizeof *QBANK * (size_t)cap);
    NQ = 0;
    Question q; memset(&q, 0, sizeof q);
    char line[4096];
    int lineno = 0, ok = 1, has = 0;
    for (;;) {
        char *got = fgets(line, sizeof line, fp);
        if (got) { lineno++; line[strcspn(line, "\r\n")] = '\0'; }
        if (!got || line[0] == '\0') {                      /* blank line = end of a question */
            if (has) {
                if (!check_question(&q, err, n)) { ok = 0; break; }
                if (NQ >= cap) { cap *= 2; QBANK = xrealloc(QBANK, sizeof *QBANK * (size_t)cap); }
                QBANK[NQ++] = q;
                memset(&q, 0, sizeof q);
                has = 0;
            }
            if (!got) break;
            continue;
        }
        if (line[0] == '#') continue;
        char *colon = strchr(line, ':');
        if (!colon) { snprintf(err, n, "line %d: expected 'name: value'", lineno); ok = 0; break; }
        *colon = '\0';
        char *key = line, *val = colon + 1;
        if (streq(key, "code")) {                          /* keep the code's own indentation */
            if (*val == ' ') val++;
            has = 1;
            if (!q.code) q.code = xstrdup(val);
            else {
                size_t a = strlen(q.code), b = strlen(val);
                q.code = xrealloc(q.code, a + b + 2);
                q.code[a] = '\n';
                memcpy(q.code + a + 1, val, b + 1);
            }
            continue;
        }
        while (*val == ' ') val++;
        has = 1;
        if (streq(key, "id")) q.id = xstrdup(val);
        else if (streq(key, "subject")) q.subject = xstrdup(val);
        else if (streq(key, "topic")) q.topic = xstrdup(val);
        else if (streq(key, "difficulty")) q.difficulty = xstrdup(val);
        else if (streq(key, "quiz")) q.quiz_set = atoi(val);
        else if (streq(key, "question")) q.question = xstrdup(val);
        else if (streq(key, "answer")) q.answer = val[0];
        else if (strlen(key) == 1 && key[0] >= 'A' && key[0] <= 'D') {
            char *sep = strstr(val, " || ");
            int i = key[0] - 'A';
            if (!sep) { snprintf(err, n, "line %d: option %c needs ' || explanation'", lineno, key[0]); ok = 0; break; }
            *sep = '\0';
            q.option[i] = xstrdup(val);
            q.why[i] = xstrdup(sep + 4);
        } else { snprintf(err, n, "line %d: unknown field '%s'", lineno, key); ok = 0; break; }
    }
    fclose(fp);
    return ok ? 0 : 1;
}

const Question *question_by_id(const char *id) {
    for (int i = 0; i < NQ; i++) if (streq(QBANK[i].id, id)) return &QBANK[i];
    return NULL;
}

/* ── XP formula (Formula 2) ──────────────────────────────────────────── */
int base_points(const char *kind) { return streq(kind, "quiz") ? 150 : 100; }
double difficulty_mult(const char *d) { return streq(d, "hard") ? 2.0 : streq(d, "medium") ? 1.5 : 1.0; }

/* Test XP = round(B × m × (0.2 + 0.8 × s)),  s = correct / total */
int raw_points(const char *kind, const char *difficulty, int correct, int total) {
    if (total <= 0) return 0;
    double s = (double)correct / total;
    return (int)(base_points(kind) * difficulty_mult(difficulty) * (0.2 + 0.8 * s) + 0.5);   /* round to nearest */
}
int max_points(const char *kind, const char *difficulty) { return raw_points(kind, difficulty, 1, 1); }

/* ── Picking questions ───────────────────────────────────────────────── */
static void shuffle(int *a, int n) {
    for (int i = n - 1; i > 0; i--) { int j = (int)(rand_next() % (unsigned long)(i + 1)); int t = a[i]; a[i] = a[j]; a[j] = t; }
}
int build_test(const char *kind, const char *subject, const char *topic, int quiz_no, const char *difficulty, int out[], int max) {
    int n = 0;
    int *pool = xmalloc(sizeof(int) * (size_t)(NQ + 1));
    if (streq(kind, "practice")) {
        int np = 0;
        for (int i = 0; i < NQ; i++)
            if (streq(QBANK[i].subject, subject) && streq(QBANK[i].topic, topic) && streq(QBANK[i].difficulty, difficulty)) pool[np++] = i;
        shuffle(pool, np);
        for (int i = 0; i < np && n < PRACTICE_LENGTH && n < max; i++) out[n++] = pool[i];
        flow("quiz: build_test() found %d matching questions, picked %d at random", np, n);
    } else {
        const Subject *s = subject_by_id(subject);
        for (int t = 0; s && t < 3; t++) {
            int np = 0;
            for (int i = 0; i < NQ; i++)
                if (streq(QBANK[i].subject, subject) && streq(QBANK[i].topic, s->topics[t].id) &&
                    streq(QBANK[i].difficulty, difficulty) && QBANK[i].quiz_set == quiz_no) pool[np++] = i;
            shuffle(pool, np);
            for (int i = 0; i < np && i < QUIZ_PER_TOPIC && n < max; i++) out[n++] = pool[i];
        }
        shuffle(out, n);
        flow("quiz: build_test() picked %d questions across 3 topics (quiz set %d)", n, quiz_no);
    }
    free(pool);
    return n;
}

/* ── Best-score rule (Formula 3) ─────────────────────────────────────── */
void assessment_key(const char *kind, const char *subject, const char *topic, int quiz_no, const char *difficulty, char *out, size_t n) {
    if (streq(kind, "quiz")) snprintf(out, n, "quiz:%s:%d:%s", subject, quiz_no, difficulty);
    else snprintf(out, n, "practice:%s:%s:%s", subject, topic, difficulty);
}
void attempt_key(const Attempt *a, char *out, size_t n) { assessment_key(a->kind, a->subject, a->topic, a->quiz_no, a->difficulty, out, n); }

int best_points(const Attempt **list, int n, const char *key) {
    int best = 0;
    char k[96];
    for (int i = 0; i < n; i++) { attempt_key(list[i], k, sizeof k); if (streq(k, key) && list[i]->points_raw > best) best = list[i]->points_raw; }
    return best;
}

/* Test XP = the sum of the best score of each different test */
int test_xp_total(const Attempt **list, int n) {
    int total = 0;
    char k[96], k2[96];
    for (int i = 0; i < n; i++) {
        attempt_key(list[i], k, sizeof k);
        int seen = 0;
        for (int j = 0; j < i && !seen; j++) { attempt_key(list[j], k2, sizeof k2); seen = streq(k, k2); }
        if (!seen) total += best_points(list, n, k);
    }
    return total;
}

int answer_is_right(const Answer *ans) {
    const Question *q = question_by_id(ans->qid);
    return q && ans->chosen == q->answer;
}

void grade_attempt(Attempt *a, const Attempt **prev, int nprev) {
    a->total = a->nans;
    a->correct = 0;
    for (int i = 0; i < a->nans; i++) if (answer_is_right(&a->ans[i])) a->correct++;
    a->points_raw = raw_points(a->kind, a->difficulty, a->correct, a->total);
    char key[96];
    attempt_key(a, key, sizeof key);
    int best_before = best_points(prev, nprev, key);
    a->points_awarded = a->points_raw > best_before ? a->points_raw - best_before : 0;
    flow("quiz: grade_attempt() %d/%d right → worth %d XP; best before %d → +%d XP",
         a->correct, a->total, a->points_raw, best_before, a->points_awarded);
}
