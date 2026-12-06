/* tracker.c — see tracker.h (Owner: Julia) */
#include "tracker.h"
#include "quiz.h"

const char *classify(int mastery, int answered) {
    if (answered < MIN_ANSWERED || mastery < 0) return "not-enough-data";
    if (mastery >= STRONG_PCT) return "strong";
    if (mastery < WEAK_PCT) return "weak";
    return "okay";
}

/* Formula 10: mastery % = Σ(correct × w) ÷ Σ(answered × w) × 100,
   with w = 1 / 1.5 / 2 for Easy / Medium / Hard (×2 below to stay in whole numbers). */
void topic_stats(TopicStat out[NTOPICS], const Attempt **a, int na) {
    int k = 0;
    for (int s = 0; s < NSUBJECTS; s++) {
        for (int t = 0; t < 3; t++, k++) {
            const Topic *tp = &SUBJECTS[s].topics[t];
            long wc = 0, wt = 0;
            int answered = 0, correct = 0;
            for (int i = 0; i < na; i++) {
                int w2 = (int)(difficulty_mult(a[i]->difficulty) * 2);   /* 2, 3 or 4 */
                for (int j = 0; j < a[i]->nans; j++) {
                    const Question *q = question_by_id(a[i]->ans[j].qid);
                    if (!q || !streq(q->topic, tp->id)) continue;
                    answered++;
                    wt += w2;
                    if (a[i]->ans[j].chosen == q->answer) { correct++; wc += w2; }
                }
            }
            out[k].subject_id = SUBJECTS[s].id; out[k].subject_name = SUBJECTS[s].name;
            out[k].topic_id = tp->id; out[k].topic_name = tp->name;
            out[k].answered = answered; out[k].correct = correct;
            out[k].mastery = wt ? (int)((wc * 100 + wt / 2) / wt) : -1;
            out[k].label = classify(out[k].mastery, answered);
        }
    }
}

/* Formula 12: lowest mastery among topics with enough data (tie → fewer answered);
   if none has enough data yet, the topic practised least. */
int recommend(const TopicStat st[NTOPICS], char *reason, size_t n) {
    int pick = -1;
    for (int i = 0; i < NTOPICS; i++) {
        if (streq(st[i].label, "not-enough-data")) continue;
        if (pick < 0 || st[i].mastery < st[pick].mastery || (st[i].mastery == st[pick].mastery && st[i].answered < st[pick].answered)) pick = i;
    }
    if (pick >= 0) { snprintf(reason, n, "Your mastery here is %d%%, your lowest so far.", st[pick].mastery); return pick; }
    pick = 0;
    for (int i = 1; i < NTOPICS; i++) if (st[i].answered < st[pick].answered) pick = i;
    snprintf(reason, n, "%s", st[pick].answered == 0 ? "You haven't practised this topic yet." : "You have practised this topic the least.");
    return pick;
}

/* Formula 13: add up focus minutes for each of the last 7 days. */
void study_minutes(int minutes[7], int days[7], const Focus **f, int nf, long long now) {
    int today = day_of(now);
    for (int i = 0; i < 7; i++) { days[i] = today - 6 + i; minutes[i] = 0; }
    for (int j = 0; j < nf; j++) {
        int d = day_of(f[j]->started) - (today - 6);
        if (d >= 0 && d < 7) minutes[d] += f[j]->minutes;
    }
}
