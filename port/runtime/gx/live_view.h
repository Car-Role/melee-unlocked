// The live 3D fighter's views (docs/redesigned-ui/live-3d.md 3.1 B and C).
//
// The native game draws a door's fighter into a corner of its frame buffer and copies it out behind
// private token 0xF9 (shim/mu_live3d.c). A backend that can resolve that copy keeps one texture per
// door slot here, at the size the overlay asks for, and the overlay draws it in the door when its tag
// matches the door's fighter and it is fresh. Everything here runs on the presentation thread (the
// backend's frame and the overlay it builds); the mutex only keeps tests and odd threading honest.
// SPDX-License-Identifier: GPL-2.0-or-later
#pragma once
#include <algorithm>
#include <atomic>
#include <cstdint>
#include <mutex>

namespace gx::live_view {

constexpr int kSlots = 4;

struct View {
  uint64_t texture = 0;   // ImTextureID (0: none)
  int width = 0, height = 0;
  uint8_t kind = 0xFF, costume = 0, seq = 0;
  uint32_t age = ~0u;     // game frames presented since the last resolve (0: this frame)
};

struct Registry {
  std::mutex mutex;
  std::atomic<bool> supported{false};
  uint64_t frame = 0;
  struct Slot {
    int want_w = 0, want_h = 0;   // the overlay's request, pixels
    View view;
    uint64_t resolved_frame = 0;
    bool resolved = false;
    uint32_t resolve_us_x100 = 0;  // budget line: the last resolve's recording time
  } slots[kSlots];
};

inline Registry& registry() {
  static Registry r;
  return r;
}

// ---- backend ----

// The running backend can resolve tagged copies (D3D12 in phase L-A, and only outside the render
// modes that keep per-present history: path tracing, RTX, the Remix layer, DLSS 5, frame generation).
inline void set_supported(bool on) { registry().supported.store(on, std::memory_order_relaxed); }
inline bool supported() { return registry().supported.load(std::memory_order_relaxed); }

// One game frame is about to be drawn and presented (before the overlay is built).
inline void begin_frame() {
  std::lock_guard<std::mutex> lock(registry().mutex);
  ++registry().frame;
}

// The size the overlay last asked for (0 x 0: nothing asked).
inline void requested_size(int slot, int* w, int* h) {
  if (slot < 0 || slot >= kSlots) { *w = *h = 0; return; }
  std::lock_guard<std::mutex> lock(registry().mutex);
  *w = registry().slots[slot].want_w;
  *h = registry().slots[slot].want_h;
}

// The slot's texture as the backend now has it (texture 0 drops it).
inline void set_texture(int slot, uint64_t texture, int w, int h) {
  if (slot < 0 || slot >= kSlots) return;
  std::lock_guard<std::mutex> lock(registry().mutex);
  auto& s = registry().slots[slot];
  s.view.texture = texture;
  s.view.width = texture ? w : 0;
  s.view.height = texture ? h : 0;
  if (!texture) s.resolved = false;
}

// This frame's copies resolve into the slot, showing what the token said.
inline void note_resolve(int slot, uint8_t kind, uint8_t costume, uint8_t seq) {
  if (slot < 0 || slot >= kSlots) return;
  std::lock_guard<std::mutex> lock(registry().mutex);
  auto& s = registry().slots[slot];
  s.view.kind = kind;
  s.view.costume = costume;
  s.view.seq = seq;
  s.resolved_frame = registry().frame;
  s.resolved = true;
}

inline void note_resolve_time(int slot, double us) {
  if (slot < 0 || slot >= kSlots) return;
  std::lock_guard<std::mutex> lock(registry().mutex);
  registry().slots[slot].resolve_us_x100 = (uint32_t)std::clamp(us * 100.0, 0.0, 4.0e9);
}

// ---- overlay ----

// The door's model rectangle in pixels; the backend sizes the slot texture to it.
inline void request(int slot, int w, int h) {
  if (slot < 0 || slot >= kSlots) return;
  std::lock_guard<std::mutex> lock(registry().mutex);
  registry().slots[slot].want_w = std::clamp(w, 0, 4096);
  registry().slots[slot].want_h = std::clamp(h, 0, 4096);
}

inline bool get(int slot, View* out) {
  if (slot < 0 || slot >= kSlots || !out) return false;
  std::lock_guard<std::mutex> lock(registry().mutex);
  const auto& s = registry().slots[slot];
  *out = s.view;
  out->age = s.resolved ? (uint32_t)std::min<uint64_t>(registry().frame - s.resolved_frame, 0xFFFFFFFFu) : ~0u;
  return s.view.texture != 0 && s.resolved;
}

// Budget line: the slots resolved this frame and the time their resolves took to record.
inline void budget(int* slots, double* resolve_us) {
  std::lock_guard<std::mutex> lock(registry().mutex);
  int n = 0;
  double us = 0.0;
  for (const auto& s : registry().slots) {
    if (s.resolved && s.resolved_frame == registry().frame) {
      ++n;
      us += s.resolve_us_x100 / 100.0;
    }
  }
  *slots = n;
  *resolve_us = us;
}

}  // namespace gx::live_view
