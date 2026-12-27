// SPDX-License-Identifier: MIT
// Between Core.kt and the shared C++: the loudspeaker, the picture, and one function for each call of manifold.h.
#include <jni.h>
#include <condition_variable>
#include "../../../../../phone/app.hpp"
#include "../../../../../phone/gles.hpp"
#include "../../../../../phone/rhythm.hpp"
#include "ahead.hpp"
#if __has_include(<aaudio/AAudio.h>)
#include <aaudio/AAudio.h>
#define SPEAKER 1
#endif

namespace {

mf* app() { static mf* one = mf_new(); return one; }
using Lock = std::lock_guard<std::recursive_timed_mutex>;

// Plays the simulation, which is worked out ahead of time (ahead.hpp). A phone's sound path goes away when headphones are plugged in or a call begins, so one thread
// looks after it: opens it, opens it again, and where there is no loudspeaker at all keeps the engine turning in silence.
class Speaker {
public:
    void start() { std::lock_guard<std::mutex> l(m); if (on) return; on = true; keeper = std::thread([this] { keep(); }); }
    void stop() { { std::lock_guard<std::mutex> l(m); if (!on) return; on = false; } wake.notify_all(); keeper.join(); }
    // state: 0 off, 1 playing, 2 silent; rate, frames in a burst, frames held, underruns, times reopened, frames made, the last error, whether Android was asked for a fast core
    void facts(int* o) { o[0] = on ? (silent ? 2 : 1) : 0; o[1] = rate; o[2] = burst; o[3] = held + ahead.reserve(); o[4] = under + ahead.missed(); o[5] = reopened; o[6] = static_cast<int>(made & 0x7FFFFFFF); o[7] = lastError; o[8] = ahead.hurried(); }
private:
    std::mutex m; std::condition_variable wake; std::thread keeper; std::atomic<bool> on{false}, silent{false}, broken{false};
    std::atomic<int> rate{0}, burst{0}, held{0}, under{0}, reopened{0}, lastError{0}; std::atomic<uint32_t> made{0};
    Ahead ahead{[](float* out, int n, int waiting) { app()->lead = waiting; mf_audio(app(), out, n); }};
    bool nap(int ms) { std::unique_lock<std::mutex> l(m); wake.wait_for(l, std::chrono::milliseconds(ms), [this] { return !on || broken; }); return on; }
#ifdef SPEAKER
    AAudioStream* stream = nullptr;
    static aaudio_data_callback_result_t play(AAudioStream* s, void* me, void* out, int32_t n) {
        auto* q = static_cast<Speaker*>(me); q->ahead.read(static_cast<float*>(out), n); q->made += static_cast<uint32_t>(n);
        const int x = AAudioStream_getXRunCount(s);                       // it stuttered: hold a little more from now on
        if (x > q->under) { q->under = x; q->held = AAudioStream_setBufferSizeInFrames(s, std::min(AAudioStream_getBufferSizeInFrames(s) + q->burst, AAudioStream_getBufferCapacityInFrames(s))); }
        return AAUDIO_CALLBACK_RESULT_CONTINUE;
    }
    static void lost(AAudioStream*, void* me, aaudio_result_t why) { auto* q = static_cast<Speaker*>(me); q->lastError = why; q->broken = true; q->wake.notify_all(); }
    bool open() {
        AAudioStreamBuilder* b = nullptr; if (AAudio_createStreamBuilder(&b) != AAUDIO_OK) return false;
        AAudioStreamBuilder_setPerformanceMode(b, AAUDIO_PERFORMANCE_MODE_LOW_LATENCY); AAudioStreamBuilder_setFormat(b, AAUDIO_FORMAT_PCM_FLOAT); AAudioStreamBuilder_setChannelCount(b, 2); AAudioStreamBuilder_setSampleRate(b, 48000);
        AAudioStreamBuilder_setUsage(b, AAUDIO_USAGE_GAME); AAudioStreamBuilder_setContentType(b, AAUDIO_CONTENT_TYPE_MUSIC); AAudioStreamBuilder_setDataCallback(b, play, this); AAudioStreamBuilder_setErrorCallback(b, lost, this);
        broken = false; under = 0; aaudio_result_t r = AAudioStreamBuilder_openStream(b, &stream); AAudioStreamBuilder_delete(b); if (r != AAUDIO_OK) { lastError = r; stream = nullptr; return false; }
        rate = AAudioStream_getSampleRate(stream); burst = std::max(1, AAudioStream_getFramesPerBurst(stream)); held = AAudioStream_setBufferSizeInFrames(stream, std::max(burst * 3, 384));
        ahead.start(burst); r = AAudioStream_requestStart(stream); if (r != AAUDIO_OK) { lastError = r; close(); return false; } return true;
    }
    void close() { if (!stream) return; AAudioStream_requestStop(stream); AAudioStream_close(stream); stream = nullptr; ahead.stop(); }
#else
    bool open() { return false; } void close() {}
#endif
    void keep() {
        using Clock = std::chrono::steady_clock; std::vector<float> nowhere(960); silent = !open(); uint32_t was = made; int still = 0, wait = 50;      // in silence: how many hundredths of a second until it asks for the loudspeaker again, longer each time
        while (on) {
            if (broken) { close(); broken = false; ++reopened; if (!nap(120)) break; silent = !open(); was = made; still = 0; }
            else if (!silent) { if (!nap(250)) break; if (broken) continue; const uint32_t n = made; still = n == was ? still + 1 : 0; if (!still) wait = 50; was = n; if (still >= 6) { close(); silent = true; } }
            else { ahead.start(480); auto due = Clock::now(); for (int k = 0; k < wait && on; ++k) { ahead.read(nowhere.data(), 480); made += 480; due = std::max(due + std::chrono::milliseconds(10), Clock::now()); std::this_thread::sleep_until(due); } ahead.stop(); wait = std::min(wait * 2, 1500); if (on && open()) { silent = false; was = made; still = 0; ++reopened; } }
        }
        close(); silent = false;
    }
};
Speaker& speaker() { static Speaker one; return one; }

draw::Gles& picture() { static draw::Gles one; return one; }
draw::Rhythm rhythm;

// Between the display's clock and the drawing, which have a thread each. While the engine runs the clock only asks for the next picture. Once two in a row are the same, it
// works the next ones out itself and asks for one only when something moves again.
class Pictures {
public:
    bool beat(double at) {
        if (!rhythm.beat(at, 0, lively)) return false; if (!rests) return true;
        const std::lock_guard<std::mutex> l(m); if (next(w, h) && still.same(last)) return false; rests = false; ready = true; return true;
    }
    void draw(int width, int height) {
        const std::lock_guard<std::mutex> l(m); bool goes = true; if (!ready || width != w || height != h) goes = next(width, height); ready = false;
        picture().frame(still, width, height); rests = goes && still.same(last); still.drawn(last);
    }
private:
    // Moves the engine on. False when that took so long that the screen may have been away meanwhile.
    bool next(int width, int height) {
        w = width; h = height; bool heavy; const double dt = rhythm.since(heavy); const Lock l(app()->m); auto& s = app()->stage; if (heavy) s.lighter(); s.canvas(w / s.density, h / s.density); app()->tick(std::min(dt, 0.1)); still.take(s); lively = s.lively > 0; return dt < 0.1;
    }
    std::mutex m; std::atomic<bool> rests{false}, lively{true}; bool ready = false; int w = 0, h = 0; draw::Still still, last;
};
Pictures pictures;
std::string rendererName;

Build buildFrom(JNIEnv* e, jdoubleArray a) { Build b{}; e->GetDoubleArrayRegion(a, 0, MF_BUILD, b.data()); return b; }
jstring say(JNIEnv* e, const std::string& t) {                            // NewStringUTF wants its own kind of UTF-8, which has no emoji
    const jbyteArray raw = e->NewByteArray(static_cast<jsize>(t.size())); e->SetByteArrayRegion(raw, 0, static_cast<jsize>(t.size()), reinterpret_cast<const jbyte*>(t.data()));
    const jclass c = e->FindClass("java/lang/String"); return static_cast<jstring>(e->NewObject(c, e->GetMethodID(c, "<init>", "([BLjava/lang/String;)V"), raw, e->NewStringUTF("UTF-8")));
}
std::string text(JNIEnv* e, jstring t) { const char* c = e->GetStringUTFChars(t, nullptr); std::string s = c; e->ReleaseStringUTFChars(t, c); return s; }

}  // namespace

#define FN(type, name, ...) extern "C" JNIEXPORT type JNICALL Java_com_au12_manifold_Core_##name([[maybe_unused]] JNIEnv* e, jobject , ##__VA_ARGS__)

FN(jint, count) { return mf_count(); }
FN(jdoubleArray, stock, jint engine) { Build b{}; mf_stock(app(), engine, b.data()); const jdoubleArray a = e->NewDoubleArray(MF_BUILD); e->SetDoubleArrayRegion(a, 0, MF_BUILD, b.data()); return a; }
FN(void, choose, jint engine, jdoubleArray b, jint start) { const Build q = buildFrom(e, b); mf_choose(app(), engine, q.data(), start); }
FN(void, build, jdoubleArray b) { const Build q = buildFrom(e, b); mf_build(app(), q.data()); }
FN(void, compare, jboolean stock) { mf_compare(app(), stock); }
FN(void, set, jint what, jdouble v) { mf_set(app(), what, v); }
FN(void, pedals, jdouble gas, jdouble brake) { mf_pedals(app(), gas, brake); }
FN(void, ignition) { mf_ignition(app()); }
FN(void, shift, jint dir) { mf_shift(app(), dir); }
FN(void, layout, jdouble w, jdouble h, jdouble d, jdouble x, jdouble y, jdouble aw, jdouble ah) { mf_layout(app(), w, h, d, x, y, aw, ah); }
FN(void, view, jint v) { mf_view(app(), v); }
FN(void, drag, jdouble x, jdouble y) { mf_drag(app(), x, y); }
FN(void, fling) { mf_fling(app()); }
FN(void, pinch, jdouble k) { mf_pinch(app(), k); }
FN(void, tilt, jdouble x, jdouble y) { mf_tilt(app(), x, y); }
FN(void, state, jdouble at, jfloatArray out) { float s[MF_STATE]; if (mf_state(app(), at, s, MF_STATE)) e->SetFloatArrayRegion(out, 0, std::min<jsize>(MF_STATE, e->GetArrayLength(out)), s); }
FN(jfloatArray, ink, jint what, jdouble w, jdouble h) { const float* v = nullptr; const int n = mf_ink(app(), what, w, h, &v); const jfloatArray a = e->NewFloatArray(n); e->SetFloatArrayRegion(a, 0, n, v); return a; }
FN(jstring, text, jint what, jdouble v) { return say(e, mf_text(app(), what, v)); }
FN(void, dyno) { mf_dyno(app()); }
FN(jboolean, record, jstring path) { return mf_record(app(), text(e, path).c_str()) != 0; }
FN(jdouble, recordStop) { return mf_record_stop(app()); }
FN(void, show, jint page) { mf_show(app(), page); }
FN(jint, showEngine, jint page) { return mf_show_engine(page); }
FN(jint, showOffers, jint engine, jint page) { return mf_show_offers(engine, page); }
FN(void, showPick, jint engine) { mf_show_pick(app(), engine); }
FN(jint, showSwitch, jint on) { return mf_show_switch(app(), on); }
FN(jint, showPedal, jint page) { return mf_show_pedal(page); }
FN(jint, showChapter, jint page) { return mf_show_chapter(page); }
FN(jint, showFirst, jint chapter) { return mf_show_first(chapter); }
FN(jint, showSlides, jint page) { return mf_show_slides(page); }
FN(jint, showPauses, jint page) { return mf_show_pauses(page); }
FN(void, showSlide, jdouble at) { mf_show_slide(app(), at); }
FN(void, showPause, jboolean on) { mf_show_pause(app(), on); }
FN(void, quizBegin, jint mode, jstring today) { mf_quiz_begin(app(), mode, text(e, today).c_str()); }
FN(void, quizAnswer, jint engine) { mf_quiz_answer(app(), engine); }
FN(void, quizHint) { mf_quiz_hint(app()); }
FN(void, quizReplay) { mf_quiz_replay(app()); }
FN(void, quizNext) { mf_quiz_next(app()); }
FN(void, quizRev, jboolean down) { mf_quiz_rev(app(), down); }
FN(void, quizEnd, jint engine, jdoubleArray b) { const Build q = buildFrom(e, b); mf_quiz_end(app(), engine, q.data()); }
FN(jintArray, quiz) { int q[MQ_STATE]; mf_quiz(app(), q); const jintArray a = e->NewIntArray(MQ_STATE); e->SetIntArrayRegion(a, 0, MQ_STATE, reinterpret_cast<const jint*>(q)); return a; }
FN(void, speaker, jboolean on) { if (on) speaker().start(); else speaker().stop(); }
FN(jintArray, speakerFacts) { int q[9]; speaker().facts(q); const jintArray a = e->NewIntArray(9); e->SetIntArrayRegion(a, 0, 9, reinterpret_cast<const jint*>(q)); return a; }
FN(void, pump, jint frames) { std::vector<float> a(960); while (frames > 0) { const int n = std::min<int>(frames, 480); mf_audio(app(), a.data(), n); frames -= n; } }
FN(jstring, pictureMake) { const bool ok = picture().make(); const std::string name = picture().name(); { const Lock l(app()->m); rendererName = ok ? name : name + ", which failed: " + picture().error; } return say(e, ok ? "" : picture().error); }
FN(jboolean, beat, jlong nanos) { return pictures.beat(static_cast<double>(nanos) / 1e9); }
FN(void, pictureDraw, jint w, jint h) { pictures.draw(w, h); }
FN(void, tick, jdouble dt) { mf_tick(app(), dt); }
FN(jstring, pictureName) { const Lock l(app()->m); return say(e, rendererName); }

#ifndef __ANDROID__
#include <EGL/egl.h>
#include <EGL/eglext.h>
// For the screen tests: the picture as it is now, drawn without a window.
extern "C" JNIEXPORT jintArray JNICALL Java_com_au12_manifold_Bench_picture(JNIEnv* e, jobject, jint w, jint h) {
    static EGLDisplay d; static EGLContext c;
    if (!c) {
        const auto platform = reinterpret_cast<PFNEGLGETPLATFORMDISPLAYEXTPROC>(eglGetProcAddress("eglGetPlatformDisplayEXT")); d = platform(EGL_PLATFORM_SURFACELESS_MESA, nullptr, nullptr); eglInitialize(d, nullptr, nullptr); eglBindAPI(EGL_OPENGL_ES_API);
        const EGLint want[] = {EGL_SURFACE_TYPE, EGL_PBUFFER_BIT, EGL_RENDERABLE_TYPE, EGL_OPENGL_ES3_BIT, EGL_NONE}, three[] = {EGL_CONTEXT_MAJOR_VERSION, 3, EGL_NONE}; EGLConfig f; EGLint n; eglChooseConfig(d, want, &f, 1, &n); c = eglCreateContext(d, f, EGL_NO_CONTEXT, three);
    }
    eglMakeCurrent(d, EGL_NO_SURFACE, EGL_NO_SURFACE, c); static draw::Gles gl; static const bool ok = gl.make(); if (!ok) { std::fprintf(stderr, "%s\n", gl.error.c_str()); return nullptr; }
    GLuint t, f; glGenTextures(1, &t); glBindTexture(GL_TEXTURE_2D, t); glTexStorage2D(GL_TEXTURE_2D, 1, GL_RGBA8, w, h); glGenFramebuffers(1, &f); glBindFramebuffer(GL_FRAMEBUFFER, f); glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, t, 0);
    static draw::Still still; { const Lock l(app()->m); still.take(app()->stage); } gl.frame(still, w, h, f);
    std::vector<uint8_t> px(static_cast<size_t>(w) * h * 4); glBindFramebuffer(GL_FRAMEBUFFER, f); glReadPixels(0, 0, w, h, GL_RGBA, GL_UNSIGNED_BYTE, px.data()); glDeleteFramebuffers(1, &f); glDeleteTextures(1, &t); eglMakeCurrent(d, EGL_NO_SURFACE, EGL_NO_SURFACE, EGL_NO_CONTEXT);
    std::vector<jint> out(static_cast<size_t>(w) * h); for (int y = 0; y < h; ++y) for (int x = 0; x < w; ++x) { const uint8_t* p = &px[(static_cast<size_t>(h - 1 - y) * w + x) * 4]; out[static_cast<size_t>(y) * w + x] = static_cast<jint>(0xff000000u | p[0] << 16 | p[1] << 8 | p[2]); }
    const jintArray a = e->NewIntArray(w * h); e->SetIntArrayRegion(a, 0, w * h, out.data()); return a;
}
#endif
