// SPDX-License-Identifier: MIT
// Draws the stage with OpenGL ES 3, on Android and in the tests. The shaders are the web's own: tools/build-phone.mjs
// copies them out of web/public/js/gl.js into shaders.hpp. The order of the passes is the same as in gl.js.
#pragma once
#include <GLES3/gl3.h>
#include <cstring>
#include <string>
#include <unordered_map>
#include "place.hpp"
#include "shaders.hpp"
#include "stage.hpp"

namespace draw {

class Gles {
public:
    std::string error;
    bool ready() const { return made; }

    // Call with a current context. Everything the last context held is gone, so nothing is freed.
    bool make() {
        made = false; error.clear(); meshes.clear(); spot.forget(); w = h = 0; summed = {}; for (GLuint& t : tex) t = 0; for (GLuint& f : to) f = 0;
        const std::string flat = "#version 300 es\nlayout(location=0) in vec2 p; layout(location=1) in vec4 c; out vec4 k; void main(){ k = c; gl_Position = vec4(p,0.,1.); }", paint = "#version 300 es\nprecision mediump float; in vec4 k; out vec4 o; void main(){ o = k; }";
        solid = program(shader::VS, shader::FS); shell = program(shader::VS, shader::SHELL); glow = program(shader::VS, shader::GLOW); mist = program(shader::VS, shader::GAS); blur = program(shader::QUAD, shader::BLUR); merge = program(shader::QUAD, shader::MERGE); moment = program(shader::QUAD, shader::MOMENT); smooth = program(shader::QUAD, shader::SMOOTH); copy = program(shader::QUAD, shader::COPY); ink = program(flat.c_str(), paint.c_str());
        std::string moving = shader::FINAL; last[0] = program(shader::QUAD, moving.c_str()); moving.insert(moving.find('\n') + 1, "#define MOVING\n"); last[1] = program(shader::QUAD, moving.c_str()); deep = halves();
        glGenVertexArrays(1, &empty); glGenVertexArrays(1, &inkArray); glGenBuffers(1, &inkBuffer); glBindVertexArray(inkArray); glBindBuffer(GL_ARRAY_BUFFER, inkBuffer);
        glEnableVertexAttribArray(0); glVertexAttribPointer(0, 2, GL_FLOAT, GL_FALSE, sizeof(Corner), nullptr); glEnableVertexAttribArray(1); glVertexAttribPointer(1, 4, GL_UNSIGNED_BYTE, GL_TRUE, sizeof(Corner), reinterpret_cast<void*>(8)); glBindVertexArray(0);
        return made = error.empty();
    }

    // W, H: the surface in pixels. The engine may be drawn smaller, the floor and the edges never are.
    void frame(const Still& s, int W, int H, GLuint screen = 0) {
        if (!made || W < 8 || H < 8) return;
        const bool shows = s.shows && spot.find(s.reach(), W, H, std::min(1.0, s.scale() * s.W / W)); if (shows) engine(s); else summed = {};
        glBindFramebuffer(GL_FRAMEBUFFER, screen); glViewport(0, 0, W, H); glDisable(GL_DEPTH_TEST); glClearColor(0.0588f, 0.0745f, 0.0824f, 1); glClear(GL_COLOR_BUFFER_BIT); glEnable(GL_BLEND); glBlendFunc(GL_ONE, GL_ONE_MINUS_SRC_ALPHA);
        paint(s.floor);
        if (shows) {
            glViewport(spot.x, spot.y, spot.w, spot.h); if (spot.iw < spot.w) flat(copy, o1); else flat(smooth, o0); glViewport(0, 0, W, H);
        }
        paint(s.over); glDisable(GL_BLEND); glBindVertexArray(0); sweep();
    }
    std::string name() const { const auto* s = reinterpret_cast<const char*>(glGetString(GL_RENDERER)); return s ? s : "unknown"; }

private:
    struct Program { GLuint id = 0; std::unordered_map<std::string, GLint> at; };
    struct Loaded { std::weak_ptr<Mesh> of; GLuint array = 0, points = 0, order = 0; GLsizei n = 0; };
    Program solid, shell, glow, mist, blur, moment, merge, smooth, copy, last[2], ink; const Program* now = nullptr; std::unordered_map<int, Loaded> meshes; bool made = false; Place spot; int w = 0, h = 0;
    // The pictures: t the parts that stand still, s the casings, q and r the smeared light, k what turns at one moment, m all its moments added up, and o the finished picture, before and after its edges are smoothed.
    enum { tC, tN, tE, tD, sN, sF, sD, q0, q1, r0, r1, kC, kN, kE, kD, mC, mE, mI, o0, o1, PICTURES }; enum { fSolid, fLight, fShell, fq0, fq1, fr0, fr1, fKept, fKeptLight, fSum, fo0, fo1, TARGETS };
    std::array<GLuint, PICTURES> tex{}; std::array<GLuint, TARGETS> to{}; GLuint empty = 0, inkArray = 0, inkBuffer = 0; bool deep = false; std::array<int, 6> summed{};       // deep: more than 8 bits a color. summed: the place the moments of the last picture were added up for

    Program program(const char* vs, const char* fs) {
        Program p; p.id = glCreateProgram(); char log[1024];
        for (auto [type, text] : {std::pair<GLenum, const char*>{GL_VERTEX_SHADER, vs}, {GL_FRAGMENT_SHADER, fs}}) {
            const GLuint s = glCreateShader(type); glShaderSource(s, 1, &text, nullptr); glCompileShader(s); GLint ok = 0; glGetShaderiv(s, GL_COMPILE_STATUS, &ok);
            if (!ok) { glGetShaderInfoLog(s, sizeof log, nullptr, log); error += log; } glAttachShader(p.id, s); glDeleteShader(s);
        }
        glLinkProgram(p.id); GLint ok = 0; glGetProgramiv(p.id, GL_LINK_STATUS, &ok); if (!ok) { glGetProgramInfoLog(p.id, sizeof log, nullptr, log); error += log; return p; }
        GLint n = 0; glGetProgramiv(p.id, GL_ACTIVE_UNIFORMS, &n); for (GLint k = 0; k < n; ++k) { char name[64]; GLint many; GLenum type; glGetActiveUniform(p.id, k, sizeof name, nullptr, &many, &type, name); std::string q = name; if (q.size() > 3 && q.substr(q.size() - 3) == "[0]") q.resize(q.size() - 3); p.at[q] = glGetUniformLocation(p.id, name); }
        return p;
    }
    void use(const Program& p) { glUseProgram(p.id); now = &p; }
    GLint at(const char* n) const { const auto f = now->at.find(n); return f == now->at.end() ? -1 : f->second; }
    void one(const char* n, double v) { glUniform1f(at(n), static_cast<float>(v)); }
    void part() { glUniform2f(at("part"), static_cast<float>(spot.iw) / static_cast<float>(spot.tw), static_cast<float>(spot.ih) / static_cast<float>(spot.th)); }
    // Whether half floats can be drawn into. With only 8 bits a color a trace of the last pictures would never fade.
    static bool halves() {
        GLint n = 0, a = 0, b = 0; glGetIntegerv(GL_MAJOR_VERSION, &a); glGetIntegerv(GL_MINOR_VERSION, &b); if (a * 10 + b >= 32) return true;
        glGetIntegerv(GL_NUM_EXTENSIONS, &n); for (GLint k = 0; k < n; ++k) { const auto* e = reinterpret_cast<const char*>(glGetStringi(GL_EXTENSIONS, static_cast<GLuint>(k))); if (e && (!std::strcmp(e, "GL_EXT_color_buffer_half_float") || !std::strcmp(e, "GL_EXT_color_buffer_float"))) return true; } return false;
    }
    // A pass that draws outlines, with the first n of its pictures.
    void inked(const Program& p, std::initializer_list<std::pair<const char*, int>> pictures, int n = 99) {
        use(p); glBindVertexArray(empty); int unit = 0; for (auto [name, t] : pictures) { if (unit >= n) break; glActiveTexture(GL_TEXTURE0 + static_cast<GLenum>(unit)); glBindTexture(GL_TEXTURE_2D, tex[t]); glUniform1i(at(name), unit++); }
        part(); one("ink", 0.85);
    }
    // One finished picture, smoothed or as it is.
    void flat(const Program& p, int from) { use(p); glBindVertexArray(empty); glActiveTexture(GL_TEXTURE0); glBindTexture(GL_TEXTURE_2D, tex[from]); glUniform1i(at("t"), 0); part(); glUniform2f(at("px"), 1.0f / static_cast<float>(spot.tw), 1.0f / static_cast<float>(spot.th)); glDrawArrays(GL_TRIANGLES, 0, 3); }
    void three(const char* n, V3 v) { glUniform3f(at(n), static_cast<float>(v.x), static_cast<float>(v.y), static_cast<float>(v.z)); }

    void draw(const Item& it) {
        glUniformMatrix4fv(at("model"), 1, GL_FALSE, it.m.data()); Loaded& l = meshes[it.mesh->id];
        if (!l.array) {
            l.of = it.mesh; l.n = static_cast<GLsizei>(it.mesh->i.size()); glGenVertexArrays(1, &l.array); glBindVertexArray(l.array); glGenBuffers(1, &l.points); glBindBuffer(GL_ARRAY_BUFFER, l.points); glBufferData(GL_ARRAY_BUFFER, static_cast<GLsizeiptr>(it.mesh->v.size() * 4), it.mesh->v.data(), GL_STATIC_DRAW);
            for (GLuint k = 0; k < 3; ++k) { glEnableVertexAttribArray(k); glVertexAttribPointer(k, k < 2 ? 3 : 1, GL_FLOAT, GL_FALSE, 28, reinterpret_cast<void*>(static_cast<uintptr_t>(k * 12))); }
            glGenBuffers(1, &l.order); glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, l.order); glBufferData(GL_ELEMENT_ARRAY_BUFFER, static_cast<GLsizeiptr>(it.mesh->i.size() * 4), it.mesh->i.data(), GL_STATIC_DRAW);
        }
        glBindVertexArray(l.array); glDrawElements(GL_TRIANGLES, l.n, GL_UNSIGNED_INT, nullptr);
    }
    void sweep() { for (auto it = meshes.begin(); it != meshes.end();) { if (it->second.of.expired()) { glDeleteVertexArrays(1, &it->second.array); glDeleteBuffers(1, &it->second.points); glDeleteBuffers(1, &it->second.order); it = meshes.erase(it); } else ++it; } }

    void textures(int w, int h) {
        glDeleteTextures(PICTURES, tex.data()); glDeleteFramebuffers(TARGETS, to.data()); summed = {};
        const auto make = [&](std::initializer_list<int> which, int by, GLenum f) { for (int k : which) { glGenTextures(1, &tex[k]); glBindTexture(GL_TEXTURE_2D, tex[k]); glTexStorage2D(GL_TEXTURE_2D, 1, f, std::max(1, w >> by), std::max(1, h >> by)); const GLint q = f == GL_DEPTH_COMPONENT24 ? GL_NEAREST : GL_LINEAR; glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, q); glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, q); glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE); glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE); } };
        const auto target = [&](int which, std::initializer_list<int> colors, int depth) { glGenFramebuffers(1, &to[which]); glBindFramebuffer(GL_FRAMEBUFFER, to[which]); std::vector<GLenum> list; for (int c : colors) { list.push_back(GL_COLOR_ATTACHMENT0 + static_cast<GLenum>(list.size())); glFramebufferTexture2D(GL_FRAMEBUFFER, list.back(), GL_TEXTURE_2D, tex[c], 0); } if (depth) glFramebufferTexture2D(GL_FRAMEBUFFER, GL_DEPTH_ATTACHMENT, GL_TEXTURE_2D, tex[depth], 0); glDrawBuffers(static_cast<GLsizei>(list.size()), list.data()); };
        make({tC, tN, tE, sN, sF, kC, kN, kE, o0, o1}, 0, GL_RGBA8); make({tD, sD, kD}, 0, GL_DEPTH_COMPONENT24); make({q0, q1}, 2, GL_RGBA8); make({r0, r1}, 3, GL_RGBA8); make({mC, mE}, 0, deep ? GL_RGBA16F : GL_RGBA8); make({mI}, 0, deep ? GL_R16F : GL_R8);
        target(fSolid, {tC, tN, tE}, tD); target(fLight, {tE}, 0); target(fShell, {sN, sF}, sD); target(fq0, {q0}, 0); target(fq1, {q1}, 0); target(fr0, {r0}, 0); target(fr1, {r1}, 0); target(fKept, {kC, kN, kE}, kD); target(fKeptLight, {kE}, 0); target(fSum, {mC, mE, mI}, 0); target(fo0, {o0}, 0); target(fo1, {o1}, 0);
    }

    void engine(const Still& s) {
        if (spot.grown) { textures(spot.tw, spot.th); w = 0; }
        if (w != spot.iw || h != spot.ih) { w = spot.iw; h = spot.ih; glDisable(GL_SCISSOR_TEST); glClearColor(0, 0, 0, 0); for (int f : {fq0, fq1, fr0, fr1, fo0, fo1}) { glBindFramebuffer(GL_FRAMEBUFFER, to[f]); glClear(GL_COLOR_BUFFER_BIT); } }     // or old light would leak in from the sides
        const M4 vp = spot.look(s.cam.vp); const double light = 0.42 + 0.58 * s.lit;
        const GLfloat none[4] = {0, 0, 0, 0}, far = 1; const auto clear = [&](int f, int n) { glBindFramebuffer(GL_FRAMEBUFFER, to[f]); for (GLint k = 0; k < n; ++k) glClearBufferfv(GL_COLOR, k, none); glClearBufferfv(GL_DEPTH, 0, &far); };
        const M4* seen = &vp; const auto view = [&] { glUniformMatrix4fv(at("vp"), 1, GL_FALSE, seen->data()); three("eye", s.cam.eye); }; const auto start = [] { glDisable(GL_BLEND); glEnable(GL_DEPTH_TEST); glDepthFunc(GL_LESS); glDepthMask(GL_TRUE); };
        const auto solids = [&](const std::vector<Item>& items) {
            use(solid); view(); three("sun", s.cam.sun); static constexpr GLfloat dark[12] = {}; bool lit = true;                     // lit: whether the last part had a lamp
            for (const Item& it : items) if (it.layer == Layer::Solid) { three("color", it.color * light); glUniform2f(at("hot"), static_cast<float>(it.hot0), static_cast<float>(it.hot1)); one("id", it.id / 255.0); one("rough", it.rough); one("waveOn", it.wave ? 1 : 0); one("cold", it.cold ? 1 : 0); if (it.wave) glUniform1fv(at("wave"), 8, it.wave->data()); if (it.lamp || lit) glUniform4fv(at("lamp"), 3, it.lamp ? it.g.data() : dark); lit = it.lamp; draw(it); }
        };
        // The gas adds its light to what is there, but reads how far away the solid parts are (deep), so that picture can't be written to meanwhile. Of a space only the far side is drawn, once for each ray through it, and of the skin of a port both.
        const auto gas = [&](const std::vector<Item>& items, int f, int deep) {
            glBindFramebuffer(GL_FRAMEBUFFER, to[f]); use(mist); view(); glEnable(GL_BLEND); glBlendFunc(GL_ONE, GL_ONE); glActiveTexture(GL_TEXTURE0); glBindTexture(GL_TEXTURE_2D, tex[deep]); glUniform1i(at("tD"), 0); glCullFace(GL_FRONT);
            for (const Item& it : items) if (it.layer == Layer::Gas) { if (it.g[24] == 1) glDisable(GL_CULL_FACE); else { glEnable(GL_CULL_FACE); glFrontFace(it.flip ? GL_CW : GL_CCW); } glUniform4fv(at("g"), 8, it.g.data()); draw(it); }
            glDisable(GL_CULL_FACE);
        };
        glViewport(0, 0, w, h); glDisable(GL_SCISSOR_TEST); start(); clear(fSolid, 3); solids(s.items);
        use(glow); glDepthMask(GL_FALSE); glEnable(GL_BLEND); glBlendFunc(GL_ONE, GL_ONE); view(); for (const Item& it : s.items) if (it.layer == Layer::Glow) { three("color", it.color); one("soft", it.soft); draw(it); }
        if (s.moments == 1) gas(s.items, fLight, tD);
        start(); clear(fShell, 2); use(shell); view(); if (s.ghost() > 0.01) for (const Item& it : s.items) if (it.layer == Layer::Shell) { one("id", it.id / 255.0); draw(it); }

        // What turns, at each of the picture's moments, inked and added up
        // A new sum is written, not blended with 0 times what new memory holds: that can be no number at all, and stays. And it is the constant color that fades the old one, because the Android emulator's driver gets the constant alpha wrong for half floats.
        if (s.moments > 1) {
            const std::array<int, 6> here{spot.x, spot.y, spot.w, spot.h, w, h}; const float fresh = here == summed && deep ? static_cast<float>(s.fresh) : 1; summed = here; const float kept = 1 - fresh; glBlendColor(kept, kept, kept, kept);
            M4 moved{}; seen = &moved; Place::Reach turning{}; const auto only = [&](int m) { const auto r = spot.pixels(turning, m); glScissor(r[0], r[1], r[2], r[3]); };
            for (int k = 0; k < s.moments; ++k) {
                moved = spot.nudge(vp, k, s.moments); start(); if (k) { turning = Place::reach(s.quick[k], moved); glEnable(GL_SCISSOR_TEST); only(Place::RIM * 2); }        // only where something turns
                clear(fKept, 3); glBindFramebuffer(GL_READ_FRAMEBUFFER, to[fSolid]); glBlitFramebuffer(0, 0, w, h, 0, 0, w, h, GL_DEPTH_BUFFER_BIT, GL_NEAREST);
                glBindFramebuffer(GL_FRAMEBUFFER, to[fKept]); solids(s.quick[k]); gas(s.quick[k], fKeptLight, kD);
                glBindFramebuffer(GL_FRAMEBUFFER, to[fSum]); if (k) only(Place::RIM); glDisable(GL_DEPTH_TEST); if (k || kept > 0) glEnable(GL_BLEND); else glDisable(GL_BLEND); glBlendFunc(GL_ONE, k ? GL_ONE : GL_CONSTANT_COLOR); inked(moment, {{"tC", kC}, {"tN", kN}, {"tE", kE}, {"tD", kD}, {"sD", sD}}); one("share", fresh / static_cast<float>(s.moments)); one("flash", s.flash); glDrawArrays(GL_TRIANGLES, 0, 3);
            }
            glDisable(GL_SCISSOR_TEST); glBindFramebuffer(GL_FRAMEBUFFER, to[fLight]); glEnable(GL_BLEND); glBlendFunc(GL_ONE, GL_ONE_MINUS_SRC_ALPHA); use(merge); part(); int unit = 0;
            for (auto [name, t] : {std::pair<const char*, int>{"mC", mC}, {"mE", mE}}) { glActiveTexture(GL_TEXTURE0 + static_cast<GLenum>(unit)); glBindTexture(GL_TEXTURE_2D, tex[t]); glUniform1i(at(name), unit++); } glDrawArrays(GL_TRIANGLES, 0, 3);
        } else summed = {};

        // glow, smeared at a quarter and an eighth of the size
        glDisable(GL_BLEND); glDisable(GL_DEPTH_TEST); glDepthMask(GL_TRUE); glBindVertexArray(empty); use(blur); glActiveTexture(GL_TEXTURE0); glUniform1i(at("t"), 0); part();
        const auto pass = [&](int f, int from, int by, double dx, double dy) { glBindFramebuffer(GL_FRAMEBUFFER, to[f]); glViewport(0, 0, w >> by, h >> by); glBindTexture(GL_TEXTURE_2D, tex[from]); glUniform2f(at("d"), static_cast<float>(dx / (spot.tw >> by)), static_cast<float>(dy / (spot.th >> by))); glDrawArrays(GL_TRIANGLES, 0, 3); };
        pass(fq0, tE, 2, 1, 0); pass(fq1, q0, 2, 0, 1); pass(fq0, q1, 2, 1.6, 0); pass(fq1, q0, 2, 0, 1.6);
        pass(fr0, q1, 3, 1.5, 0); pass(fr1, r0, 3, 0, 1.5); pass(fr0, r1, 3, 2.8, 0); pass(fr1, r0, 3, 0, 2.8);

        // all of it put together, and where the screen has finer pixels than that, smoothed before it is enlarged
        const bool many = s.moments > 1; glViewport(0, 0, w, h); glBindFramebuffer(GL_FRAMEBUFFER, to[fo0]); inked(last[many], {{"tC", tC}, {"tN", tN}, {"tE", tE}, {"tD", tD}, {"sN", sN}, {"sF", sF}, {"sD", sD}, {"b1", q1}, {"b2", r1}, {"mC", mC}, {"mE", mE}, {"mI", mI}}, many ? 12 : 9);
        one("ghost", s.ghost()); one("reveal", s.reveal); glDrawArrays(GL_TRIANGLES, 0, 3); if (spot.iw < spot.w) { glBindFramebuffer(GL_FRAMEBUFFER, to[fo1]); flat(smooth, o0); }
    }
    void paint(const Painter& p) {
        if (p.v.empty()) return;
        use(ink); glBindVertexArray(inkArray); glBindBuffer(GL_ARRAY_BUFFER, inkBuffer); glBufferData(GL_ARRAY_BUFFER, static_cast<GLsizeiptr>(p.v.size() * sizeof(Corner)), p.v.data(), GL_STREAM_DRAW); glDrawArrays(GL_TRIANGLES, 0, static_cast<GLsizei>(p.v.size()));
    }
};

}  // namespace draw
