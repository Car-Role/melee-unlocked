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
// flags() plus what the game asks of the live fighter's views this frame (MU_RUI_FLAG_LIVE3D_REDRAW0
// << slot for a still model the host holds no current picture of). This is what the game reads.
uint32_t game_flags();

// The flags the overlay draws a snapshot with: the host's, less the select screens' own when the game
// says it runs the vanilla screen there (snapshot vanilla_suppressed 0: MEX, lobby, console session).
uint32_t screen_flags(const MuRedesignedUiSnapshot& snap, uint32_t host_flags);

// Tests (menus.inl): the live fighter's rectangle in whole screen pixels for a portrait rectangle in
// overlay units drawn at scale fb, and whether the door shows the live view (live-3d.md 3.1 C).
void live_door_rect_px(float ax, float ay, float bx, float by, float fb, int px[4]);
bool live_door_current(bool locked, const MuRuiCssLive& live, int char_kind, int costume, int slot);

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

// True while the Redesigned UI is drawing a match pause (the VS pause or the Training menu): host
// overlays that would sit on it (the practice hint) stand aside (review round 2, ruling 3).
bool pause_on_screen();

// Returns current screen transition state (0..1 eased progress since last screen switch).
uint8_t previous_screen();
float screen_transition_t();

// Loads the bundled Main Stage faces (Barlow Condensed, Barlow, JetBrains Mono; SIL OFL 1.1) into
// `atlas`. `resolve` maps a file name such as "Barlow-Medium.ttf" to its path. Returns false when
// a required face is missing (call set_fonts() with fallbacks then).
bool load_fonts(ImFontAtlas* atlas, const std::function<std::string(const char* file)>& resolve);

// Fallback faces when the bundled fonts are missing: every role maps onto these four.
void set_fonts(ImFont* display, ImFont* heading, ImFont* body, ImFont* mono);

// Presentation settings from F1 Settings > Customize > Redesigned UI: HUD layout (0 centre console,
// 1 classic columns), Motion (0 full, 1 reduced, 2 off), and the damage delta chip.
void set_presentation(int hud_layout, int motion_mode, bool delta_chip);

// The renderer will not draw the game's off-screen lens picture this frame (its pipeline is still
// being built): the overlay fills the ring with its stand-in (DIRECTION.md 6.10). Set before the
// overlay is built for the frame (review round 5, H29).
void set_lens_picture_missing(bool missing);

// Tests: asks the mask table (ink.inl RingTiles) for `count` masks of distinct radii; returns how many
// it holds after, and through `evicted` how many it has let go so far (review round 5, H30).
size_t mask_table_churn_for_test(int count, uint64_t* evicted);

// Draws the active Redesigned UI layer into the background ImGui draw list inside
// [picture_min, picture_max]. Safe to call every frame (no-op when disabled or inactive).
void draw(ImVec2 picture_min, ImVec2 picture_max, float dt);

// Releases cached GPU textures and resets state (called when ImGui context shuts down).
void shutdown();

// Direct test helpers (used by port/tests/redesigned_ui_test.cpp).
void draw_snapshot_for_test(const MuRedesignedUiSnapshot& snapshot, ImDrawList* draw_list,
                            ImVec2 picture_min, ImVec2 picture_max, float time_sec, float dt);
// One step of the match glyph prewarm, as draw() runs it on a frame outside a match; true once the
// prewarm has nothing left to do (DIRECTION.md 3.2, round 3).
bool prewarm_step_for_test(const MuRedesignedUiSnapshot& snapshot, ImVec2 picture_min, ImVec2 picture_max);

}  // namespace redesigned_ui
}  // namespace gx
