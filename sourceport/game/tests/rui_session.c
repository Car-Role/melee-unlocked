/* The select screens in a console session (docs/redesigned-ui/live-3d.md 5.10, reviews/live3d-LA.md X1,
 * reviews/live3d-LB0.md M1): with any session condition true (a console session, a join pending or
 * locked, a join boot, a rollback resimulation, and the test switches that stand in for them), the
 * production mu_rui_css_active() and mu_rui_sss_active() return 0 whatever the seat's flags say, and
 * mu_rui_sync_css_bounds() leaves the select's hit boxes as the vanilla table. The functions are the
 * shipping ones, extracted from shim/mu_redesigned_ui.c; only the game's services are stubbed here.
 * SPDX-License-Identifier: GPL-2.0-or-later */
#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

#include "mu_redesigned_ui.h"

typedef struct CSSIcon {
    float bound_l, bound_r, bound_u, bound_d;
} CSSIcon;
typedef struct MuRuiSavedBounds {
    float bound_l, bound_r, bound_u, bound_d;
} MuRuiSavedBounds;
static struct {
    uint8_t css_is_mex, css_fallback, sss_is_mex;
    int css_bounds_saved, css_bounds_applied, bounds_log, test_session;
    unsigned int test_session_at;
    MuRuiSavedBounds css_vanilla_bounds[MU_RUI_CSS_SLOTS];
} g_rui = { .bounds_log = 0, .test_session = -1 };

/* The seat's flags and the session conditions. */
static uint32_t fixture_flags;
static int fixture_console, fixture_join_locked, fixture_join_boot, fixture_resim;
static const char* fixture_env_session;
static const char* fixture_env_session_at;
static unsigned int fixture_select_frames;

static uint32_t rui_flags_raw(void) { return fixture_flags; }
static int mu_console_active(void) { return fixture_console; }
static int mu_css_join_locked(void) { return fixture_join_locked; }
static int mu_css_origin_host(int operation) { return operation == 32 ? fixture_join_boot : 0; }
static int mu_online_resim_active(void) { return fixture_resim; }
static int mu_lobby_css(void) { return 0; }
static int mu_ranked_rank_animating(void) { return 0; }
static unsigned int mu_live3d_select_frames(void) { return fixture_select_frames; }
static const char* mu_test_getenv(const char* name)
{
    if (strcmp(name, "MELEE_TEST_RUI_SESSION") == 0) return fixture_env_session;
    if (strcmp(name, "MELEE_TEST_LIVE3D_SESSION_AT") == 0) return fixture_env_session_at;
    return NULL;
}
static void OSReport(const char* fmt, ...) { (void) fmt; }

#include "rui_test_session_body.h"
#include "mu_rui_session_vanilla_body.h"
#include "mu_rui_css_active_body.h"
#include "mu_rui_sss_active_body.h"
#include "rui_bounds_log_body.h"
#include "mu_rui_sync_css_bounds_body.h"

static CSSIcon icons[MU_RUI_CSS_SLOTS];
static CSSIcon vanilla[MU_RUI_CSS_SLOTS];

static void reset_icons(void)
{
    int i;
    for (i = 0; i < MU_RUI_CSS_SLOTS; i++) {
        vanilla[i].bound_l = -30.0f + (float) (i % 9) * 6.0f;
        vanilla[i].bound_r = vanilla[i].bound_l + 6.0f;
        vanilla[i].bound_u = 20.0f - (float) (i / 9) * 7.0f;
        vanilla[i].bound_d = vanilla[i].bound_u - 7.0f;
    }
    memcpy(icons, vanilla, sizeof icons);
    memset(&g_rui, 0, sizeof g_rui);
    g_rui.test_session = -1;
}

static int icons_vanilla(void) { return memcmp(icons, vanilla, sizeof icons) == 0; }

static void clear_conditions(void)
{
    fixture_console = fixture_join_locked = fixture_join_boot = fixture_resim = 0;
    fixture_env_session = fixture_env_session_at = NULL;
    fixture_select_frames = 0;
    g_rui.test_session = -1;   /* the switches are read again */
}

int main(void)
{
    static const char* names[] = { "a console session", "a join pending or locked", "a join boot",
                                   "a rollback resimulation", "MELEE_TEST_RUI_SESSION=1",
                                   "MELEE_TEST_LIVE3D_SESSION_AT=N from frame N" };
    int condition;
    setvbuf(stdout, NULL, _IONBF, 0);
    fixture_flags = MU_RUI_FLAG_ALL | MU_RUI_FLAG_LIVE3D;

    /* No session: the seat's setting decides, and the select's hit boxes are the Redesigned 2x13 grid. */
    reset_icons();
    clear_conditions();
    assert(mu_rui_css_active() == 1 && mu_rui_sss_active() == 1);
    mu_rui_sync_css_bounds(icons, MU_RUI_CSS_SLOTS, 0);
    assert(g_rui.css_bounds_applied && !icons_vanilla());
    /* The frame switch before its frame is no session yet. */
    fixture_env_session_at = "180";
    fixture_select_frames = 179;
    assert(mu_rui_css_active() == 1 && mu_rui_sss_active() == 1);
    printf("no session: the seat's setting decides, Redesigned hit boxes: PASS\n");

    for (condition = 0; condition < 6; condition++) {
        /* Each condition in turn, both from the select's first frame (vanilla table kept) and after the
         * Redesigned table was applied (the vanilla table restored). */
        int applied_first;
        for (applied_first = 0; applied_first < 2; applied_first++) {
            reset_icons();
            clear_conditions();
            if (applied_first) {
                mu_rui_sync_css_bounds(icons, MU_RUI_CSS_SLOTS, 0);
                assert(!icons_vanilla());
            }
            switch (condition) {
            case 0: fixture_console = 1; break;
            case 1: fixture_join_locked = 1; break;
            case 2: fixture_join_boot = 1; break;
            case 3: fixture_resim = 1; break;
            case 4: fixture_env_session = "1"; break;
            case 5: fixture_env_session_at = "180"; fixture_select_frames = 180; break;
            }
            g_rui.test_session = -1;   /* the process starts with the switch set: read it afresh */
            assert(mu_rui_session_vanilla() == 1);
            assert(mu_rui_css_active() == 0);
            assert(mu_rui_sss_active() == 0);
            mu_rui_sync_css_bounds(icons, MU_RUI_CSS_SLOTS, 0);
            assert(icons_vanilla());
            assert(!g_rui.css_bounds_applied);
            /* Every frame after: still vanilla. */
            mu_rui_sync_css_bounds(icons, MU_RUI_CSS_SLOTS, 0);
            assert(icons_vanilla() && mu_rui_css_active() == 0 && mu_rui_sss_active() == 0);
        }
        printf("%s: both screens vanilla, vanilla hit boxes: PASS\n", names[condition]);
    }

    /* MELEE_TEST_RUI_SESSION=0 is no session. */
    reset_icons();
    clear_conditions();
    fixture_env_session = "0";
    assert(mu_rui_session_vanilla() == 0 && mu_rui_css_active() == 1);
    printf("MELEE_TEST_RUI_SESSION=0 is no session: PASS\n");
    return 0;
}
