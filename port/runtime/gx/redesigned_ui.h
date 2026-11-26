// Thin host adapter for the optional Redesigned UI refresh (ui_sources/redesigned/).
// Pure presentation: never modifies game memory or simulation state. Safe online & in replays.
// SPDX-License-Identifier: GPL-2.0-or-later
#pragma once

#include "../abi/mu_redesigned_ui.h"
#include "imgui.h"
#include <cstdint>
#include <functional>
#include <string>
#include <vector>

namespace gx {
struct Frame;
struct RenderOptions;

namespace redesigned_ui {

// Optional disc/VFS file reader callback (returns full file bytes for e.g. "IfAll.usd",
// "MnSlChr.usd", "MnSlMap.usd" from active ISO/RVZ/WIA/ModOverlay/CosmeticMods).
using DiscFileReader = std::function<std::vector<uint8_t>(const char* filename)>;

// Live flag bitmask (MU_RUI_FLAG_*), queried by the Source Port game DLL via MuHostApi.
void set_flags(uint32_t mask);
uint32_t flags();

// Computes the effective MU_RUI_FLAG_* mask from RenderOptions + Clean Replays suppression.
uint32_t effective_flags(const RenderOptions& options, bool clean_replay_active);

// Called from the game thread (Source Port MuHostApi.redesigned_ui_snapshot). Thread-safe.
void publish_snapshot(const MuRedesignedUiSnapshot* snapshot);

// Resets Source Port snapshot dominance (allows Static Recomp fallback if switching modes).
void reset_source_snapshot();

// Fallback HUD publisher for Static Recomp frames when no Source Port snapshot is active.
void publish_fallback_frame(const Frame& frame);

// Supplies optional player names (e.g. online tags) for the 4 match HUD ports.
void set_online_names(const std::string names[4]);

// Configures the Melee NTSC 1.02 ISO path so fighter portraits, stock icons, and stage
// previews can be decoded directly from the player's own disc at runtime (standalone fallback).
void set_iso_path(const std::string& iso_path);

// Registers a host VFS/RVZ/mod disc-file reader callback (preferred over direct ISO fopen).
void set_disc_reader(DiscFileReader reader);

// Reports current replay scrubber bar height in pixels so bottom HUD lifts cleanly above it.
void set_replay_bar_height(float height_px);
float replay_bar_height();

// Reports True Widescreen horizontal stretch ratio (1.0f for 4:3, ~1.333f for 16:9) so
// over-fighter & off-screen tags map Melee's 4:3 screen coordinates accurately.
void set_widescreen_factor(float factor);
float widescreen_factor();

// Returns current screen transition state (0..1 eased progress since last screen switch).
uint8_t previous_screen();
float screen_transition_t();

// Supplies condensed display/heading/body/mono fonts created by the settings ImGui context.
void set_fonts(ImFont* display, ImFont* heading, ImFont* body, ImFont* mono);

// Draws the active Redesigned UI layer into the background ImGui draw list inside
// [picture_min, picture_max]. Safe to call every frame (no-op when disabled or inactive).
void draw(ImVec2 picture_min, ImVec2 picture_max, float dt);

// Releases cached GPU textures and resets state (called when ImGui context shuts down).
void shutdown();

// Direct test helpers (used by port/tests/redesigned_ui_test.cpp).
void draw_snapshot_for_test(const MuRedesignedUiSnapshot& snapshot, ImDrawList* draw_list,
                            ImVec2 picture_min, ImVec2 picture_max, float time_sec, float dt);

}  // namespace redesigned_ui
}  // namespace gx
