/*
 * gamify.h — XP, Level, avatars, streak and badges (Owner: Huffle)
 * Formulas 4–9 in the Formula Guide. Nothing here is saved: every number is
 * worked out fresh from the attempts and focus sessions in the database.
 */
#ifndef GAMIFY_H
#define GAMIFY_H
#include "db.h"

#define POINT_CAP        4000   /* avatar fully unlocked here               */
#define PIECES           16     /* 4 × 4 avatar grid → 250 XP per piece     */
#define PER_PIECE        (POINT_CAP / PIECES)
#define FOCUS_XP_PER_MIN 2      /* 25-minute session → 50 XP                */
#define FOCUS_MIN_MIN    10     /* shorter sessions earn nothing            */
#define FOCUS_MAX_MIN    60     /* longer sessions count as 60              */
#define FOCUS_DAY_CAP    200    /* most focus XP per day                    */
#define PASS_PCT         60     /* a test is "passed" at 60% or more        */
#define NBADGES          9
#define NFLOWERS         12     /* garden collection: flower n = n full hours in one focus session */
#define NAVATARS         5      /* KMUTT's O-Ranger mascots, unlocked by level */

extern const int REVEAL_ORDER[PIECES];   /* which avatar piece opens first */

typedef struct {
    int xp, test_xp, focus_xp;
    int level;              /* 0..16 = avatar pieces shown                   */
    int pct10;              /* progress bar fill × 10  (e.g. 235 = 23.5%)    */
    int to_next;            /* XP to the next level                          */
    double next_progress;   /* 0..1: how clear the next piece already is     */
    int unlocked;
    int streak, best_streak, studied_today;
} Profile;

typedef struct {
    const char *id, *name, *description;
    int have, need, earned;
} Badge;

int  focus_session_xp(int minutes);
int  focus_xp_total(const Focus **list, int n);
int  focus_xp_for_new(const Focus **prev, int n, const Focus *added);
int  total_xp(const Attempt **a, int na, const Focus **f, int nf);
void level_info(int xp, Profile *p);                  /* fills level, pct10, to_next … */
int  current_streak(const int *days, int n, int today);
int  best_streak(const int *days, int n);
int  activity_days(const Attempt **a, int na, const Focus **f, int nf, int *out, int max);
void profile_compute(Profile *p, const Attempt **a, int na, const Focus **f, int nf, long long now);
void badges_compute(Badge out[NBADGES], const Attempt **a, int na, const Focus **f, int nf);

/* Formula 15: avatars. KMUTT's five O-Ranger mascots are unlocked by level
   (Level 0, 4, 8, 12 and 16 = 0, 1,000, 2,000, 3,000 and 4,000 XP). A student shows
   the avatar they picked; until they pick one, the newest one they unlocked. */
typedef struct {
    const char *key;        /* "o-ro" … also the picture: /assets/avatars/<key>.jpg and <key>-card.jpg */
    const char *name;       /* "O-RO"                     */
    const char *title;      /* "Orange Robot"             */
    const char *role;       /* one line about who they are */
    int level;              /* level that unlocks it      */
} Avatar;
extern const Avatar AVATARS[NAVATARS];
int avatars_unlocked(int level);                       /* how many are unlocked at this level */
const Avatar *avatar_by_key(const char *key);          /* NULL if there is no such avatar */
const Avatar *avatar_for(const char *chosen, int level);  /* the one to show */
const Avatar *avatar_next(int level);                  /* next one to unlock, NULL when all are */

/* Formula 14: the flower collection. Flower n (1..12) is earned by every focus session
   with at least n full hours of focus; counts[n-1] = how many times it was earned. */
extern const char *FLOWER_NAMES[NFLOWERS];
int  flower_collection(int counts[NFLOWERS], const Focus **f, int nf);   /* returns how many different flowers */

#endif
