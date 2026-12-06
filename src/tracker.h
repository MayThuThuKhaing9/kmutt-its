/*
 * tracker.h — the Progress Tracker formulas (Owner: Julia)
 * Formulas 10–13: topic mastery, weak/okay/strong, Recommended Review, study time.
 */
#ifndef TRACKER_H
#define TRACKER_H
#include "db.h"
#include "quiz.h"

#define MIN_ANSWERED 5      /* need 5 questions before judging a topic */
#define STRONG_PCT   75
#define WEAK_PCT     50

typedef struct {
    const char *subject_id, *subject_name, *topic_id, *topic_name;
    int answered, correct;
    int mastery;            /* 0..100, or -1 if nothing answered yet */
    const char *label;      /* "strong" "okay" "weak" "not-enough-data" */
} TopicStat;

void topic_stats(TopicStat out[NTOPICS], const Attempt **a, int na);
const char *classify(int mastery, int answered);
/* Returns the index (0..NTOPICS-1) of the topic to review and writes the reason. */
int  recommend(const TopicStat stats[NTOPICS], char *reason, size_t n);
/* Minutes studied on each of the last 7 days (oldest first). */
void study_minutes(int minutes[7], int days[7], const Focus **f, int nf, long long now);

#endif
