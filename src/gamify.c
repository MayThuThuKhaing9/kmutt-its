/* gamify.c — see gamify.h (Owner: Huffle) */
#include "gamify.h"
#include "quiz.h"

/* Tiles of the 4 × 4 avatar (0 = top-left, row by row): centre first, corners last. */
const int REVEAL_ORDER[PIECES] = { 5, 6, 9, 10, 1, 2, 4, 8, 7, 11, 13, 14, 0, 3, 12, 15 };

/* ── Formula 4: Focus XP ─────────────────────────────────────────────── */
int focus_session_xp(int minutes) {
    if (minutes < FOCUS_MIN_MIN) return 0;
    if (minutes > FOCUS_MAX_MIN) minutes = FOCUS_MAX_MIN;
    return FOCUS_XP_PER_MIN * minutes;
}

/* Add up each day's sessions, cap each day at 200, then add the days. */
int focus_xp_total(const Focus **list, int n) {
    int total = 0;
    for (int i = 0; i < n; i++) {
        int day = day_of(list[i]->started), first = 1;
        for (int j = 0; j < i; j++) if (day_of(list[j]->started) == day) { first = 0; break; }
        if (!first) continue;                                 /* this day is already counted */
        int sum = 0;
        for (int j = i; j < n; j++) if (day_of(list[j]->started) == day) sum += focus_session_xp(list[j]->minutes);
        total += sum < FOCUS_DAY_CAP ? sum : FOCUS_DAY_CAP;
    }
    return total;
}

int focus_xp_for_new(const Focus **prev, int n, const Focus *added) {
    const Focus **all = xmalloc(sizeof *all * (size_t)(n + 1));
    for (int i = 0; i < n; i++) all[i] = prev[i];
    all[n] = added;
    int gained = focus_xp_total(all, n + 1) - focus_xp_total(prev, n);
    free(all);
    return gained;
}

/* ── Formulas 5–7: total XP, level, bar, avatar ──────────────────────── */
int total_xp(const Attempt **a, int na, const Focus **f, int nf) { return test_xp_total(a, na) + focus_xp_total(f, nf); }

void level_info(int xp, Profile *p) {
    int capped = xp < 0 ? 0 : xp > POINT_CAP ? POINT_CAP : xp;
    p->xp = xp;
    p->level = capped / PER_PIECE;                            /* round down */
    p->unlocked = p->level >= PIECES;
    p->pct10 = capped * 1000 / POINT_CAP;
    int into = p->unlocked ? 0 : capped - p->level * PER_PIECE;
    p->to_next = p->unlocked ? 0 : PER_PIECE - into;
    p->next_progress = p->unlocked ? 1.0 : (double)into / PER_PIECE;
}

/* ── Formula 8: streak ───────────────────────────────────────────────── */
static int has_day(const int *days, int n, int d) { for (int i = 0; i < n; i++) if (days[i] == d) return 1; return 0; }

int activity_days(const Attempt **a, int na, const Focus **f, int nf, int *out, int max) {
    int n = 0;
    for (int i = 0; i < na && n < max; i++) { int d = day_of(a[i]->finished); if (!has_day(out, n, d)) out[n++] = d; }
    for (int i = 0; i < nf && n < max; i++) { int d = day_of(f[i]->started); if (!has_day(out, n, d)) out[n++] = d; }
    return n;
}

/* Count back day by day. Start today if today has activity, otherwise yesterday. */
int current_streak(const int *days, int n, int today) {
    int d = has_day(days, n, today) ? today : today - 1, count = 0;
    while (has_day(days, n, d)) { count++; d--; }
    return count;
}
int best_streak(const int *days, int n) {
    int best = 0;
    for (int i = 0; i < n; i++) {
        if (has_day(days, n, days[i] - 1)) continue;          /* not the start of a run */
        int len = 0, d = days[i];
        while (has_day(days, n, d)) { len++; d++; }
        if (len > best) best = len;
    }
    return best;
}

void profile_compute(Profile *p, const Attempt **a, int na, const Focus **f, int nf, long long now) {
    memset(p, 0, sizeof *p);
    p->test_xp = test_xp_total(a, na);
    p->focus_xp = focus_xp_total(f, nf);
    level_info(p->test_xp + p->focus_xp, p);
    int *days = xmalloc(sizeof(int) * (size_t)(na + nf + 1));
    int nd = activity_days(a, na, f, nf, days, na + nf + 1);
    p->streak = current_streak(days, nd, day_of(now));
    p->best_streak = best_streak(days, nd);
    p->studied_today = has_day(days, nd, day_of(now));
    free(days);
}

#if NTOPICS != 9 || NQUIZZES != 6
#error "Update the All-Rounder and Quiz Champion badge descriptions below"
#endif

/* ── Formula 9: badges ───────────────────────────────────────────────── */
void badges_compute(Badge out[NBADGES], const Attempt **a, int na, const Focus **f, int nf) {
    int perfect = 0, hard_passed = 0, focus_sessions = 0, focus_minutes = 0, topics = 0, quizzes = 0;
    char seen_topic[NTOPICS][24] = {{0}}; char seen_quiz[NQUIZZES][24] = {{0}};
    for (int i = 0; i < na; i++) {
        int pct = a[i]->total ? a[i]->correct * 100 / a[i]->total : 0;
        if (pct == 100) perfect++;
        if (pct >= PASS_PCT && streq(a[i]->difficulty, "hard")) hard_passed++;
        if (streq(a[i]->kind, "practice")) {
            int s = 0; for (int t = 0; t < topics; t++) if (streq(seen_topic[t], a[i]->topic)) s = 1;
            if (!s && topics < NTOPICS) copy_field(seen_topic[topics++], 24, a[i]->topic);
        } else if (pct >= PASS_PCT) {
            char k[24]; snprintf(k, sizeof k, "%s:%d", a[i]->subject, a[i]->quiz_no);
            int s = 0; for (int t = 0; t < quizzes; t++) if (streq(seen_quiz[t], k)) s = 1;
            if (!s && quizzes < NQUIZZES) copy_field(seen_quiz[quizzes++], 24, k);
        }
    }
    for (int i = 0; i < nf; i++) { focus_minutes += f[i]->minutes; if (focus_session_xp(f[i]->minutes) > 0) focus_sessions++; }
    Profile p; profile_compute(&p, a, na, f, nf, now_s());

    Badge list[NBADGES] = {
        { "first-step",     "First Step",     "Finish your first test or quiz",              na,             1,   0 },
        { "perfect-score",  "Perfect Score",  "Get 100% on any test or quiz",                perfect,        1,   0 },
        { "brave-mind",     "Brave Mind",     "Pass (60%+) any Hard test or quiz",           hard_passed,    1,   0 },
        { "all-rounder",    "All-Rounder",    "Do a practice test in all 9 topics",          topics,         NTOPICS,  0 },
        { "quiz-champion",  "Quiz Champion",  "Pass all 6 comprehensive quizzes",            quizzes,        NQUIZZES, 0 },
        { "focus-starter",  "Focus Starter",  "Finish your first focus session (10+ min)",   focus_sessions, 1,   0 },
        { "focus-master",   "Focus Master",   "Study 5 hours in total with the Focus Timer", focus_minutes,  300, 0 },
        { "on-fire",        "On Fire",        "Study 7 days in a row",                       p.best_streak,  7,   0 },
        { "fully-revealed", "Fully Revealed", "Reach Level 16 and reveal all 5 avatars",     p.level,        16,  0 },
    };
    for (int i = 0; i < NBADGES; i++) {
        out[i] = list[i];
        out[i].earned = out[i].have >= out[i].need;
        if (out[i].have > out[i].need) out[i].have = out[i].need;
    }
}

/* ── Formula 14: the flower collection (Focus Mode garden) ───────────── */
const char *FLOWER_NAMES[NFLOWERS] = { "Sunflower", "Rose", "Lilies", "Daisy", "Carnation", "Hyacinth",
                                       "Forget-me-not", "Orchid", "Hibiscus", "Cherry blossom", "Magnolia", "Jacaranda" };

int flower_collection(int counts[NFLOWERS], const Focus **f, int nf) {
    int kinds = 0;
    for (int n = 0; n < NFLOWERS; n++) counts[n] = 0;
    for (int i = 0; i < nf; i++) {
        int hours = f[i]->minutes / 60;                       /* full hours in this session */
        if (hours > NFLOWERS) hours = NFLOWERS;
        for (int n = 0; n < hours; n++) counts[n]++;
    }
    for (int n = 0; n < NFLOWERS; n++) if (counts[n]) kinds++;
    return kinds;
}

/* ── Formula 15: avatars (KMUTT's O-Ranger mascots) ──────────────────── */
const Avatar AVATARS[NAVATARS] = {
    { "o-ro",  "O-RO",  "Orange Robot",      "Stands for every KMUTT student, learning through science and technology.", 1 * AVATAR_XP },
    { "pi",    "PI",    "Pioneer",           "The explorer ant, always ready to go and discover new ideas.",              2 * AVATAR_XP },
    { "int",   "INT",   "Integrity",         "The volunteer ant, who uses science and technology honestly to help society.", 3 * AVATAR_XP },
    { "prof",  "PROF",  "Professional",      "The researcher ant, who loves experimenting with technology like a pro.",   4 * AVATAR_XP },
    { "colly", "COLLY", "Collective Impact", "The queen ant, who brings everyone together to create something great.",    5 * AVATAR_XP },
};
const int PIXEL_STEPS[NPIXEL_STEPS] = { 4, 6, 8, 12, 16, 24, 32, 48 };

int avatars_unlocked(int xp) {
    int n = 0;
    for (int i = 0; i < NAVATARS; i++) if (xp >= AVATARS[i].xp) n++;
    return n;
}
int avatar_reveal(const Avatar *a, int xp) {
    int from = a->xp - AVATAR_XP;
    if (xp <= from) return 0;
    if (xp >= a->xp) return 100;
    return (xp - from) * 100 / AVATAR_XP;
}
int avatar_pixels(int pct) {
    if (pct >= 100) return 0;
    if (pct < 0) pct = 0;
    return PIXEL_STEPS[pct * NPIXEL_STEPS / 100];
}
const Avatar *avatar_by_key(const char *key) {
    if (!key) return NULL;
    for (int i = 0; i < NAVATARS; i++) if (strcmp(AVATARS[i].key, key) == 0) return &AVATARS[i];
    return NULL;
}
const Avatar *avatar_for(const char *chosen, int xp) {
    const Avatar *a = avatar_by_key(chosen);
    if (a && xp >= a->xp) return a;                       /* their pick, if it is unlocked */
    int n = avatars_unlocked(xp);
    return &AVATARS[n > 0 ? n - 1 : 0];                   /* otherwise the newest one (O-RO if none yet) */
}
const Avatar *avatar_next(int xp) {
    for (int i = 0; i < NAVATARS; i++) if (xp < AVATARS[i].xp) return &AVATARS[i];
    return NULL;
}
