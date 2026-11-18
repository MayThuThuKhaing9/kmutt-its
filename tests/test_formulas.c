/*
 * test_formulas.c — automatic checks for every formula (run:  make test)
 * Each check uses the same numbers as the worked examples in the Formula Guide.
 */
#include "../src/quiz.h"
#include "../src/gamify.h"
#include "../src/tracker.h"
#include "../src/sha256.h"

static int passed = 0, failed = 0;
#define CHECK(name, cond) do { if (cond) { passed++; printf("  ok    %s\n", name); } \
                               else { failed++; printf("  FAIL  %s   (line %d)\n", name, __LINE__); } } while (0)

static Attempt make_attempt(const char *kind, const char *subject, const char *topic, int quiz_no, const char *diff, int raw, long long finished) {
    Attempt a; memset(&a, 0, sizeof a);
    copy_field(a.kind, sizeof a.kind, kind); copy_field(a.subject, sizeof a.subject, subject);
    copy_field(a.topic, sizeof a.topic, topic); a.quiz_no = quiz_no; copy_field(a.difficulty, sizeof a.difficulty, diff);
    a.points_raw = raw; a.finished = finished;
    return a;
}
static long long at_day(int day, int hour) { return (long long)day * 86400 - TZ_OFFSET + hour * 3600; }

int main(void) {
    char err[200] = "";
    printf("Question bank\n");
    CHECK("content/questions.txt loads without errors", questions_load("content/questions.txt", err, sizeof err) == 0);
    if (err[0]) printf("        → %s\n", err);
    CHECK("36 questions", NQ == 36);
    int pools_ok = 1;
    for (int s = 0; s < NSUBJECTS; s++) for (int t = 0; t < 3; t++) {
        const char *d[3] = { "easy", "medium", "hard" };
        for (int k = 0; k < 3; k++) for (int set = 1; set <= 2; set++) {
            int found = 0;
            for (int i = 0; i < NQ; i++) if (streq(QBANK[i].topic, SUBJECTS[s].topics[t].id) && streq(QBANK[i].difficulty, d[k]) && QBANK[i].quiz_set == set) found = 1;
            if (!found) pools_ok = 0;
        }
    }
    CHECK("every topic × difficulty has questions in both quiz sets", pools_ok);

    printf("Picking questions\n");
    int idx[60];
    int n = build_test("practice", "calculus", "calc-deriv", 0, "medium", idx, 60);
    int ok = n > 0;
    for (int i = 0; i < n; i++) if (!streq(QBANK[idx[i]].topic, "calc-deriv") || !streq(QBANK[idx[i]].difficulty, "medium")) ok = 0;
    CHECK("practice test uses only the chosen topic and difficulty", ok);
    n = build_test("quiz", "discrete", NULL, 2, "hard", idx, 60);
    int topics_seen[3] = {0}; ok = n == 3;
    for (int i = 0; i < n; i++) {
        if (QBANK[idx[i]].quiz_set != 2 || !streq(QBANK[idx[i]].difficulty, "hard")) ok = 0;
        for (int t = 0; t < 3; t++) if (streq(QBANK[idx[i]].topic, SUBJECTS[1].topics[t].id)) topics_seen[t] = 1;
    }
    CHECK("quiz covers all 3 topics, one quiz set, one difficulty", ok && topics_seen[0] && topics_seen[1] && topics_seen[2]);

    printf("Test XP (Formulas 1-3)\n");
    CHECK("Medium practice 7/10 = 114", raw_points("practice", "medium", 7, 10) == 114);
    CHECK("Medium practice 9/10 = 138", raw_points("practice", "medium", 9, 10) == 138);
    CHECK("Medium practice 6/10 = 102", raw_points("practice", "medium", 6, 10) == 102);
    CHECK("Hard quiz 12/15 = 252", raw_points("quiz", "hard", 12, 15) == 252);
    CHECK("Hard quiz 0/15 = 60", raw_points("quiz", "hard", 0, 15) == 60);
    CHECK("max: practice 100/150/200", max_points("practice", "easy") == 100 && max_points("practice", "medium") == 150 && max_points("practice", "hard") == 200);
    CHECK("max: quiz 150/225/300", max_points("quiz", "easy") == 150 && max_points("quiz", "medium") == 225 && max_points("quiz", "hard") == 300);
    CHECK("everything perfect = 5,400", 6 * (100 + 150 + 200) + 4 * (150 + 225 + 300) == 5400);

    Attempt a1 = make_attempt("practice", "calculus", "calc-deriv", 0, "medium", 114, 1000);
    Attempt a2 = make_attempt("practice", "calculus", "calc-deriv", 0, "medium", 138, 2000);
    Attempt a3 = make_attempt("quiz", "calculus", "-", 1, "hard", 252, 3000);
    const Attempt *list[3] = { &a1, &a2, &a3 };
    CHECK("best-score: total = 138 + 252 = 390", test_xp_total(list, 3) == 390);

    Attempt g; memset(&g, 0, sizeof g);
    copy_field(g.kind, sizeof g.kind, "practice"); copy_field(g.subject, sizeof g.subject, "calculus");
    copy_field(g.topic, sizeof g.topic, "calc-integ"); copy_field(g.difficulty, sizeof g.difficulty, "hard");
    g.nans = 2;
    copy_field(g.ans[0].qid, 40, "calc-integ-h-01"); g.ans[0].chosen = 'B';     /* right */
    copy_field(g.ans[1].qid, 40, "calc-integ-h-02"); g.ans[1].chosen = 'C';     /* wrong */
    grade_attempt(&g, NULL, 0);
    CHECK("grading: 1/2 hard practice = 100 × 2 × 0.6 = 120", g.correct == 1 && g.total == 2 && g.points_raw == 120 && g.points_awarded == 120);
    Attempt g2 = g; g2.ans[1].chosen = 'A';
    const Attempt *prev[1] = { &g };
    grade_attempt(&g2, prev, 1);
    CHECK("retake 2/2 = 200, only +80 awarded", g2.points_raw == 200 && g2.points_awarded == 80);
    Attempt g3 = g; g3.ans[0].chosen = 'D';
    const Attempt *prev2[2] = { &g, &g2 };
    grade_attempt(&g3, prev2, 2);
    CHECK("worse retake awards 0", g3.points_awarded == 0);

    printf("Focus XP (Formula 4)\n");
    CHECK("25 min = 50, 8 min = 0, 90 min counts as 60 = 120", focus_session_xp(25) == 50 && focus_session_xp(8) == 0 && focus_session_xp(90) == 120);
    Focus fs[5]; const Focus *fl[5];
    for (int i = 0; i < 5; i++) { fs[i].minutes = 25; fs[i].started = at_day(20000, 9 + i); fl[i] = &fs[i]; }
    CHECK("five 25-min sessions in one day = 200 (cap)", focus_xp_total(fl, 5) == 200);
    CHECK("4th session adds 50, 5th adds 0", focus_xp_for_new(fl, 3, fl[3]) == 50 && focus_xp_for_new(fl, 4, fl[4]) == 0);
    fs[4].started = at_day(20001, 9);
    CHECK("4 today + 1 tomorrow = 250", focus_xp_total(fl, 5) == 250);

    printf("Level (Formulas 5-7)\n");
    Profile p;
    level_info(940, &p);  CHECK("940 XP = Level 3, 60 to next, 23.5%", p.level == 3 && p.to_next == 60 && p.pct10 == 235);
    level_info(249, &p);  CHECK("249 XP = Level 0", p.level == 0);
    level_info(2000, &p); CHECK("2,000 XP = Level 8", p.level == 8);
    level_info(5000, &p); CHECK("5,000 XP = Level 16, unlocked, bar full", p.level == 16 && p.unlocked && p.pct10 == 1000);
    level_info(375, &p);  CHECK("375 XP: next piece 50% clear", p.next_progress > 0.49 && p.next_progress < 0.51);

    printf("Streak (Formula 8)\n");
    int days[4] = { 20012, 20014, 20015, 20016 };
    CHECK("Nov-16-style example: streak 3 on the day", current_streak(days, 4, 20016) == 3);
    CHECK("still 3 next morning (counts from yesterday)", current_streak(days, 4, 20017) == 3);
    CHECK("0 after a missed day", current_streak(days, 4, 20018) == 0);
    CHECK("best streak = 3", best_streak(days, 4) == 3);
    CHECK("UTC 17:00 = Bangkok 00:00 next day", day_of(20000LL * 86400 + 17 * 3600) == 20001);

    printf("Badges (Formula 9)\n");
    Badge b[NBADGES];
    badges_compute(b, NULL, 0, NULL, 0);
    int none = 1; for (int i = 0; i < NBADGES; i++) if (b[i].earned) none = 0;
    CHECK("nothing done → no badges", none);
    Focus twelve[12]; const Focus *tl[12];
    for (int i = 0; i < 12; i++) { twelve[i].minutes = 25; twelve[i].started = at_day(20000 + i, 10); tl[i] = &twelve[i]; }
    Attempt perfect = make_attempt("practice", "calculus", "calc-limits", 0, "easy", 100, at_day(20011, 11));
    perfect.total = 2; perfect.correct = 2;
    const Attempt *pl[1] = { &perfect };
    badges_compute(b, pl, 1, tl, 12);
    CHECK("First Step, Perfect Score, Focus Starter, Focus Master (300 min), On Fire (12 days)",
          b[0].earned && b[1].earned && b[5].earned && b[6].earned && b[7].earned && !b[2].earned && !b[8].earned);

    printf("Tracker (Formulas 10-12)\n");
    Attempt h = make_attempt("practice", "calculus", "calc-deriv", 0, "hard", 0, 1);
    h.nans = 2;
    copy_field(h.ans[0].qid, 40, "calc-deriv-h-01"); h.ans[0].chosen = 'A';    /* right */
    copy_field(h.ans[1].qid, 40, "calc-deriv-h-02"); h.ans[1].chosen = 'B';    /* wrong */
    Attempt e = make_attempt("practice", "calculus", "calc-deriv", 0, "easy", 0, 2);
    e.nans = 2;
    copy_field(e.ans[0].qid, 40, "calc-deriv-e-01"); e.ans[0].chosen = 'B';    /* wrong */
    copy_field(e.ans[1].qid, 40, "calc-deriv-e-02"); e.ans[1].chosen = 'C';    /* wrong */
    const Attempt *tlist[2] = { &h, &e };
    TopicStat st[6];
    topic_stats(st, tlist, 2);
    /* (1×2) / (2×2 + 2×1) = 2/6 = 33% weighted; a plain average would be 1/4 = 25% */
    CHECK("weighted mastery: 1/2 hard + 0/2 easy = 33%", st[1].mastery == 33 && st[1].answered == 4);
    CHECK("under 5 answered → not enough data", streq(st[1].label, "not-enough-data"));
    CHECK("classify: 75 strong, 74 okay, 49 weak", streq(classify(75, 5), "strong") && streq(classify(74, 5), "okay") && streq(classify(49, 5), "weak"));
    char reason[120];
    int r = recommend(st, reason, sizeof reason);
    CHECK("no topic judged yet → recommend one not practised", st[r].answered == 0);

    printf("Passwords\n");
    unsigned char hh[32]; char hex[65];
    sha256((const unsigned char *)"abc", 3, hh); sha256_hex(hh, hex);
    CHECK("SHA-256(\"abc\") matches the official test vector", streq(hex, "ba7816bf8f01cfea414140de5dae2223b00361a396177a9cb410ff61f20015ad"));
    char p1[65], p2[65];
    password_hash("salt1", "secret", p1); password_hash("salt2", "secret", p2);
    CHECK("same password + different salt → different hash", !streq(p1, p2));

    printf("\n%s: %d passed, %d failed.\n", failed ? "SOME CHECKS FAILED" : "All checks passed", passed, failed);
    return failed ? 1 : 0;
}
