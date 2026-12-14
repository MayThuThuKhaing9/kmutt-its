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

/* Formula 15: avatars. KMUTT's five O-Ranger mascots are revealed one after another,
   800 XP each: O-RO from 0 to 800 XP, PI from 800 to 1,600, INT to 2,400, PROF to 3,200
   and COLLY to 4,000 (Level 16). While an avatar is being revealed it is shown as big
   pixels that get sharper with every XP; at 100% it is unlocked. A student shows the
   avatar they picked; until they pick one, the newest one they unlocked. */
#define AVATAR_XP 800       /* XP to reveal one avatar */
#define NPIXEL_STEPS 8      /* pixel pictures: 4, 6, 8, 12, 16, 24, 32, 48 pixels wide */
typedef struct {
    const char *key;        /* "o-ro" … also the picture: /assets/avatars/<key>.jpg and <key>-card.jpg */
    const char *name;       /* "O-RO"                     */
    const char *title;      /* "Orange Robot"             */
    const char *role;       /* one line about who they are */
    int xp;                 /* XP that unlocks it (fully revealed) */
} Avatar;
extern const Avatar AVATARS[NAVATARS];
extern const int PIXEL_STEPS[NPIXEL_STEPS];
int avatars_unlocked(int xp);                          /* how many are fully revealed */
const Avatar *avatar_by_key(const char *key);          /* NULL if there is no such avatar */
const Avatar *avatar_for(const char *chosen, int xp);  /* the unlocked one to show (O-RO if none yet) */
const Avatar *avatar_next(int xp);                     /* the one being revealed now, NULL when all are */
int  avatar_reveal(const Avatar *a, int xp);           /* 0..100 % revealed */
int  avatar_pixels(int pct);                           /* picture width in pixels at that %, 0 = sharp */

/* Formula 14: the flower collection. Flower n (1..12) is earned by every focus session
   with at least n full hours of focus; counts[n-1] = how many times it was earned. */
extern const char *FLOWER_NAMES[NFLOWERS];
int  flower_collection(int counts[NFLOWERS], const Focus **f, int nf);   /* returns how many different flowers */

#endif
