// SPDX-License-Identifier: MIT
// Where the camera is on each page of the walk (show.hpp), and which parts of the engine step aside. The apps' stage only follows.
#pragma once
#include "engine.hpp"

namespace shots {
struct Shot { static constexpr int N = 16, TAGS = 4; double v[N]{}; const char* tags[TAGS]{}; };      // tags: names of parts, drawn over the picture by Show::tags()
// shown: seconds on this page. slid: where its slider is, 0 to 1. switched: whether its switch is on.
inline Shot shot(int page, double shown, double slid, bool switched, const EngineSpec& s) { (void)page; (void)shown; (void)slid; (void)switched; (void)s; return {}; }
}
