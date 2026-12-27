// ============================================================================
//  CORE
//     What everything else is built on. Uses nothing but the C++ library.
//
//     Maths     vec2 vec3 vec4 quat mat4 and their operators; dot cross len norm
//               lerp damp smooth sat clampf wrapPi; qrot qaxis qlerp; mTrans mQuat
//               mAt mLook mPersp mOrtho mInv xform xdir; rgb
//     Chance    Rng: the same numbers for the same seed. gRng: one for everybody
//     Text      fmt commas
//     Input     Key, Input: what is held down and what was hit in this tick
//     Time      gTime: seconds in the world, rewinds during a replay
//               gEnv: hour, rain, wet streets, fog; night(), lamps()
//     Events    gEvents.push(EV_...) to tell everybody; read gEvents.last
//     Names     Mat: what surfaces are made of. LX LY LZ LN: nodes of a dented body
// ============================================================================
#pragma once

#include <algorithm>
#include <array>
#include <atomic>
#include <chrono>
#include <climits>
#include <cmath>
#include <condition_variable>
#include <cstdarg>
#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <deque>
#include <functional>
#include <map>
#include <initializer_list>
#include <memory>
#include <mutex>
#include <set>
#include <string>
#include <thread>
#include <unordered_map>
#include <unordered_set>
#include <utility>
#include <vector>

#include "core/01_maths_and_input.inc"  // vectors, quaternions, matrices, Rng, text, keys, gTime
#include "core/02_shared_names.inc"  // Mat: materials; size of the lattice of dents
#include "core/03_time_and_weather.inc"  // Env gEnv
#include "core/04_events.inc"  // event types and EventBus gEvents
