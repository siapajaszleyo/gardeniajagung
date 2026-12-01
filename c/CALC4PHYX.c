/* =====================================================================
   PHYSICS 4531  ·  CALC4PHYX

   An SPM Physics companion for Form 4 and Form 5.

     Calculator       solve any relationship for any symbol
     Learning Hub     the notes behind the numbers
     Quick Practice   ten questions, answered and explained
     Exam Practice    a timed paper, marked and reviewed
     Progress         what you have done so far

   Build      gcc CALC4PHYX.c -o calc4phyx
   Run        ./calc4phyx            colour
              ./calc4phyx --plain    no escape codes
              ./calc4phyx --reset    clear saved progress

   One file, no libraries beyond the C standard library.
   The formula engine knows nothing about the screen: every solver
   takes numbers and returns a number, so the same engine can sit
   behind a terminal today and a graphical window later.
   ===================================================================== */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stddef.h>
#include <time.h>
#include <ctype.h>
#include <sys/stat.h>
#include <sys/types.h>

#define PH_MAXV 8

/* ---------------------------------------------------------------------
   the shape of a formula
   --------------------------------------------------------------------- */

enum {
    R_F4C1 = 0, R_F4C2, R_F4C3, R_F4C4, R_F4C5, R_F4C6,
    R_F5C1, R_F5C2, R_F5C3, R_F5C4, R_F5C5, R_F5C6, R_F5C7,
    R_COUNT
};

typedef struct {
    const char *sym;
    const char *name;
    const char *unit;
    double      def;
    int         isConst;
} PVar;

typedef int (*SolveFn)(int target, double *x, char *err, size_t errlen);

typedef struct {
    const char *name;
    const char *eq;
    const char *meaning;
    const char *usage;
    const char *conditions;
    const char *note;
    const char *rearr;
    int         realm;
    int         nv;
    PVar        v[PH_MAXV];
    const char *work[PH_MAXV];
    SolveFn     solve;
} Formula;

typedef struct {
    int         form;
    int         chapter;
    const char *title;
    const char *flavour;
    int         conceptual;
} Realm;

/* ---------------------------------------------------------------------
   a question
   --------------------------------------------------------------------- */

typedef struct {
    const char *stem;
    const char *opt[4];
    unsigned char key;      /* 0..3 */
    unsigned char realm;
    unsigned char level;    /* 1 recall   2 apply   3 demand */
    const char *why;
} Question;

/* ---------------------------------------------------------------------
   a chapter note card
   --------------------------------------------------------------------- */

#define NOTE_POINTS 7
#define NOTE_TRAPS  3

typedef struct {
    const char *headline;
    const char *point[NOTE_POINTS];
    const char *trap[NOTE_TRAPS];
} NoteCard;

/* ---------------------------------------------------------------------
   colour
   --------------------------------------------------------------------- */

typedef enum {
    C_PLAIN = 0, C_DIM, C_BOLD, C_CYAN, C_GREEN, C_RED, C_YELLOW, C_WHITE
} Colour;

/* ---------------------------------------------------------------------
   shared declarations
   --------------------------------------------------------------------- */

double nm_fabs(double x);
double nm_sqrt(double x);
double nm_sin(double x);
double nm_cos(double x);
double nm_asin(double x);
double nm_acos(double x);
double nm_exp(double x);
double nm_log(double x);
double nm_pow(double a, double b);
double nm_cbrt(double x);
double nm_deg2rad(double deg);
double nm_rad2deg(double rad);

#define NM_PI 3.14159265358979323846

/* screen ---------------------------------------------------------------- */
void  scInit(int colour);
void  scSet(Colour c);
int   scWidth(const char *s);
void  scPad(const char *s, int width);
void  scRule(void);
void  scThinRule(void);
void  scWrap(const char *text, int indent, int width);
void  scWrapH(const char *text, int startCol, int restIndent, int width);
void  scLabel(const char *label, const char *value, int indent);
void  scPause(void);
int   scReadLine(char *buf, size_t n);
int   scReadInt(int lo, int hi);
int   scAskNumber(const char *label, const char *unit, double def,
                  int hasDef, double *out);
int   scEof(void);
void  scClear(void);
int   scQuitRequested(void);
void  scRequestQuit(void);

/* engine ---------------------------------------------------------------- */
void  numToText(double v, char *out, size_t n);
void  fillTemplate(const char *tmpl, const Formula *f, const double *x,
                   char *out, size_t n);
void  showFormulaCard(const Formula *f);
int   solveWith(const Formula *f, int target, const double *given);
void  showWorking(const Formula *f, int target, const double *x);

/* data ------------------------------------------------------------------ */
extern const Realm     REALMS[R_COUNT];
extern const Formula   FORMULAS[];
extern const int       FORMULA_COUNT;
extern const NoteCard  NOTES[R_COUNT];
extern const Question  QUESTIONS[];
extern const int       QUESTION_COUNT;

#define CONST_G       6.67e-11
#define CONST_C_LIGHT 3.00e8
#define CONST_G_EARTH 9.81
#define CONST_H_PLANCK 6.63e-34

/* screens --------------------------------------------------------------- */
void scrHome(void);
void scrCalculator(void);
void scrLearning(void);
void scrQuick(void);
void scrExam(void);
void scrProgress(void);

/* progress -------------------------------------------------------------- */
void  progLoad(void);
void  progSave(void);
void  progClear(void);
void  progNoteAnswer(int realm, int correct);
void  progNoteExam(int score, int total);
int   progTried(int realm);
int   progRight(int realm);
int   progExamCount(void);
int   progBestScore(void);
int   progBestTotal(void);
/* =========================================================
   numath.c — the maths kit, in plain C, no -lm required
   ========================================================= */


#define LN2 0.69314718055994530942

double nm_fabs(double x)
{
    return x < 0.0 ? -x : x;
}

double nm_deg2rad(double deg)
{
    return deg * (NM_PI / 180.0);
}

double nm_rad2deg(double rad)
{
    return rad * (180.0 / NM_PI);
}

/* Newton's method, with the number first scaled into [1, 4) so that a
   huge or tiny input still converges in a handful of steps. */
double nm_sqrt(double x)
{
    int shift = 0;
    double g;

    if (!(x > 0.0) || x > 1.0e300)
        return 0.0;

    while (x > 4.0) { x /= 4.0; shift++; }
    while (x < 1.0) { x *= 4.0; shift--; }

    g = x;
    for (int i = 0; i < 40; i++)
        g = 0.5 * (g + x / g);

    while (shift > 0) { g *= 2.0; shift--; }
    while (shift < 0) { g /= 2.0; shift++; }

    return g;
}

/* Reduce the angle onto [-pi, pi] before summing the series. */
static double wrap(double x)
{
    double turns;

    if (x > 1.0e6 || x < -1.0e6)
        return 0.0;                 /* absurd angle: not a real input */

    turns = x / (2.0 * NM_PI);
    turns = (double)(long)turns;    /* truncate towards zero */
    x -= turns * 2.0 * NM_PI;

    if (x > NM_PI)
        x -= 2.0 * NM_PI;
    else if (x < -NM_PI)
        x += 2.0 * NM_PI;

    return x;
}

double nm_sin(double x)
{
    double term, sum;

    x = wrap(x);
    term = x;
    sum = x;

    for (int n = 1; n < 14; n++)
    {
        double d = (double)(2 * n) * (double)(2 * n + 1);
        term *= -x * x / d;
        sum += term;
    }

    return sum;
}

double nm_cos(double x)
{
    double term, sum;

    x = wrap(x);
    term = 1.0;
    sum = 1.0;

    for (int n = 1; n < 16; n++)
    {
        double d = (double)(2 * n - 1) * (double)(2 * n);
        term *= -x * x / d;
        sum += term;
    }

    return sum;
}

double nm_asin(double x)
{
    double y;

    if (x >= 1.0) return NM_PI / 2.0;
    if (x <= -1.0) return -NM_PI / 2.0;

    /* Newton's method on sin(y) - x = 0, starting near the answer. */
    y = x;
    if (nm_fabs(x) > 0.6)
        y = (x > 0.0 ? 1.0 : -1.0) * (NM_PI / 2.0 - 0.3);

    for (int i = 0; i < 60; i++)
    {
        double c = nm_cos(y);
        double step;

        if (nm_fabs(c) < 1.0e-13)
            break;

        step = (nm_sin(y) - x) / c;
        y -= step;

        if (nm_fabs(step) < 1.0e-14)
            break;
    }

    return y;
}

double nm_acos(double x)
{
    return NM_PI / 2.0 - nm_asin(x);
}

double nm_exp(double x)
{
    double r, term, sum;
    int k;

    if (x > 700.0) x = 700.0;
    if (x < -745.0) return 0.0;

    k = (int)(x / LN2);
    r = x - (double)k * LN2;

    term = 1.0;
    sum = 1.0;

    for (int i = 1; i < 26; i++)
    {
        term *= r / (double)i;
        sum += term;
    }

    while (k > 0) { sum *= 2.0; k--; }
    while (k < 0) { sum /= 2.0; k++; }

    return sum;
}

double nm_log(double x)
{
    double y, y2, term, sum;
    int e = 0;

    if (!(x > 0.0) || x > 1.0e300)
        return 0.0;

    while (x >= 2.0) { x /= 2.0; e++; }
    while (x < 1.0) { x *= 2.0; e--; }

    /* ln(m) = 2 * atanh((m-1)/(m+1)), the series converges fast here. */
    y = (x - 1.0) / (x + 1.0);
    y2 = y * y;
    term = y;
    sum = 0.0;

    for (int i = 1; i < 41; i += 2)
    {
        sum += term / (double)i;
        term *= y2;
    }

    return 2.0 * sum + (double)e * LN2;
}

double nm_pow(double a, double b)
{
    if (a <= 0.0)
    {
        if (a == 0.0 && b > 0.0)
            return 0.0;
        return 0.0;
    }

    return nm_exp(b * nm_log(a));
}

double nm_cbrt(double x)
{
    double a = nm_fabs(x);
    double r = nm_exp(nm_log(a) / 3.0);

    return x < 0.0 ? -r : r;
}
/* =========================================================
   formulas.c — the codex itself

   Every relationship in the booklet, its solver, and the two
   lines of working shown to the student.  Nothing here is
   invented: the set follows the supplied SPM Physics formula
   list for KSSM Form 4 and Form 5.
   ========================================================= */



static int bad(char *err, size_t n, const char *msg)
{
    if (err != NULL && n > 0)
        snprintf(err, n, "%s", msg);
    return 0;
}

static int divzero(char *err, size_t n, const char *what)
{
    if (err != NULL && n > 0)
        snprintf(err, n, "%s is zero, so this form cannot be used.", what);
    return 0;
}

/* =========================================================
   FORM 4 · CHAPTER 2 — FORCE AND MOTION I
   ========================================================= */

/* v = u + at                      0:v  1:u  2:a  3:t */
static int sol_vuat(int t, double *x, char *err, size_t n)
{
    switch (t)
    {
    case 0: x[0] = x[1] + x[2] * x[3]; return 1;
    case 1: x[1] = x[0] - x[2] * x[3]; return 1;
    case 2:
        if (x[3] == 0.0) return divzero(err, n, "the time t");
        x[2] = (x[0] - x[1]) / x[3];
        return 1;
    case 3:
        if (x[2] == 0.0) return divzero(err, n, "the acceleration a");
        x[3] = (x[0] - x[1]) / x[2];
        return 1;
    }
    return bad(err, n, "This symbol cannot be found from this equation.");
}

/* s = ut + ½at²                   0:s  1:u  2:a  3:t */
static int sol_suat(int t, double *x, char *err, size_t n)
{
    switch (t)
    {
    case 0:
        x[0] = x[1] * x[3] + 0.5 * x[2] * x[3] * x[3];
        return 1;
    case 1:
        if (x[3] == 0.0) return divzero(err, n, "the time t");
        x[1] = (x[0] - 0.5 * x[2] * x[3] * x[3]) / x[3];
        return 1;
    case 2:
        if (x[3] == 0.0) return divzero(err, n, "the time t");
        x[2] = 2.0 * (x[0] - x[1] * x[3]) / (x[3] * x[3]);
        return 1;
    case 3:
    {
        double u = x[1], a = x[2], s = x[0], disc, root;

        if (a == 0.0)
        {
            if (u == 0.0)
                return bad(err, n, "With a = 0 and u = 0 the body never moves, so t has no value.");
            x[3] = s / u;
            return 1;
        }

        disc = u * u + 2.0 * a * s;
        if (disc < 0.0)
            return bad(err, n, "No real time: u² + 2as is negative for these values.");

        root = nm_sqrt(disc);
        x[3] = (-u + root) / a;
        if (x[3] < 0.0)
            x[3] = (-u - root) / a;
        if (x[3] < 0.0)
            return bad(err, n, "Both roots are negative, so these values describe no forward motion.");
        return 1;
    }
    }
    return bad(err, n, "This symbol cannot be found from this equation.");
}

/* v² = u² + 2as                   0:v  1:u  2:a  3:s */
static int sol_v2u2as(int t, double *x, char *err, size_t n)
{
    double sq;

    switch (t)
    {
    case 0:
        sq = x[1] * x[1] + 2.0 * x[2] * x[3];
        if (sq < 0.0)
            return bad(err, n, "v² would be negative: no real final velocity for these values.");
        x[0] = nm_sqrt(sq);
        return 1;
    case 1:
        sq = x[0] * x[0] - 2.0 * x[2] * x[3];
        if (sq < 0.0)
            return bad(err, n, "u² would be negative: no real initial velocity for these values.");
        x[1] = nm_sqrt(sq);
        return 1;
    case 2:
        if (x[3] == 0.0) return divzero(err, n, "the displacement s");
        x[2] = (x[0] * x[0] - x[1] * x[1]) / (2.0 * x[3]);
        return 1;
    case 3:
        if (x[2] == 0.0) return divzero(err, n, "the acceleration a");
        x[3] = (x[0] * x[0] - x[1] * x[1]) / (2.0 * x[2]);
        return 1;
    }
    return bad(err, n, "This symbol cannot be found from this equation.");
}

/* a = (v − u)/t                   0:a  1:v  2:u  3:t */
static int sol_accel(int t, double *x, char *err, size_t n)
{
    switch (t)
    {
    case 0:
        if (x[3] == 0.0) return divzero(err, n, "the time t");
        x[0] = (x[1] - x[2]) / x[3];
        return 1;
    case 1:
        x[1] = x[2] + x[0] * x[3];
        return 1;
    case 2:
        x[2] = x[1] - x[0] * x[3];
        return 1;
    case 3:
        if (x[0] == 0.0) return divzero(err, n, "the acceleration a");
        x[3] = (x[1] - x[2]) / x[0];
        return 1;
    }
    return bad(err, n, "This symbol cannot be found from this equation.");
}

/* p = mv                          0:p  1:m  2:v */
static int sol_momentum(int t, double *x, char *err, size_t n)
{
    switch (t)
    {
    case 0: x[0] = x[1] * x[2]; return 1;
    case 1:
        if (x[2] == 0.0) return divzero(err, n, "the velocity v");
        x[1] = x[0] / x[2];
        return 1;
    case 2:
        if (x[1] == 0.0) return divzero(err, n, "the mass m");
        x[2] = x[0] / x[1];
        return 1;
    }
    return bad(err, n, "This symbol cannot be found from this equation.");
}

/* F = ma                          0:F  1:m  2:a */
static int sol_fma(int t, double *x, char *err, size_t n)
{
    switch (t)
    {
    case 0: x[0] = x[1] * x[2]; return 1;
    case 1:
        if (x[2] == 0.0) return divzero(err, n, "the acceleration a");
        x[1] = x[0] / x[2];
        return 1;
    case 2:
        if (x[1] == 0.0) return divzero(err, n, "the mass m");
        x[2] = x[0] / x[1];
        return 1;
    }
    return bad(err, n, "This symbol cannot be found from this equation.");
}

/* Impulse J = Ft                  0:J  1:F  2:t */
static int sol_impulse(int t, double *x, char *err, size_t n)
{
    switch (t)
    {
    case 0: x[0] = x[1] * x[2]; return 1;
    case 1:
        if (x[2] == 0.0) return divzero(err, n, "the contact time t");
        x[1] = x[0] / x[2];
        return 1;
    case 2:
        if (x[1] == 0.0) return divzero(err, n, "the force F");
        x[2] = x[0] / x[1];
        return 1;
    }
    return bad(err, n, "This symbol cannot be found from this equation.");
}

/* F = (mv − mu)/t        0:F  1:m  2:v  3:u  4:t */
static int sol_impforce(int t, double *x, char *err, size_t n)
{
    switch (t)
    {
    case 0:
        if (x[4] == 0.0) return divzero(err, n, "the contact time t");
        x[0] = x[1] * (x[2] - x[3]) / x[4];
        return 1;
    case 1:                       /* m  =  Ft / (v − u) */
        if (x[2] - x[3] == 0.0)
            return bad(err, n, "v = u, so the momentum did not change and m cannot be found.");
        x[1] = x[0] * x[4] / (x[2] - x[3]);
        return 1;
    case 2:                       /* v  =  u + Ft/m */
        if (x[1] == 0.0) return divzero(err, n, "the mass m");
        x[2] = x[3] + x[0] * x[4] / x[1];
        return 1;
    case 3:                       /* u  =  v − Ft/m */
        if (x[1] == 0.0) return divzero(err, n, "the mass m");
        x[3] = x[2] - x[0] * x[4] / x[1];
        return 1;
    case 4:                       /* t  =  m(v − u)/F */
        if (x[0] == 0.0) return divzero(err, n, "the force F");
        x[4] = x[1] * (x[2] - x[3]) / x[0];
        return 1;
    }
    return bad(err, n, "This symbol cannot be found from this equation.");
}

/* W = mg                          0:W  1:m  2:g */
static int sol_weight(int t, double *x, char *err, size_t n)
{
    switch (t)
    {
    case 0: x[0] = x[1] * x[2]; return 1;
    case 1:
        if (x[2] == 0.0) return divzero(err, n, "the field strength g");
        x[1] = x[0] / x[2];
        return 1;
    case 2:
        if (x[1] == 0.0) return divzero(err, n, "the mass m");
        x[2] = x[0] / x[1];
        return 1;
    }
    return bad(err, n, "This symbol cannot be found from this equation.");
}

/* =========================================================
   FORM 4 · CHAPTER 3 — GRAVITATION
   ========================================================= */

/* F = G m₁m₂/r²     0:F  1:m₁  2:m₂  3:r  4:G */
static int sol_grav(int t, double *x, char *err, size_t n)
{
    switch (t)
    {
    case 0:
        if (x[3] == 0.0) return divzero(err, n, "the separation r");
        x[0] = x[4] * x[1] * x[2] / (x[3] * x[3]);
        return 1;
    case 1:
        if (x[2] == 0.0 || x[4] == 0.0)
            return bad(err, n, "m₂ and G must both be non-zero here.");
        x[1] = x[0] * x[3] * x[3] / (x[4] * x[2]);
        return 1;
    case 2:
        if (x[1] == 0.0 || x[4] == 0.0)
            return bad(err, n, "m₁ and G must both be non-zero here.");
        x[2] = x[0] * x[3] * x[3] / (x[4] * x[1]);
        return 1;
    case 3:
        if (x[0] == 0.0 || x[4] == 0.0)
            return bad(err, n, "F and G must both be non-zero here.");
        x[3] = nm_sqrt(x[4] * x[1] * x[2] / x[0]);
        return 1;
    case 4:
        if (x[1] == 0.0 || x[2] == 0.0 || x[3] == 0.0)
            return bad(err, n, "m₁, m₂ and r must all be non-zero here.");
        x[4] = x[0] * x[3] * x[3] / (x[1] * x[2]);
        return 1;
    }
    return bad(err, n, "This symbol cannot be found from this equation.");
}

/* g = GM/r²      0:g  1:G  2:M  3:r */
static int sol_gfield(int t, double *x, char *err, size_t n)
{
    switch (t)
    {
    case 0:
        if (x[3] == 0.0) return divzero(err, n, "the distance r");
        x[0] = x[1] * x[2] / (x[3] * x[3]);
        return 1;
    case 1:
        if (x[2] == 0.0 || x[3] == 0.0)
            return bad(err, n, "M and r must both be non-zero here.");
        x[1] = x[0] * x[3] * x[3] / x[2];
        return 1;
    case 2:
        if (x[1] == 0.0 || x[3] == 0.0)
            return bad(err, n, "G and r must both be non-zero here.");
        x[2] = x[0] * x[3] * x[3] / x[1];
        return 1;
    case 3:
        if (x[0] == 0.0) return divzero(err, n, "the field strength g");
        x[3] = nm_sqrt(x[1] * x[2] / x[0]);
        return 1;
    }
    return bad(err, n, "This symbol cannot be found from this equation.");
}

/* T²/r³ = constant k     0:T  1:r  2:k */
static int sol_kepler(int t, double *x, char *err, size_t n)
{
    switch (t)
    {
    case 0:
        if (x[2] < 0.0)
            return bad(err, n, "The constant k cannot be negative here.");
        x[0] = nm_sqrt(x[2] * x[1] * x[1] * x[1]);
        return 1;
    case 1:
        if (x[2] <= 0.0)
            return bad(err, n, "The constant k must be positive to find r.");
        x[1] = nm_cbrt(x[0] * x[0] / x[2]);
        return 1;
    case 2:
        if (x[1] == 0.0) return divzero(err, n, "the orbital radius r");
        x[2] = x[0] * x[0] / (x[1] * x[1] * x[1]);
        return 1;
    }
    return bad(err, n, "This symbol cannot be found from this equation.");
}

/* v = √(GM/r)     0:v  1:G  2:M  3:r */
static int sol_orbit(int t, double *x, char *err, size_t n)
{
    switch (t)
    {
    case 0:
        if (x[3] == 0.0) return divzero(err, n, "the orbital radius r");
        x[0] = nm_sqrt(x[1] * x[2] / x[3]);
        return 1;
    case 1:
        if (x[2] == 0.0 || x[3] == 0.0)
            return bad(err, n, "M and r must both be non-zero here.");
        x[1] = x[0] * x[0] * x[3] / x[2];
        return 1;
    case 2:
        if (x[1] == 0.0) return divzero(err, n, "the gravitational constant G");
        x[2] = x[0] * x[0] * x[3] / x[1];
        return 1;
    case 3:
        if (x[0] == 0.0) return divzero(err, n, "the orbital speed v");
        x[3] = x[1] * x[2] / (x[0] * x[0]);
        return 1;
    }
    return bad(err, n, "This symbol cannot be found from this equation.");
}

/* =========================================================
   FORM 4 · CHAPTER 4 — HEAT
   ========================================================= */

/* Q = mcθ        0:Q  1:m  2:c  3:θ */
static int sol_heatmc(int t, double *x, char *err, size_t n)
{
    switch (t)
    {
    case 0: x[0] = x[1] * x[2] * x[3]; return 1;
    case 1:
        if (x[2] == 0.0 || x[3] == 0.0)
            return bad(err, n, "c and θ must both be non-zero to find m.");
        x[1] = x[0] / (x[2] * x[3]);
        return 1;
    case 2:
        if (x[1] == 0.0 || x[3] == 0.0)
            return bad(err, n, "m and θ must both be non-zero to find c.");
        x[2] = x[0] / (x[1] * x[3]);
        return 1;
    case 3:
        if (x[1] == 0.0 || x[2] == 0.0)
            return bad(err, n, "m and c must both be non-zero to find θ.");
        x[3] = x[0] / (x[1] * x[2]);
        return 1;
    }
    return bad(err, n, "This symbol cannot be found from this equation.");
}

/* Q = mL         0:Q  1:m  2:L */
static int sol_latent(int t, double *x, char *err, size_t n)
{
    switch (t)
    {
    case 0: x[0] = x[1] * x[2]; return 1;
    case 1:
        if (x[2] == 0.0) return divzero(err, n, "the specific latent heat L");
        x[1] = x[0] / x[2];
        return 1;
    case 2:
        if (x[1] == 0.0) return divzero(err, n, "the mass m");
        x[2] = x[0] / x[1];
        return 1;
    }
    return bad(err, n, "This symbol cannot be found from this equation.");
}

/* p₁V₁/T₁ = p₂V₂/T₂     0:p₁ 1:V₁ 2:T₁ 3:p₂ 4:V₂ 5:T₂ */
static int sol_gasgen(int t, double *x, char *err, size_t n)
{
    switch (t)
    {
    case 0:
        if (x[1] == 0.0) return divzero(err, n, "the volume V₁");
        if (x[5] == 0.0) return divzero(err, n, "the temperature T₂");
        if (x[4] == 0.0) return divzero(err, n, "the volume V₂");
        x[0] = x[3] * x[4] * x[2] / (x[5] * x[1]);
        return 1;
    case 1:
        if (x[0] == 0.0) return divzero(err, n, "the pressure p₁");
        if (x[5] == 0.0) return divzero(err, n, "the temperature T₂");
        x[1] = x[3] * x[4] * x[2] / (x[5] * x[0]);
        return 1;
    case 2:
        if (x[3] == 0.0) return divzero(err, n, "the pressure p₂");
        if (x[4] == 0.0) return divzero(err, n, "the volume V₂");
        x[2] = x[0] * x[1] * x[5] / (x[3] * x[4]);
        return 1;
    case 3:
        if (x[2] == 0.0) return divzero(err, n, "the temperature T₁");
        if (x[4] == 0.0) return divzero(err, n, "the volume V₂");
        x[3] = x[0] * x[1] * x[5] / (x[2] * x[4]);
        return 1;
    case 4:
        if (x[2] == 0.0) return divzero(err, n, "the temperature T₁");
        if (x[3] == 0.0) return divzero(err, n, "the pressure p₂");
        x[4] = x[0] * x[1] * x[5] / (x[2] * x[3]);
        return 1;
    case 5:
        if (x[0] == 0.0) return divzero(err, n, "the pressure p₁");
        if (x[1] == 0.0) return divzero(err, n, "the volume V₁");
        x[5] = x[3] * x[4] * x[2] / (x[0] * x[1]);
        return 1;
    }

    return bad(err, n, "This symbol cannot be found from this equation.");
}

/* p₁V₁ = p₂V₂      0:p₁ 1:V₁ 2:p₂ 3:V₂ */
static int sol_boyle(int t, double *x, char *err, size_t n)
{
    switch (t)
    {
    case 0:
        if (x[1] == 0.0) return divzero(err, n, "the volume V₁");
        x[0] = x[2] * x[3] / x[1];
        return 1;
    case 1:
        if (x[0] == 0.0) return divzero(err, n, "the pressure p₁");
        x[1] = x[2] * x[3] / x[0];
        return 1;
    case 2:
        if (x[3] == 0.0) return divzero(err, n, "the volume V₂");
        x[2] = x[0] * x[1] / x[3];
        return 1;
    case 3:
        if (x[2] == 0.0) return divzero(err, n, "the pressure p₂");
        x[3] = x[0] * x[1] / x[2];
        return 1;
    }
    return bad(err, n, "This symbol cannot be found from this equation.");
}

/* V₁/T₁ = V₂/T₂      0:V₁ 1:T₁ 2:V₂ 3:T₂ */
static int sol_charles(int t, double *x, char *err, size_t n)
{
    switch (t)
    {
    case 0:
        if (x[3] == 0.0) return divzero(err, n, "the temperature T₂");
        x[0] = x[2] * x[1] / x[3];
        return 1;
    case 1:
        if (x[2] == 0.0) return divzero(err, n, "the volume V₂");
        x[1] = x[0] * x[3] / x[2];
        return 1;
    case 2:
        if (x[1] == 0.0) return divzero(err, n, "the temperature T₁");
        x[2] = x[0] * x[3] / x[1];
        return 1;
    case 3:
        if (x[0] == 0.0) return divzero(err, n, "the volume V₁");
        x[3] = x[2] * x[1] / x[0];
        return 1;
    }
    return bad(err, n, "This symbol cannot be found from this equation.");
}

/* p₁/T₁ = p₂/T₂      0:p₁ 1:T₁ 2:p₂ 3:T₂ */
static int sol_plaw(int t, double *x, char *err, size_t n)
{
    switch (t)
    {
    case 0:
        if (x[3] == 0.0) return divzero(err, n, "the temperature T₂");
        x[0] = x[2] * x[1] / x[3];
        return 1;
    case 1:
        if (x[2] == 0.0) return divzero(err, n, "the pressure p₂");
        x[1] = x[0] * x[3] / x[2];
        return 1;
    case 2:
        if (x[1] == 0.0) return divzero(err, n, "the temperature T₁");
        x[2] = x[0] * x[3] / x[1];
        return 1;
    case 3:
        if (x[0] == 0.0) return divzero(err, n, "the pressure p₁");
        x[3] = x[2] * x[1] / x[0];
        return 1;
    }
    return bad(err, n, "This symbol cannot be found from this equation.");
}

/* =========================================================
   FORM 4 · CHAPTER 5 — WAVES
   ========================================================= */

/* v = fλ         0:v  1:f  2:λ */
static int sol_wave(int t, double *x, char *err, size_t n)
{
    switch (t)
    {
    case 0: x[0] = x[1] * x[2]; return 1;
    case 1:
        if (x[2] == 0.0) return divzero(err, n, "the wavelength λ");
        x[1] = x[0] / x[2];
        return 1;
    case 2:
        if (x[1] == 0.0) return divzero(err, n, "the frequency f");
        x[2] = x[0] / x[1];
        return 1;
    }
    return bad(err, n, "This symbol cannot be found from this equation.");
}

/* T = 1/f        0:T  1:f */
static int sol_period(int t, double *x, char *err, size_t n)
{
    if (t == 0)
    {
        if (x[1] == 0.0) return divzero(err, n, "the frequency f");
        x[0] = 1.0 / x[1];
        return 1;
    }
    if (t == 1)
    {
        if (x[0] == 0.0) return divzero(err, n, "the period T");
        x[1] = 1.0 / x[0];
        return 1;
    }
    return bad(err, n, "This symbol cannot be found from this equation.");
}

/* λ = ax/D       0:λ  1:a  2:x  3:D */
static int sol_interf(int t, double *x, char *err, size_t n)
{
    switch (t)
    {
    case 0:
        if (x[3] == 0.0) return divzero(err, n, "the distance D");
        x[0] = x[1] * x[2] / x[3];
        return 1;
    case 1:
        if (x[2] == 0.0) return divzero(err, n, "the fringe separation x");
        x[1] = x[0] * x[3] / x[2];
        return 1;
    case 2:
        if (x[1] == 0.0) return divzero(err, n, "the source separation a");
        x[2] = x[0] * x[3] / x[1];
        return 1;
    case 3:
        if (x[0] == 0.0) return divzero(err, n, "the wavelength λ");
        x[3] = x[1] * x[2] / x[0];
        return 1;
    }
    return bad(err, n, "This symbol cannot be found from this equation.");
}

/* =========================================================
   FORM 4 · CHAPTER 6 — LIGHT AND OPTICS
   ========================================================= */

/* n = sin i / sin r      0:n  1:i  2:r  (degrees) */
static int sol_snell(int t, double *x, char *err, size_t n)
{
    double si, sr;

    switch (t)
    {
    case 0:
    {
        double rad = nm_deg2rad(x[2]);
        sr = nm_sin(rad);
        if (nm_fabs(sr) < 1.0e-12)
            return bad(err, n, "sin r = 0, so the refractive index cannot be found.");
        si = nm_sin(nm_deg2rad(x[1]));
        x[0] = si / sr;
        return 1;
    }
    case 1:
    {
        double s;
        sr = nm_sin(nm_deg2rad(x[2]));
        s = x[0] * sr;
        if (s > 1.0 || s < -1.0)
            return bad(err, n, "n sin r is greater than 1: no real angle of incidence.");
        x[1] = nm_rad2deg(nm_asin(s));
        return 1;
    }
    case 2:
    {
        double s;
        si = nm_sin(nm_deg2rad(x[1]));
        if (x[0] == 0.0) return divzero(err, n, "the refractive index n");
        s = si / x[0];
        if (s > 1.0 || s < -1.0)
            return bad(err, n, "sin i / n is greater than 1: no real angle of refraction.");
        x[2] = nm_rad2deg(nm_asin(s));
        return 1;
    }
    }
    return bad(err, n, "This symbol cannot be found from this equation.");
}

/* n = real depth / apparent depth      0:n  1:real  2:apparent */
static int sol_depth(int t, double *x, char *err, size_t n)
{
    switch (t)
    {
    case 0:
        if (x[2] == 0.0) return divzero(err, n, "the apparent depth");
        x[0] = x[1] / x[2];
        return 1;
    case 1: x[1] = x[0] * x[2]; return 1;
    case 2:
        if (x[0] == 0.0) return divzero(err, n, "the refractive index n");
        x[2] = x[1] / x[0];
        return 1;
    }
    return bad(err, n, "This symbol cannot be found from this equation.");
}

/* n = 1/sin c      0:n  1:c (degrees) */
static int sol_crit(int t, double *x, char *err, size_t n)
{
    if (t == 0)
    {
        double sc = nm_sin(nm_deg2rad(x[1]));
        if (nm_fabs(sc) < 1.0e-12)
            return bad(err, n, "The critical angle cannot be 0° or 180°.");
        x[0] = 1.0 / sc;
        return 1;
    }
    if (t == 1)
    {
        if (x[0] == 0.0) return divzero(err, n, "the refractive index n");
        if (x[0] < 1.0)
            return bad(err, n, "n is below 1, so no total internal reflection can occur.");
        x[1] = nm_rad2deg(nm_asin(1.0 / x[0]));
        return 1;
    }
    return bad(err, n, "This symbol cannot be found from this equation.");
}

/* 1/f = 1/u + 1/v     0:f  1:u  2:v */
static int sol_lens(int t, double *x, char *err, size_t n)
{
    switch (t)
    {
    case 0:
        if (x[1] + x[2] == 0.0)
            return bad(err, n, "u + v is zero, so f cannot be found.");
        x[0] = x[1] * x[2] / (x[1] + x[2]);
        return 1;
    case 1:
        if (x[2] - x[0] == 0.0)
            return bad(err, n, "v = f, so the object distance cannot be found.");
        x[1] = x[0] * x[2] / (x[2] - x[0]);
        return 1;
    case 2:
        if (x[1] - x[0] == 0.0)
            return bad(err, n, "u = f, so the image distance cannot be found.");
        x[2] = x[0] * x[1] / (x[1] - x[0]);
        return 1;
    }
    return bad(err, n, "This symbol cannot be found from this equation.");
}

/* m = v/u      0:m  1:v  2:u */
static int sol_mag_vu(int t, double *x, char *err, size_t n)
{
    switch (t)
    {
    case 0:
        if (x[2] == 0.0) return divzero(err, n, "the object distance u");
        x[0] = x[1] / x[2];
        return 1;
    case 1:
        x[1] = x[0] * x[2];
        return 1;
    case 2:
        if (x[0] == 0.0) return divzero(err, n, "the magnification m");
        x[2] = x[1] / x[0];
        return 1;
    }
    return bad(err, n, "This symbol cannot be found from this equation.");
}

/* m = hᵢ/hₒ      0:m  1:hᵢ  2:hₒ */
static int sol_mag_h(int t, double *x, char *err, size_t n)
{
    switch (t)
    {
    case 0:
        if (x[2] == 0.0) return divzero(err, n, "the object height hₒ");
        x[0] = x[1] / x[2];
        return 1;
    case 1:
        x[1] = x[0] * x[2];
        return 1;
    case 2:
        if (x[0] == 0.0) return divzero(err, n, "the magnification m");
        x[2] = x[1] / x[0];
        return 1;
    }
    return bad(err, n, "This symbol cannot be found from this equation.");
}

/* =========================================================
   FORM 5 · CHAPTER 1 — FORCE AND MOTION II
   ========================================================= */

/* Fx = F cos θ     0:Fx  1:F  2:θ (degrees) */
static int sol_fx(int t, double *x, char *err, size_t n)
{
    double c;

    switch (t)
    {
    case 0:
        x[0] = x[1] * nm_cos(nm_deg2rad(x[2]));
        return 1;
    case 1:
        c = nm_cos(nm_deg2rad(x[2]));
        if (nm_fabs(c) < 1.0e-12)
            return bad(err, n, "cos θ = 0, so F cannot be found from this component.");
        x[1] = x[0] / c;
        return 1;
    case 2:
        if (x[1] == 0.0) return divzero(err, n, "the force F");
        if (nm_fabs(x[0] / x[1]) > 1.0)
            return bad(err, n, "The component is larger than F, which is impossible.");
        x[2] = nm_rad2deg(nm_acos(x[0] / x[1]));
        return 1;
    }
    return bad(err, n, "This symbol cannot be found from this equation.");
}

/* Fy = F sin θ     0:Fy  1:F  2:θ (degrees) */
static int sol_fy(int t, double *x, char *err, size_t n)
{
    double s;

    switch (t)
    {
    case 0:
        x[0] = x[1] * nm_sin(nm_deg2rad(x[2]));
        return 1;
    case 1:
        s = nm_sin(nm_deg2rad(x[2]));
        if (nm_fabs(s) < 1.0e-12)
            return bad(err, n, "sin θ = 0, so F cannot be found from this component.");
        x[1] = x[0] / s;
        return 1;
    case 2:
        if (x[1] == 0.0) return divzero(err, n, "the force F");
        if (nm_fabs(x[0] / x[1]) > 1.0)
            return bad(err, n, "The component is larger than F, which is impossible.");
        x[2] = nm_rad2deg(nm_asin(x[0] / x[1]));
        return 1;
    }
    return bad(err, n, "This symbol cannot be found from this equation.");
}

/* F = kx          0:F  1:k  2:x */
static int sol_hooke(int t, double *x, char *err, size_t n)
{
    switch (t)
    {
    case 0: x[0] = x[1] * x[2]; return 1;
    case 1:
        if (x[2] == 0.0) return divzero(err, n, "the extension x");
        x[1] = x[0] / x[2];
        return 1;
    case 2:
        if (x[1] == 0.0) return divzero(err, n, "the spring constant k");
        x[2] = x[0] / x[1];
        return 1;
    }
    return bad(err, n, "This symbol cannot be found from this equation.");
}

/* E = ½Fx      0:E  1:F  2:x */
static int sol_elastic_fx(int t, double *x, char *err, size_t n)
{
    switch (t)
    {
    case 0:
        x[0] = 0.5 * x[1] * x[2];
        return 1;
    case 1:
        if (x[2] == 0.0) return divzero(err, n, "the extension x");
        x[1] = 2.0 * x[0] / x[2];
        return 1;
    case 2:
        if (x[1] == 0.0) return divzero(err, n, "the force F");
        x[2] = 2.0 * x[0] / x[1];
        return 1;
    }
    return bad(err, n, "This symbol cannot be found from this equation.");
}

/* E = ½kx²      0:E  1:k  2:x */
static int sol_elastic_kx(int t, double *x, char *err, size_t n)
{
    switch (t)
    {
    case 0:
        x[0] = 0.5 * x[1] * x[2] * x[2];
        return 1;
    case 1:
        if (x[2] == 0.0) return divzero(err, n, "the extension x");
        x[1] = 2.0 * x[0] / (x[2] * x[2]);
        return 1;
    case 2:
        if (x[1] <= 0.0)
            return bad(err, n, "The spring constant k must be positive.");
        x[2] = nm_sqrt(2.0 * x[0] / x[1]);
        return 1;
    }
    return bad(err, n, "This symbol cannot be found from this equation.");
}

/* =========================================================
   FORM 5 · CHAPTER 2 — PRESSURE
   ========================================================= */

/* P = F/A         0:P  1:F  2:A */
static int sol_press(int t, double *x, char *err, size_t n)
{
    switch (t)
    {
    case 0:
        if (x[2] == 0.0) return divzero(err, n, "the area A");
        x[0] = x[1] / x[2];
        return 1;
    case 1: x[1] = x[0] * x[2]; return 1;
    case 2:
        if (x[0] == 0.0) return divzero(err, n, "the pressure P");
        x[2] = x[1] / x[0];
        return 1;
    }
    return bad(err, n, "This symbol cannot be found from this equation.");
}

/* P = hρg         0:P  1:h  2:ρ  3:g */
static int sol_liqpress(int t, double *x, char *err, size_t n)
{
    switch (t)
    {
    case 0: x[0] = x[1] * x[2] * x[3]; return 1;
    case 1:
        if (x[2] == 0.0 || x[3] == 0.0)
            return bad(err, n, "ρ and g must both be non-zero to find the depth.");
        x[1] = x[0] / (x[2] * x[3]);
        return 1;
    case 2:
        if (x[1] == 0.0 || x[3] == 0.0)
            return bad(err, n, "h and g must both be non-zero to find the density.");
        x[2] = x[0] / (x[1] * x[3]);
        return 1;
    case 3:
        if (x[1] == 0.0 || x[2] == 0.0)
            return bad(err, n, "h and ρ must both be non-zero to find g.");
        x[3] = x[0] / (x[1] * x[2]);
        return 1;
    }
    return bad(err, n, "This symbol cannot be found from this equation.");
}

/* F₁/A₁ = F₂/A₂      0:F₁ 1:A₁ 2:F₂ 3:A₂ */
static int sol_pascal(int t, double *x, char *err, size_t n)
{
    switch (t)
    {
    case 0:
        if (x[1] == 0.0) return divzero(err, n, "the area A₁");
        if (x[3] == 0.0) return divzero(err, n, "the area A₂");
        x[0] = x[2] * x[1] / x[3];
        return 1;
    case 1:
        if (x[3] == 0.0) return divzero(err, n, "the area A₂");
        if (x[2] == 0.0) return divzero(err, n, "the force F₂");
        x[1] = x[0] * x[3] / x[2];
        return 1;
    case 2:
        if (x[1] == 0.0) return divzero(err, n, "the area A₁");
        x[2] = x[0] * x[3] / x[1];
        return 1;
    case 3:
        if (x[0] == 0.0) return divzero(err, n, "the force F₁");
        x[3] = x[2] * x[1] / x[0];
        return 1;
    }
    return bad(err, n, "This symbol cannot be found from this equation.");
}

/* Fb = ρVg        0:Fb  1:ρ  2:V  3:g */
static int sol_buoy(int t, double *x, char *err, size_t n)
{
    switch (t)
    {
    case 0: x[0] = x[1] * x[2] * x[3]; return 1;
    case 1:
        if (x[2] == 0.0 || x[3] == 0.0)
            return bad(err, n, "V and g must both be non-zero to find the density.");
        x[1] = x[0] / (x[2] * x[3]);
        return 1;
    case 2:
        if (x[1] == 0.0 || x[3] == 0.0)
            return bad(err, n, "ρ and g must both be non-zero to find the volume.");
        x[2] = x[0] / (x[1] * x[3]);
        return 1;
    case 3:
        if (x[1] == 0.0 || x[2] == 0.0)
            return bad(err, n, "ρ and V must both be non-zero to find g.");
        x[3] = x[0] / (x[1] * x[2]);
        return 1;
    }
    return bad(err, n, "This symbol cannot be found from this equation.");
}

/* =========================================================
   FORM 5 · CHAPTER 3 — ELECTRICITY
   ========================================================= */

/* Q = It          0:Q  1:I  2:t */
static int sol_charge(int t, double *x, char *err, size_t n)
{
    switch (t)
    {
    case 0: x[0] = x[1] * x[2]; return 1;
    case 1:
        if (x[2] == 0.0) return divzero(err, n, "the time t");
        x[1] = x[0] / x[2];
        return 1;
    case 2:
        if (x[1] == 0.0) return divzero(err, n, "the current I");
        x[2] = x[0] / x[1];
        return 1;
    }
    return bad(err, n, "This symbol cannot be found from this equation.");
}

/* V = W/Q         0:V  1:W  2:Q */
static int sol_pd(int t, double *x, char *err, size_t n)
{
    switch (t)
    {
    case 0:
        if (x[2] == 0.0) return divzero(err, n, "the charge Q");
        x[0] = x[1] / x[2];
        return 1;
    case 1: x[1] = x[0] * x[2]; return 1;
    case 2:
        if (x[0] == 0.0) return divzero(err, n, "the potential difference V");
        x[2] = x[1] / x[0];
        return 1;
    }
    return bad(err, n, "This symbol cannot be found from this equation.");
}

/* V = IR          0:V  1:I  2:R */
static int sol_ohm(int t, double *x, char *err, size_t n)
{
    switch (t)
    {
    case 0: x[0] = x[1] * x[2]; return 1;
    case 1:
        if (x[2] == 0.0) return divzero(err, n, "the resistance R");
        x[1] = x[0] / x[2];
        return 1;
    case 2:
        if (x[1] == 0.0) return divzero(err, n, "the current I");
        x[2] = x[0] / x[1];
        return 1;
    }
    return bad(err, n, "This symbol cannot be found from this equation.");
}

/* R = R₁ + R₂     0:R  1:R₁  2:R₂ */
static int sol_series(int t, double *x, char *err, size_t n)
{
    switch (t)
    {
    case 0: x[0] = x[1] + x[2]; return 1;
    case 1: x[1] = x[0] - x[2]; return 1;
    case 2: x[2] = x[0] - x[1]; return 1;
    }
    return bad(err, n, "This symbol cannot be found from this equation.");
}

/* 1/R = 1/R₁ + 1/R₂      0:R  1:R₁  2:R₂ */
static int sol_parallel(int t, double *x, char *err, size_t n)
{
    switch (t)
    {
    case 0:
        if (x[1] + x[2] == 0.0)
            return bad(err, n, "R₁ + R₂ is zero, so the combined resistance cannot be found.");
        x[0] = x[1] * x[2] / (x[1] + x[2]);
        return 1;
    case 1:
        if (x[2] - x[0] == 0.0)
            return bad(err, n, "R equals R₂, so R₁ cannot be found from these values.");
        x[1] = x[2] * x[0] / (x[2] - x[0]);
        return 1;
    case 2:
        if (x[1] - x[0] == 0.0)
            return bad(err, n, "R equals R₁, so R₂ cannot be found from these values.");
        x[2] = x[1] * x[0] / (x[1] - x[0]);
        return 1;
    }
    return bad(err, n, "This symbol cannot be found from this equation.");
}

/* ε = IR + Ir     0:ε  1:I  2:R  3:r */
static int sol_emf(int t, double *x, char *err, size_t n)
{
    switch (t)
    {
    case 0: x[0] = x[1] * (x[2] + x[3]); return 1;
    case 1:
        if (x[2] + x[3] == 0.0)
            return bad(err, n, "R + r is zero, so the current cannot be found.");
        x[1] = x[0] / (x[2] + x[3]);
        return 1;
    case 2:
        if (x[1] == 0.0) return divzero(err, n, "the current I");
        x[2] = x[0] / x[1] - x[3];
        return 1;
    case 3:
        if (x[1] == 0.0) return divzero(err, n, "the current I");
        x[3] = x[0] / x[1] - x[2];
        return 1;
    }
    return bad(err, n, "This symbol cannot be found from this equation.");
}

/* E = VIt         0:E  1:V  2:I  3:t */
static int sol_energy(int t, double *x, char *err, size_t n)
{
    switch (t)
    {
    case 0: x[0] = x[1] * x[2] * x[3]; return 1;
    case 1:
        if (x[2] == 0.0 || x[3] == 0.0)
            return bad(err, n, "I and t must both be non-zero to find V.");
        x[1] = x[0] / (x[2] * x[3]);
        return 1;
    case 2:
        if (x[1] == 0.0 || x[3] == 0.0)
            return bad(err, n, "V and t must both be non-zero to find I.");
        x[2] = x[0] / (x[1] * x[3]);
        return 1;
    case 3:
        if (x[1] == 0.0 || x[2] == 0.0)
            return bad(err, n, "V and I must both be non-zero to find t.");
        x[3] = x[0] / (x[1] * x[2]);
        return 1;
    }
    return bad(err, n, "This symbol cannot be found from this equation.");
}

/* P = VI      0:P  1:V  2:I */
static int sol_power_vi(int t, double *x, char *err, size_t n)
{
    switch (t)
    {
    case 0: x[0] = x[1] * x[2]; return 1;
    case 1:
        if (x[2] == 0.0) return divzero(err, n, "the current I");
        x[1] = x[0] / x[2];
        return 1;
    case 2:
        if (x[1] == 0.0) return divzero(err, n, "the voltage V");
        x[2] = x[0] / x[1];
        return 1;
    }
    return bad(err, n, "This symbol cannot be found from this equation.");
}

/* P = I²R      0:P  1:I  2:R */
static int sol_power_ir(int t, double *x, char *err, size_t n)
{
    switch (t)
    {
    case 0: x[0] = x[1] * x[1] * x[2]; return 1;
    case 1:
        if (x[2] <= 0.0)
            return bad(err, n, "The resistance R must be positive to find the current.");
        x[1] = nm_sqrt(x[0] / x[2]);
        return 1;
    case 2:
        if (x[1] == 0.0) return divzero(err, n, "the current I");
        x[2] = x[0] / (x[1] * x[1]);
        return 1;
    }
    return bad(err, n, "This symbol cannot be found from this equation.");
}

/* P = V²/R      0:P  1:V  2:R */
static int sol_power_vr(int t, double *x, char *err, size_t n)
{
    switch (t)
    {
    case 0:
        if (x[2] == 0.0) return divzero(err, n, "the resistance R");
        x[0] = x[1] * x[1] / x[2];
        return 1;
    case 1:
        if (x[2] <= 0.0)
            return bad(err, n, "The resistance R must be positive to find the voltage.");
        x[1] = nm_sqrt(x[0] * x[2]);
        return 1;
    case 2:
        if (x[0] == 0.0) return divzero(err, n, "the power P");
        x[2] = x[1] * x[1] / x[0];
        return 1;
    }
    return bad(err, n, "This symbol cannot be found from this equation.");
}

/* =========================================================
   FORM 5 · CHAPTER 4 — ELECTROMAGNETISM
   ========================================================= */

/* Vp/Vs = Np/Ns     0:Vp  1:Vs  2:Np  3:Ns */
static int sol_turns(int t, double *x, char *err, size_t n)
{
    switch (t)
    {
    case 0:
        if (x[3] == 0.0) return divzero(err, n, "the secondary turns N₂");
        x[0] = x[1] * x[2] / x[3];
        return 1;
    case 1:
        if (x[2] == 0.0) return divzero(err, n, "the primary turns N₁");
        x[1] = x[0] * x[3] / x[2];
        return 1;
    case 2:
        if (x[1] == 0.0) return divzero(err, n, "the secondary voltage V₂");
        x[2] = x[0] * x[3] / x[1];
        return 1;
    case 3:
        if (x[0] == 0.0) return divzero(err, n, "the primary voltage V₁");
        x[3] = x[1] * x[2] / x[0];
        return 1;
    }
    return bad(err, n, "This symbol cannot be found from this equation.");
}

/* VpIp = VsIs     0:Vp  1:Ip  2:Vs  3:Is */
static int sol_ideal(int t, double *x, char *err, size_t n)
{
    switch (t)
    {
    case 0:
        if (x[1] == 0.0) return divzero(err, n, "the primary current I₁");
        x[0] = x[2] * x[3] / x[1];
        return 1;
    case 1:
        if (x[0] == 0.0) return divzero(err, n, "the primary voltage V₁");
        x[1] = x[2] * x[3] / x[0];
        return 1;
    case 2:
        if (x[3] == 0.0) return divzero(err, n, "the secondary current I₂");
        x[2] = x[0] * x[1] / x[3];
        return 1;
    case 3:
        if (x[2] == 0.0) return divzero(err, n, "the secondary voltage V₂");
        x[3] = x[0] * x[1] / x[2];
        return 1;
    }
    return bad(err, n, "This symbol cannot be found from this equation.");
}

/* η = (VsIs)/(VpIp) × 100%     0:η  1:Vs  2:Is  3:Vp  4:Ip */
static int sol_eff(int t, double *x, char *err, size_t n)
{
    switch (t)
    {
    case 0:
        if (x[3] == 0.0 || x[4] == 0.0)
            return bad(err, n, "V₁ and I₁ must both be non-zero to find the efficiency.");
        x[0] = (x[1] * x[2]) / (x[3] * x[4]) * 100.0;
        return 1;
    case 1:
        if (x[2] == 0.0 || x[3] == 0.0 || x[4] == 0.0)
            return bad(err, n, "I₂, V₁ and I₁ must all be non-zero here.");
        x[1] = (x[0] / 100.0) * x[3] * x[4] / x[2];
        return 1;
    case 2:
        if (x[1] == 0.0 || x[3] == 0.0 || x[4] == 0.0)
            return bad(err, n, "V₂, V₁ and I₁ must all be non-zero here.");
        x[2] = (x[0] / 100.0) * x[3] * x[4] / x[1];
        return 1;
    case 3:
        if (x[4] == 0.0 || x[1] == 0.0 || x[2] == 0.0)
            return bad(err, n, "I₁, V₂ and I₂ must all be non-zero here.");
        x[3] = x[1] * x[2] / ((x[0] / 100.0) * x[4]);
        return 1;
    case 4:
        if (x[3] == 0.0 || x[1] == 0.0 || x[2] == 0.0)
            return bad(err, n, "V₁, V₂ and I₂ must all be non-zero here.");
        x[4] = x[1] * x[2] / ((x[0] / 100.0) * x[3]);
        return 1;
    }
    return bad(err, n, "This symbol cannot be found from this equation.");
}

/* =========================================================
   FORM 5 · CHAPTER 6 — NUCLEAR PHYSICS
   ========================================================= */

/* E = mc²         0:E  1:m  2:c */
static int sol_emc2(int t, double *x, char *err, size_t n)
{
    switch (t)
    {
    case 0: x[0] = x[1] * x[2] * x[2]; return 1;
    case 1:
        if (x[2] == 0.0) return divzero(err, n, "the speed of light c");
        x[1] = x[0] / (x[2] * x[2]);
        return 1;
    case 2:
        if (x[1] == 0.0) return divzero(err, n, "the mass m");
        if (x[0] / x[1] < 0.0)
            return bad(err, n, "Negative energy is not meaningful here.");
        x[2] = nm_sqrt(x[0] / x[1]);
        return 1;
    }
    return bad(err, n, "This symbol cannot be found from this equation.");
}

/* N = N₀(½)ⁿ       0:N  1:N₀  2:n */
static int sol_decay(int t, double *x, char *err, size_t n)
{
    switch (t)
    {
    case 0: x[0] = x[1] * nm_pow(0.5, x[2]); return 1;
    case 1:
    {
        double half = nm_pow(0.5, x[2]);
        if (half == 0.0) return divzero(err, n, "half-life power (n is too large)");
        x[1] = x[0] / half;
        return 1;
    }
    case 2:
        if (x[0] <= 0.0 || x[1] <= 0.0)
            return bad(err, n, "Both activities must be positive.");
        x[2] = nm_log(x[0] / x[1]) / nm_log(0.5);
        return 1;
    }
    return bad(err, n, "This symbol cannot be found from this equation.");
}

/* =========================================================
   FORM 5 · CHAPTER 7 — QUANTUM PHYSICS
   ========================================================= */

/* E = hf          0:E  1:h  2:f */
static int sol_photon(int t, double *x, char *err, size_t n)
{
    switch (t)
    {
    case 0: x[0] = x[1] * x[2]; return 1;
    case 1:
        if (x[2] == 0.0) return divzero(err, n, "the frequency f");
        x[1] = x[0] / x[2];
        return 1;
    case 2:
        if (x[1] == 0.0) return divzero(err, n, "Planck's constant h");
        x[2] = x[0] / x[1];
        return 1;
    }
    return bad(err, n, "This symbol cannot be found from this equation.");
}

/* E = hc/λ        0:E  1:h  2:c  3:λ */
static int sol_photonlam(int t, double *x, char *err, size_t n)
{
    switch (t)
    {
    case 0:
        if (x[3] == 0.0) return divzero(err, n, "the wavelength λ");
        x[0] = x[1] * x[2] / x[3];
        return 1;
    case 1:
        if (x[2] == 0.0 || x[3] == 0.0)
            return bad(err, n, "c and λ must both be non-zero here.");
        x[1] = x[0] * x[3] / x[2];
        return 1;
    case 2:
        if (x[1] == 0.0 || x[3] == 0.0)
            return bad(err, n, "h and λ must both be non-zero here.");
        x[2] = x[0] * x[3] / x[1];
        return 1;
    case 3:
        if (x[0] == 0.0) return divzero(err, n, "the photon energy E");
        x[3] = x[1] * x[2] / x[0];
        return 1;
    }
    return bad(err, n, "This symbol cannot be found from this equation.");
}

/* W = hf₀         0:W  1:h  2:f₀ */
static int sol_workfn(int t, double *x, char *err, size_t n)
{
    switch (t)
    {
    case 0: x[0] = x[1] * x[2]; return 1;
    case 1:
        if (x[2] == 0.0) return divzero(err, n, "the threshold frequency f₀");
        x[1] = x[0] / x[2];
        return 1;
    case 2:
        if (x[1] == 0.0) return divzero(err, n, "Planck's constant h");
        x[2] = x[0] / x[1];
        return 1;
    }
    return bad(err, n, "This symbol cannot be found from this equation.");
}

/* hf = W + ½mv²max     0:f  1:W  2:m  3:v(max)  4:h */
static int sol_photo(int t, double *x, char *err, size_t n)
{
    double kinetic;

    if (x[4] == 0.0)
        return bad(err, n, "Planck's constant h must be non-zero.");

    switch (t)
    {
    case 0:
        x[0] = (x[1] + 0.5 * x[2] * x[3] * x[3]) / x[4];
        return 1;
    case 1:
        x[1] = x[4] * x[0] - 0.5 * x[2] * x[3] * x[3];
        return 1;
    case 2:
        kinetic = x[4] * x[0] - x[1];
        if (x[3] == 0.0)
            return bad(err, n, "v(max) is zero, so the mass cannot be found this way.");
        x[2] = 2.0 * kinetic / (x[3] * x[3]);
        return 1;
    case 3:
        kinetic = x[4] * x[0] - x[1];
        if (kinetic < 0.0)
            return bad(err, n, "No photoelectrons are emitted: hf is below the work function.");
        if (x[2] <= 0.0)
            return bad(err, n, "The mass m must be positive.");
        x[3] = nm_sqrt(2.0 * kinetic / x[2]);
        return 1;
    case 4:
        if (x[0] == 0.0) return divzero(err, n, "the frequency f");
        x[4] = (x[1] + 0.5 * x[2] * x[3] * x[3]) / x[0];
        return 1;
    }
    return bad(err, n, "This symbol cannot be found from this equation.");
}

/* =========================================================
   THE REALMS — one per chapter of the syllabus
   ========================================================= */

const Realm REALMS[R_COUNT] = {
    { 4, 1, "Measurement",
      "The Gate of Certainty — every reading carries a doubt.", 1 },
    { 4, 2, "Force and Motion I",
      "The Halls of Motion — arrows, carts and falling stones.", 0 },
    { 4, 3, "Gravitation",
      "The Orrery — moons held on invisible strings.", 0 },
    { 4, 4, "Heat",
      "The Forge — heat stored, moved and spent.", 0 },
    { 4, 5, "Waves",
      "The Shore of Echoes — ripples that carry news.", 0 },
    { 4, 6, "Light and Optics",
      "The Prism Gallery — bent light and honest lenses.", 0 },
    { 5, 1, "Force and Motion II",
      "The Springworks — balanced forces and stored energy.", 0 },
    { 5, 2, "Pressure",
      "The Drowned Vault — pressure grows with depth.", 0 },
    { 5, 3, "Electricity",
      "The Circuit Hall — charge, resistance and power.", 0 },
    { 5, 4, "Electromagnetism",
      "The Coil Chamber — fields that push and pull.", 0 },
    { 5, 5, "Electronics",
      "The Silent Foundry — conceptual only; no formula is prescribed.", 1 },
    { 5, 6, "Nuclear Physics",
      "The Decay Vault — half-life, and mass turned into light.", 0 },
    { 5, 7, "Quantum Physics",
      "The Photon Shrine — light arriving in packets.", 0 }
};

/* =========================================================
   THE FORMULAS
   ========================================================= */

const Formula FORMULAS[] = {

/* ---------- Form 4 · Chapter 2 · Force and Motion I ---------- */

{
    .name = "First equation of motion",
    .eq = "v = u + a·t",
    .meaning = "The velocity after a time t, when the acceleration has been steady the whole way.",
    .usage = "Reach for it when three of v, u, a and t are known and the fourth is wanted.",
    .conditions = "Constant acceleration in a straight line. Take one direction as positive and keep it.",
    .note = "SPM writes v = u + at. A car braking has a negative a, not a smaller v.",
    .rearr = "u = v − at      a = (v − u)/t      t = (v − u)/a",
    .realm = R_F4C2, .nv = 4,
    .v = {
        { "v", "final velocity", "m s⁻¹", 0.0, 0 },
        { "u", "initial velocity", "m s⁻¹", 0.0, 0 },
        { "a", "acceleration", "m s⁻²", 0.0, 0 },
        { "t", "time taken", "s", 0.0, 0 }
    },
    .work = {
        "v = u + a·t|v = [u] + ([a])([t])",
        "u = v − a·t|u = [v] − ([a])([t])",
        "a = (v − u)/t|a = ([v] − [u])/([t])",
        "t = (v − u)/a|t = ([v] − [u])/([a])"
    },
    .solve = sol_vuat
},
{
    .name = "Second equation of motion",
    .eq = "s = u·t + ½·a·t²",
    .meaning = "The displacement travelled in time t under constant acceleration.",
    .usage = "Use it when distance is wanted from u, a and t, or when a distance has been measured.",
    .conditions = "Constant acceleration, straight line, s measured from the starting point.",
    .note = "From rest (u = 0) it collapses to s = ½at². For a body thrown up, a = −g.",
    .rearr = "u = (s − ½at²)/t      a = 2(s − ut)/t²      t = (−u + √(u² + 2as))/a",
    .realm = R_F4C2, .nv = 4,
    .v = {
        { "s", "displacement", "m", 0.0, 0 },
        { "u", "initial velocity", "m s⁻¹", 0.0, 0 },
        { "a", "acceleration", "m s⁻²", 0.0, 0 },
        { "t", "time taken", "s", 0.0, 0 }
    },
    .work = {
        "s = u·t + ½·a·t²|s = ([u])([t]) + ½([a])([t]²)",
        "u = (s − ½at²)/t|u = ([s] − ½([a])([t]²))/([t])",
        "a = 2(s − ut)/t²|a = 2([s] − ([u])([t]))/([t]²)",
        "t = (−u + √(u² + 2as))/a|t = (−[u] + √([u]² + 2([a])([s])))/([a])"
    },
    .solve = sol_suat
},
{
    .name = "Third equation of motion",
    .eq = "v² = u² + 2·a·s",
    .meaning = "Velocity, acceleration and displacement linked without any time in the formula.",
    .usage = "The fastest route when time is not given: braking distances, heights of fall.",
    .conditions = "Constant acceleration in a straight line.",
    .note = "Take the positive root for speed; the negative root only points the other way.",
    .rearr = "u = √(v² − 2as)      a = (v² − u²)/(2s)      s = (v² − u²)/(2a)",
    .realm = R_F4C2, .nv = 4,
    .v = {
        { "v", "final velocity", "m s⁻¹", 0.0, 0 },
        { "u", "initial velocity", "m s⁻¹", 0.0, 0 },
        { "a", "acceleration", "m s⁻²", 0.0, 0 },
        { "s", "displacement", "m", 0.0, 0 }
    },
    .work = {
        "v = √(u² + 2as)|v = √([u]² + 2([a])([s]))",
        "u = √(v² − 2as)|u = √([v]² − 2([a])([s]))",
        "a = (v² − u²)/(2s)|a = ([v]² − [u]²)/(2([s]))",
        "s = (v² − u²)/(2a)|s = ([v]² − [u]²)/(2([a]))"
    },
    .solve = sol_v2u2as
},
{
    .name = "Acceleration",
    .eq = "a = (v − u)/t",
    .meaning = "The rate at which velocity changes — the first equation solved for a.",
    .usage = "Use with a stopwatch and two speed readings to measure acceleration in the lab.",
    .conditions = "Constant acceleration over the measured interval.",
    .note = "A negative answer means the body is slowing down in your chosen positive direction.",
    .rearr = "v = u + at      t = (v − u)/a",
    .realm = R_F4C2, .nv = 4,
    .v = {
        { "a", "acceleration", "m s⁻²", 0.0, 0 },
        { "v", "final velocity", "m s⁻¹", 0.0, 0 },
        { "u", "initial velocity", "m s⁻¹", 0.0, 0 },
        { "t", "time taken", "s", 0.0, 0 }
    },
    .work = {
        "a = (v − u)/t|a = ([v] − [u])/([t])",
        "v = u + a·t|v = [u] + ([a])([t])",
        "u = v − a·t|u = [v] − ([a])([t])",
        "t = (v − u)/a|t = ([v] − [u])/([a])"
    },
    .solve = sol_accel
},
{
    .name = "Momentum",
    .eq = "p = m·v",
    .meaning = "How much motion a body carries — mass multiplied by velocity.",
    .usage = "Use in collisions and explosions, where total momentum before equals total after.",
    .conditions = "Mass constant. In one dimension, give velocity a sign for direction.",
    .note = "p is a vector. A ball bouncing back has a negative momentum afterwards.",
    .rearr = "m = p/v      v = p/m",
    .realm = R_F4C2, .nv = 3,
    .v = {
        { "p", "momentum", "kg m s⁻¹", 0.0, 0 },
        { "m", "mass", "kg", 0.0, 0 },
        { "v", "velocity", "m s⁻¹", 0.0, 0 }
    },
    .work = {
        "p = m·v|p = ([m])([v])",
        "m = p/v|m = [p]/([v])",
        "v = p/m|v = [p]/([m])"
    },
    .solve = sol_momentum
},
{
    .name = "Newton's second law",
    .eq = "F = m·a",
    .meaning = "The resultant force on a body equals its mass times its acceleration.",
    .usage = "Use when the net force and the mass are known, or to find the force needed.",
    .conditions = "Constant mass; F is the resultant force; SI units throughout.",
    .note = "SPM also writes F = (mv − mu)/t when the momentum form is more natural.",
    .rearr = "m = F/a      a = F/m",
    .realm = R_F4C2, .nv = 3,
    .v = {
        { "F", "resultant force", "N", 0.0, 0 },
        { "m", "mass", "kg", 0.0, 0 },
        { "a", "acceleration", "m s⁻²", 0.0, 0 }
    },
    .work = {
        "F = m·a|F = ([m])([a])",
        "m = F/a|m = [F]/([a])",
        "a = F/m|a = [F]/([m])"
    },
    .solve = sol_fma
},
{
    .name = "Impulse",
    .eq = "J = F·t",
    .meaning = "The effect of a force acting for a length of time.",
    .usage = "Use to find the impulse given to a body, or the force if the contact time is known.",
    .conditions = "F constant during the contact; otherwise use the average force.",
    .note = "Impulse is also the change of momentum: J = mv − mu. Same change over a longer time means a smaller force — that is what a crumple zone does.",
    .rearr = "F = J/t      t = J/F      J = mv − mu",
    .realm = R_F4C2, .nv = 3,
    .v = {
        { "J", "impulse", "N s", 0.0, 0 },
        { "F", "force", "N", 0.0, 0 },
        { "t", "contact time", "s", 0.0, 0 }
    },
    .work = {
        "J = F·t|J = ([F])([t])",
        "F = J/t|F = [J]/([t])",
        "t = J/F|t = [J]/([F])"
    },
    .solve = sol_impulse
},
{
    .name = "Impulsive force",
    .eq = "F = (m·v − m·u)/t",
    .meaning = "The average force that changes a body's momentum in a given contact time.",
    .usage = "Use for impacts: a bat hitting a ball, an egg landing on a cushion, an airbag.",
    .conditions = "Average force over the contact time; mass constant.",
    .note = "This is F = ma written in momentum form. The '-' matters: u and v have opposite signs after a rebound.",
    .rearr = "t = m(v − u)/F      m = Ft/(v − u)",
    .realm = R_F4C2, .nv = 5,
    .v = {
        { "F", "average force", "N", 0.0, 0 },
        { "m", "mass", "kg", 0.0, 0 },
        { "v", "final velocity", "m s⁻¹", 0.0, 0 },
        { "u", "initial velocity", "m s⁻¹", 0.0, 0 },
        { "t", "contact time", "s", 0.0, 0 }
    },
    .work = {
        "F = m(v − u)/t|F = [m]([v] − [u])/([t])",
        "m = F·t/(v − u)|m = ([F])([t])/([v] − [u])",
        "v = u + F·t/m|v = [u] + ([F])([t])/([m])",
        "u = v − F·t/m|u = [v] − ([F])([t])/([m])",
        "t = m(v − u)/F|t = [m]([v] − [u])/([F])"
    },
    .solve = sol_impforce
},
{
    .name = "Weight",
    .eq = "W = m·g",
    .meaning = "The gravitational force pulling on a mass.",
    .usage = "Use to turn a mass into a force before applying F = ma to a hanging or falling body.",
    .conditions = "Near a planet's surface; g is the local field strength.",
    .note = "g = 9.81 N kg⁻¹ on Earth, but SPM questions often say 'use g = 10'. Always use the value the question gives.",
    .rearr = "m = W/g      g = W/m",
    .realm = R_F4C2, .nv = 3,
    .v = {
        { "W", "weight", "N", 0.0, 0 },
        { "m", "mass", "kg", 0.0, 0 },
        { "g", "gravitational field strength", "N kg⁻¹", CONST_G_EARTH, 1 }
    },
    .work = {
        "W = m·g|W = ([m])([g])",
        "m = W/g|m = [W]/([g])",
        "g = W/m|g = [W]/([m])"
    },
    .solve = sol_weight
},

/* ---------- Form 4 · Chapter 3 · Gravitation ---------- */

{
    .name = "Newton's law of universal gravitation",
    .eq = "F = G·m₁·m₂/r²",
    .meaning = "The attractive force between two masses separated by a distance r.",
    .usage = "Use for the pull between two bodies when r is measured centre to centre.",
    .conditions = "Point masses, or uniform spheres with r between their centres.",
    .note = "G = 6.67 × 10⁻¹¹ N m² kg⁻². Double r and the force falls to a quarter.",
    .rearr = "r = √(G·m₁·m₂/F)      m₁ = F·r²/(G·m₂)",
    .realm = R_F4C3, .nv = 5,
    .v = {
        { "F", "gravitational force", "N", 0.0, 0 },
        { "m₁", "mass of body 1", "kg", 0.0, 0 },
        { "m₂", "mass of body 2", "kg", 0.0, 0 },
        { "r", "separation (centre to centre)", "m", 0.0, 0 },
        { "G", "gravitational constant", "N m² kg⁻²", CONST_G, 1 }
    },
    .work = {
        "F = G·m₁·m₂/r²|F = ([G])([m₁])([m₂])/([r]²)",
        "m₁ = F·r²/(G·m₂)|m₁ = ([F])([r]²)/(([G])([m₂]))",
        "m₂ = F·r²/(G·m₁)|m₂ = ([F])([r]²)/(([G])([m₁]))",
        "r = √(G·m₁·m₂/F)|r = √(([G])([m₁])([m₂])/[F])",
        "G = F·r²/(m₁·m₂)|G = ([F])([r]²)/(([m₁])([m₂]))"
    },
    .solve = sol_grav
},
{
    .name = "Gravitational field strength",
    .eq = "g = G·M/r²",
    .meaning = "The gravitational force per unit mass at a point — also the local acceleration of free fall.",
    .usage = "Use to find g at a planet's surface, or at a height h above it using r = R + h.",
    .conditions = "Outside or at the surface of a spherically symmetric body: r ≥ R.",
    .note = "At the surface r is the planet's radius, not the height above it.",
    .rearr = "M = g·r²/G      r = √(G·M/g)",
    .realm = R_F4C3, .nv = 4,
    .v = {
        { "g", "field strength", "N kg⁻¹", 0.0, 0 },
        { "G", "gravitational constant", "N m² kg⁻²", CONST_G, 1 },
        { "M", "mass of the planet", "kg", 0.0, 0 },
        { "r", "distance from the centre", "m", 0.0, 0 }
    },
    .work = {
        "g = G·M/r²|g = ([G])([M])/([r]²)",
        "G = g·r²/M|G = ([g])([r]²)/([M])",
        "M = g·r²/G|M = ([g])([r]²)/([G])",
        "r = √(G·M/g)|r = √(([G])([M])/[g])"
    },
    .solve = sol_gfield
},
{
    .name = "Kepler's third law",
    .eq = "T²/r³ = constant,  T² ∝ r³",
    .meaning = "The square of the orbital period grows with the cube of the orbital radius.",
    .usage = "Use to compare two orbits around the same central body, or to find the constant.",
    .conditions = "Same central mass; r is the orbital radius (semi-major axis for an ellipse).",
    .note = "The constant equals 4π²/(GM). For two orbits: T₂²/T₁² = r₂³/r₁³.",
    .rearr = "T₂²/T₁² = r₂³/r₁³      k = T²/r³",
    .realm = R_F4C3, .nv = 3,
    .v = {
        { "T", "orbital period", "s", 0.0, 0 },
        { "r", "orbital radius", "m", 0.0, 0 },
        { "k", "the constant T²/r³", "s² m⁻³", 0.0, 0 }
    },
    .work = {
        "T = √(k·r³)|T = √(([k])([r]³))",
        "r = ∛(T²/k)|r = ∛(([T]²)/[k])",
        "k = T²/r³|k = ([T]²)/([r]³)"
    },
    .solve = sol_kepler
},
{
    .name = "Orbital velocity",
    .eq = "v = √(G·M/r)",
    .meaning = "The speed a satellite needs to stay in a circular orbit of radius r.",
    .usage = "Use for satellites and moons: the ISS, a geostationary orbit, a planet around a star.",
    .conditions = "Circular orbit; the satellite's mass is negligible beside M; r from the centre.",
    .note = "This is the SPM relationship. Escape velocity and gravitational potential energy are not required at SPM level.",
    .rearr = "M = v²·r/G      r = G·M/v²",
    .realm = R_F4C3, .nv = 4,
    .v = {
        { "v", "orbital speed", "m s⁻¹", 0.0, 0 },
        { "G", "gravitational constant", "N m² kg⁻²", CONST_G, 1 },
        { "M", "mass of the central body", "kg", 0.0, 0 },
        { "r", "orbital radius", "m", 0.0, 0 }
    },
    .work = {
        "v = √(G·M/r)|v = √(([G])([M])/[r])",
        "G = v²·r/M|G = ([v]²)([r])/([M])",
        "M = v²·r/G|M = ([v]²)([r])/([G])",
        "r = G·M/v²|r = ([G])([M])/([v]²)"
    },
    .solve = sol_orbit
},

/* ---------- Form 4 · Chapter 4 · Heat ---------- */

{
    .name = "Specific heat capacity",
    .eq = "Q = m·c·θ",
    .meaning = "The heat needed to change the temperature of a mass, with no change of state.",
    .usage = "Use for heating or cooling one substance: a kettle, a block of metal, water in a calorimeter.",
    .conditions = "No melting or boiling; c is treated as constant over the temperature range.",
    .note = "θ is the change in temperature, θ = θ₂ − θ₁, not the final reading.",
    .rearr = "c = Q/(mθ)      m = Q/(cθ)      θ = Q/(mc)",
    .realm = R_F4C4, .nv = 4,
    .v = {
        { "Q", "heat energy", "J", 0.0, 0 },
        { "m", "mass", "kg", 0.0, 0 },
        { "c", "specific heat capacity", "J kg⁻¹ K⁻¹", 0.0, 0 },
        { "θ", "temperature change", "K or °C", 0.0, 0 }
    },
    .work = {
        "Q = m·c·θ|Q = ([m])([c])([θ])",
        "m = Q/(c·θ)|m = [Q]/(([c])([θ]))",
        "c = Q/(m·θ)|c = [Q]/(([m])([θ]))",
        "θ = Q/(m·c)|θ = [Q]/(([m])([c]))"
    },
    .solve = sol_heatmc
},
{
    .name = "Specific latent heat",
    .eq = "Q = m·L",
    .meaning = "The heat needed to change the state of a mass while the temperature stays constant.",
    .usage = "Use for melting, freezing, boiling and condensing.",
    .conditions = "Temperature constant during the change of state.",
    .note = "Use L of fusion for solid ↔ liquid, L of vaporisation for liquid ↔ gas.",
    .rearr = "m = Q/L      L = Q/m",
    .realm = R_F4C4, .nv = 3,
    .v = {
        { "Q", "heat energy", "J", 0.0, 0 },
        { "m", "mass", "kg", 0.0, 0 },
        { "L", "specific latent heat", "J kg⁻¹", 0.0, 0 }
    },
    .work = {
        "Q = m·L|Q = ([m])([L])",
        "m = Q/L|m = [Q]/([L])",
        "L = Q/m|L = [Q]/([m])"
    },
    .solve = sol_latent
},
{
    .name = "General gas law",
    .eq = "p₁V₁/T₁ = p₂V₂/T₂",
    .meaning = "Pressure, volume and temperature of a fixed mass of gas, before and after a change.",
    .usage = "Use when all three quantities change at once — a sealed syringe left in the sun.",
    .conditions = "Fixed mass of gas; temperatures in kelvin.",
    .note = "Convert first: T = θ + 273. Using °C here is the most common SPM mistake.",
    .rearr = "p₂ = p₁V₁T₂/(T₁V₂)      V₂ = p₁V₁T₂/(T₁p₂)      T₂ = p₂V₂T₁/(p₁V₁)",
    .realm = R_F4C4, .nv = 6,
    .v = {
        { "p₁", "initial pressure", "Pa", 0.0, 0 },
        { "V₁", "initial volume", "m³", 0.0, 0 },
        { "T₁", "initial temperature", "K", 0.0, 0 },
        { "p₂", "final pressure", "Pa", 0.0, 0 },
        { "V₂", "final volume", "m³", 0.0, 0 },
        { "T₂", "final temperature", "K", 0.0, 0 }
    },
    .work = {
        "p₁ = p₂V₂T₁/(T₂V₁)|p₁ = ([p₂])([V₂])([T₁])/(([T₂])([V₁]))",
        "V₁ = p₂V₂T₁/(T₂p₁)|V₁ = ([p₂])([V₂])([T₁])/(([T₂])([p₁]))",
        "T₁ = p₁V₁T₂/(p₂V₂)|T₁ = ([p₁])([V₁])([T₂])/(([p₂])([V₂]))",
        "p₂ = p₁V₁T₂/(T₁V₂)|p₂ = ([p₁])([V₁])([T₂])/(([T₁])([V₂]))",
        "V₂ = p₁V₁T₂/(T₁p₂)|V₂ = ([p₁])([V₁])([T₂])/(([T₁])([p₂]))",
        "T₂ = p₂V₂T₁/(p₁V₁)|T₂ = ([p₂])([V₂])([T₁])/(([p₁])([V₁]))"
    },
    .solve = sol_gasgen
},
{
    .name = "Boyle's law",
    .eq = "p₁V₁ = p₂V₂",
    .meaning = "At constant temperature, pressure and volume trade off against each other.",
    .usage = "Use when a gas is compressed or expanded slowly enough that T does not change.",
    .conditions = "Fixed mass; constant temperature.",
    .note = "Doubling the pressure halves the volume.",
    .rearr = "p₂ = p₁V₁/V₂      V₂ = p₁V₁/p₂",
    .realm = R_F4C4, .nv = 4,
    .v = {
        { "p₁", "initial pressure", "Pa", 0.0, 0 },
        { "V₁", "initial volume", "m³", 0.0, 0 },
        { "p₂", "final pressure", "Pa", 0.0, 0 },
        { "V₂", "final volume", "m³", 0.0, 0 }
    },
    .work = {
        "p₁ = p₂V₂/V₁|p₁ = ([p₂])([V₂])/([V₁])",
        "V₁ = p₂V₂/p₁|V₁ = ([p₂])([V₂])/([p₁])",
        "p₂ = p₁V₁/V₂|p₂ = ([p₁])([V₁])/([V₂])",
        "V₂ = p₁V₁/p₂|V₂ = ([p₁])([V₁])/([p₂])"
    },
    .solve = sol_boyle
},
{
    .name = "Charles's law",
    .eq = "V₁/T₁ = V₂/T₂",
    .meaning = "At constant pressure, volume is proportional to absolute temperature.",
    .usage = "Use for a gas in a cylinder with a freely moving piston.",
    .conditions = "Fixed mass; constant pressure; temperatures in kelvin.",
    .note = "Volume against temperature in °C gives a straight line that hits −273 °C.",
    .rearr = "V₂ = V₁T₂/T₁      T₂ = V₂T₁/V₁",
    .realm = R_F4C4, .nv = 4,
    .v = {
        { "V₁", "initial volume", "m³", 0.0, 0 },
        { "T₁", "initial temperature", "K", 0.0, 0 },
        { "V₂", "final volume", "m³", 0.0, 0 },
        { "T₂", "final temperature", "K", 0.0, 0 }
    },
    .work = {
        "V₁ = V₂T₁/T₂|V₁ = ([V₂])([T₁])/([T₂])",
        "T₁ = V₁T₂/V₂|T₁ = ([V₁])([T₂])/([V₂])",
        "V₂ = V₁T₂/T₁|V₂ = ([V₁])([T₂])/([T₁])",
        "T₂ = V₂T₁/V₁|T₂ = ([V₂])([T₁])/([V₁])"
    },
    .solve = sol_charles
},
{
    .name = "Pressure law",
    .eq = "p₁/T₁ = p₂/T₂",
    .meaning = "At constant volume, pressure is proportional to absolute temperature.",
    .usage = "Use for a sealed rigid container warmed or cooled: a gas cylinder, a tyre left in the sun.",
    .conditions = "Fixed mass; constant volume; temperatures in kelvin.",
    .note = "A sealed tin does not 'use up' pressure when cold — the absolute temperature falls.",
    .rearr = "p₂ = p₁T₂/T₁      T₂ = p₂T₁/p₁",
    .realm = R_F4C4, .nv = 4,
    .v = {
        { "p₁", "initial pressure", "Pa", 0.0, 0 },
        { "T₁", "initial temperature", "K", 0.0, 0 },
        { "p₂", "final pressure", "Pa", 0.0, 0 },
        { "T₂", "final temperature", "K", 0.0, 0 }
    },
    .work = {
        "p₁ = p₂T₁/T₂|p₁ = ([p₂])([T₁])/([T₂])",
        "T₁ = p₁T₂/p₂|T₁ = ([p₁])([T₂])/([p₂])",
        "p₂ = p₁T₂/T₁|p₂ = ([p₁])([T₂])/([T₁])",
        "T₂ = p₂T₁/p₁|T₂ = ([p₂])([T₁])/([p₁])"
    },
    .solve = sol_plaw
},

/* ---------- Form 4 · Chapter 5 · Waves ---------- */

{
    .name = "Wave speed",
    .eq = "v = f·λ",
    .meaning = "How fast a wave crest travels: one wavelength each period.",
    .usage = "Use for any wave — sound, water, light — when two of v, f and λ are known.",
    .conditions = "A single frequency; the medium does not change along the path.",
    .note = "When a wave enters a new medium, f stays the same and v and λ change together.",
    .rearr = "f = v/λ      λ = v/f",
    .realm = R_F4C5, .nv = 3,
    .v = {
        { "v", "wave speed", "m s⁻¹", 0.0, 0 },
        { "f", "frequency", "Hz", 0.0, 0 },
        { "λ", "wavelength", "m", 0.0, 0 }
    },
    .work = {
        "v = f·λ|v = ([f])([λ])",
        "f = v/λ|f = [v]/([λ])",
        "λ = v/f|λ = [v]/([f])"
    },
    .solve = sol_wave
},
{
    .name = "Period and frequency",
    .eq = "T = 1/f",
    .meaning = "The time for one complete oscillation, and how many fit into a second.",
    .usage = "Use to convert between a stopwatch period and a frequency, and back.",
    .conditions = "Steady, repeating oscillation.",
    .note = "f in hertz, T in seconds. 50 Hz mains means T = 0.02 s.",
    .rearr = "f = 1/T",
    .realm = R_F4C5, .nv = 2,
    .v = {
        { "T", "period", "s", 0.0, 0 },
        { "f", "frequency", "Hz", 0.0, 0 }
    },
    .work = {
        "T = 1/f|T = 1/([f])",
        "f = 1/T|f = 1/([T])"
    },
    .solve = sol_period
},
{
    .name = "Interference of waves",
    .eq = "λ = a·x/D",
    .meaning = "Links the wavelength of two coherent sources to the fringe pattern they make.",
    .usage = "Use for Young's double-slit style questions and ripple-tank measurements.",
    .conditions = "Two coherent sources a apart; D much larger than a; x measured between neighbouring antinodes (or neighbouring nodes).",
    .note = "a is the source separation, x the fringe spacing, D the source-to-screen distance. Do not swap a and x.",
    .rearr = "a = λD/x      x = λD/a      D = ax/λ",
    .realm = R_F4C5, .nv = 4,
    .v = {
        { "λ", "wavelength", "m", 0.0, 0 },
        { "a", "separation of the sources", "m", 0.0, 0 },
        { "x", "fringe separation", "m", 0.0, 0 },
        { "D", "source-to-screen distance", "m", 0.0, 0 }
    },
    .work = {
        "λ = a·x/D|λ = ([a])([x])/([D])",
        "a = λ·D/x|a = ([λ])([D])/([x])",
        "x = λ·D/a|x = ([λ])([D])/([a])",
        "D = a·x/λ|D = ([a])([x])/([λ])"
    },
    .solve = sol_interf
},

/* ---------- Form 4 · Chapter 6 · Light and Optics ---------- */

{
    .name = "Refractive index (Snell's law)",
    .eq = "n = sin i / sin r",
    .meaning = "How strongly a medium bends light passing into it from air.",
    .usage = "Use with angles measured from the normal, in ray-diagram and prism questions.",
    .conditions = "Light travelling from air (or vacuum) into the medium; angles from the normal.",
    .note = "i is always in the less dense medium here. Angles in degrees; the sine does the work.",
    .rearr = "i = sin⁻¹(n sin r)      r = sin⁻¹(sin i / n)",
    .realm = R_F4C6, .nv = 3,
    .v = {
        { "n", "refractive index", "", 0.0, 0 },
        { "i", "angle of incidence", "°", 0.0, 0 },
        { "r", "angle of refraction", "°", 0.0, 0 }
    },
    .work = {
        "n = sin i / sin r|n = sin([i]°)/sin([r]°)",
        "i = sin⁻¹(n·sin r)|i = sin⁻¹(([n])·sin([r]°))",
        "r = sin⁻¹(sin i / n)|r = sin⁻¹(sin([i]°)/([n]))"
    },
    .solve = sol_snell
},
{
    .name = "Refractive index by depth",
    .eq = "n = real depth / apparent depth",
    .meaning = "The refractive index found from how much shallower a pool looks.",
    .usage = "Use in the classic 'coin in a beaker' and swimming-pool depth questions.",
    .conditions = "Looking straight down, near-normal viewing.",
    .note = "Apparent depth is what the eye judges, so it is always the smaller number.",
    .rearr = "real depth = n × apparent depth      apparent depth = real depth / n",
    .realm = R_F4C6, .nv = 3,
    .v = {
        { "n", "refractive index", "", 0.0, 0 },
        { "D", "real depth", "m", 0.0, 0 },
        { "d", "apparent depth", "m", 0.0, 0 }
    },
    .work = {
        "n = real depth / apparent depth|n = [D]/[d]",
        "D = n·d|D = ([n])([d])",
        "d = D/n|d = [D]/([n])"
    },
    .solve = sol_depth
},
{
    .name = "Critical angle",
    .eq = "n = 1 / sin c",
    .meaning = "The largest angle inside a medium for which light can still escape.",
    .usage = "Use for total internal reflection: optical fibres, prisms, diamond sparkle.",
    .conditions = "Light travelling from the denser medium towards the less dense one.",
    .note = "Total internal reflection happens only when the angle in the denser medium exceeds c.",
    .rearr = "c = sin⁻¹(1/n)",
    .realm = R_F4C6, .nv = 2,
    .v = {
        { "n", "refractive index", "", 0.0, 0 },
        { "c", "critical angle", "°", 0.0, 0 }
    },
    .work = {
        "n = 1/sin c|n = 1/sin([c]°)",
        "c = sin⁻¹(1/n)|c = sin⁻¹(1/[n])"
    },
    .solve = sol_crit
},
{
    .name = "Thin lens formula",
    .eq = "1/f = 1/u + 1/v",
    .meaning = "Object distance, image distance and focal length of a thin lens.",
    .usage = "Use for ray-diagram questions and any lens or mirror calculation.",
    .conditions = "Thin lens; distances measured from the lens; use the sign convention your textbook states.",
    .note = "SPM usually takes real object and real image distances as positive. A virtual image gives a negative v.",
    .rearr = "f = uv/(u + v)      u = fv/(v − f)      v = fu/(u − f)",
    .realm = R_F4C6, .nv = 3,
    .v = {
        { "f", "focal length", "m", 0.0, 0 },
        { "u", "object distance", "m", 0.0, 0 },
        { "v", "image distance", "m", 0.0, 0 }
    },
    .work = {
        "1/f = 1/u + 1/v  →  f = uv/(u + v)|f = ([u])([v])/([u] + [v])",
        "u = f·v/(v − f)|u = ([f])([v])/([v] − [f])",
        "v = f·u/(u − f)|v = ([f])([u])/([u] − [f])"
    },
    .solve = sol_lens
},
{
    .name = "Linear magnification (distances)",
    .eq = "m = v/u",
    .meaning = "How many times larger the image is than the object, from the two distances.",
    .usage = "Use to check a ray diagram, or when both object and image distances are known.",
    .conditions = "v and u measured from the lens with the same sign convention.",
    .note = "m greater than 1 means enlarged, less than 1 means diminished. A negative m means inverted. This is the first half of the listed line m = v/u = hᵢ/hₒ.",
    .rearr = "v = m·u      u = v/m",
    .realm = R_F4C6, .nv = 3,
    .v = {
        { "m", "magnification", "", 0.0, 0 },
        { "v", "image distance", "m", 0.0, 0 },
        { "u", "object distance", "m", 0.0, 0 }
    },
    .work = {
        "m = v/u|m = [v]/([u])",
        "v = m·u|v = ([m])([u])",
        "u = v/m|u = [v]/([m])"
    },
    .solve = sol_mag_vu
},
{
    .name = "Linear magnification (heights)",
    .eq = "m = hᵢ/hₒ",
    .meaning = "The same magnification, found from the heights instead of the distances.",
    .usage = "Use when the object and image heights are given or measured on a scale diagram.",
    .conditions = "Both heights in the same unit; the image height carries the sign of the image.",
    .note = "This is the second half of the listed line m = v/u = hᵢ/hₒ. It gives the same m as the distance form.",
    .rearr = "hᵢ = m·hₒ      hₒ = hᵢ/m",
    .realm = R_F4C6, .nv = 3,
    .v = {
        { "m", "magnification", "", 0.0, 0 },
        { "hᵢ", "image height", "m", 0.0, 0 },
        { "hₒ", "object height", "m", 0.0, 0 }
    },
    .work = {
        "m = hᵢ/hₒ|m = [hᵢ]/([hₒ])",
        "hᵢ = m·hₒ|hᵢ = ([m])([hₒ])",
        "hₒ = hᵢ/m|hₒ = [hᵢ]/([m])"
    },
    .solve = sol_mag_h
},

/* ---------- Form 5 · Chapter 1 · Force and Motion II ---------- */

{
    .name = "Horizontal component of a force",
    .eq = "Fₓ = F·cos θ",
    .meaning = "The part of a force that acts along the horizontal.",
    .usage = "Use when resolving a slanted force into horizontal and vertical parts.",
    .conditions = "θ measured from the horizontal, between F and the x-axis.",
    .note = "If your θ is measured from the vertical instead, the sine and cosine swap. Always check where θ sits on the diagram.",
    .rearr = "F = Fₓ/cos θ      θ = cos⁻¹(Fₓ/F)",
    .realm = R_F5C1, .nv = 3,
    .v = {
        { "Fₓ", "horizontal component", "N", 0.0, 0 },
        { "F", "the force", "N", 0.0, 0 },
        { "θ", "angle from the horizontal", "°", 0.0, 0 }
    },
    .work = {
        "Fₓ = F·cos θ|Fₓ = ([F])·cos([θ]°)",
        "F = Fₓ/cos θ|F = [Fₓ]/cos([θ]°)",
        "θ = cos⁻¹(Fₓ/F)|θ = cos⁻¹([Fₓ]/[F])"
    },
    .solve = sol_fx
},
{
    .name = "Vertical component of a force",
    .eq = "F_y = F·sin θ",
    .meaning = "The part of a force that acts vertically.",
    .usage = "Use together with the horizontal component to resolve any slanted force.",
    .conditions = "θ measured from the horizontal, between F and the x-axis.",
    .note = "The two components rebuild the original: F = √(Fₓ² + F_y²).",
    .rearr = "F = F_y/sin θ      θ = sin⁻¹(F_y/F)",
    .realm = R_F5C1, .nv = 3,
    .v = {
        { "F_y", "vertical component", "N", 0.0, 0 },
        { "F", "the force", "N", 0.0, 0 },
        { "θ", "angle from the horizontal", "°", 0.0, 0 }
    },
    .work = {
        "F_y = F·sin θ|F_y = ([F])·sin([θ]°)",
        "F = F_y/sin θ|F = [F_y]/sin([θ]°)",
        "θ = sin⁻¹(F_y/F)|θ = sin⁻¹([F_y]/[F])"
    },
    .solve = sol_fy
},
{
    .name = "Hooke's law",
    .eq = "F = k·x",
    .meaning = "The force a spring exerts is proportional to how far it is stretched or compressed.",
    .usage = "Use for springs, rubber bands and elastic cords within their elastic limit.",
    .conditions = "Within the elastic limit; x is the extension from natural length, not the total length.",
    .note = "If the question gives total length l, then x = l − l₀. These are the marks most often lost.",
    .rearr = "k = F/x      x = F/k",
    .realm = R_F5C1, .nv = 3,
    .v = {
        { "F", "force", "N", 0.0, 0 },
        { "k", "spring constant", "N m⁻¹", 0.0, 0 },
        { "x", "extension", "m", 0.0, 0 }
    },
    .work = {
        "F = k·x|F = ([k])([x])",
        "k = F/x|k = [F]/([x])",
        "x = F/k|x = [F]/([k])"
    },
    .solve = sol_hooke
},
{
    .name = "Elastic potential energy (force form)",
    .eq = "E = ½·F·x",
    .meaning = "The energy stored in a spring, from the force and the extension.",
    .usage = "Use when the force on the spring and its extension are both known.",
    .conditions = "Within the elastic limit; F is the force at extension x (not a force at some other length).",
    .note = "The area under the force–extension graph is ½Fx. This is the first half of the listed line E = ½Fx = ½kx².",
    .rearr = "F = 2E/x      x = 2E/F",
    .realm = R_F5C1, .nv = 3,
    .v = {
        { "E", "elastic potential energy", "J", 0.0, 0 },
        { "F", "force at that extension", "N", 0.0, 0 },
        { "x", "extension", "m", 0.0, 0 }
    },
    .work = {
        "E = ½·F·x|E = ½([F])([x])",
        "F = 2E/x|F = 2([E])/([x])",
        "x = 2E/F|x = 2([E])/([F])"
    },
    .solve = sol_elastic_fx
},
{
    .name = "Elastic potential energy (spring form)",
    .eq = "E = ½·k·x²",
    .meaning = "The same stored energy, from the spring constant and the extension.",
    .usage = "Use when k is known — the usual form, because k is measured in the experiment.",
    .conditions = "Within the elastic limit; x is the extension from natural length.",
    .note = "Double the extension and the stored energy becomes four times larger, because it depends on x². This is the second half of E = ½Fx = ½kx².",
    .rearr = "k = 2E/x²      x = √(2E/k)",
    .realm = R_F5C1, .nv = 3,
    .v = {
        { "E", "elastic potential energy", "J", 0.0, 0 },
        { "k", "spring constant", "N m⁻¹", 0.0, 0 },
        { "x", "extension", "m", 0.0, 0 }
    },
    .work = {
        "E = ½·k·x²|E = ½([k])([x]²)",
        "k = 2E/x²|k = 2([E])/([x]²)",
        "x = √(2E/k)|x = √(2([E])/([k]))"
    },
    .solve = sol_elastic_kx
},

/* ---------- Form 5 · Chapter 2 · Pressure ---------- */

{
    .name = "Pressure",
    .eq = "P = F/A",
    .meaning = "Force spread over an area — how concentrated a push is.",
    .usage = "Use for any normal force on a surface: a block on a table, a nail point, a shoe.",
    .conditions = "F acts perpendicular to the area A.",
    .note = "Smaller area, same force, much larger pressure — that is why a knife is sharp.",
    .rearr = "F = P·A      A = F/P",
    .realm = R_F5C2, .nv = 3,
    .v = {
        { "P", "pressure", "Pa", 0.0, 0 },
        { "F", "normal force", "N", 0.0, 0 },
        { "A", "area", "m²", 0.0, 0 }
    },
    .work = {
        "P = F/A|P = [F]/([A])",
        "F = P·A|F = ([P])([A])",
        "A = F/P|A = [F]/([P])"
    },
    .solve = sol_press
},
{
    .name = "Pressure in a liquid column",
    .eq = "P = h·ρ·g",
    .meaning = "The pressure a column of liquid exerts at depth h.",
    .usage = "Use for depth questions: dams, diving, barometers, water tanks.",
    .conditions = "Still liquid of uniform density; h measured from the surface down to the point.",
    .note = "Only depth matters, not the width or shape of the container. Total pressure at depth adds atmospheric pressure if asked.",
    .rearr = "h = P/(ρg)      ρ = P/(hg)      g = P/(hρ)",
    .realm = R_F5C2, .nv = 4,
    .v = {
        { "P", "pressure", "Pa", 0.0, 0 },
        { "h", "depth", "m", 0.0, 0 },
        { "ρ", "density of the liquid", "kg m⁻³", 0.0, 0 },
        { "g", "gravitational field strength", "N kg⁻¹", CONST_G_EARTH, 1 }
    },
    .work = {
        "P = h·ρ·g|P = ([h])([ρ])([g])",
        "h = P/(ρg)|h = [P]/(([ρ])([g]))",
        "ρ = P/(hg)|ρ = [P]/(([h])([g]))",
        "g = P/(hρ)|g = [P]/(([h])([ρ]))"
    },
    .solve = sol_liqpress
},
{
    .name = "Pascal's principle",
    .eq = "F₁/A₁ = F₂/A₂",
    .meaning = "Pressure applied to an enclosed liquid is transmitted unchanged throughout it.",
    .usage = "Use for hydraulic systems: car brakes, jacks, excavators.",
    .conditions = "Enclosed, incompressible liquid; same level, or the difference is negligible.",
    .note = "A small force on a small piston lifts a large load on a large piston, but the small piston must travel further.",
    .rearr = "F₂ = F₁A₂/A₁      A₂ = F₂A₁/F₁",
    .realm = R_F5C2, .nv = 4,
    .v = {
        { "F₁", "force on piston 1", "N", 0.0, 0 },
        { "A₁", "area of piston 1", "m²", 0.0, 0 },
        { "F₂", "force on piston 2", "N", 0.0, 0 },
        { "A₂", "area of piston 2", "m²", 0.0, 0 }
    },
    .work = {
        "F₁/A₁ = F₂/A₂  →  F₁ = F₂A₁/A₂|F₁ = ([F₂])([A₁])/([A₂])",
        "A₁ = F₁A₂/F₂|A₁ = ([F₁])([A₂])/([F₂])",
        "F₂ = F₁A₂/A₁|F₂ = ([F₁])([A₂])/([A₁])",
        "A₂ = F₂A₁/F₁|A₂ = ([F₂])([A₁])/([F₁])"
    },
    .solve = sol_pascal
},
{
    .name = "Buoyant force (Archimedes' principle)",
    .eq = "F_b = ρ·V·g",
    .meaning = "The upward force on a body immersed in a fluid equals the weight of fluid displaced.",
    .usage = "Use for floating and sinking, ships, submarines, hot-air balloons.",
    .conditions = "Body fully or partly immersed; ρ is the density of the fluid, V the displaced volume.",
    .note = "Floating means the buoyant force equals the weight, not that the density is zero.",
    .rearr = "ρ = F_b/(Vg)      V = F_b/(ρg)",
    .realm = R_F5C2, .nv = 4,
    .v = {
        { "F_b", "buoyant force", "N", 0.0, 0 },
        { "ρ", "density of the fluid", "kg m⁻³", 0.0, 0 },
        { "V", "volume displaced", "m³", 0.0, 0 },
        { "g", "gravitational field strength", "N kg⁻¹", CONST_G_EARTH, 1 }
    },
    .work = {
        "F_b = ρ·V·g|F_b = ([ρ])([V])([g])",
        "ρ = F_b/(Vg)|ρ = [F_b]/(([V])([g]))",
        "V = F_b/(ρg)|V = [F_b]/(([ρ])([g]))",
        "g = F_b/(ρV)|g = [F_b]/(([ρ])([V]))"
    },
    .solve = sol_buoy
},

/* ---------- Form 5 · Chapter 3 · Electricity ---------- */

{
    .name = "Electric charge",
    .eq = "Q = I·t",
    .meaning = "The charge that flows when a current runs for a time.",
    .usage = "Use whenever charge, current or time appear together, including electrolysis questions.",
    .conditions = "Steady current.",
    .note = "1 A = 1 C s⁻¹. One electron carries 1.6 × 10⁻¹⁹ C, so charge divided by that gives a number of electrons.",
    .rearr = "I = Q/t      t = Q/I",
    .realm = R_F5C3, .nv = 3,
    .v = {
        { "Q", "charge", "C", 0.0, 0 },
        { "I", "current", "A", 0.0, 0 },
        { "t", "time", "s", 0.0, 0 }
    },
    .work = {
        "Q = I·t|Q = ([I])([t])",
        "I = Q/t|I = [Q]/([t])",
        "t = Q/I|t = [Q]/([I])"
    },
    .solve = sol_charge
},
{
    .name = "Potential difference",
    .eq = "V = W/Q",
    .meaning = "The energy transferred per unit charge between two points.",
    .usage = "Use when energy and charge are given instead of current and resistance.",
    .conditions = "Steady flow; W is the energy transferred by the charge Q.",
    .note = "1 V = 1 J C⁻¹. This is the definition of the volt; V = IR is a consequence for a resistor.",
    .rearr = "W = V·Q      Q = W/V",
    .realm = R_F5C3, .nv = 3,
    .v = {
        { "V", "potential difference", "V", 0.0, 0 },
        { "W", "energy transferred", "J", 0.0, 0 },
        { "Q", "charge", "C", 0.0, 0 }
    },
    .work = {
        "V = W/Q|V = [W]/([Q])",
        "W = V·Q|W = ([V])([Q])",
        "Q = W/V|Q = [W]/([V])"
    },
    .solve = sol_pd
},
{
    .name = "Ohm's law",
    .eq = "V = I·R",
    .meaning = "For a conductor at constant temperature, voltage and current are proportional.",
    .usage = "Use for resistors, filament lamps at a fixed temperature, and whole circuits.",
    .conditions = "Ohmic conductor at constant temperature.",
    .note = "A filament lamp is not ohmic: its resistance rises as it heats, so its graph curves.",
    .rearr = "I = V/R      R = V/I",
    .realm = R_F5C3, .nv = 3,
    .v = {
        { "V", "potential difference", "V", 0.0, 0 },
        { "I", "current", "A", 0.0, 0 },
        { "R", "resistance", "Ω", 0.0, 0 }
    },
    .work = {
        "V = I·R|V = ([I])([R])",
        "I = V/R|I = [V]/([R])",
        "R = V/I|R = [V]/([I])"
    },
    .solve = sol_ohm
},
{
    .name = "Resistors in series",
    .eq = "R = R₁ + R₂ + …",
    .meaning = "Resistances in a single line add up.",
    .usage = "Use in series circuits, where the same current passes through every component.",
    .conditions = "Components connected end to end, no branches.",
    .note = "For more than two resistors keep adding: R = R₁ + R₂ + R₃.",
    .rearr = "R₁ = R − R₂",
    .realm = R_F5C3, .nv = 3,
    .v = {
        { "R", "total resistance", "Ω", 0.0, 0 },
        { "R₁", "resistance 1", "Ω", 0.0, 0 },
        { "R₂", "resistance 2", "Ω", 0.0, 0 }
    },
    .work = {
        "R = R₁ + R₂|R = [R₁] + [R₂]",
        "R₁ = R − R₂|R₁ = [R] − [R₂]",
        "R₂ = R − R₁|R₂ = [R] − [R₁]"
    },
    .solve = sol_series
},
{
    .name = "Resistors in parallel",
    .eq = "1/R = 1/R₁ + 1/R₂ + …",
    .meaning = "Resistances across the same two points combine to a smaller total.",
    .usage = "Use in parallel circuits, where every branch has the same voltage.",
    .conditions = "Branches connected across the same two points.",
    .note = "The total is always smaller than the smallest branch. Two equal resistors in parallel give half of one.",
    .rearr = "R = R₁R₂/(R₁ + R₂)      R₁ = RR₂/(R₂ − R)",
    .realm = R_F5C3, .nv = 3,
    .v = {
        { "R", "total resistance", "Ω", 0.0, 0 },
        { "R₁", "resistance 1", "Ω", 0.0, 0 },
        { "R₂", "resistance 2", "Ω", 0.0, 0 }
    },
    .work = {
        "1/R = 1/R₁ + 1/R₂  →  R = R₁R₂/(R₁ + R₂)|R = ([R₁])([R₂])/([R₁] + [R₂])",
        "R₁ = R·R₂/(R₂ − R)|R₁ = ([R])([R₂])/([R₂] − [R])",
        "R₂ = R·R₁/(R₁ − R)|R₂ = ([R])([R₁])/([R₁] − [R])"
    },
    .solve = sol_parallel
},
{
    .name = "Electromotive force",
    .eq = "ε = I·R + I·r = V + I·r",
    .meaning = "The energy per charge supplied by a source, part of it lost inside the source itself.",
    .usage = "Use when a battery has internal resistance: finding terminal voltage, current, or the lost volts.",
    .conditions = "Single source of emf ε with internal resistance r driving current I through external R.",
    .note = "Terminal voltage V = ε − Ir is always less than ε while current flows. 'Lost volts' = Ir.",
    .rearr = "I = ε/(R + r)      R = ε/I − r      r = ε/I − R",
    .realm = R_F5C3, .nv = 4,
    .v = {
        { "ε", "electromotive force", "V", 0.0, 0 },
        { "I", "current", "A", 0.0, 0 },
        { "R", "external resistance", "Ω", 0.0, 0 },
        { "r", "internal resistance", "Ω", 0.0, 0 }
    },
    .work = {
        "ε = I(R + r)|ε = ([I])([R] + [r])",
        "I = ε/(R + r)|I = [ε]/([R] + [r])",
        "R = ε/I − r|R = [ε]/([I]) − [r]",
        "r = ε/I − R|r = [ε]/([I]) − [R]"
    },
    .solve = sol_emf
},
{
    .name = "Electrical energy",
    .eq = "E = V·I·t",
    .meaning = "The energy used by a component carrying a current for a time.",
    .usage = "Use for electricity bills, heaters, and energy-transfer questions.",
    .conditions = "Steady current and voltage over the time t.",
    .note = "In joules this is E = VIt. To bill in kWh, divide by 3.6 × 10⁶.",
    .rearr = "V = E/(It)      I = E/(Vt)      t = E/(VI)",
    .realm = R_F5C3, .nv = 4,
    .v = {
        { "E", "electrical energy", "J", 0.0, 0 },
        { "V", "potential difference", "V", 0.0, 0 },
        { "I", "current", "A", 0.0, 0 },
        { "t", "time", "s", 0.0, 0 }
    },
    .work = {
        "E = V·I·t|E = ([V])([I])([t])",
        "V = E/(I·t)|V = [E]/(([I])([t]))",
        "I = E/(V·t)|I = [E]/(([V])([t]))",
        "t = E/(V·I)|t = [E]/(([V])([I]))"
    },
    .solve = sol_energy
},
{
    .name = "Electrical power (voltage and current)",
    .eq = "P = V·I",
    .meaning = "The rate at which a component transfers energy, from its voltage and current.",
    .usage = "Use when a voltmeter and an ammeter readings are both available.",
    .conditions = "Steady voltage and current; V and I measured across and through the same component.",
    .note = "This is the first form of the listed line P = VI = I²R = V²/R.",
    .rearr = "V = P/I      I = P/V",
    .realm = R_F5C3, .nv = 3,
    .v = {
        { "P", "power", "W", 0.0, 0 },
        { "V", "potential difference", "V", 0.0, 0 },
        { "I", "current", "A", 0.0, 0 }
    },
    .work = {
        "P = V·I|P = ([V])([I])",
        "V = P/I|V = [P]/([I])",
        "I = P/V|I = [P]/([V])"
    },
    .solve = sol_power_vi
},
{
    .name = "Electrical power (current and resistance)",
    .eq = "P = I²·R",
    .meaning = "Power from the current through a resistor and its resistance.",
    .usage = "Use when the current is known but the voltage is not — a common SPM shortcut.",
    .conditions = "Ohmic component; I is the current through R.",
    .note = "Because I is squared, doubling the current quadruples the power. Second form of P = VI = I²R = V²/R.",
    .rearr = "I = √(P/R)      R = P/I²",
    .realm = R_F5C3, .nv = 3,
    .v = {
        { "P", "power", "W", 0.0, 0 },
        { "I", "current", "A", 0.0, 0 },
        { "R", "resistance", "Ω", 0.0, 0 }
    },
    .work = {
        "P = I²·R|P = ([I]²)([R])",
        "I = √(P/R)|I = √([P]/([R]))",
        "R = P/I²|R = [P]/([I]²)"
    },
    .solve = sol_power_ir
},
{
    .name = "Electrical power (voltage and resistance)",
    .eq = "P = V²/R",
    .meaning = "Power from the voltage across a resistor and its resistance.",
    .usage = "Use when the supply voltage and the resistance are known, as in a heater element.",
    .conditions = "Ohmic component; V is the voltage across R.",
    .note = "Higher resistance at the same voltage means less power. Third form of P = VI = I²R = V²/R.",
    .rearr = "V = √(P·R)      R = V²/P",
    .realm = R_F5C3, .nv = 3,
    .v = {
        { "P", "power", "W", 0.0, 0 },
        { "V", "potential difference", "V", 0.0, 0 },
        { "R", "resistance", "Ω", 0.0, 0 }
    },
    .work = {
        "P = V²/R|P = ([V]²)/([R])",
        "V = √(P·R)|V = √(([P])([R]))",
        "R = V²/P|R = ([V]²)/([P])"
    },
    .solve = sol_power_vr
},

/* ---------- Form 5 · Chapter 4 · Electromagnetism ---------- */

{
    .name = "Transformer turns ratio",
    .eq = "V₁/V₂ = N₁/N₂",
    .meaning = "The voltage ratio of a transformer equals the ratio of its turns.",
    .usage = "Use for step-up and step-down transformer questions.",
    .conditions = "Ideal transformer: no flux loss, no resistance in the coils.",
    .note = "A step-up transformer raises voltage but lowers current — power is not created.",
    .rearr = "V₂ = V₁N₂/N₁      N₂ = N₁V₂/V₁",
    .realm = R_F5C4, .nv = 4,
    .v = {
        { "V₁", "primary voltage", "V", 0.0, 0 },
        { "V₂", "secondary voltage", "V", 0.0, 0 },
        { "N₁", "primary turns", "", 0.0, 0 },
        { "N₂", "secondary turns", "", 0.0, 0 }
    },
    .work = {
        "V₁/V₂ = N₁/N₂  →  V₁ = V₂N₁/N₂|V₁ = ([V₂])([N₁])/([N₂])",
        "V₂ = V₁N₂/N₁|V₂ = ([V₁])([N₂])/([N₁])",
        "N₁ = V₁N₂/V₂|N₁ = ([V₁])([N₂])/([V₂])",
        "N₂ = V₂N₁/V₁|N₂ = ([V₂])([N₁])/([V₁])"
    },
    .solve = sol_turns
},
{
    .name = "Ideal transformer (power)",
    .eq = "V₁·I₁ = V₂·I₂",
    .meaning = "In an ideal transformer the power in equals the power out.",
    .usage = "Use to find the current on one side when the other side's V and I are known.",
    .conditions = "Ideal transformer, 100% efficiency.",
    .note = "With a real transformer use the efficiency equation instead; the output power is smaller.",
    .rearr = "I₂ = V₁I₁/V₂      V₂ = V₁I₁/I₂",
    .realm = R_F5C4, .nv = 4,
    .v = {
        { "V₁", "primary voltage", "V", 0.0, 0 },
        { "I₁", "primary current", "A", 0.0, 0 },
        { "V₂", "secondary voltage", "V", 0.0, 0 },
        { "I₂", "secondary current", "A", 0.0, 0 }
    },
    .work = {
        "V₁·I₁ = V₂·I₂  →  V₁ = V₂I₂/I₁|V₁ = ([V₂])([I₂])/([I₁])",
        "I₁ = V₂I₂/V₁|I₁ = ([V₂])([I₂])/([V₁])",
        "V₂ = V₁I₁/I₂|V₂ = ([V₁])([I₁])/([I₂])",
        "I₂ = V₁I₁/V₂|I₂ = ([V₁])([I₁])/([V₂])"
    },
    .solve = sol_ideal
},
{
    .name = "Transformer efficiency",
    .eq = "η = (V₂I₂)/(V₁I₁) × 100%",
    .meaning = "The percentage of input power that leaves as useful output power.",
    .usage = "Use when a transformer is not ideal and heat losses are present.",
    .conditions = "Input and output measured at the same moment, same units.",
    .note = "Efficiency is always below 100%. Losses come from resistance in the coils, eddy currents and hysteresis.",
    .rearr = "output power = η × input power / 100",
    .realm = R_F5C4, .nv = 5,
    .v = {
        { "η", "efficiency", "%", 0.0, 0 },
        { "V₂", "secondary voltage", "V", 0.0, 0 },
        { "I₂", "secondary current", "A", 0.0, 0 },
        { "V₁", "primary voltage", "V", 0.0, 0 },
        { "I₁", "primary current", "A", 0.0, 0 }
    },
    .work = {
        "η = (V₂I₂)/(V₁I₁) × 100%|η = ([V₂])([I₂])/(([V₁])([I₁])) × 100",
        "V₂ = ηV₁I₁/(100·I₂)|V₂ = ([η])([V₁])([I₁])/(100([I₂]))",
        "I₂ = ηV₁I₁/(100·V₂)|I₂ = ([η])([V₁])([I₁])/(100([V₂]))",
        "V₁ = 100·V₂I₂/(η·I₁)|V₁ = 100([V₂])([I₂])/(([η])([I₁]))",
        "I₁ = 100·V₂I₂/(η·V₁)|I₁ = 100([V₂])([I₂])/(([η])([V₁]))"
    },
    .solve = sol_eff
},

/* ---------- Form 5 · Chapter 6 · Nuclear Physics ---------- */

{
    .name = "Mass–energy equivalence",
    .eq = "E = m·c²",
    .meaning = "A mass m is equivalent to an enormous amount of energy.",
    .usage = "Use for nuclear fission, fusion, and the mass defect of a nucleus.",
    .conditions = "c = 3.00 × 10⁸ m s⁻¹; the mass is the defect, not the whole nucleus.",
    .note = "Answers come out in joules. Divide by 1.6 × 10⁻¹³ to convert to MeV.",
    .rearr = "m = E/c²      c = √(E/m)",
    .realm = R_F5C6, .nv = 3,
    .v = {
        { "E", "energy released", "J", 0.0, 0 },
        { "m", "mass defect", "kg", 0.0, 0 },
        { "c", "speed of light", "m s⁻¹", CONST_C_LIGHT, 1 }
    },
    .work = {
        "E = m·c²|E = ([m])([c]²)",
        "m = E/c²|m = [E]/([c]²)",
        "c = √(E/m)|c = √([E]/[m])"
    },
    .solve = sol_emc2
},
{
    .name = "Radioactive decay (half-life)",
    .eq = "N = N₀·(½)ⁿ",
    .meaning = "How much of a sample remains after n half-lives have passed.",
    .usage = "Use for activity, count rate, or number of undecayed nuclei after a time.",
    .conditions = "n is the number of half-lives; the decay is random but the pattern is statistical.",
    .note = "Find n from n = t/T½ first. After one half-life half remains, after two a quarter, and so on.",
    .rearr = "N₀ = N/(½)ⁿ      n = ln(N/N₀)/ln(½)      n = t/T½",
    .realm = R_F5C6, .nv = 3,
    .v = {
        { "N", "number remaining", "counts s⁻¹ or nuclei", 0.0, 0 },
        { "N₀", "initial number", "counts s⁻¹ or nuclei", 0.0, 0 },
        { "n", "number of half-lives", "", 0.0, 0 }
    },
    .work = {
        "N = N₀(½)ⁿ|N = ([N₀])(½)^[n]",
        "N₀ = N/(½)ⁿ|N₀ = [N]/(½)^[n]",
        "n = ln(N/N₀)/ln(½)|n = ln([N]/[N₀])/ln(½)"
    },
    .solve = sol_decay
},

/* ---------- Form 5 · Chapter 7 · Quantum Physics ---------- */

{
    .name = "Photon energy",
    .eq = "E = h·f",
    .meaning = "The energy carried by one photon of light of frequency f.",
    .usage = "Use whenever light is treated as particles: photoelectric effect, emission spectra.",
    .conditions = "h = 6.63 × 10⁻³⁴ J s; f in hertz.",
    .note = "Photon energy depends on frequency, not on brightness. Brighter light means more photons, not more energetic ones.",
    .rearr = "f = E/h      h = E/f",
    .realm = R_F5C7, .nv = 3,
    .v = {
        { "E", "photon energy", "J", 0.0, 0 },
        { "h", "Planck's constant", "J s", CONST_H_PLANCK, 1 },
        { "f", "frequency", "Hz", 0.0, 0 }
    },
    .work = {
        "E = h·f|E = ([h])([f])",
        "h = E/f|h = [E]/([f])",
        "f = E/h|f = [E]/([h])"
    },
    .solve = sol_photon
},
{
    .name = "Photon energy (wavelength form)",
    .eq = "E = h·c/λ",
    .meaning = "The same photon energy, written with wavelength instead of frequency.",
    .usage = "Use when a wavelength is given — the usual form in SPM photoelectric questions.",
    .conditions = "Light in vacuum or air; λ in metres.",
    .note = "Convert nm to m first: 500 nm = 5.00 × 10⁻⁷ m.",
    .rearr = "λ = hc/E      h = Eλ/c",
    .realm = R_F5C7, .nv = 4,
    .v = {
        { "E", "photon energy", "J", 0.0, 0 },
        { "h", "Planck's constant", "J s", CONST_H_PLANCK, 1 },
        { "c", "speed of light", "m s⁻¹", CONST_C_LIGHT, 1 },
        { "λ", "wavelength", "m", 0.0, 0 }
    },
    .work = {
        "E = h·c/λ|E = ([h])([c])/([λ])",
        "h = E·λ/c|h = ([E])([λ])/([c])",
        "c = E·λ/h|c = ([E])([λ])/([h])",
        "λ = h·c/E|λ = ([h])([c])/([E])"
    },
    .solve = sol_photonlam
},
{
    .name = "Work function",
    .eq = "W = h·f₀",
    .meaning = "The minimum energy needed to release an electron from a metal surface.",
    .usage = "Use to find the threshold frequency of a metal, or the work function from it.",
    .conditions = "Clean metal surface; f₀ is the lowest frequency that emits electrons.",
    .note = "Below f₀ no electrons leave at all, however bright the light.",
    .rearr = "f₀ = W/h      h = W/f₀",
    .realm = R_F5C7, .nv = 3,
    .v = {
        { "W", "work function", "J", 0.0, 0 },
        { "h", "Planck's constant", "J s", CONST_H_PLANCK, 1 },
        { "f₀", "threshold frequency", "Hz", 0.0, 0 }
    },
    .work = {
        "W = h·f₀|W = ([h])([f₀])",
        "h = W/f₀|h = [W]/([f₀])",
        "f₀ = W/h|f₀ = [W]/([h])"
    },
    .solve = sol_workfn
},
{
    .name = "Einstein's photoelectric equation",
    .eq = "h·f = W + ½·m·v²max",
    .meaning = "Photon energy splits into escaping the metal and the kinetic energy of the electron.",
    .usage = "Use to find the maximum speed of photoelectrons, the work function, or the threshold frequency.",
    .conditions = "Single photon absorbed by a single electron; v(max) is the fastest electron.",
    .note = "hf must exceed W, otherwise nothing is emitted. The ½mv² term is the maximum kinetic energy, not the average.",
    .rearr = "K(max) = hf − W      v(max) = √(2(hf − W)/m)",
    .realm = R_F5C7, .nv = 5,
    .v = {
        { "f", "frequency of the light", "Hz", 0.0, 0 },
        { "W", "work function", "J", 0.0, 0 },
        { "m", "mass of an electron", "kg", 0.0, 0 },
        { "v", "maximum speed of the electron", "m s⁻¹", 0.0, 0 },
        { "h", "Planck's constant", "J s", CONST_H_PLANCK, 1 }
    },
    .work = {
        "f = (W + ½mv²max)/h|f = ([W] + ½([m])([v]²))/([h])",
        "W = hf − ½mv²max|W = ([h])([f]) − ½([m])([v]²)",
        "m = 2(hf − W)/v²max|m = 2(([h])([f]) − [W])/([v]²)",
        "v(max) = √(2(hf − W)/m)|v = √(2(([h])([f]) − [W])/[m])",
        "h = (W + ½mv²max)/f|h = ([W] + ½([m])([v]²))/([f])"
    },
    .solve = sol_photo
}

};

const int FORMULA_COUNT = (int)(sizeof FORMULAS / sizeof FORMULAS[0]);

/* =====================================================================
   the answer

   Turning a number into something that reads like physics: 2.5, 20,
   or 6.63×10⁻³⁴ when the quantity is very small.
   ===================================================================== */

static void scSuperscript(int exp, char *out, size_t n)
{
    static const char *digits[10] = {
        "⁰", "¹", "²", "³", "⁴", "⁵", "⁶", "⁷", "⁸", "⁹"
    };
    char tmp[16];
    size_t o = 0;

    snprintf(tmp, sizeof tmp, "%d", exp);

    for (int i = 0; tmp[i] != '\0' && o + 4 < n; i++)
    {
        if (tmp[i] == '-')
        {
            memcpy(out + o, "⁻", 3);
            o += 3;
        }
        else if (tmp[i] >= '0' && tmp[i] <= '9')
        {
            const char *d = digits[tmp[i] - '0'];
            size_t len = strlen(d);

            memcpy(out + o, d, len);
            o += len;
        }
    }

    out[o] = '\0';
}

void numToText(double v, char *out, size_t n)
{
    double a;

    if (v == 0.0)
        v = 0.0;

    a = v < 0.0 ? -v : v;

    if (a != 0.0 && (a >= 1.0e5 || a < 1.0e-3))
    {
        char tmp[48];
        char *e;
        char mant[48];
        char expPart[24];
        int  exp;

        snprintf(tmp, sizeof tmp, "%.3e", v);

        e = strchr(tmp, 'e');
        if (e == NULL)
        {
            snprintf(out, n, "%s", tmp);
            return;
        }

        *e = '\0';
        snprintf(mant, sizeof mant, "%s", tmp);
        exp = (int)strtol(e + 1, NULL, 10);

        if (strchr(mant, '.') != NULL)
        {
            size_t len = strlen(mant);

            while (len > 0 && mant[len - 1] == '0')
                mant[--len] = '\0';
            if (len > 0 && mant[len - 1] == '.')
                mant[--len] = '\0';
        }

        scSuperscript(exp, expPart, sizeof expPart);
        snprintf(out, n, "%s×10%s", mant, expPart);
        return;
    }

    snprintf(out, n, "%.4g", v);
}

static int scFindSymbol(const Formula *f, const char *sym, size_t len)
{
    for (int i = 0; i < f->nv; i++)
        if (strlen(f->v[i].sym) == len && strncmp(f->v[i].sym, sym, len) == 0)
            return i;

    return -1;
}

void fillTemplate(const char *tmpl, const Formula *f, const double *x,
                  char *out, size_t n)
{
    size_t o = 0;

    if (n == 0)
        return;

    while (*tmpl != '\0' && o + 1 < n)
    {
        if (*tmpl == '[')
        {
            const char *close = strchr(tmpl + 1, ']');

            if (close != NULL && (size_t)(close - tmpl - 1) < 12)
            {
                int idx = scFindSymbol(f, tmpl + 1, (size_t)(close - tmpl - 1));

                if (idx >= 0)
                {
                    char num[48];
                    int  squared = (close[1] == '\xC2' &&
                                    (close[2] == '\xB2' || close[2] == '\xB3'));

                    numToText(x[idx], num, sizeof num);

                    if (x[idx] < 0.0 || squared)
                        o += (size_t)snprintf(out + o, n - o, "(%s)", num);
                    else
                        o += (size_t)snprintf(out + o, n - o, "%s", num);

                    if (o >= n)
                        o = n - 1;

                    tmpl = close + 1;
                    continue;
                }
            }
        }

        out[o++] = *tmpl++;
    }

    out[o] = '\0';
}

/* ---------------------------------------------------------------------
   the card that introduces a relationship
   --------------------------------------------------------------------- */

void showFormulaCard(const Formula *f)
{
    printf("\n  ");
    scSet(C_BOLD);
    scSet(C_WHITE);
    printf("%s\n", f->name);
    scSet(C_PLAIN);

    printf("  ");
    scSet(C_CYAN);
    printf("%s\n", f->eq);
    scSet(C_PLAIN);

    printf("\n");
    scWrap(f->meaning, 2, 62);

    if (f->usage != NULL && f->usage[0] != '\0')
    {
        printf("\n");
        scWrap(f->usage, 2, 62);
    }

    if (f->conditions != NULL && f->conditions[0] != '\0')
    {
        printf("\n  ");
        scSet(C_DIM);
        printf("Applies\n");
        scSet(C_PLAIN);
        scWrap(f->conditions, 4, 58);
    }

    if (f->note != NULL && f->note[0] != '\0')
    {
        printf("\n  ");
        scSet(C_YELLOW);
        printf("Watch\n");
        scSet(C_PLAIN);
        scWrap(f->note, 4, 58);
    }

    if (f->rearr != NULL && f->rearr[0] != '\0')
    {
        printf("\n  ");
        scSet(C_DIM);
        printf("Rearranged\n");
        scSet(C_PLAIN);
        printf("    ");
        scSet(C_DIM);
        printf("%s\n", f->rearr);
        scSet(C_PLAIN);
    }
}

/* ---------------------------------------------------------------------
   the working, line by line
   --------------------------------------------------------------------- */

void showWorking(const Formula *f, int target, const double *x)
{
    const char *tmpl = f->work[target];
    char block[512];
    char line[512];
    int  steps = 0;

    printf("\n");
    scSet(C_DIM);
    printf("  working\n");
    scSet(C_PLAIN);

    if (tmpl == NULL)
    {
        printf("    %s = %s\n", f->v[target].sym, f->eq);
    }
    else
    {
        const char *p;

        fillTemplate(tmpl, f, x, block, sizeof block);
        p = block;

        while (*p != '\0')
        {
            size_t len = 0;

            while (p[len] != '\0' && p[len] != '|' && len + 1 < sizeof line)
                len++;

            memcpy(line, p, len);
            line[len] = '\0';

            if (len > 0)
            {
                printf("    %s\n", line);
                steps++;
            }

            p += len;
            if (*p == '|')
                p++;
        }
    }

    if (steps == 0)
        printf("    %s = %s\n", f->v[target].sym, f->eq);

    {
        char num[48];

        numToText(x[target], num, sizeof num);

        printf("\n  ");
        scSet(C_GREEN);
        scSet(C_BOLD);
        if (f->v[target].unit != NULL && f->v[target].unit[0] != '\0')
            printf("%s = %s %s\n", f->v[target].sym, num, f->v[target].unit);
        else
            printf("%s = %s\n", f->v[target].sym, num);
        scSet(C_PLAIN);
    }
}

/* solve, given a full set of numbers; 1 on success */
int solveWith(const Formula *f, int target, const double *given)
{
    double x[PH_MAXV];
    char   err[192];

    for (int i = 0; i < PH_MAXV; i++)
        x[i] = (i < f->nv) ? given[i] : 0.0;

    if (!f->solve(target, x, err, sizeof err))
    {
        scSet(C_RED);
        printf("\n  cannot solve: %s\n", err);
        scSet(C_PLAIN);
        return 0;
    }

    showWorking(f, target, x);

    if (x[target] < 0.0)
    {
        printf("\n  ");
        scSet(C_YELLOW);
        printf("negative answer — check the direction convention, or whether\n");
        printf("  these values can all be true at once.\n");
        scSet(C_PLAIN);
    }

    return 1;
}

/* =====================================================================
   the screen

   Everything the student sees passes through here, so the rest of the
   program never has to think about colour, width or wrapping.
   ===================================================================== */

static int  scColour = 1;
static int  scAtEof  = 0;
static int  scQuit   = 0;

void scInit(int colour)
{
    scColour = colour;
}

void scSet(Colour c)
{
    if (!scColour)
        return;

    switch (c)
    {
    case C_DIM:    fputs("\033[2m", stdout);  break;
    case C_BOLD:   fputs("\033[1m", stdout);  break;
    case C_CYAN:   fputs("\033[36m", stdout); break;
    case C_GREEN:  fputs("\033[32m", stdout); break;
    case C_RED:    fputs("\033[31m", stdout); break;
    case C_YELLOW: fputs("\033[33m", stdout); break;
    case C_WHITE:  fputs("\033[97m", stdout); break;
    default:       fputs("\033[0m", stdout);  break;
    }
}

void scClear(void)
{
    if (scColour)
        fputs("\033[2J\033[H", stdout);
}

int scWidth(const char *s)
{
    int w = 0;

    for (const unsigned char *p = (const unsigned char *)s; *p != '\0'; p++)
        if (*p < 0x80 || *p >= 0xC0)
            w++;

    return w;
}

void scPad(const char *s, int width)
{
    int w = scWidth(s);

    fputs(s, stdout);

    for (int i = w; i < width; i++)
        putchar(' ');
}

int scQuitRequested(void)
{
    return scQuit;
}

void scRequestQuit(void)
{
    scQuit = 1;
}

void scRule(void)
{
    scSet(C_DIM);
    printf("  ");
    for (int i = 0; i < 64; i++)
        fputs("─", stdout);        /* box-drawing light horizontal */
    scSet(C_PLAIN);
    putchar('\n');
}

void scThinRule(void)
{
    scSet(C_DIM);
    printf("  ");
    for (int i = 0; i < 64; i++)
        putchar('.');
    scSet(C_PLAIN);
    putchar('\n');
}

/* print a paragraph, wrapped on spaces, never splitting a UTF-8 letter.
   startCol is the column the cursor is already sitting at; continuation
   lines fall back to restIndent, which gives a hanging indent. */
void scWrapH(const char *text, int startCol, int restIndent, int width)
{
    const char *p = text;
    int  col = startCol;
    int  fresh = 1;

    if (text == NULL)
        return;

    if (width < 20)
        width = 20;

    while (*p != '\0')
    {
        const char *q;
        int len = 0;
        int bytes;
        unsigned char c = (unsigned char)*p;

        if (c == '\n')
        {
            putchar('\n');
            for (int i = 0; i < restIndent; i++)
                putchar(' ');
            col = restIndent;
            fresh = 1;
            p++;
            continue;
        }

        if (c == ' ' || c == '\t')
        {
            p++;
            continue;
        }

        q = p;
        while (*q != '\0' && *q != ' ' && *q != '\t' && *q != '\n')
        {
            unsigned char d = (unsigned char)*q;
            int step = (d < 0x80) ? 1 : (d < 0xE0) ? 2 : (d < 0xF0) ? 3 : 4;

            q += step;
            len++;
        }

        if (!fresh)
        {
            if (col + 1 + len > width)
            {
                putchar('\n');
                for (int i = 0; i < restIndent; i++)
                    putchar(' ');
                col = restIndent;
                fresh = 1;
            }
            else
            {
                putchar(' ');
                col++;
            }
        }

        bytes = (int)(q - p);
        fwrite(p, 1, (size_t)bytes, stdout);
        col += len;
        fresh = 0;
        p = q;
    }

    putchar('\n');
}

void scWrap(const char *text, int indent, int width)
{
    int i;

    for (i = 0; i < indent; i++)
        putchar(' ');

    scWrapH(text, indent, indent, width);
}

void scLabel(const char *label, const char *value, int indent)
{
    for (int i = 0; i < indent; i++)
        putchar(' ');

    scSet(C_DIM);
    printf("%-14s", label);
    scSet(C_PLAIN);
    printf("%s\n", value != NULL ? value : "");
}

int scEof(void)
{
    return scAtEof;
}

int scReadLine(char *buf, size_t n)
{
    size_t len;

    if (buf == NULL || n == 0)
        return 0;

    if (fgets(buf, (int)n, stdin) == NULL)
    {
        scAtEof = 1;
        buf[0] = '\0';
        return 0;
    }

    len = strlen(buf);
    while (len > 0 && (buf[len - 1] == '\n' || buf[len - 1] == '\r'))
        buf[--len] = '\0';

    return 1;
}

void scPause(void)
{
    char buf[64];

    if (scAtEof)
        return;

    printf("\n");
    scSet(C_DIM);
    printf("  enter ");
    scSet(C_PLAIN);
    fflush(stdout);
    scReadLine(buf, sizeof buf);
    putchar('\n');
}

int scReadInt(int lo, int hi)
{
    char buf[64];

    for (;;)
    {
        char *end = NULL;
        long  v;

        if (!scReadLine(buf, sizeof buf))
            return -1;

        if (buf[0] == '\0')
            return -1;                      /* blank means back */

        if (buf[0] == 'q' || buf[0] == 'Q')
        {
            scQuit = 1;
            return -1;
        }

        v = strtol(buf, &end, 10);

        if (end == buf || (end != NULL && *end != '\0'))
        {
            scSet(C_DIM);
            printf("  not a number — try again: ");
            scSet(C_PLAIN);
            continue;
        }

        if (v < lo || v > hi)
        {
            scSet(C_DIM);
            printf("  between %d and %d — try again: ", lo, hi);
            scSet(C_PLAIN);
            continue;
        }

        return (int)v;
    }
}

int scAskNumber(const char *label, const char *unit, double def,
                int hasDef, double *out)
{
    char buf[128];

    for (;;)
    {
        char *end = NULL;

        printf("  ");
        scSet(C_DIM);
        printf("%s", label);
        scSet(C_PLAIN);

        if (unit != NULL && unit[0] != '\0')
        {
            scSet(C_DIM);
            printf("  (%s)", unit);
            scSet(C_PLAIN);
        }

        if (hasDef)
        {
            char d[48];

            numToText(def, d, sizeof d);
            scSet(C_DIM);
            printf("  [%s]", d);
            scSet(C_PLAIN);
        }

        scSet(C_DIM);
        printf("  > ");
        scSet(C_PLAIN);
        fflush(stdout);

        if (!scReadLine(buf, sizeof buf))
            return 0;

        if (buf[0] == '\0')
        {
            if (hasDef)
            {
                *out = def;
                return 1;
            }
            return 0;
        }

        if (strcmp(buf, "?") == 0 || strcmp(buf, "back") == 0)
            return 0;

        *out = strtod(buf, &end);

        if (*out != *out || *out > 1.0e300 || *out < -1.0e300)
        {
            scSet(C_RED);
            printf("  that number is out of range for this calculator\n");
            scSet(C_PLAIN);
            continue;
        }

        if (end == buf)
        {
            scSet(C_RED);
            printf("  that is not a number\n");
            scSet(C_PLAIN);
            continue;
        }

        while (end != NULL && (*end == ' ' || *end == '\t'))
            end++;

        if (end != NULL && *end != '\0')
        {
            scSet(C_RED);
            printf("  numbers only, please\n");
            scSet(C_PLAIN);
            continue;
        }

        putchar('\n');
        return 1;
    }
}

/* =====================================================================
   the notes behind the numbers

   One card per chapter. Written for the night before the paper: what
   the chapter is really about, the facts that get marked, and the three
   mistakes that cost the most.
   ===================================================================== */

const NoteCard NOTES[R_COUNT] = {

/* Form 4 · Chapter 1 · Measurement */
{
    "A measurement is a number, a unit, and an admission of doubt.",
    {
        "Base quantities: length (m), mass (kg), time (s), temperature (K), \
current (A). Every other quantity is built from these.",
        "Derived units follow the algebra: speed m s⁻¹, force kg m s⁻² = N, \
pressure N m⁻² = Pa, work N m = J.",
        "Read a ruler or vernier to the smallest division, then add one \
estimated digit. That extra digit is what 'precision' means.",
        "Accuracy is closeness to the true value. Precision is closeness of \
repeated readings to each other. They are not the same thing.",
        "A zero error shifts every reading by the same amount. Check the \
vernier or micrometer against its closed jaws before you trust it.",
        "On a graph, the gradient is Δy/Δx taken over the widest triangle \
you can draw, and the intercept is read where the line crosses the axis.",
        "Uncertainty of a single reading is half the smallest division; for \
repeated readings use half the range."
    },
    {
        "Do not tidy 2.50 into 2.5. The trailing zero is a real digit and \
it carries the precision.",
        "Random error scatters above and below and averages out; systematic \
error pulls every reading the same way and does not.",
        "When the question says 'suitable instrument', name it and give its \
precision — a metre rule to 0.1 cm, a vernier to 0.01 cm."
    }
},

/* Form 4 · Chapter 2 · Force and Motion I */
{
    "Motion is three graphs and three equations, and they say the same thing.",
    {
        "Distance and speed are scalars. Displacement and velocity carry \
direction, and the sign is part of the answer.",
        "For constant acceleration only: v = u + at, s = ut + ½at², \
v² = u² + 2as.",
        "The gradient of a velocity–time graph is acceleration; the area \
under it is displacement.",
        "Newton's second law uses the resultant force: F = ma. Draw the \
arrows before you write the equation.",
        "Momentum p = mv. Impulse Ft = mv − mu, and it equals the change in \
momentum, not the momentum itself.",
        "Free fall is constant acceleration g = 9.81 m s⁻² downwards, with \
air resistance ignored.",
        "Weight is a force, W = mg; mass is not."
    },
    {
        "A ball thrown up slows at g and speeds up coming down at g. If up \
is positive, a = −g for the whole flight — choose once and keep it.",
        "s = ut + ½at² measures from where the body was at t = 0. If it \
started earlier, your s is not the total distance.",
        "Deceleration is a negative acceleration, not a negative speed."
    }
},

/* Form 4 · Chapter 3 · Gravitation */
{
    "Gravity is an inverse-square conversation between two masses.",
    {
        "F = Gm₁m₂/r², with G = 6.67×10⁻¹¹ N m² kg⁻² and r measured from \
centre to centre.",
        "Doubling r divides the force by four. Tripling r divides it by nine.",
        "Field strength at a distance: g = GM/r². It weakens with height, \
which is why satellites far out move slowly.",
        "Kepler's third law: T² is proportional to a³, so T²/a³ is the same \
for every planet around one star.",
        "A satellite stays up when its orbital speed supplies exactly the \
centripetal force: v = √(GM/(R + h)).",
        "Geostationary means a 24-hour period, above the equator, moving \
with the Earth — three conditions, all needed.",
        "Escape velocity v = √(2GM/R) is the speed at which kinetic energy \
equals the depth of the gravitational well."
    },
    {
        "r is never the height above the surface — add the planet's radius.",
        "G and g are different letters and different things; do not \
substitute one for the other.",
        "Keep masses in kg and distances in m; a km left unconverted is the \
most common lost mark in this chapter."
    }
},

/* Form 4 · Chapter 4 · Heat */
{
    "Heat is energy in transit; temperature is the average kinetic \
energy it leaves behind.",
    {
        "Two bodies in thermal equilibrium have equal temperature and zero \
net heat flow. Heat still crosses both ways — equally.",
        "Q = mcθ raises the temperature of a mass. Q = ml changes its state \
at constant temperature.",
        "Specific heat capacity is per kilogram: the energy to lift 1 kg by \
1 °C. Heat capacity is for the whole object.",
        "Boyle: P₁V₁ = P₂V₂ at constant temperature. Charles: V₁/T₁ = V₂/T₂ \
at constant pressure. Pressure law: P₁/T₁ = P₂/T₂ at constant volume.",
        "All three gas laws need kelvin. T(K) = θ(°C) + 273.",
        "Heat lost by the hot body equals heat gained by the cold one, only \
when the container is insulated and nothing escapes.",
        "A mercury thermometer is read against two fixed points: 0 °C at \
ice, 100 °C at steam. Interpolate between them."
    },
    {
        "Never put θ into Q = ml. During a change of state the temperature \
does not move.",
        "A large mass at a low temperature can hold more energy than a small \
mass that is hotter.",
        "For a gas law question, write the kelvin values down first, before \
any algebra."
    }
},

/* Form 4 · Chapter 5 · Waves */
{
    "A wave carries energy and information, never matter.",
    {
        "v = fλ, and f = 1/T. Frequency is set by the source; it does not \
change when the wave enters a new medium.",
        "Transverse: vibration across the direction of travel. Longitudinal: \
vibration along it, in compressions and rarefactions.",
        "Amplitude is the maximum displacement from rest; wavelength is the \
distance between two points in phase.",
        "Refraction happens because the speed changes. Since f is fixed, \
λ must change with it.",
        "Diffraction is most obvious when the gap is about the same size as \
the wavelength, or smaller.",
        "Interference needs two coherent sources: same frequency, constant \
phase difference.",
        "Damping removes energy, so amplitude falls while the period stays \
almost the same. Resonance is driving at the natural frequency."
    },
    {
        "Do not say the frequency changes when a wave slows down. It does \
not — the wavelength does.",
        "Amplitude never affects speed or frequency.",
        "Two sources are not coherent just because they are loud; they must \
share a frequency and a fixed phase relationship."
    }
},

/* Form 4 · Chapter 6 · Light and Optics */
{
    "Light bends because it slows, and lenses are just careful bends.",
    {
        "Refractive index n = sin i / sin r = c/v = real depth / apparent \
depth.",
        "Total internal reflection needs two things at once: light going \
from denser to less dense, and the angle of incidence above the \
critical angle c, where sin c = 1/n.",
        "Thin lens: 1/f = 1/u + 1/v. Magnification m = v/u = hᵢ/hₒ.",
        "Power P = 1/f with f in metres. Convex is positive, concave is \
negative.",
        "Signs: real image distances positive, virtual negative; convex \
focal length positive, concave negative.",
        "A concave lens always gives a virtual, upright, diminished image. \
A convex lens depends on where the object stands.",
        "Draw two rays: parallel-then-through-focus, and through-centre-\
undeviated. Where they meet is the image."
    },
    {
        "n is always greater than 1; an answer below 1 means the fraction \
was upside down.",
        "A negative image distance is not an error — it means the image is \
virtual and on the same side as the object.",
        "Convert centimetres to metres before P = 1/f, or your dioptre will \
be out by a hundred."
    }
},

/* Form 5 · Chapter 1 · Force and Motion II */
{
    "Forces are arrows: add them head to tail, or split them into parts.",
    {
        "Resolve before you add: Fx = F cos θ, Fy = F sin θ, with θ measured \
from the horizontal.",
        "Equilibrium means the resultant is zero — the force triangle closes.",
        "Friction opposes relative motion, not motion itself. At the point \
of slipping, F = μN.",
        "Work W = Fs cos θ. It is zero when the force is perpendicular to \
the displacement.",
        "Energy: kinetic ½mv², gravitational mgh, elastic ½kx² or ½Fx.",
        "Power P = W/t, and for a body moving at constant speed P = Fv.",
        "Momentum is conserved when no external force acts. Kinetic energy \
is conserved only in an elastic collision."
    },
    {
        "Hooke's law F = kx needs x in metres; a spring constant in N m⁻¹ \
is meaningless against centimetres.",
        "Momentum is a vector: a body reversing direction changes sign, not \
just speed.",
        "In an inelastic collision momentum survives but kinetic energy does \
not — do not set them equal."
    }
},

/* Form 5 · Chapter 2 · Pressure */
{
    "Pressure is force spread thin, and in a liquid it grows with depth.",
    {
        "P = F/A in pascals. One pascal is one newton per square metre.",
        "In a liquid P = hρg: depth, density and gravity, and nothing else. \
The shape of the container does not matter.",
        "Atmospheric pressure is about 1.0×10⁵ Pa, which holds up 76 cm of \
mercury or about 10 m of water.",
        "Pascal's principle: pressure applied to a trapped liquid is \
transmitted undiminished, so F₁/A₁ = F₂/A₂ in a hydraulic press.",
        "Archimedes: the upthrust equals the weight of fluid displaced, so \
a floating body displaces its own weight.",
        "Bernoulli: where a fluid moves faster, its pressure is lower."
    },
    {
        "h is vertical depth below the surface, not the length of a slanted \
tube.",
        "A wider tank does not give greater pressure at the same depth.",
        "Water is 1000 kg m⁻³, not 1 g cm⁻³, when you work in SI."
    }
},

/* Form 5 · Chapter 3 · Electricity */
{
    "Charge is conserved, energy per charge is what we call voltage, and \
resistance is the toll.",
    {
        "I = Q/t, so Q = It. One electron carries 1.6×10⁻¹⁹ C.",
        "Voltage is energy per charge: V = W/Q. EMF is the energy given per \
coulomb by the source; potential difference is the energy taken per \
coulomb by a component.",
        "Ohm's law V = IR holds for a conductor at constant temperature. \
A filament lamp is not ohmic.",
        "Series: one path, same current, voltages add, resistances add.",
        "Parallel: same voltage, currents add, and 1/R adds.",
        "Power P = VI = I²R = V²/R. Energy E = Pt, and household bills use \
the kilowatt-hour.",
        "Resistance of a wire R = ρl/A: longer is worse, thicker is better."
    },
    {
        "Current is not used up as it goes round. It is the same before and \
after every component in series.",
        "An ammeter goes in series with low resistance; a voltmeter goes in \
parallel with high resistance.",
        "kWh measures energy, kW measures power. A 1 kW heater for 2 hours is \
2 kWh, not 2 kW."
    }
},

/* Form 5 · Chapter 4 · Electromagnetism */
{
    "A current makes a magnetic field, and a changing field makes a current.",
    {
        "Right-hand grip rule: thumb along the current, fingers curl the way \
the field goes.",
        "A current-carrying wire in a field feels F = BIl sin θ; the force is \
greatest when the wire is perpendicular to the field and zero when it \
is parallel.",
        "A moving charge feels F = Bqv. Its path curves into a circle because \
the force is always perpendicular to the velocity.",
        "Fleming's left hand gives the motor effect; the right hand gives the \
generator effect.",
        "Faraday: the induced EMF is proportional to the rate of change of \
magnetic flux. Lenz: the induced current opposes the change that made \
it.",
        "Transformer: Vₛ/Vₚ = Nₛ/Nₚ. For an ideal transformer VₚIₚ = VₛIₛ, \
so stepping voltage up steps current down."
    },
    {
        "Lenz's law is conservation of energy wearing a disguise — say that \
in the explanation, not just 'it opposes'.",
        "A transformer needs a changing flux, so it works only with \
alternating current.",
        "sin θ uses the angle between the wire and the field, not with the \
normal."
    }
},

/* Form 5 · Chapter 5 · Electronics */
{
    "No formula is prescribed here: this chapter is marked on description \
and reasoning.",
    {
        "Thermionic emission: a heated metal surface releases electrons. \
Rate rises with temperature, surface area and the choice of metal.",
        "An electron gun accelerates those electrons with a high voltage; \
they then travel in a beam.",
        "In a cathode-ray oscilloscope the Y-plates move the trace up and \
down, the time-base sweeps it across, and the Y-gain sets the scale.",
        "A diode conducts when forward biased and blocks when reverse \
biased, which is what makes rectification possible.",
        "Half-wave rectification uses one diode; full-wave uses a bridge of \
four.",
        "A transistor works as a switch: a small base current controls a \
much larger collector current.",
        "Logic gates: NOT inverts, AND needs both, OR needs either, NAND and \
NOR are their negations."
    },
    {
        "Say 'forward biased' explicitly when you explain conduction; the \
mark is for the direction, not the word 'conducts'.",
        "On a CRO, the time-base controls horizontal speed and the Y-gain \
controls vertical size. Do not mix them up.",
        "When a question asks for a truth table, fill every row — a partial \
table scores partial marks only."
    }
},

/* Form 5 · Chapter 6 · Nuclear Physics */
{
    "Unstable nuclei settle down at random, and the missing mass becomes \
energy.",
    {
        "Nucleon number A = protons + neutrons; proton number Z = protons. \
Isotopes share Z and differ in A.",
        "Alpha is a helium nucleus: A falls by 4, Z falls by 2. Beta is an \
electron: A unchanged, Z rises by 1. Gamma changes neither.",
        "Half-life is the time for half the undecayed nuclei to decay. \
After n half-lives, N = N₀ (½)ⁿ.",
        "The count rate follows the same halving rule, which is how \
archaeology dates wood from its carbon-14 activity.",
        "Mass defect is the mass that disappears in a reaction; E = mc² \
turns it into energy.",
        "1 u = 1.66×10⁻²⁷ kg, so an atomic mass in u becomes kilograms by \
multiplying.",
        "Fission splits a heavy nucleus and releases neutrons; fusion joins \
light ones and needs enormous temperature."
    },
    {
        "Half-life does not halve the mass you can see — it halves the \
number of undecayed nuclei.",
        "Mass defect is before minus after, not the mass of the uranium.",
        "In a decay equation the nucleon numbers and the proton numbers must \
balance on both sides separately."
    }
},

/* Form 5 · Chapter 7 · Quantum Physics */
{
    "Light arrives in packets, and one electron can only take one packet.",
    {
        "A photon carries E = hf = hc/λ, with h = 6.63×10⁻³⁴ J s. Its \
momentum is p = h/λ.",
        "De Broglie: any particle with momentum has a wavelength λ = h/mv, \
which is why a cricket ball's wave is undetectable.",
        "A beam of n photons per second carries power P = nhf.",
        "The photoelectric effect happens only above a threshold frequency \
f₀, however bright the light.",
        "Work function W = hf₀ is the minimum energy to free an electron; \
the rest becomes kinetic energy: hf = W + K(max).",
        "Brightness sets the number of photons, so it sets the current. \
Frequency sets each photon's energy, so it sets K(max).",
        "Graph of K(max) against f: gradient h, intercept −W, and the \
threshold frequency where it crosses the axis."
    },
    {
        "Bright red light never ejects electrons from a metal whose \
threshold is in the ultraviolet, no matter how intense it is.",
        "K(max) does not change when intensity changes — only the number of \
electrons, and therefore the current, changes.",
        "Convert nanometres to metres before dividing by λ, or hc/λ will be \
out by a factor of a billion."
    }
}

};

/* =====================================================================
   the question bank

   Written for this app in the SPM style: one mark, four options, no
   trick arithmetic. Every numeric answer was computed rather than
   typed, and the explanation shows the working the marker expects.
   ===================================================================== */

const Question QUESTIONS[] = {
{
    "Which of these is a base quantity in the SI system?",
    {
        "Temperature",
        "Force",
        "Pressure",
        "Velocity",
    },
    0, 0, 1,
    "Temperature is one of the seven base quantities. Force, pressure and velocity are all built from length, mass and time."
},
{
    "The pascal, expressed in base SI units, is",
    {
        "kg m² s⁻²",
        "kg m⁻² s⁻³",
        "kg m⁻¹ s⁻²",
        "kg m s⁻²",
    },
    2, 0, 2,
    "Pressure is force over area: (kg m s⁻²) / m² = kg m⁻¹ s⁻²."
},
{
    "A vernier caliper has a smallest division of 0.01 cm. The uncertainty of a single reading is best stated as",
    {
        "±0.05 cm",
        "±0.005 cm",
        "±0.01 cm",
        "±0.1 cm",
    },
    1, 0, 2,
    "For a single reading the uncertainty is half the smallest division, so 0.01 / 2 = 0.005 cm."
},
{
    "A micrometer screw gauge that reads 0.02 mm when its jaws are closed is used for a whole experiment. This is",
    {
        "a parallax error, and it disappears if you look straight on",
        "a random error, and it averages out over many readings",
        "a systematic error, and it can be removed by subtracting 0.02 mm from every reading",
        "not an error at all, because the instrument still works",
    },
    2, 0, 2,
    "A zero error shifts every reading by the same amount, which is the signature of a systematic error. Repeat readings will not remove it."
},
{
    "A velocity–time graph is a straight line from (0 s, 2 m s⁻¹) to (5 s, 12 m s⁻¹). The acceleration is",
    {
        "2.8 m s⁻²",
        "0.5 m s⁻²",
        "2 m s⁻²",
        "2.4 m s⁻²",
    },
    2, 0, 2,
    "Acceleration is the gradient: (12 − 2) / (5 − 0) = 2.0 m s⁻²."
},
{
    "A car starts from rest and accelerates at 2.0 m s⁻² for 5.0 s. Its final velocity is",
    {
        "2.5 m s⁻¹",
        "10 m s⁻¹",
        "50 m s⁻¹",
        "7 m s⁻¹",
    },
    1, 1, 1,
    "v = u + at = 0 + (2.0)(5.0) = 10 m s⁻¹."
},
{
    "A car travelling at 20 m s⁻¹ brakes to rest in 50 m. Its acceleration is",
    {
        "-0.4 m s⁻²",
        "-2 m s⁻²",
        "-8 m s⁻²",
        "-4 m s⁻²",
    },
    3, 1, 2,
    "v² = u² + 2as gives a = (0 − 20²)/(2 × 50) = −400/100 = −4.0 m s⁻². The minus sign means it opposes the motion."
},
{
    "A stone is dropped from rest and falls for 3.0 s. Take g = 9.81 m s⁻² and ignore air resistance. It has fallen",
    {
        "14.7 m",
        "29.4 m",
        "44.1 m",
        "88.3 m",
    },
    2, 1, 2,
    "s = ut + ½at² = 0 + ½(9.81)(3.0²) = 44.1 m."
},
{
    "A 1200 kg car moves at 15 m s⁻¹. Its momentum is",
    {
        "80 kg m s⁻¹",
        "1.8×10⁴ kg m s⁻¹",
        "1800 kg m s⁻¹",
        "3.6×10⁴ kg m s⁻¹",
    },
    1, 1, 2,
    "p = mv = (1200)(15) = 1.8×10⁴ kg m s⁻¹."
},
{
    "A 0.50 kg ball hits a wall at 8.0 m s⁻¹ and rebounds at 6.0 m s⁻¹ along the same line. The impulse on the ball is",
    {
        "4 N s",
        "7 N s",
        "3 N s",
        "1 N s",
    },
    1, 1, 3,
    "Impulse = change in momentum = m(v − u) = 0.50(6.0 − (−8.0)) = 7.0 N s. The reversal makes the change 14 m s⁻¹, not 2 m s⁻¹."
},
{
    "Two masses of 50 kg and 80 kg are 2.0 m apart. The gravitational force between them is",
    {
        "1.33×10⁻⁷ N",
        "6.67×10⁻⁸ N",
        "3.34×10⁻⁸ N",
        "2.67×10⁻⁷ N",
    },
    1, 2, 1,
    "F = Gm₁m₂/r² = (6.67×10⁻¹¹)(50)(80)/(2.0²) = 6.67×10⁻⁸ N."
},
{
    "If the distance between two masses is doubled while the masses stay the same, the gravitational force becomes",
    {
        "twice its original value",
        "half of its original value",
        "one quarter of its original value",
        "four times its original value",
    },
    2, 2, 1,
    "F is inversely proportional to r². Doubling r multiplies the force by 1/2² = 1/4."
},
{
    "At a height where the distance from the Earth's centre is twice the Earth's radius, the gravitational field strength is",
    {
        "2.45 N kg⁻¹",
        "1.23 N kg⁻¹",
        "19.6 N kg⁻¹",
        "4.91 N kg⁻¹",
    },
    0, 2, 2,
    "g = GM/r², so doubling r divides g by four: 9.81 / 4 = 2.45 N kg⁻¹."
},
{
    "A satellite orbits at 6.97×10⁶ m from the Earth's centre. Take GM = 3.98×10¹⁴ m³ s⁻². Its orbital speed is",
    {
        "1.07×10⁴ m s⁻¹",
        "2390 m s⁻¹",
        "1×10⁴ m s⁻¹",
        "7557 m s⁻¹",
    },
    3, 2, 3,
    "v = √(GM/r) = √(3.98×10¹⁴ / 6.97×10⁶) = 7.56×10³ m s⁻¹."
},
{
    "Mars has mass 6.39×10²³ kg and radius 3.37×10⁶ m. Its escape velocity is",
    {
        "1.01×10⁴ m s⁻¹",
        "3556 m s⁻¹",
        "2515 m s⁻¹",
        "5029 m s⁻¹",
    },
    3, 2, 3,
    "v = √(2GM/R) = √(2 × 6.67×10⁻¹¹ × 6.39×10²³ / 3.37×10⁶) = 5.03×10³ m s⁻¹."
},
{
    "3.0 kg of a metal absorbs 9.45×10⁴ J and rises from 28 °C to 63 °C. Its specific heat capacity is",
    {
        "500 J kg⁻¹ °C⁻¹",
        "2700 J kg⁻¹ °C⁻¹",
        "346 J kg⁻¹ °C⁻¹",
        "900 J kg⁻¹ °C⁻¹",
    },
    3, 3, 2,
    "c = Q/(mθ) = 9.45×10⁴ / (3.0 × 35) = 900 J kg⁻¹ °C⁻¹."
},
{
    "A 1.5 kW heater raises the temperature of 0.50 kg of water by 50 °C in 70 s. The specific heat capacity of the water is",
    {
        "60 J kg⁻¹ °C⁻¹",
        "2.1×10⁵ J kg⁻¹ °C⁻¹",
        "2100 J kg⁻¹ °C⁻¹",
        "4200 J kg⁻¹ °C⁻¹",
    },
    3, 3, 2,
    "Energy supplied = Pt = 1500 × 70 = 1.05×10⁵ J. c = Q/(mθ) = 1.05×10⁵ / (0.50 × 50) = 4200 J kg⁻¹ °C⁻¹."
},
{
    "The specific latent heat of fusion of ice is 3.36×10⁵ J kg⁻¹. The heat needed to melt 0.50 kg of ice at 0 °C is",
    {
        "3.36×10⁵ J",
        "2.1×10⁵ J",
        "1.68×10⁵ J",
        "8.4×10⁴ J",
    },
    2, 3, 2,
    "Q = ml = (0.50)(3.36×10⁵) = 1.68×10⁵ J. No temperature change, so mcθ does not appear."
},
{
    "A tyre holds air at 230 kPa when the temperature is 27 °C. At constant volume, the pressure at 57 °C is",
    {
        "23 kPa",
        "209 kPa",
        "253 kPa",
        "486 kPa",
    },
    2, 3, 2,
    "The pressure law needs kelvin: 300 K and 330 K. P₂ = P₁T₂/T₁ = 230 × 330/300 = 253 kPa."
},
{
    "A gas at 100 kPa occupies 600 cm³. At constant temperature it is compressed to 200 cm³. Its new pressure is",
    {
        "33.3 kPa",
        "300 kPa",
        "200 kPa",
        "150 kPa",
    },
    1, 3, 2,
    "Boyle's law: P₁V₁ = P₂V₂, so P₂ = 100 × 600/200 = 300 kPa. The volume fell to a third, so the pressure tripled."
},
{
    "A wave has a period of 0.25 s. Its frequency is",
    {
        "4 Hz",
        "2.5 Hz",
        "8 Hz",
        "0.25 Hz",
    },
    0, 4, 1,
    "f = 1/T = 1/0.25 = 4.0 Hz."
},
{
    "A wave of frequency 50 Hz travels with wavelength 4.0 m. Its speed is",
    {
        "400 m s⁻¹",
        "200 m s⁻¹",
        "0.08 m s⁻¹",
        "12.5 m s⁻¹",
    },
    1, 4, 1,
    "v = fλ = 50 × 4.0 = 200 m s⁻¹."
},
{
    "A water wave passes from deep water into shallow water. Which statement is correct?",
    {
        "The frequency falls, the speed stays the same and the wavelength shortens",
        "The wavelength stays the same and the frequency rises",
        "The frequency stays the same, the speed rises and the wavelength lengthens",
        "The frequency stays the same, the speed falls and the wavelength shortens",
    },
    3, 4, 2,
    "Frequency is fixed by the source. In shallower water the wave slows, so v = fλ forces λ to shorten."
},
{
    "Diffraction of a water wave through a gap is most noticeable when",
    {
        "the gap is much wider than the wavelength",
        "the wave is travelling fast",
        "the width of the gap is about the same as, or smaller than, the wavelength",
        "the amplitude of the wave is large",
    },
    2, 4, 2,
    "Spreading is greatest when the gap and the wavelength are comparable. A wide gap lets the wave pass almost straight through."
},
{
    "A wave completes 5 full oscillations in 1.0 s. Its period is",
    {
        "0.2 s",
        "0.5 s",
        "1 s",
        "5 s",
    },
    0, 4, 1,
    "Five cycles per second means f = 5 Hz, so T = 1/f = 0.20 s."
},
{
    "Light passes from air into glass with an angle of incidence of 45° and an angle of refraction of 30°. The refractive index is",
    {
        "1.4",
        "0.71",
        "1",
        "1.5",
    },
    0, 5, 2,
    "n = sin i / sin r = sin 45° / sin 30° = 0.7071/0.5000 = 1.41. n has no unit."
},
{
    "The refractive index of water is 1.33. Its critical angle is",
    {
        "24.4 °",
        "33 °",
        "48.8 °",
        "41.2 °",
    },
    2, 5, 2,
    "sin c = 1/n = 1/1.33 = 0.752, so c = 48.8°. Beyond this angle the light is totally internally reflected."
},
{
    "A converging lens of focal length 15 cm forms an image of an object 30 cm away. The image distance is",
    {
        "10 cm",
        "15 cm",
        "30 cm",
        "45 cm",
    },
    2, 5, 2,
    "1/v = 1/f − 1/u = 1/15 − 1/30 = 1/30, so v = 30 cm. The image is real, inverted and the same size (m = 1)."
},
{
    "A lens is labelled +5 D. It is",
    {
        "a convex lens of focal length 5 cm",
        "a convex lens of focal length 20 cm",
        "a concave lens of focal length 5 cm",
        "a concave lens of focal length 20 cm",
    },
    1, 5, 1,
    "P = 1/f with f in metres, so f = 1/5 = 0.20 m = 20 cm. A positive power means a converging, convex lens."
},
{
    "A pool is 1.20 m deep and the refractive index of water is 1.33. The apparent depth of the pool is",
    {
        "1.6 m",
        "0.6 m",
        "-0.13 m",
        "0.902 m",
    },
    3, 5, 2,
    "n = real depth / apparent depth, so apparent = 1.20/1.33 = 0.90 m. The pool looks shallower than it is."
},
{
    "A force of 50 N acts at 30° above the horizontal. Its horizontal component is",
    {
        "28.9 N",
        "50 N",
        "43.3 N",
        "25 N",
    },
    2, 6, 2,
    "Fx = F cos θ = 50 × cos 30° = 43.3 N. The vertical component would be F sin θ = 25 N."
},
{
    "A spring of spring constant 200 N m⁻¹ is stretched by 15 cm. The force in the spring is",
    {
        "3000 N",
        "15 N",
        "1333 N",
        "30 N",
    },
    3, 6, 2,
    "F = kx with x in metres: F = 200 × 0.15 = 30 N."
},
{
    "The elastic potential energy stored in that stretched spring is",
    {
        "30 J",
        "15 J",
        "2.25 J",
        "4.5 J",
    },
    2, 6, 2,
    "E = ½kx² = ½(200)(0.15²) = 2.25 J. Note the square on x."
},
{
    "A force of 20 N pulls a box 5.0 m along the floor at 60° to the horizontal. The work done is",
    {
        "100 J",
        "50 J",
        "25 J",
        "86.6 J",
    },
    1, 6, 2,
    "W = Fs cos θ = 20 × 5.0 × cos 60° = 50 J. Only the component along the motion does work."
},
{
    "A 2.0 kg trolley moving at 3.0 m s⁻¹ collides with a stationary 1.0 kg trolley and they move off together. Their common velocity is",
    {
        "2 m s⁻¹",
        "1.5 m s⁻¹",
        "3 m s⁻¹",
        "6 m s⁻¹",
    },
    0, 6, 3,
    "Momentum is conserved: (2.0)(3.0) = (3.0)v, so v = 2.0 m s⁻¹. Kinetic energy is not conserved here."
},
{
    "The pressure 3.0 m below the surface of water is",
    {
        "3000 Pa",
        "5.89×10⁴ Pa",
        "2.94×10⁴ Pa",
        "1.47×10⁴ Pa",
    },
    2, 7, 1,
    "P = hρg = (3.0)(1000)(9.81) = 2.94×10⁴ Pa. This is the pressure due to the water alone."
},
{
    "In a hydraulic press a force of 100 N acts on a piston of area 0.010 m². The force produced on a piston of area 0.50 m² is",
    {
        "500 N",
        "5000 N",
        "100 N",
        "2 N",
    },
    1, 7, 2,
    "Pascal's principle: F₁/A₁ = F₂/A₂, so F₂ = 100 × (0.50/0.010) = 5000 N. The force is multiplied, but the distance moved is not."
},
{
    "A block of volume 0.020 m³ is completely submerged in water. The upthrust on it is",
    {
        "196 N",
        "98.1 N",
        "20 N",
        "1962 N",
    },
    0, 7, 2,
    "Upthrust = weight of fluid displaced = ρVg = (1000)(0.020)(9.81) = 196 N."
},
{
    "Atmospheric pressure is often quoted as 76 cm Hg. This means",
    {
        "the atmosphere is 76 cm thick",
        "a column of mercury 76 cm high produces that pressure",
        "mercury boils at 76 °C",
        "the density of air is 76 cm⁻³",
    },
    1, 7, 2,
    "Atmospheric pressure balances a mercury column of 76 cm. That is about 1.0×10⁵ Pa, or roughly 10 m of water."
},
{
    "The pressure due to water at a depth of 20 m is",
    {
        "3.92×10⁵ Pa",
        "2×10⁴ Pa",
        "1.96×10⁵ Pa",
        "1.96×10⁴ Pa",
    },
    2, 7, 2,
    "P = hρg = (20)(1000)(9.81) = 1.96×10⁵ Pa."
},
{
    "1.25×10¹⁸ electrons pass a point in a conductor in 5.0 s. The current is",
    {
        "0.04 A",
        "1 A",
        "2.5×10¹⁷ A",
        "0.2 A",
    },
    0, 8, 2,
    "Q = Ne = 1.25×10¹⁸ × 1.6×10⁻¹⁹ = 0.20 C. I = Q/t = 0.20/5.0 = 0.040 A."
},
{
    "A 6.0 Ω resistor and a 3.0 Ω resistor are connected in parallel. The combined resistance is",
    {
        "4.5 Ω",
        "12 Ω",
        "2 Ω",
        "9 Ω",
    },
    2, 8, 1,
    "1/R = 1/6 + 1/3 = 1/2, so R = 2.0 Ω. A parallel pair is always smaller than the smaller resistor."
},
{
    "A lamp rated 60 W at 240 V has a resistance of",
    {
        "1.44×10⁴ Ω",
        "4 Ω",
        "960 Ω",
        "0.25 Ω",
    },
    2, 8, 2,
    "P = V²/R, so R = V²/P = 240²/60 = 960 Ω."
},
{
    "A 1.5 kW heater runs for 4.0 hours a day for 30 days. At RM0.30 per kWh, the cost is",
    {
        "180 RM",
        "13.5 RM",
        "1.8 RM",
        "54 RM",
    },
    3, 8, 3,
    "Energy = 1.5 kW × 4.0 h × 30 = 180 kWh. Cost = 180 × 0.30 = RM54."
},
{
    "A 12 V supply is connected to 2.0 Ω and 4.0 Ω in series. The voltage across the 4.0 Ω resistor is",
    {
        "8 V",
        "12 V",
        "4 V",
        "6 V",
    },
    0, 8, 2,
    "R(total) = 6.0 Ω, so I = 12/6 = 2.0 A. V = IR = 2.0 × 4.0 = 8.0 V."
},
{
    "A 0.20 m wire carrying 4.0 A sits at right angles to a 0.50 T field. The force on it is",
    {
        "0.1 N",
        "0.4 N",
        "2 N",
        "0.8 N",
    },
    1, 9, 2,
    "F = BIl sin θ = (0.50)(4.0)(0.20)(sin 90°) = 0.40 N."
},
{
    "A transformer has 500 turns on the primary and 50 turns on the secondary. With 240 V on the primary, the secondary voltage is",
    {
        "240 V",
        "2400 V",
        "120 V",
        "24 V",
    },
    3, 9, 2,
    "Vₛ/Vₚ = Nₛ/Nₚ, so Vₛ = 240 × 50/500 = 24 V. This is a step-down transformer."
},
{
    "Lenz's law states that the induced current",
    {
        "flows in the same direction as the change in flux",
        "opposes the change in magnetic flux that produced it",
        "depends only on the resistance of the coil",
        "is always zero in a closed coil",
    },
    1, 9, 1,
    "The induced current always acts to oppose the change that caused it. That is conservation of energy in another form."
},
{
    "A transformer will not work with a steady direct current because",
    {
        "a steady current produces a constant flux, so no EMF is induced",
        "the resistance of the secondary is too high",
        "direct current cannot flow through a coil",
        "the iron core blocks direct current",
    },
    0, 9, 2,
    "Induction needs a changing flux. A steady d.c. gives a constant field and therefore no induced EMF."
},
{
    "An ideal transformer has 240 V and 0.50 A in the primary, and 12 V in the secondary. The secondary current is",
    {
        "0.025 A",
        "0.5 A",
        "10 A",
        "5 A",
    },
    2, 9, 3,
    "For an ideal transformer VₚIₚ = VₛIₛ, so Iₛ = (240 × 0.50)/12 = 10 A. Voltage steps down, current steps up."
},
{
    "Thermionic emission is",
    {
        "the emission of light from a hot filament",
        "the release of electrons from the surface of a heated metal",
        "the emission of protons from a heated metal",
        "the absorption of electrons by a cold cathode",
    },
    1, 10, 1,
    "Heating gives surface electrons enough energy to escape. The rate rises with temperature, surface area and the choice of metal."
},
{
    "On a cathode-ray oscilloscope, the time-base control",
    {
        "changes the vertical size of the trace",
        "focuses the beam into a sharp point",
        "moves the electron beam horizontally at a steady rate",
        "changes the brightness of the spot",
    },
    2, 10, 2,
    "The time-base sweeps the beam across the screen so that time runs along the horizontal axis. The Y-gain controls height."
},
{
    "A semiconductor diode conducts when it is",
    {
        "forward biased, with the p-side at the higher potential",
        "reverse biased, with the n-side at the higher potential",
        "connected either way, since it is ohmic",
        "forward biased, with the n-side at the higher potential",
    },
    0, 10, 1,
    "Conduction needs the p-type side positive. Reversed, the depletion layer widens and almost no current flows."
},
{
    "Full-wave rectification of an alternating supply needs",
    {
        "one diode",
        "two diodes in series",
        "a single capacitor",
        "four diodes in a bridge arrangement",
    },
    3, 10, 2,
    "A bridge of four diodes steers both halves of the a.c. cycle the same way through the load. One diode gives half-wave only."
},
{
    "In a transistor used as a switch, a small change in the base current",
    {
        "stops the collector current completely in every circuit",
        "produces an equal change in the collector current",
        "has no effect on the collector current",
        "produces a large change in the collector current",
    },
    3, 10, 2,
    "The base current controls the collector current, and a small base current can switch a much larger collector current on and off."
},
{
    "When a nucleus emits an alpha particle, its nucleon number and proton number change by",
    {
        "−4 and −4",
        "−4 and −2",
        "0 and +1",
        "−2 and −4",
    },
    1, 11, 1,
    "An alpha particle is a helium nucleus, ⁴₂He, so the nucleus loses 4 nucleons and 2 protons."
},
{
    "A sample starts with 3.6×10¹⁸ radioactive atoms. How many half-lives pass before 4.5×10¹⁷ remain?",
    {
        "4",
        "3",
        "8",
        "2",
    },
    1, 11, 2,
    "3.6×10¹⁸ → 1.8×10¹⁸ → 9.0×10¹⁷ → 4.5×10¹⁷: three halvings."
},
{
    "In a nuclear reaction the mass defect is 1.5×10⁻⁸ kg. The energy released is",
    {
        "1.35×10⁹ J",
        "4.5 J",
        "2.7×10⁹ J",
        "6.75×10⁸ J",
    },
    0, 11, 2,
    "E = mc² = (1.5×10⁻⁸)(3.0×10⁸)² = 1.35×10⁹ J."
},
{
    "The mass of a uranium-235 atom is 235.043925 u. In kilograms this is",
    {
        "1.42×10²⁹ kg",
        "2.14×10⁻²⁸ kg",
        "3.9×10⁻²⁵ kg",
        "3.9×10⁻²² kg",
    },
    2, 11, 2,
    "1 u = 1.66×10⁻²⁷ kg, so m = 235.043925 × 1.66×10⁻²⁷ = 3.90×10⁻²⁵ kg."
},
{
    "A piece of wood has 25% of the carbon-14 activity of a living plant. The half-life of carbon-14 is 5730 years. Its age is",
    {
        "2.29×10⁴ years",
        "1.15×10⁴ years",
        "2865 years",
        "5730 years",
    },
    1, 11, 3,
    "25% is ½ × ½, so two half-lives have passed: 2 × 5730 = 11460 years."
},
{
    "A photon has a frequency of 5.0×10¹⁴ Hz. Take h = 6.63×10⁻³⁴ J s. Its energy is",
    {
        "1.66×10⁻¹⁹ J",
        "6.63×10⁻¹⁹ J",
        "1.33×10⁻⁴⁸ J",
        "3.31×10⁻¹⁹ J",
    },
    3, 12, 1,
    "E = hf = (6.63×10⁻³⁴)(5.0×10¹⁴) = 3.32×10⁻¹⁹ J."
},
{
    "A photon of wavelength 500 nm has energy",
    {
        "3.98×10⁻²² J",
        "1.1×10⁻⁴⁸ J",
        "9.94×10⁻³² J",
        "3.98×10⁻¹⁹ J",
    },
    3, 12, 2,
    "E = hc/λ with λ in metres: (6.63×10⁻³⁴)(3.0×10⁸)/(5.00×10⁻⁷) = 3.98×10⁻¹⁹ J."
},
{
    "A metal has a work function of 3.0×10⁻¹⁹ J. Its threshold frequency is",
    {
        "2.21×10⁻¹⁵ Hz",
        "1×10⁻²⁷ Hz",
        "4.52×10¹⁴ Hz",
        "1.99×10⁻⁵² Hz",
    },
    2, 12, 2,
    "W = hf₀, so f₀ = W/h = 3.0×10⁻¹⁹ / 6.63×10⁻³⁴ = 4.52×10¹⁴ Hz."
},
{
    "In the photoelectric effect, increasing the intensity of light above the threshold frequency",
    {
        "increases the number of photoelectrons but not their maximum kinetic energy",
        "increases both the number and the maximum kinetic energy",
        "increases their maximum kinetic energy but not their number",
        "changes neither the number nor the energy",
    },
    0, 12, 2,
    "Each electron absorbs one photon. Brighter light means more photons, so more electrons and a larger current. Their energy comes from the photon's frequency, which has not changed."
},
{
    "An electron (m = 9.11×10⁻³¹ kg) moves at 2.0×10⁶ m s⁻¹. Its de Broglie wavelength is",
    {
        "3.31×10⁻⁴⁰ m",
        "1.21×10⁻⁵⁷ m",
        "1.82×10⁻¹⁰ m",
        "3.64×10⁻¹⁰ m",
    },
    3, 12, 3,
    "λ = h/mv = 6.63×10⁻³⁴ / (9.11×10⁻³¹ × 2.0×10⁶) = 3.64×10⁻¹⁰ m."
},
{
    "Light of frequency 8.0×10¹⁴ Hz falls on a metal of work function 3.0×10⁻¹⁹ J. The maximum kinetic energy of the photoelectrons is",
    {
        "-2.3×10⁻¹⁹ J",
        "8.3×10⁻¹⁹ J",
        "2.3×10⁻¹⁹ J",
        "5.3×10⁻¹⁹ J",
    },
    2, 12, 3,
    "hf = 5.30×10⁻¹⁹ J, so K(max) = hf − W = 5.30×10⁻¹⁹ − 3.0×10⁻¹⁹ = 2.3×10⁻¹⁹ J."
},
};

const int QUESTION_COUNT = (int)(sizeof QUESTIONS / sizeof QUESTIONS[0]);

/* =====================================================================
   the screens

   Five doors, one at a time. Every screen can be left with a blank
   line, and nothing here touches the solver directly: the formula
   engine is asked for an answer and returns a number.
   ===================================================================== */

static unsigned long scSeed = 1UL;

static int scRand(int n)
{
    scSeed = scSeed * 1103515245UL + 12345UL;
    return (int)((scSeed >> 16) % (unsigned long)(n > 0 ? n : 1));
}

static void shuffle(int *a, int n)
{
    for (int i = n - 1; i > 0; i--)
    {
        int j = scRand(i + 1);
        int t = a[i];

        a[i] = a[j];
        a[j] = t;
    }
}

static void head(const char *kicker, const char *title)
{
    printf("\n  ");
    scSet(C_DIM);
    printf("%s\n", kicker);
    scSet(C_PLAIN);

    printf("  ");
    scSet(C_BOLD);
    scSet(C_WHITE);
    printf("%s\n", title);
    scSet(C_PLAIN);

    scRule();
}

static int menu(const char *prompt, int n)
{
    printf("\n  ");
    scSet(C_DIM);
    printf("%s", prompt);
    scSet(C_PLAIN);
    printf("  > ");
    fflush(stdout);
    return scReadInt(1, n);
}

static int countInRealm(int realm)
{
    int n = 0;

    for (int i = 0; i < FORMULA_COUNT; i++)
        if (FORMULAS[i].realm == realm)
            n++;

    return n;
}

static int countQuestionsIn(int realm)
{
    int n = 0;

    for (int i = 0; i < QUESTION_COUNT; i++)
        if (QUESTIONS[i].realm == realm)
            n++;

    return n;
}

static void chapterLine(int i, int number)
{
    char line[96];

    snprintf(line, sizeof line, "Form %d  Ch %d  %s",
             REALMS[i].form, REALMS[i].chapter, REALMS[i].title);

    printf("  %2d  ", number);
    scPad(line, 42);
    scSet(C_DIM);
    printf("%2d formulas  %2d questions\n", countInRealm(i), countQuestionsIn(i));
    scSet(C_PLAIN);
}

static const char *levelName(int level)
{
    if (level <= 1)
        return "recall";
    if (level == 2)
        return "apply";
    return "demand";
}

/* ---------------------------------------------------------------------
   answering a question
   --------------------------------------------------------------------- */

#define ANS_SKIP   (-1)
#define ANS_SUBMIT (-2)

static int askOption(void)
{
    char buf[32];

    for (;;)
    {
        printf("\n  ");
        scSet(C_DIM);
        printf("answer A-D, s to submit, blank to skip  > ");
        scSet(C_PLAIN);
        fflush(stdout);

        if (!scReadLine(buf, sizeof buf))
            return ANS_SKIP;

        if (buf[0] == '\0')
            return ANS_SKIP;

        {
            unsigned char c = (unsigned char)toupper((unsigned char)buf[0]);

            if ((c == 'Q') && buf[1] == '\0')
            {
                scRequestQuit();
                return ANS_SKIP;
            }

            if ((c == 'S') && buf[1] == '\0')
                return ANS_SUBMIT;

            if (buf[1] == '\0' && c >= 'A' && c <= 'D')
                return (int)(c - 'A');

            if (buf[1] == '\0' && c >= '1' && c <= '4')
                return (int)(c - '1');
        }

        printf("  " );
        scSet(C_RED);
        printf("A, B, C or D.\n");
        scSet(C_PLAIN);
    }
}

static void printQuestion(const Question *q)
{
    printf("\n");
    scWrap(q->stem, 2, 60);
    printf("\n");

    for (int i = 0; i < 4; i++)
    {
        printf("  ");
        scSet(C_DIM);
        printf("%c  ", (char)('A' + i));
        scSet(C_PLAIN);
        scWrapH(q->opt[i], 5, 5, 62);
    }
}

static void markAnswer(const Question *q, int chosen, int showWhy)
{
    printf("\n  ");

    if (chosen == (int)q->key)
    {
        scSet(C_GREEN);
        scSet(C_BOLD);
        printf("correct");
        scSet(C_PLAIN);
    }
    else if (chosen == ANS_SKIP)
    {
        scSet(C_YELLOW);
        printf("skipped");
        scSet(C_PLAIN);
    }
    else
    {
        scSet(C_RED);
        scSet(C_BOLD);
        printf("not this time");
        scSet(C_PLAIN);
        printf("   answer is %c", (char)('A' + q->key));
    }

    scSet(C_DIM);
    printf("   ·  Form %d ch %d  ·  %s", REALMS[q->realm].form,
           REALMS[q->realm].chapter, levelName(q->level));
    scSet(C_PLAIN);
    printf("\n");

    if (showWhy)
    {
        printf("\n  ");
        scSet(C_DIM);
        printf("Why\n");
        scSet(C_PLAIN);
        scWrap(q->why, 4, 58);
    }
}

static int pickChapterQuestion(int realm, int *used, int usedCount)
{
    int pool[64];
    int n = 0;

    (void)used;
    (void)usedCount;

    for (int i = 0; i < QUESTION_COUNT; i++)
        if (QUESTIONS[i].realm == realm)
            pool[n++] = i;

    if (n == 0)
        return -1;

    return pool[scRand(n)];
}

/* =====================================================================
   the calculator
   ===================================================================== */

static void solveFlow(const Formula *f)
{
    double x[PH_MAXV];
    char   err[192];
    int    target;
    int    i;

    for (i = 0; i < PH_MAXV; i++)
        x[i] = 0.0;

    showFormulaCard(f);

    printf("\n");
    scSet(C_DIM);
    printf("  solve for\n");
    scSet(C_PLAIN);

    for (i = 0; i < f->nv; i++)
    {
        printf("   %d  ", i + 1);
        scPad(f->v[i].sym, 5);
        printf("%-34s", f->v[i].name);
        scSet(C_DIM);
        printf("%s\n", f->v[i].unit);
        scSet(C_PLAIN);
    }

    {
        char prompt[32];

        snprintf(prompt, sizeof prompt, "1-%d", f->nv);
        target = menu(prompt, f->nv);
    }

    if (target < 0)
        return;

    target -= 1;

    printf("\n");
    scSet(C_DIM);
    printf("  known values — a blank line cancels\n");
    scSet(C_PLAIN);
    printf("\n");

    for (i = 0; i < f->nv; i++)
    {
        char label[128];

        if (i == target)
            continue;

        snprintf(label, sizeof label, "%s  %s", f->v[i].sym, f->v[i].name);

        if (!scAskNumber(label, f->v[i].unit, f->v[i].def, f->v[i].isConst, &x[i]))
            return;
    }

    if (!f->solve(target, x, err, sizeof err))
    {
        printf("\n  ");
        scSet(C_RED);
        printf("%s\n", err);
        scSet(C_PLAIN);
        scPause();
        return;
    }

    showWorking(f, target, x);

    if (x[target] < 0.0)
    {
        printf("\n  ");
        scSet(C_YELLOW);
        printf("negative answer — check the direction convention, or whether\n");
        printf("  these values can all be true at once.\n");
        scSet(C_PLAIN);
    }

    if (f->note != NULL && f->note[0] != '\0')
    {
        printf("\n  ");
        scSet(C_DIM);
        printf("Note\n");
        scSet(C_PLAIN);
        scWrap(f->note, 4, 58);
    }

    scPause();
}

void scrCalculator(void)
{
    for (;;)
    {
        int realm = -1;
        int shown = 0;

        head("calculator", "Choose a chapter");

        for (int i = 0; i < R_COUNT; i++)
        {
            if (countInRealm(i) == 0)
                continue;
            chapterLine(i, shown + 1);
            shown++;
        }

        if (shown == 0)
            return;

        {
            int pick = menu("chapter", shown);

            if (pick < 0)
                return;

            shown = 0;
            for (int i = 0; i < R_COUNT; i++)
            {
                if (countInRealm(i) == 0)
                    continue;
                shown++;
                if (shown == pick)
                {
                    realm = i;
                    break;
                }
            }
        }

        if (realm < 0)
            continue;

        for (;;)
        {
            int n = 0;
            int index[64];

            head(REALMS[realm].title, "Choose a relationship");

            for (int i = 0; i < FORMULA_COUNT; i++)
            {
                if (FORMULAS[i].realm != realm)
                    continue;

                index[n++] = i;

                printf("  %2d  ", n);
                scPad(FORMULAS[i].eq, 26);
                scSet(C_DIM);
                printf("%s\n", FORMULAS[i].name);
                scSet(C_PLAIN);
            }

            {
                char prompt[32];
                int  pick;

                snprintf(prompt, sizeof prompt, "1-%d", n);
                pick = menu(prompt, n);

                if (pick < 0)
                    break;

                solveFlow(&FORMULAS[index[pick - 1]]);

                if (scEof())
                    return;
            }
        }

        if (scEof())
            return;
    }
}

/* =====================================================================
   the learning hub
   ===================================================================== */

static void noteCard(int realm)
{
    const NoteCard *n = &NOTES[realm];

    head("learning hub", REALMS[realm].title);

    printf("\n");
    scSet(C_CYAN);
    scWrap(n->headline, 2, 62);
    scSet(C_PLAIN);
    printf("\n");

    for (int i = 0; i < NOTE_POINTS; i++)
    {
        if (n->point[i] == NULL)
            continue;

        printf("  ");
        scSet(C_DIM);
        printf("%d  ", i + 1);
        scSet(C_PLAIN);
        scWrapH(n->point[i], 5, 5, 59);
        printf("\n");
    }

    printf("  ");
    scSet(C_YELLOW);
    printf("where marks are lost");
    scSet(C_PLAIN);
    printf("\n");

    for (int i = 0; i < NOTE_TRAPS; i++)
    {
        if (n->trap[i] == NULL)
            continue;

        printf("  ");
        scSet(C_YELLOW);
        printf("· ");
        scSet(C_PLAIN);
        scWrapH(n->trap[i], 4, 4, 60);
        printf("\n");
    }
}

static void oneQuestion(int realm)
{
    int idx = pickChapterQuestion(realm, NULL, 0);
    int chosen;

    if (idx < 0)
    {
        printf("  no questions in this chapter yet.\n");
        scPause();
        return;
    }

    head(REALMS[realm].title, "One question, for practice");
    printQuestion(&QUESTIONS[idx]);
    chosen = askOption();

    if (chosen < 0)
        return;

    markAnswer(&QUESTIONS[idx], chosen, 1);
    progNoteAnswer(realm, chosen == (int)QUESTIONS[idx].key);
    scPause();
}

void scrLearning(void)
{
    for (;;)
    {
        int pick;

        head("learning hub", "Thirteen chapters");

        for (int i = 0; i < R_COUNT; i++)
            chapterLine(i, i + 1);

        pick = menu("chapter", R_COUNT);
        if (pick < 0)
            return;

        {
            int realm = pick - 1;

            for (;;)
            {
                noteCard(realm);

                printf("\n  1  the formulas here    2  one question    blank  back\n");
                printf("\n  ");
                scSet(C_DIM);
                printf("choice  > ");
                scSet(C_PLAIN);
                fflush(stdout);

                {
                    int c = scReadInt(1, 2);

                    if (c < 0)
                        break;

                    if (c == 1)
                    {
                        int n = 0;
                        int index[64];

                        head(REALMS[realm].title, "The formulas here");

                        for (int i = 0; i < FORMULA_COUNT; i++)
                        {
                            if (FORMULAS[i].realm != realm)
                                continue;

                            index[n++] = i;

                            printf("  %2d  ", n);
                            scPad(FORMULAS[i].eq, 26);
                            scSet(C_DIM);
                            printf("%s\n", FORMULAS[i].name);
                            scSet(C_PLAIN);
                        }

                        {
                            char prompt[32];
                            int  p2;

                            snprintf(prompt, sizeof prompt, "1-%d", n);
                            p2 = menu(prompt, n);

                            if (p2 > 0)
                            {
                                char b[16];

                                showFormulaCard(&FORMULAS[index[p2 - 1]]);
                                printf("\n  1  solve this now    blank  back\n");
                                printf("\n  ");
                                scSet(C_DIM);
                                printf("choice  > ");
                                scSet(C_PLAIN);
                                fflush(stdout);

                                if (scReadLine(b, sizeof b) && b[0] == '1')
                                    solveFlow(&FORMULAS[index[p2 - 1]]);
                            }
                        }
                    }
                    else
                    {
                        oneQuestion(realm);
                    }
                }

                if (scEof())
                    return;
            }
        }

        if (scEof())
            return;
    }
}

/* =====================================================================
   quick practice
   ===================================================================== */

static int buildQuick(int *out, int want)
{
    int chapters[R_COUNT];
    int n = 0;

    for (int i = 0; i < R_COUNT; i++)
        if (countQuestionsIn(i) > 0)
            chapters[n++] = i;

    if (n == 0)
        return 0;

    shuffle(chapters, n);

    {
        int got = 0;

        while (got < want)
        {
            for (int i = 0; i < n && got < want; i++)
            {
                int q = pickChapterQuestion(chapters[i], NULL, 0);

                if (q >= 0)
                    out[got++] = q;
            }

            if (n == 0)
                break;
        }

        return got;
    }
}

void scrQuick(void)
{
    int  pick[16];
    int  n = buildQuick(pick, 10);
    int  score = 0;
    char line[64];

    if (n == 0)
    {
        printf("  the question bank is empty.\n");
        scPause();
        return;
    }

    for (int i = 0; i < n; i++)
    {
        const Question *q = &QUESTIONS[pick[i]];
        int chosen;

        snprintf(line, sizeof line, "question %d of %d", i + 1, n);
        head("quick practice", line);
        printQuestion(q);

        chosen = askOption();

        if (chosen == ANS_SUBMIT)
            break;

        markAnswer(q, chosen, 1);

        if (scQuitRequested())
            break;

        if (chosen == (int)q->key)
            score++;

        progNoteAnswer(q->realm, chosen == (int)q->key);

        scPause();

        if (scEof())
            break;
    }

    progSave();

    printf("\n");
    scRule();
    printf("  ");
    scSet(C_BOLD);
    scSet(C_WHITE);
    printf("%d of %d", score, n);
    scSet(C_PLAIN);

    if (score * 10 >= n * 9)
        printf("  — steady. Keep the working on paper, not in your head.\n");
    else if (score * 10 >= n * 6)
        printf("  — closer than it looks. Read the trap lines in the chapter notes.\n");
    else
        printf("  — start with the notes, then come back. Guessing teaches nothing.\n");

    scPause();
}

/* =====================================================================
   exam practice
   ===================================================================== */

static void clockText(int seconds, char *out, size_t n)
{
    if (seconds < 0)
        seconds = 0;

    snprintf(out, n, "%d:%02d", seconds / 60, seconds % 60);
}

void scrExam(void)
{
    int  pick[64];
    int  ans[64];
    int  n = 0;
    int  score = 0;
    int  answered = 0;
    time_t start;
    const int limit = 60 * 60;
    char line[64];

    for (int i = 0; i < QUESTION_COUNT && n < 40; i++)
        pick[n++] = i;

    shuffle(pick, n);

    for (int i = 0; i < n; i++)
        ans[i] = ANS_SKIP;

    head("exam practice", "Forty questions · sixty minutes");
    printf("\n");
    scWrap("Answer what you can. A blank line skips and you can come back "
           "to it in the review. Type s to hand the paper in early.", 2, 60);
    scPause();

    start = time(NULL);

    for (int i = 0; i < n; i++)
    {
        const Question *q = &QUESTIONS[pick[i]];
        int chosen;
        int used = (int)(time(NULL) - start);
        int left = limit - used;

        if (left <= 0)
            break;

        {
            char clock[16];

            clockText(left, clock, sizeof clock);
            snprintf(line, sizeof line, "question %d of %d", i + 1, n);
            head("exam practice", line);
            printf("  ");
            scSet(C_DIM);
            printf("time left  ");
            scSet(C_PLAIN);
            if (left < 300)
                scSet(C_RED);
            printf("%s\n", clock);
            scSet(C_PLAIN);
        }

        printQuestion(q);
        chosen = askOption();

        if (chosen == ANS_SUBMIT)
            break;

        ans[i] = chosen;

        if (chosen != ANS_SKIP)
            answered++;

        if (scEof())
            break;
    }

    for (int i = 0; i < n; i++)
    {
        if (ans[i] == (int)QUESTIONS[pick[i]].key)
            score++;

        progNoteAnswer(QUESTIONS[pick[i]].realm,
                       ans[i] == (int)QUESTIONS[pick[i]].key);
    }

    progNoteExam(score, n);
    progSave();

    printf("\n");
    scRule();
    printf("  ");
    scSet(C_BOLD);
    scSet(C_WHITE);
    printf("marked: %d / %d", score, n);
    scSet(C_PLAIN);
    printf("   answered %d of %d\n", answered, n);

    {
        int pct = n > 0 ? (score * 100) / n : 0;
        char  buf[16];

        snprintf(buf, sizeof buf, "%d%%", pct);
        printf("\n  ");
        scSet(C_DIM);
        printf("score  ");
        scSet(C_PLAIN);
        scSet(C_GREEN);
        printf("%s\n", buf);
        scSet(C_PLAIN);
    }

    printf("\n  1  review the ones you missed    blank  leave\n");
    printf("\n  ");
    scSet(C_DIM);
    printf("choice  > ");
    scSet(C_PLAIN);
    fflush(stdout);

    {
        int c = scReadInt(1, 1);

        if (c == 1)
        {
            int shown = 0;

            for (int i = 0; i < n; i++)
            {
                if (ans[i] == (int)QUESTIONS[pick[i]].key)
                    continue;

                shown++;
                snprintf(line, sizeof line, "review %d", shown);
                head("exam practice · review", line);
                printQuestion(&QUESTIONS[pick[i]]);
                markAnswer(&QUESTIONS[pick[i]], ans[i], 1);
                scPause();

                if (scEof())
                    return;
            }

            if (shown == 0)
            {
                printf("\n  nothing to review — a clean paper.\n");
                scPause();
            }
        }
    }
}

/* =====================================================================
   progress
   ===================================================================== */

static void bar(double fraction, int width)
{
    int filled = (int)(fraction * width + 0.5);

    if (filled < 0)
        filled = 0;
    if (filled > width)
        filled = width;

    printf("[");

    for (int i = 0; i < width; i++)
        putchar(i < filled ? '#' : '.');

    printf("]");
}

void scrProgress(void)
{
    int totalTried = 0;
    int totalRight = 0;

    head("progress", "Your record so far");

    for (int i = 0; i < R_COUNT; i++)
    {
        totalTried += progTried(i);
        totalRight += progRight(i);
    }

    printf("\n  ");
    scSet(C_DIM);
    printf("questions answered   ");
    scSet(C_PLAIN);
    printf("%d\n", totalTried);

    printf("  ");
    scSet(C_DIM);
    printf("answered correctly   ");
    scSet(C_PLAIN);
    printf("%d", totalRight);

    if (totalTried > 0)
        printf("   (%d%%)", (totalRight * 100) / totalTried);

    printf("\n\n  ");
    scSet(C_DIM);
    printf("papers sat           ");
    scSet(C_PLAIN);
    printf("%d", progExamCount());

    if (progExamCount() > 0)
        printf("   best %d / %d", progBestScore(), progBestTotal());

    printf("\n");

    scRule();

    for (int i = 0; i < R_COUNT; i++)
    {
        int tried = progTried(i);
        char label[64];

        snprintf(label, sizeof label, "F%d ch%d %s", REALMS[i].form,
                 REALMS[i].chapter, REALMS[i].title);

        printf("  ");
        scPad(label, 30);

        if (tried == 0)
        {
            scSet(C_DIM);
            printf("  not started\n");
            scSet(C_PLAIN);
        }
        else
        {
            bar((double)progRight(i) / (double)tried, 18);
            printf("  %d/%d\n", progRight(i), tried);
        }
    }

    printf("\n  1  clear this record    blank  back\n");
    printf("\n  ");
    scSet(C_DIM);
    printf("choice  > ");
    scSet(C_PLAIN);
    fflush(stdout);

    {
        int c = scReadInt(1, 1);

        if (c == 1)
        {
            progClear();
            printf("\n  cleared.\n");
        }
    }

    scPause();
}

/* =====================================================================
   the record

   A small text file in the home folder. If it cannot be written the app
   still runs; a lost record is annoying, not fatal.
   ===================================================================== */

static int  pTried[R_COUNT];
static int  pRight[R_COUNT];
static int  pExams = 0;
static int  pBest  = 0;
static int  pBestTotal = 0;

static void profDir(char *buf, size_t n)
{
    const char *home = getenv("HOME");

    if (home == NULL || home[0] == '\0')
        home = ".";

    snprintf(buf, n, "%s/.calc4phyx", home);
}

static void profFile(char *buf, size_t n)
{
    char dir[512];

    profDir(dir, sizeof dir);
    snprintf(buf, n, "%s/profile.dat", dir);
}

void progLoad(void)
{
    char path[600];
    FILE *fp;

    for (int i = 0; i < R_COUNT; i++)
    {
        pTried[i] = 0;
        pRight[i] = 0;
    }

    profFile(path, sizeof path);
    fp = fopen(path, "r");

    if (fp == NULL)
        return;

    {
        char word[32];

        while (fscanf(fp, "%31s", word) == 1)
        {
            if (strcmp(word, "topic") == 0)
            {
                int idx, tried, right;

                if (fscanf(fp, "%d %d %d", &idx, &tried, &right) != 3)
                    break;

                if (idx >= 0 && idx < R_COUNT)
                {
                    pTried[idx] = tried;
                    pRight[idx] = right;
                }
            }
            else if (strcmp(word, "exam") == 0)
            {
                int count, best, total;

                if (fscanf(fp, "%d %d %d", &count, &best, &total) != 3)
                    break;

                pExams = count;
                pBest = best;
                pBestTotal = total;
            }
            else
            {
                /* unknown line: skip the rest of it */
                int c;

                while ((c = fgetc(fp)) != '\n' && c != EOF)
                    ;
            }
        }
    }

    fclose(fp);
}

void progSave(void)
{
    char dir[512];
    char path[600];
    FILE *fp;

    profDir(dir, sizeof dir);
    mkdir(dir, 0755);            /* harmless if it already exists */

    profFile(path, sizeof path);
    fp = fopen(path, "w");

    if (fp == NULL)
        return;

    fprintf(fp, "# calc4phyx record\n");

    for (int i = 0; i < R_COUNT; i++)
        fprintf(fp, "topic %d %d %d\n", i, pTried[i], pRight[i]);

    fprintf(fp, "exam %d %d %d\n", pExams, pBest, pBestTotal);
    fclose(fp);
}

void progClear(void)
{
    for (int i = 0; i < R_COUNT; i++)
    {
        pTried[i] = 0;
        pRight[i] = 0;
    }

    pExams = 0;
    pBest = 0;
    pBestTotal = 0;
    progSave();
}

void progNoteAnswer(int realm, int correct)
{
    if (realm < 0 || realm >= R_COUNT)
        return;

    pTried[realm]++;

    if (correct)
        pRight[realm]++;
}

void progNoteExam(int score, int total)
{
    pExams++;

    if (total > 0 &&
        (pBestTotal == 0 || score * pBestTotal > pBest * total))
    {
        pBest = score;
        pBestTotal = total;
    }
}

int progTried(int realm)
{
    return (realm >= 0 && realm < R_COUNT) ? pTried[realm] : 0;
}

int progRight(int realm)
{
    return (realm >= 0 && realm < R_COUNT) ? pRight[realm] : 0;
}

int progExamCount(void)
{
    return pExams;
}

int progBestScore(void)
{
    return pBest;
}

int progBestTotal(void)
{
    return pBestTotal;
}

/* =====================================================================
   the door
   ===================================================================== */

static void homeScreen(void)
{
    scClear();

    printf("\n");
    scSet(C_DIM);
    printf("  PHYSICS 4531\n");
    scSet(C_PLAIN);

    printf("  ");
    scSet(C_BOLD);
    scSet(C_WHITE);
    printf("C A L C 4 P H Y X\n");
    scSet(C_PLAIN);

    printf("  ");
    scSet(C_DIM);
    printf("SPM Physics · Form 4 & Form 5\n");
    scSet(C_PLAIN);

    scRule();

    printf("  1   ");
    scSet(C_WHITE);
    printf("Calculator");
    scSet(C_PLAIN);
    scSet(C_DIM);
    printf("        any relationship, any symbol\n");
    scSet(C_PLAIN);

    printf("  2   ");
    scSet(C_WHITE);
    printf("Learning Hub");
    scSet(C_PLAIN);
    scSet(C_DIM);
    printf("      the notes behind the numbers\n");
    scSet(C_PLAIN);

    printf("  3   ");
    scSet(C_WHITE);
    printf("Quick Practice");
    scSet(C_PLAIN);
    scSet(C_DIM);
    printf("    ten questions, explained\n");
    scSet(C_PLAIN);

    printf("  4   ");
    scSet(C_WHITE);
    printf("Exam Practice");
    scSet(C_PLAIN);
    scSet(C_DIM);
    printf("     a marked paper, sixty minutes\n");
    scSet(C_PLAIN);

    printf("  5   ");
    scSet(C_WHITE);
    printf("Progress");
    scSet(C_PLAIN);
    scSet(C_DIM);
    printf("          your record\n");
    scSet(C_PLAIN);

    printf("\n  ");
    scSet(C_DIM);
    printf("q   quit\n");
    scSet(C_PLAIN);

    printf("\n  ");
    scSet(C_DIM);
    printf("> ");
    scSet(C_PLAIN);
    fflush(stdout);
}

static void usage(void)
{
    printf("CALC4PHYX — SPM Physics for Form 4 and Form 5\n\n");
    printf("  ./calc4phyx            colour\n");
    printf("  ./calc4phyx --plain    no escape codes\n");
    printf("  ./calc4phyx --reset    clear saved progress\n");
    printf("  ./calc4phyx --help     this text\n");
}

int main(int argc, char **argv)
{
    int colour = 1;
    int reset = 0;

    for (int i = 1; i < argc; i++)
    {
        if (strcmp(argv[i], "--plain") == 0)
            colour = 0;
        else if (strcmp(argv[i], "--reset") == 0)
            reset = 1;
        else if (strcmp(argv[i], "--help") == 0 || strcmp(argv[i], "-h") == 0)
        {
            usage();
            return 0;
        }
        else
        {
            printf("unknown option: %s\n\n", argv[i]);
            usage();
            return 1;
        }
    }

    scInit(colour);
    scSeed = (unsigned long)time(NULL) * 2654435761UL + 12345UL;

    progLoad();

    if (reset)
    {
        progClear();
        printf("record cleared.\n");
    }

    for (;;)
    {
        char buf[32];

        homeScreen();

        if (!scReadLine(buf, sizeof buf))
            break;

        if (buf[0] == 'q' || buf[0] == 'Q')
            break;

        if (buf[0] >= '1' && buf[0] <= '5' && buf[1] == '\0')
        {
            switch (buf[0])
            {
            case '1': scrCalculator(); break;
            case '2': scrLearning();   break;
            case '3': scrQuick();      break;
            case '4': scrExam();       break;
            case '5': scrProgress();   break;
            }

            if (scEof())
                break;
        }
    }

    progSave();
    printf("\n  take care.\n\n");
    return 0;
}
