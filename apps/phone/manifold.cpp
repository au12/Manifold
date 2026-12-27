// SPDX-License-Identifier: MIT
#include "app.hpp"

using Lock = std::lock_guard<std::recursive_timed_mutex>;
// A kept build can be damaged, or from a later version. A number the simulation can't run with is stock again; the rest stays as it was made, also beyond the end of a slider.
static Build from(int e, const double* b) {
    Build x; std::copy(b, b + MF_BUILD, x.begin()); const Build s = stockBuild(garage()[std::max(0, std::min(mf_count() - 1, e))]); static constexpr int options[] = {3, 3, 4, 4, 3, 3, 3};      // how many each of Parts has, from P_MANIFOLD to P_METAL
    for (int k = P_MANIFOLD; k < MF_BUILD; ++k) if (!std::isfinite(x[k]) || (k <= P_METAL && (x[k] < 0 || x[k] >= options[k - P_MANIFOLD])) || (k == P_REDLINE && x[k] < 100) || (k == P_FLYWHEEL && x[k] < 0.05)) x[k] = s[k];
    return x;
}

mf*  mf_new(void) { return new mf; }
void mf_free(mf* a) { delete a; }
int  mf_count(void) { return static_cast<int>(garage().size()); }
void mf_stock(mf*, int i, double* b) { const Build s = stockBuild(garage()[i]); std::copy(s.begin(), s.end(), b); }
void mf_choose(mf* a, int i, const double* b, int start) { Lock l(a->m); a->choose(i, from(i, b), start); }
void mf_build(mf* a, const double* b) { Lock l(a->m); a->rebuild(a->build = from(a->chosen(), b)); }
void mf_compare(mf* a, int stock) { Lock l(a->m); a->compare(stock != 0); }
void mf_set(mf* a, int what, double v) { Lock l(a->m); a->set(what, v); }
void mf_pedals(mf* a, double gas, double brake) { a->pedals(gas, brake); }
void mf_ignition(mf* a) { Lock l(a->m); a->ignition(); }
void mf_shift(mf* a, int d) { Lock l(a->m); a->shift(d); }
void mf_audio(mf* a, float* out, int n) { a->audio(out, n); }
void mf_layout(mf* a, double w, double h, double d, double x, double y, double aw, double ah) { Lock l(a->m); a->room = {x, y, aw, ah}; a->stage.size(w, h, d, a->room); }
void mf_view(mf* a, int v) { Lock l(a->m); if (!a->film.on) a->stage.look(static_cast<draw::View>(v)); }
void mf_drag(mf* a, double x, double y) { Lock l(a->m); if (a->film.on) a->film.drag(x, y); else a->stage.drag(x, y); }
void mf_fling(mf* a) { Lock l(a->m); if (!a->film.on) a->stage.fling(); }
void mf_pinch(mf* a, double k) { Lock l(a->m); if (a->film.on) a->film.pinch(k); else a->stage.pinch(k); }
void mf_tilt(mf* a, double x, double y) { Lock l(a->m); a->stage.tilt(x, y); }
void mf_tick(mf* a, double dt) { Lock l(a->m); a->tick(dt); }
int  mf_state(mf* a, double at, float* out, int room) { if (room < MF_STATE) return 0; std::unique_lock<std::recursive_timed_mutex> l(a->m, std::chrono::milliseconds(4)); if (!l) return 0; a->state(at, out); return MF_STATE; }
int  mf_ink(mf* a, int what, double w, double h, const float** out) { static thread_local draw::Sheet s; s.begin(w, h); if (w > 4 && h > 4) { Lock l(a->m); a->ink(s, what); } *out = s.v.data(); return static_cast<int>(s.v.size()); }
const char* mf_text(mf* a, int what, double v) { static thread_local std::string s; Lock l(a->m); s = a->text(what, v); return s.c_str(); }
void mf_show(mf* a, int page) { Lock l(a->m); a->walk(page); }
int  mf_show_engine(int page) { return Show::shows(page); }
int  mf_show_offers(int engine, int page) { return Show::offers(engine, page); }
void mf_show_pick(mf* a, int engine) { Lock l(a->m); a->pick(engine); }
int  mf_show_switch(mf* a, int on) { Lock l(a->m); return a->flip(on); }
int  mf_show_pedal(int page) { return Show::pedal(page); }
int  mf_show_chapter(int page) { return Show::chapter(page); }
int  mf_show_first(int chapter) { return Show::first(chapter); }
int  mf_show_slides(int page) { return Show::slides(page); }
int  mf_show_pauses(int page) { return Show::pauses(page); }
void mf_show_slide(mf* a, double at) { a->slideTo(at); }
void mf_show_pause(mf* a, int on) { a->pause(on != 0); }
void mf_dyno(mf* a) { Lock l(a->m); a->measure(); }
int  mf_record(mf* a, const char* path) { Lock l(a->m); return a->tape.start(path); }
double mf_record_stop(mf* a) { Lock l(a->m); return a->tape.stop(); }
void mf_quiz_begin(mf* a, int mode, const char* today) { Lock l(a->m); a->begin(mode, today); }
void mf_quiz_answer(mf* a, int e) { Lock l(a->m); a->answer(e); }
void mf_quiz_hint(mf* a) { Lock l(a->m); a->game.hinted = true; }
void mf_quiz_replay(mf* a) { Lock l(a->m); if (a->game.phase == quiz::Ask) a->mystery(); }
void mf_quiz_next(mf* a) { Lock l(a->m); a->next(); }
void mf_quiz_rev(mf* a, int down) { Lock l(a->m); a->rev(down != 0); }
void mf_quiz_end(mf* a, int e, const double* b) { Lock l(a->m); a->leave(e, from(e, b)); }
void mf_quiz(mf* a, int* o) {
    Lock l(a->m); const quiz::Game& g = a->game; std::fill(o, o + MQ_STATE, 0); o[MQ_PHASE] = g.phase; if (g.phase == quiz::Menu) return;
    o[MQ_AT] = g.at; o[MQ_SIZE] = g.size(); o[MQ_SCORE] = g.score; o[MQ_POINTS] = g.points; o[MQ_HINTED] = g.hinted; o[MQ_ANSWER] = g.now().answer; o[MQ_PICKED] = g.picked; o[MQ_RIGHT] = g.right(); o[MQ_LAST] = g.last(); for (int k = 0; k < 6; ++k) o[MQ_OPTION + k] = g.now().options[k];
}
