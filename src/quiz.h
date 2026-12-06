/*
 * quiz.h — the quiz engine (Owner: Huffle)
 *   - the subjects and topics
 *   - the question bank (loaded from content/questions.txt)
 *   - picking questions for a practice test or a quiz
 *   - grading, and Test XP (Formulas 1–3 in the Formula Guide)
 */
#ifndef QUIZ_H
#define QUIZ_H
#include "db.h"

#define PRACTICE_LENGTH 15     /* questions in a practice test           */
#define QUIZ_PER_TOPIC   5     /* questions per topic in a quiz (3 → 15) */

typedef struct { const char *id, *name, *blurb; } Topic;
typedef struct { const char *id, *name, *blurb; Topic topics[3]; } Subject;
#define NSUBJECTS 3
#define NTOPICS (NSUBJECTS * 3)   /* every subject has 3 topics */
#define NQUIZZES (NSUBJECTS * 2)  /* and 2 comprehensive quizzes */
extern const Subject SUBJECTS[NSUBJECTS];

typedef struct {
    char *id, *subject, *topic, *difficulty;
    int   quiz_set;                 /* 1 or 2: which comprehensive quiz it can appear in */
    char *question;
    char *code;                     /* optional short C code shown under the question (NULL if none) */
    char *option[4];                /* A, B, C, D                                        */
    char *why[4];                   /* explanation for each option                        */
    char  answer;                   /* 'A'..'D'                                           */
} Question;
extern Question *QBANK;
extern int NQ;

int  questions_load(const char *path, char *error, size_t n);   /* 0 = ok              */
const Question *question_by_id(const char *id);
const Subject  *subject_by_id(const char *id);
const Topic    *topic_by_id(const char *id, const Subject **subject_out);
const char     *topic_name(const char *id);
int  valid_difficulty(const char *d);

/* XP formula pieces */
int    base_points(const char *kind);              /* practice 100, quiz 150           */
double difficulty_mult(const char *difficulty);    /* easy 1, medium 1.5, hard 2       */
int    raw_points(const char *kind, const char *difficulty, int correct, int total);
int    max_points(const char *kind, const char *difficulty);

/* Pick questions. Returns how many indexes into QBANK were put in out[]. */
int build_test(const char *kind, const char *subject, const char *topic, int quiz_no,
               const char *difficulty, int out[], int max);

/* "practice:calculus:calc-deriv:medium" — names "the same test" for the best-score rule */
void assessment_key(const char *kind, const char *subject, const char *topic, int quiz_no,
                    const char *difficulty, char *out, size_t n);
void attempt_key(const Attempt *a, char *out, size_t n);
int  best_points(const Attempt **list, int n, const char *key);
int  test_xp_total(const Attempt **list, int n);    /* sum of the best of each test */

/* Fill correct / total / points from a->ans using the answer key.
   prev = this student's earlier attempts (for the best-score rule). */
void grade_attempt(Attempt *a, const Attempt **prev, int nprev);
int  answer_is_right(const Answer *ans);

#endif
