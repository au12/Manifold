/* SPDX-License-Identifier: MIT
   Everything the iPhone and Android apps ask of the shared C++, in plain C. The apps draw buttons and hand over a
   screen and a loudspeaker; the simulation, the engine, the instruments, the quiz and the dyno are behind these calls.
   Only mf_audio belongs on the audio thread. The rest may be called from any other thread. */
#pragma once
#ifdef __cplusplus
extern "C" {
#endif

typedef struct mf mf;
enum { MF_BUILD = 60 };                              /* a build: parts at 20 to 29, tune at 40 to 59, numbered as in core/host.hpp */

/* settings for mf_set; the first ones are core/host.hpp's own numbers */
enum { MF_VOLUME = 3, MF_MIC = 4, MF_PACE = 5, MF_TUNNEL = 6, MF_TRACTION = 8,
       MF_DEMO = 100, MF_LEVER, MF_MPH, MF_CALM, MF_DETAIL, MF_POINT, MF_COVERED, MF_SLOWED, MF_SMALL };       /* lever: 0 neutral, 1 automatic, 2 manual; detail: 0 automatic, 1 high, 2 low; point: parts to outline, as bits; covered: another screen lies over the engine, so nothing is drawn; slowed: a fast engine is drawn slower than it turns, so an eye can follow it; small: it plays through the little loudspeaker of a phone (voice.hpp) */
/* what mf_state fills in */
enum { MF_RPM, MF_GEAR, MF_SPEED, MF_FLAGS, MF_HP, MF_NM, MF_BOOST, MF_MAP, MF_EGT, MF_PEDAL, MF_BRAKE, MF_THROTTLE, MF_HEAT, MF_GLOW, MF_STROBE, MF_FPS, MF_QUALITY, MF_LOAD, MF_HZ,
       MF_POPS, MF_TOO_FAST, MF_RECORDING, MF_REDLINE, MF_TOP, MF_CAR_X, MF_LEVER_NOW, MF_DEMO_NOW, MF_MIC_NOW, MF_HUM, MF_ON, MF_PEAK, MF_LEVEL, MF_DYNO, MF_DEG, MF_SLIP, MF_ESC_LIT, MF_SHOW_SLID, MF_SHOW_OVER, MF_STATE };      /* show slid: where the slider of the open page is. show over: how much of a page that turns by itself is over, below 0 for the others; esc lit: the light on the ESC button, which flickers while it holds the throttle back */
/* drawings for mf_ink */
enum { MF_ORDER, MF_PRESSURE, MF_SPECTRUM, MF_FINGERPRINT, MF_STRIP, MF_DYNO_SHEET, MF_SHOW };                 /* MF_SHOW: the page of the walk through the simulation that is open. It moves on by itself, and needs a picture every frame */
/* words for mf_text */
enum { MF_HINT, MF_NOTE, MF_DYNO_POWER, MF_DYNO_LOUD, MF_QUIZ_HINT, MF_QUIZ_VERDICT, MF_QUIZ_SHARE, MF_QUIZ_MARKS, MF_SHOW_ENGINE, MF_SHOW_HEAD, MF_SHOW_TEXT, MF_SHOW_SMALL, MF_SHOW_BUTTON, MF_SHOW_OTHER, MF_SHOW_OFF, MF_SHOW_ON, MF_SHOW_LEAVE, MF_SHOW_TERMS, MF_SHOW_FROM, MF_SHOW_TO, MF_SHOW_CHAPTER, MF_SHOW_SEEN, MF_VALUE = 1000 };  /* MF_VALUE + a build number: that setting, as people say it. MF_SHOW_HEAD and on: of the page given as the value, see Say in core/show.hpp */
/* what mf_quiz fills in */
enum { MQ_PHASE, MQ_AT, MQ_SIZE, MQ_SCORE, MQ_POINTS, MQ_HINTED, MQ_ANSWER, MQ_PICKED, MQ_RIGHT, MQ_LAST, MQ_OPTION, MQ_STATE = MQ_OPTION + 6 };

mf*  mf_new(void);
void mf_free(mf*);
int  mf_count(void);

void mf_stock(mf*, int engine, double* build);
void mf_choose(mf*, int engine, const double* build, int start);              /* start: 0 stays off, 1 turns it over, 2 already running */
void mf_build(mf*, const double* build);
void mf_compare(mf*, int stock);
void mf_set(mf*, int what, double v);
void mf_pedals(mf*, double gas, double brake);
void mf_ignition(mf*);
void mf_shift(mf*, int dir);

void mf_audio(mf*, float* stereo, int frames);                                /* 48 kHz, left and right in turn */

void mf_layout(mf*, double w, double h, double density, double x, double y, double aw, double ah);   /* the whole screen, and the part of it the engine should fill, in points */
void mf_view(mf*, int view);                                                  /* 0 engine, 1 exhaust, 2 taken apart */
void mf_drag(mf*, double dx, double dy);
void mf_fling(mf*);
void mf_pinch(mf*, double k);
void mf_tilt(mf*, double x, double y);
void mf_tick(mf*, double dt);                                                 /* moves the picture on; the renderer draws what it left */

int  mf_state(mf*, double at, float* out, int room);                          /* once a frame. at: the screen's own time in seconds, by which the instruments move */
int  mf_ink(mf*, int what, double w, double h, const float** orders);     /* valid until this thread asks again */
const char* mf_text(mf*, int what, double value);                             /* likewise */

void mf_dyno(mf*);                                                            /* measures the build against stock in the background */
int  mf_record(mf*, const char* path);
double mf_record_stop(mf*);                                                   /* seconds saved */

void mf_quiz_begin(mf*, int mode, const char* today);                         /* 0 today's five, 1 easy, 2 hard, 3 endless */
void mf_quiz_answer(mf*, int engine);
void mf_quiz_hint(mf*);
void mf_quiz_replay(mf*);
void mf_quiz_next(mf*);
void mf_quiz_rev(mf*, int down);
void mf_quiz_end(mf*, int engine, const double* build);                       /* back to driving this one */
void mf_quiz(mf*, int* out);

enum { MF_PAGES = 16, MF_LIVE = 8, MF_FORCED = 9, MF_CHAPTERS = 5 };           /* live: the page you can leave from, because what follows is about turbos and superchargers. forced: the first of those */
void mf_show(mf*, int page);                                                  /* the walk through the simulation, core/show.hpp: opens it, turns the page, or leaves it for the car as it was: with -1 not running, with -2 running */
int  mf_show_engine(int page);                                                /* the engine a page is about */
int  mf_show_offers(int engine, int page);                                    /* 1 if that page can be about this engine: any but a rotary, and later only those with a turbo or a supercharger */
void mf_show_pick(mf*, int engine);                                           /* somebody chose it on the open page */
int  mf_show_switch(mf*, int on);                                             /* the switch of the open page: the muffler off, the turbo with the engine, no blow-off valve (1), or as it was (0). -1 changes nothing. Returns 1 if there is something to change */
int  mf_show_pedal(int page);                                                 /* 1 if that page has a gas pedal */
int  mf_show_chapter(int page);
int  mf_show_first(int chapter);                                              /* its first page */
int  mf_show_slides(int page);                                                /* what the page's slider moves: 0 it has none, 1 how fast time goes, 2 how far the parts are from each other */
int  mf_show_pauses(int page);                                                /* 1 if that page can be held still, and turns by itself */
void mf_show_slide(mf*, double at);                                           /* a finger has the slider here, 0 to 1. It moves by itself until then */
void mf_show_pause(mf*, int on);

#ifdef __cplusplus
}
#endif
