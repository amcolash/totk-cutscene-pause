#include <stdint.h>
#include <stddef.h>

// ---- TotK 1.4.3 main offsets (verified in game/exefs/main build_id 277178b7...) ----
// Hook 0: UIMgr::calc() — runs once per frame unconditionally (before "UI" PauseMgr check)
static constexpr uintptr_t kUiMgrCalcHookOff      = 0x002d98a4; // str s0, [x0, #0x400]
static constexpr uint32_t  kExpectedUiMgrCalc     = 0xbd040000u;

// Hook 1: eui::Layout::CalculateMtx() — 1 instruction before StaminaWarning (0x26a6c) so both coexist cleanly
static constexpr uintptr_t kCalcMtxHookOff        = 0x00026a68; // add x2, sp, #0x0
static constexpr uint32_t  kExpectedCalcMtx       = 0x910003e2u;

// Hook 2: MoviePlayer::sendDemuxedPacket() — right after ldr x4, [x29, #0x18] (pts_us)
static constexpr uintptr_t kMovieSendHookOff      = 0x02b452c8; // mov w1, w20
static constexpr uint32_t  kExpectedMovieSend     = 0x2a1403e1u;

// Hook 3: MoviePlayer::consumeFrame() — right after ldr w23, [x19, #0x170] (ready frame count)
static constexpr uintptr_t kMovieConsumeHookOff   = 0x02b45c6c; // cmp w23, #0x1
static constexpr uint32_t  kExpectedMovieConsume  = 0x710006ffu;

// Hook 4: MovieController::play() — marks pre-rendered movie active & resets PTS pause accumulator
static constexpr uintptr_t kMoviePlayHookOff      = 0x02b435b0; // mov w8, #-0x1
static constexpr uint32_t  kExpectedMoviePlay     = 0x12800008u;

// Hook 5: MovieController::stop() — marks pre-rendered movie inactive
static constexpr uintptr_t kMovieStopHookOff      = 0x02b435c0; // strb wzr, [x0, #0x18]
static constexpr uint32_t  kExpectedMovieStop     = 0x3900601fu;

// Global singletons
static constexpr uintptr_t kEventMgrInstanceOff   = 0x03ada558; // EventMgr* sInstance
static constexpr uintptr_t kControllerMgrPtrOff   = 0x03960150; // ControllerMgr**

// Engine functions
static constexpr uintptr_t kFnGetController       = 0x0037ccc0; // (ControllerMgr*, void* id_null, SafeString* "UI") -> sead::Controller*
static constexpr uintptr_t kFnPauseRequest        = 0x009a8a7c; // PauseMgr::requestPause(uint32_t hash) -> bool
static constexpr uintptr_t kFnPauseRelease        = 0x010a9184; // PauseMgr::releasePause(uint32_t hash) -> bool
static constexpr uintptr_t kFnSoundPauseAllOn     = 0x02059210; // GameSound Custom_SoundPauseAll(1) + stop rumble
static constexpr uintptr_t kFnSoundPauseAllOff    = 0x02059284; // GameSound Custom_SoundPauseAll(0)
static constexpr uintptr_t kFnGetCurrentEventName = 0x02b3b15c; // (EventMgr*) -> sead::SafeString* (const char**)
static constexpr uintptr_t kFnFindPaneByName      = 0x00406760; // (eui::Layout*, const char*) -> nn::ui2d::Pane*
static constexpr uintptr_t kFnTextBoxSetString    = 0x003e078c; // nn::ui2d::TextBox::SetString(tb, str, dstIdx, strLen)

// Murmur3-32 hashes (verified against PauseConfig & main)
static constexpr uint32_t  kHashPostGamePause     = 0x90ddf88bu; // "PostGamePause" (freezes Event/Camera/Actors/Physics; keeps UI + ActorDraw alive)
static constexpr uint32_t  kHashEventSkip00       = 0xb9283e8au; // "EventSkip_00"
static constexpr uint32_t  kHashEventFade00       = 0xf7450aa2u; // "EventFade_00"
static constexpr uint32_t  kHashMessageDemo00     = 0x6b8f8fddu; // "MessageDemo_00"
static constexpr uint32_t  kHashLoadingFade00     = 0x9f33c1bdu; // "LoadingFade_00" (checked at 0x633f00)

// sead::Controller offsets & button bitmasks (verified at 0xecbe84 & ui_grid.hpp)
static constexpr uintptr_t kCtrlTrigOff           = 0x0008;
static constexpr uintptr_t kCtrlHeldOff           = 0x0114;
static constexpr uint32_t  kBtnMinus              = (1u << 9);   // 0x0200 (Select / -)

// EventMgr & UI Screen struct offsets
static constexpr uintptr_t kEventMgrActiveOff     = 0x0058;      // EventController* active_event
static constexpr uintptr_t kEventCtrlNameOff      = 0x0008;      // const char* root event name
static constexpr uintptr_t kScreenLayoutOff       = 0x0028;      // eui::Layout*
static constexpr uintptr_t kScreenStateOff        = 0x016e;      // uint8_t (0=closed, 1=opening, 2=open, 3=closing)

// nn::ui2d::Pane & Material offsets (verified in Pane::Pane @ 0x10d6080 & StaminaWarning)
static constexpr uintptr_t kPaneTransXOff         = 0x0030;
static constexpr uintptr_t kPaneTransYOff         = 0x0034;
static constexpr uintptr_t kPaneTransZOff         = 0x0038;
static constexpr uintptr_t kPaneScaleXOff         = 0x0048;
static constexpr uintptr_t kPaneScaleYOff         = 0x004c;
static constexpr uintptr_t kPaneFlagOff           = 0x0058;      // bit 0 = visible, bit 4 = dirty
static constexpr uintptr_t kPaneAlphaOff          = 0x0059;      // uint8_t mAlpha (0..255)
static constexpr uintptr_t kPaneGetMatCntVtblOff  = 0x0050;
static constexpr uintptr_t kPaneGetMatVtblOff     = 0x0058;
static constexpr uintptr_t kTextBoxBufOff         = 0x00d8;      // char16_t* mTextBuf
static constexpr uintptr_t kTextBoxLenOff         = 0x0112;      // uint16_t  mTextLen
static constexpr uintptr_t kTextBoxUpdateVtblOff  = 0x01b0;      // eui::TextBox::updateTextLayout(nullptr)
static constexpr uintptr_t kMatBlackColorOff      = 0x0008;
static constexpr uintptr_t kMatWhiteColorOff      = 0x000c;
static constexpr uintptr_t kMatExtColorsPtrOff    = 0x0008;
static constexpr uintptr_t kMatFlagsOff           = 0x0049;

// Visual tuning
static constexpr uint8_t   kDimOverlayAlpha       = 115;         // ~45% dark screen dim
static constexpr float     kPausedLabelScale      = 1.55f;
static constexpr float     kPausedTextCenterX     = 56.0f;       // compensates for T_Guide_00 right-center origin (0x02)

// ---- nn::os import (in totk-pc-recomp REACH_IMPORTS) ----
namespace nn::os {
    int64_t GetSystemTickFrequency();
}

// ---- Horizon SVC wrappers (ALLOWED_SVCS & REACH_SVCS only) ----
struct MemoryInfo {
    uint64_t addr;
    uint64_t size;
    uint32_t type;
    uint32_t attr;
    uint32_t perm;
    uint32_t ipc_refcount;
    uint32_t device_refcount;
    uint32_t padding;
};

static inline uint32_t svcQueryMemory(MemoryInfo* out_info, uint32_t* out_pageinfo, uint64_t addr) {
    register uint64_t x0 __asm__("x0") = reinterpret_cast<uint64_t>(out_info);
    register uint64_t x1 __asm__("x1") = reinterpret_cast<uint64_t>(out_pageinfo);
    register uint64_t x2 __asm__("x2") = addr;
    __asm__ volatile("svc #0x06" : "+r"(x0), "+r"(x1) : "r"(x2) : "x3", "x4", "x5", "x6", "x7", "memory");
    *out_pageinfo = static_cast<uint32_t>(x1);
    return static_cast<uint32_t>(x0);
}

static inline void svcSleepThread(int64_t ns) {
    register int64_t x0 __asm__("x0") = ns;
    __asm__ volatile("svc #0x0b" : "+r"(x0) : : "x1", "x2", "x3", "x4", "x5", "x6", "x7", "memory");
}

static inline uint64_t svcGetSystemTick() {
    register uint64_t x0 __asm__("x0") = 0;
    __asm__ volatile("svc #0x1e" : "=r"(x0) : : "x1", "x2", "x3", "x4", "x5", "x6", "x7");
    return x0;
}

static inline uint32_t svcGetInfo(uint64_t* out_val, uint32_t id0, uint32_t handle, uint64_t id1) {
    register uint64_t x0 __asm__("x0") = 0;
    register uint64_t x1 __asm__("x1") = id0;
    register uint64_t x2 __asm__("x2") = handle;
    register uint64_t x3 __asm__("x3") = id1;
    __asm__ volatile("svc #0x29" : "+r"(x0), "+r"(x1) : "r"(x2), "r"(x3) : "x4", "x5", "x6", "x7", "memory");
    *out_val = x1;
    return static_cast<uint32_t>(x0);
}

static inline uint32_t svcMapProcessMemory(uint64_t dst, uint32_t proc_handle, uint64_t src, uint64_t size) {
    register uint64_t x0 __asm__("x0") = dst;
    register uint64_t x1 __asm__("x1") = proc_handle;
    register uint64_t x2 __asm__("x2") = src;
    register uint64_t x3 __asm__("x3") = size;
    __asm__ volatile("svc #0x74" : "+r"(x0) : "r"(x1), "r"(x2), "r"(x3) : "x4", "x5", "x6", "x7", "memory");
    return static_cast<uint32_t>(x0);
}

static inline uint32_t svcUnmapProcessMemory(uint64_t dst, uint32_t proc_handle, uint64_t src, uint64_t size) {
    register uint64_t x0 __asm__("x0") = dst;
    register uint64_t x1 __asm__("x1") = proc_handle;
    register uint64_t x2 __asm__("x2") = src;
    register uint64_t x3 __asm__("x3") = size;
    __asm__ volatile("svc #0x75" : "+r"(x0) : "r"(x1), "r"(x2), "r"(x3) : "x4", "x5", "x6", "x7", "memory");
    return static_cast<uint32_t>(x0);
}

// ---- Inline hook context ----
struct alignas(16) QReg {
    uint64_t lo;
    uint64_t hi;
};

struct InlineFloatCtx {
    QReg     q[32];  // 0x000..0x1FF
    uint64_t x[30];  // 0x200..0x2EF
};

// ---- Saved pane & material snapshots for clean restore on resume ----
struct SavedPane {
    uintptr_t pane;
    float     tx, ty, tz;
    float     sx, sy;
    uint8_t   flag;
    uint8_t   alpha;
};

struct SavedMatColor {
    uintptr_t mat;
    bool      is_ext;
    uint32_t  black_rgba;
    uint32_t  white_rgba;
    float     ext_black[4];
    float     ext_white[4];
};

static constexpr int kMaxSavedPanes = 16;

// ---- Runtime state (.bss) ----
static uintptr_t         g_main_base          = 0;
static volatile uint32_t g_paused             = 0;
static volatile uint32_t g_movie_active       = 0;
static volatile uint64_t g_movie_paused_us    = 0;
static uint64_t          g_pause_start_tick   = 0;
static int               g_toggle_cooldown    = 0;

// Visual overlay state (fade & label have independent close lifecycles so fade-out stays smooth)
static uintptr_t         g_fade_screen        = 0;
static uintptr_t         g_fade_layout        = 0;
static bool              g_fade_was_open      = false;
static bool              g_fade_closing       = false;
static bool              g_fade_pane_saved    = false;
static SavedPane         g_fade_pane          = {};
static bool              g_fade_mat_saved     = false;
static SavedMatColor     g_fade_mat           = {};

static uintptr_t         g_skip_screen        = 0;
static uintptr_t         g_skip_layout        = 0;
static bool              g_skip_was_open      = false;
static bool              g_skip_closing       = false;
static bool              g_overlay_text_dirty = false;
static uint8_t           g_last_skip_state    = 0xFF;
static int               g_skip_saved_count   = 0;
static SavedPane         g_skip_saved_panes[kMaxSavedPanes];
static bool              g_guide_text_saved   = false;
static uintptr_t         g_guide_text_pane    = 0;
static uint16_t          g_saved_guide_len    = 0;
static char16_t          g_saved_guide_text[64];

static const char     kUiCtrlName[] = "UI";
static const char16_t kPausedText[] = u"Paused";

// ---- Freestanding string helpers ----
static bool StartsWith(const char* s, const char* prefix) {
    if (!s || !prefix) return false;
    while (*prefix) {
        if (*s != *prefix) return false;
        ++s;
        ++prefix;
    }
    return true;
}

static bool Contains(const char* s, const char* sub) {
    if (!s || !sub || !*sub) return false;
    for (const char* p = s; *p; ++p) {
        const char* a = p;
        const char* b = sub;
        while (*a && *b && *a == *b) {
            ++a;
            ++b;
        }
        if (*b == '\0') return true;
    }
    return false;
}

static bool IsExcludedEventName(const char* name) {
    if (!name || !name[0]) return true;
    // Field/system short animations: chests, shrines, cooking, towers/cannons, checkpoints, campfires, koroks
    if (StartsWith(name, "DmF_")) return true;
    // Non-story / gameplay transitions & boss intros
    if (Contains(name, "BossIn")) return true;
    if (Contains(name, "BossOut")) return true;
    if (Contains(name, "MiddleBoss")) return true;
    if (Contains(name, "Treasure")) return true;
    if (Contains(name, "TBox")) return true;
    if (Contains(name, "SmallDungeon")) return true;
    if (Contains(name, "Cook")) return true;
    if (Contains(name, "Warp")) return true;
    if (Contains(name, "CheckPoint")) return true;
    if (Contains(name, "Cannon")) return true;
    if (Contains(name, "Camp")) return true;
    if (Contains(name, "Korok")) return true;
    if (Contains(name, "GameOver")) return true;
    if (Contains(name, "Title")) return true;
    if (Contains(name, "Boot")) return true;
    if (Contains(name, "Loading")) return true;
    if (Contains(name, "BaseBreak")) return true;
    return false;
}

// ---- Engine helpers ----
static uintptr_t GetUIController() {
    uintptr_t pp = *reinterpret_cast<const uintptr_t*>(g_main_base + kControllerMgrPtrOff);
    if (!pp) return 0;
    uintptr_t mgr = *reinterpret_cast<const uintptr_t*>(pp);
    if (!mgr) return 0;
    const char* name = kUiCtrlName;
    using FnGetCtrl = uintptr_t (*)(uintptr_t, void*, const char**);
    return reinterpret_cast<FnGetCtrl>(g_main_base + kFnGetController)(mgr, nullptr, &name);
}

static uintptr_t LookupScreenByHash(uintptr_t ui_mgr, uint32_t hash) {
    if (!ui_mgr) return 0;
    uintptr_t map = *reinterpret_cast<const uintptr_t*>(ui_mgr + 0x28);
    if (!map) return 0;
    uintptr_t vtbl = *reinterpret_cast<const uintptr_t*>(map);
    if (!vtbl) return 0;
    using FnFindIdx = int32_t (*)(uintptr_t, uint32_t);
    auto fn_find = *reinterpret_cast<const FnFindIdx*>(vtbl + 0x48);
    int32_t idx = fn_find(map, hash);
    uint32_t cap = *reinterpret_cast<const uint32_t*>(ui_mgr + 0x08);
    uintptr_t arr = *reinterpret_cast<const uintptr_t*>(ui_mgr + 0x10);
    if (!arr || idx < 0 || static_cast<uint32_t>(idx) >= cap) return 0;
    return *reinterpret_cast<const uintptr_t*>(arr + static_cast<uintptr_t>(idx) * 8);
}

static bool IsScreenClosed(uintptr_t screen) {
    if (!screen) return true;
    uint8_t state = *reinterpret_cast<const uint8_t*>(screen + kScreenStateOff);
    return state == 0;
}

static bool IsScreenOpenOrOpening(uintptr_t screen) {
    if (!screen) return false;
    uint8_t state = *reinterpret_cast<const uint8_t*>(screen + kScreenStateOff);
    return state == 1 || state == 2;
}

static void OpenScreen(uintptr_t screen) {
    if (!screen) return;
    uintptr_t vtbl = *reinterpret_cast<const uintptr_t*>(screen);
    if (!vtbl) return;
    using FnOpen = void (*)(uintptr_t, int32_t);
    (*reinterpret_cast<const FnOpen*>(vtbl + 0x28))(screen, 1);
}

static void CloseScreen(uintptr_t screen) {
    if (!screen) return;
    uintptr_t vtbl = *reinterpret_cast<const uintptr_t*>(screen);
    if (!vtbl) return;
    using FnClose = void (*)(uintptr_t, int32_t);
    (*reinterpret_cast<const FnClose*>(vtbl + 0x30))(screen, -1);
}

static uintptr_t FindPane(uintptr_t layout, const char* name) {
    if (!layout || !name) return 0;
    using FnFindPane = uintptr_t (*)(uintptr_t, const char*);
    return reinterpret_cast<FnFindPane>(g_main_base + kFnFindPaneByName)(layout, name);
}

static void SetTextBoxString(uintptr_t tb, const char16_t* text, uint16_t len) {
    if (!tb || !text) return;
    using FnSetStr = uint16_t (*)(uintptr_t, const char16_t*, uint16_t, uint16_t);
    reinterpret_cast<FnSetStr>(g_main_base + kFnTextBoxSetString)(tb, text, 0, len);
    uintptr_t vtbl = *reinterpret_cast<const uintptr_t*>(tb);
    if (vtbl) {
        using FnUpdate = void (*)(uintptr_t, void*);
        (*reinterpret_cast<const FnUpdate*>(vtbl + kTextBoxUpdateVtblOff))(tb, nullptr);
    }
    uint8_t fl = *reinterpret_cast<const uint8_t*>(tb + kPaneFlagOff);
    *reinterpret_cast<uint8_t*>(tb + kPaneFlagOff) = static_cast<uint8_t>(fl | 0x10u);
}

static void SaveGuideTextOnce(uintptr_t tb) {
    if (!tb || g_guide_text_saved) return;
    const char16_t* buf = *reinterpret_cast<const char16_t* const*>(tb + kTextBoxBufOff);
    uint16_t len = *reinterpret_cast<const uint16_t*>(tb + kTextBoxLenOff);
    if (buf) {
        if (len > 63) len = 63;
        for (uint16_t i = 0; i < len; ++i) {
            g_saved_guide_text[i] = buf[i];
        }
        g_saved_guide_text[len] = 0;
        g_saved_guide_len       = len;
        g_guide_text_pane       = tb;
        g_guide_text_saved      = true;
    }
}

static const char* GetCurrentSubEventName(uintptr_t event_mgr) {
    if (!event_mgr) return nullptr;
    using FnGetName = const char** (*)(uintptr_t);
    const char** ss = reinterpret_cast<FnGetName>(g_main_base + kFnGetCurrentEventName)(event_mgr);
    return ss ? *ss : nullptr;
}

static bool IsPausableCutsceneActive(uintptr_t ui_mgr) {
    // Don't pause during loading screens
    uintptr_t loading = LookupScreenByHash(ui_mgr, kHashLoadingFade00);
    if (IsScreenOpenOrOpening(loading)) {
        return false;
    }

    // All 28 pre-rendered .webm movies (Memories, Dragon Tears, Sage FMVs, Blood Moon) are pausable
    if (__atomic_load_n(&g_movie_active, __ATOMIC_ACQUIRE) != 0) {
        return true;
    }

    uintptr_t event_mgr = *reinterpret_cast<const uintptr_t*>(g_main_base + kEventMgrInstanceOff);
    if (!event_mgr) return false;

    uintptr_t active_ctrl = *reinterpret_cast<const uintptr_t*>(event_mgr + kEventMgrActiveOff);
    if (!active_ctrl) return false;

    // Any scene displaying cutscene subtitles (MessageDemo_00) is pausable
    uintptr_t msg_demo = LookupScreenByHash(ui_mgr, kHashMessageDemo00);
    if (IsScreenOpenOrOpening(msg_demo)) {
        return true;
    }

    const char* root_name = *reinterpret_cast<const char* const*>(active_ctrl + kEventCtrlNameOff);
    const char* sub_name  = GetCurrentSubEventName(event_mgr);

    // Exclude short field/system animations (chests, shrines, boss intros, cooking, warps, etc.)
    if (IsExcludedEventName(root_name)) return false;
    if (sub_name && sub_name[0] && IsExcludedEventName(sub_name)) return false;

    return true;
}

// ---- Pane save/restore helpers ----
static void SnapshotPane(SavedPane& s, uintptr_t pane) {
    s.pane  = pane;
    s.tx    = *reinterpret_cast<const float*>(pane + kPaneTransXOff);
    s.ty    = *reinterpret_cast<const float*>(pane + kPaneTransYOff);
    s.tz    = *reinterpret_cast<const float*>(pane + kPaneTransZOff);
    s.sx    = *reinterpret_cast<const float*>(pane + kPaneScaleXOff);
    s.sy    = *reinterpret_cast<const float*>(pane + kPaneScaleYOff);
    s.flag  = *reinterpret_cast<const uint8_t*>(pane + kPaneFlagOff);
    s.alpha = *reinterpret_cast<const uint8_t*>(pane + kPaneAlphaOff);
}

static void RestorePane(const SavedPane& s) {
    if (!s.pane) return;
    *reinterpret_cast<float*>(s.pane + kPaneTransXOff) = s.tx;
    *reinterpret_cast<float*>(s.pane + kPaneTransYOff) = s.ty;
    *reinterpret_cast<float*>(s.pane + kPaneTransZOff) = s.tz;
    *reinterpret_cast<float*>(s.pane + kPaneScaleXOff) = s.sx;
    *reinterpret_cast<float*>(s.pane + kPaneScaleYOff) = s.sy;
    *reinterpret_cast<uint8_t*>(s.pane + kPaneFlagOff)  = static_cast<uint8_t>(s.flag | 0x10u);
    *reinterpret_cast<uint8_t*>(s.pane + kPaneAlphaOff) = s.alpha;
}

static SavedPane* SaveFadePaneOnce(uintptr_t pane) {
    if (!pane) return nullptr;
    if (!g_fade_pane_saved || g_fade_pane.pane != pane) {
        SnapshotPane(g_fade_pane, pane);
        g_fade_pane_saved = true;
    }
    return &g_fade_pane;
}

static SavedPane* SaveSkipPaneOnce(uintptr_t pane) {
    if (!pane) return nullptr;
    for (int i = 0; i < g_skip_saved_count; ++i) {
        if (g_skip_saved_panes[i].pane == pane) {
            return &g_skip_saved_panes[i];
        }
    }
    if (g_skip_saved_count >= kMaxSavedPanes) return nullptr;
    SavedPane& s = g_skip_saved_panes[g_skip_saved_count++];
    SnapshotPane(s, pane);
    return &s;
}

static void RestoreFadeMaterial();

static void RestoreFadeState() {
    RestoreFadeMaterial();
    if (g_fade_pane_saved) {
        RestorePane(g_fade_pane);
        g_fade_pane_saved = false;
        g_fade_pane.pane  = 0;
    }
    g_fade_screen   = 0;
    g_fade_layout   = 0;
    g_fade_was_open = false;
    g_fade_closing  = false;
}

static void RestoreSkipState() {
    if (g_guide_text_saved && g_guide_text_pane) {
        SetTextBoxString(g_guide_text_pane, g_saved_guide_text, g_saved_guide_len);
        g_guide_text_saved = false;
        g_guide_text_pane  = 0;
        g_saved_guide_len  = 0;
    }
    for (int i = 0; i < g_skip_saved_count; ++i) {
        RestorePane(g_skip_saved_panes[i]);
    }
    g_skip_saved_count   = 0;
    g_skip_screen        = 0;
    g_skip_layout        = 0;
    g_skip_was_open      = false;
    g_skip_closing       = false;
    g_overlay_text_dirty = false;
    g_last_skip_state    = 0xFF;
}

static void ForceMaterialBlack(uintptr_t pane) {
    if (!pane) return;
    uintptr_t vtbl = *reinterpret_cast<const uintptr_t*>(pane);
    if (!vtbl) return;
    using FnGetMatCnt = uint8_t (*)(uintptr_t);
    using FnGetMat    = uintptr_t (*)(uintptr_t, int);
    uint8_t cnt = (*reinterpret_cast<const FnGetMatCnt*>(vtbl + kPaneGetMatCntVtblOff))(pane);
    if (cnt == 0) return;
    uintptr_t mat = (*reinterpret_cast<const FnGetMat*>(vtbl + kPaneGetMatVtblOff))(pane, 0);
    if (!mat) return;

    uint8_t flags = *reinterpret_cast<const uint8_t*>(mat + kMatFlagsOff);
    bool is_ext   = (flags & 0x20u) != 0;

    if (!g_fade_mat_saved) {
        g_fade_mat.mat    = mat;
        g_fade_mat.is_ext = is_ext;
        if (is_ext) {
            const float* ext = *reinterpret_cast<float* const*>(mat + kMatExtColorsPtrOff);
            if (ext) {
                for (int i = 0; i < 4; ++i) {
                    g_fade_mat.ext_black[i] = ext[i];
                    g_fade_mat.ext_white[i] = ext[4 + i];
                }
            }
        } else {
            g_fade_mat.black_rgba = *reinterpret_cast<const uint32_t*>(mat + kMatBlackColorOff);
            g_fade_mat.white_rgba = *reinterpret_cast<const uint32_t*>(mat + kMatWhiteColorOff);
        }
        g_fade_mat_saved = true;
    }

    if (is_ext) {
        float* ext = *reinterpret_cast<float* const*>(mat + kMatExtColorsPtrOff);
        if (ext) {
            ext[0] = 0.0f; ext[1] = 0.0f; ext[2] = 0.0f;
            ext[4] = 0.0f; ext[5] = 0.0f; ext[6] = 0.0f;
        }
    } else {
        uint32_t ba = *reinterpret_cast<const uint32_t*>(mat + kMatBlackColorOff) & 0xFF000000u;
        uint32_t wa = *reinterpret_cast<const uint32_t*>(mat + kMatWhiteColorOff) & 0xFF000000u;
        *reinterpret_cast<uint32_t*>(mat + kMatBlackColorOff) = ba;
        *reinterpret_cast<uint32_t*>(mat + kMatWhiteColorOff) = wa;
    }
}

static void RestoreFadeMaterial() {
    if (!g_fade_mat_saved || !g_fade_mat.mat) return;
    if (g_fade_mat.is_ext) {
        float* ext = *reinterpret_cast<float* const*>(g_fade_mat.mat + kMatExtColorsPtrOff);
        if (ext) {
            for (int i = 0; i < 4; ++i) {
                ext[i]     = g_fade_mat.ext_black[i];
                ext[4 + i] = g_fade_mat.ext_white[i];
            }
        }
    } else {
        *reinterpret_cast<uint32_t*>(g_fade_mat.mat + kMatBlackColorOff) = g_fade_mat.black_rgba;
        *reinterpret_cast<uint32_t*>(g_fade_mat.mat + kMatWhiteColorOff) = g_fade_mat.white_rgba;
    }
    g_fade_mat_saved = false;
    g_fade_mat.mat   = 0;
}

// ---- Enter / Exit cutscene pause ----
static void EnterPause(uintptr_t ui_mgr) {
    g_pause_start_tick = svcGetSystemTick();

    // 1. Mark paused immediately (worker thread sees this via atomic acquire)
    __atomic_store_n(&g_paused, 1u, __ATOMIC_RELEASE);

    // 2. Request engine PostGamePause (freezes Event, Camera, Actors, Physics; keeps UI + ActorDraw alive)
    using FnPause = bool (*)(uint32_t);
    reinterpret_cast<FnPause>(g_main_base + kFnPauseRequest)(kHashPostGamePause);

    // 3. Pause all audio (BGM, voice acting, cutscene SFX, ambient) + stop rumble
    using FnSoundPause = uint32_t (*)();
    reinterpret_cast<FnSoundPause>(g_main_base + kFnSoundPauseAllOn)();

    // 4. Open/reuse EventFade_00 for subtle dark backdrop (preserving saved vanilla state if re-entered mid-fade-out)
    uintptr_t fade_screen = LookupScreenByHash(ui_mgr, kHashEventFade00);
    if (g_fade_closing && fade_screen == g_fade_screen) {
        g_fade_closing = false;
        if (g_fade_screen && !IsScreenOpenOrOpening(g_fade_screen)) {
            OpenScreen(g_fade_screen);
        }
    } else {
        if (g_fade_closing) {
            RestoreFadeState();
        }
        g_fade_screen   = fade_screen;
        g_fade_layout   = g_fade_screen ? *reinterpret_cast<const uintptr_t*>(g_fade_screen + kScreenLayoutOff) : 0;
        g_fade_was_open = IsScreenOpenOrOpening(g_fade_screen);
        g_fade_closing  = false;
        if (g_fade_screen && !g_fade_was_open) {
            OpenScreen(g_fade_screen);
        }
    }

    // 5. Open/reuse EventSkip_00 for clean centered "Paused" label (preserving saved state if re-entered mid-fade-out)
    uintptr_t skip_screen = LookupScreenByHash(ui_mgr, kHashEventSkip00);
    if (g_skip_closing && skip_screen == g_skip_screen) {
        g_skip_closing = false;
        if (g_skip_screen && !IsScreenOpenOrOpening(g_skip_screen)) {
            OpenScreen(g_skip_screen);
        }
    } else {
        if (g_skip_closing) {
            RestoreSkipState();
        }
        g_skip_screen   = skip_screen;
        g_skip_layout   = g_skip_screen ? *reinterpret_cast<const uintptr_t*>(g_skip_screen + kScreenLayoutOff) : 0;
        g_skip_was_open = IsScreenOpenOrOpening(g_skip_screen);
        g_skip_closing  = false;
        if (g_skip_screen && !g_skip_was_open) {
            OpenScreen(g_skip_screen);
        }
    }
    g_overlay_text_dirty = true;
}

static void ExitPause() {
    // 1. Accumulate paused microseconds for pre-rendered movie PTS compensation
    uint64_t now_tick = svcGetSystemTick();
    if (__atomic_load_n(&g_movie_active, __ATOMIC_ACQUIRE) != 0 && now_tick > g_pause_start_tick) {
        uint64_t elapsed = now_tick - g_pause_start_tick;
        int64_t  freq_s  = nn::os::GetSystemTickFrequency();
        uint64_t freq    = (freq_s > 0) ? static_cast<uint64_t>(freq_s) : 19200000ULL;
        uint64_t sec     = elapsed / freq;
        uint64_t rem     = elapsed % freq;
        uint64_t add_us  = sec * 1000000ULL + (rem * 1000000ULL) / freq;
        uint64_t prev    = __atomic_load_n(&g_movie_paused_us, __ATOMIC_RELAXED);
        __atomic_store_n(&g_movie_paused_us, prev + add_us, __ATOMIC_RELEASE);
    }

    // 2. Smoothly close EventFade_00 (keep P_Pict_00 alpha clamped to dim level during Out anim until closed!)
    if (g_fade_screen && !g_fade_was_open) {
        CloseScreen(g_fade_screen);
        g_fade_closing = true;
    } else {
        RestoreFadeState();
    }

    // 3. Smoothly close EventSkip_00 (keep "Paused" layout intact during Out anim until closed!)
    if (g_skip_screen && !g_skip_was_open) {
        CloseScreen(g_skip_screen);
        g_skip_closing = true;
    } else {
        RestoreSkipState();
    }

    // 4. Resume all audio
    using FnSoundResume = uint32_t (*)();
    reinterpret_cast<FnSoundResume>(g_main_base + kFnSoundPauseAllOff)();

    // 5. Release engine PostGamePause
    using FnRelease = bool (*)(uint32_t);
    reinterpret_cast<FnRelease>(g_main_base + kFnPauseRelease)(kHashPostGamePause);

    // 6. Clear paused flag (unblocks MoviePlayer worker thread)
    __atomic_store_n(&g_paused, 0u, __ATOMIC_RELEASE);
}

// ---- Hook 0: UIMgr::calc() — main-thread input & pause toggle ----
static void UiMgrCalcCallback(InlineFloatCtx* ctx) {
    uintptr_t ui_mgr = static_cast<uintptr_t>(ctx->x[0]);
    if (!ui_mgr) return;

    if (g_toggle_cooldown > 0) {
        --g_toggle_cooldown;
    }

    // Finalize fade / label restoration once their Out animations reach state 0 (closed)
    if (g_fade_closing && IsScreenClosed(g_fade_screen)) {
        RestoreFadeState();
    }
    if (g_skip_closing && IsScreenClosed(g_skip_screen)) {
        RestoreSkipState();
    }

    uintptr_t ctrl = GetUIController();
    uint32_t  trig = ctrl ? *reinterpret_cast<const uint32_t*>(ctrl + kCtrlTrigOff) : 0;
    bool minus_hit = (trig & kBtnMinus) != 0;

    if (__atomic_load_n(&g_paused, __ATOMIC_ACQUIRE) != 0) {
        // Safety: auto-unpause if the cutscene/movie ended unexpectedly
        uintptr_t event_mgr   = *reinterpret_cast<const uintptr_t*>(g_main_base + kEventMgrInstanceOff);
        uintptr_t active_ctrl = event_mgr ? *reinterpret_cast<const uintptr_t*>(event_mgr + kEventMgrActiveOff) : 0;
        bool still_in_scene   = (__atomic_load_n(&g_movie_active, __ATOMIC_ACQUIRE) != 0) || (active_ctrl != 0);

        if (!still_in_scene) {
            ExitPause();
            return;
        }

        // Keep "Paused" label & dark backdrop open for the entire pause duration (prevents any auto-hide timer)
        if (g_fade_screen && !IsScreenOpenOrOpening(g_fade_screen)) {
            OpenScreen(g_fade_screen);
        }
        if (g_skip_screen && !IsScreenOpenOrOpening(g_skip_screen)) {
            OpenScreen(g_skip_screen);
            g_overlay_text_dirty = true;
        }

        if (minus_hit && g_toggle_cooldown == 0) {
            ExitPause();
            g_toggle_cooldown = 10;
            if (ctrl) {
                *reinterpret_cast<uint32_t*>(ctrl + kCtrlTrigOff) = 0;
                *reinterpret_cast<uint32_t*>(ctrl + kCtrlHeldOff) &= ~kBtnMinus;
            }
            return;
        }

        // While paused, suppress all controller inputs so no UI screen reacts (no skip, no dialogue advance)
        if (ctrl) {
            *reinterpret_cast<uint32_t*>(ctrl + kCtrlTrigOff) = 0;
            *reinterpret_cast<uint32_t*>(ctrl + kCtrlHeldOff) = 0;
        }
        return;
    }

    // Not paused: check for '-' (Minus / Select) press during a pausable cutscene
    if (minus_hit && g_toggle_cooldown == 0 && IsPausableCutsceneActive(ui_mgr)) {
        EnterPause(ui_mgr);
        g_toggle_cooldown = 10;
        if (ctrl) {
            *reinterpret_cast<uint32_t*>(ctrl + kCtrlTrigOff) = 0;
            *reinterpret_cast<uint32_t*>(ctrl + kCtrlHeldOff) = 0;
        }
    }
}

// ---- Hook 1: eui::Layout::CalculateMtx() — render subtle dark dim + centered "Paused" label ----
static void ApplyPauseOverlayCallback(InlineFloatCtx* ctx) {
    bool is_paused = (__atomic_load_n(&g_paused, __ATOMIC_ACQUIRE) != 0);
    if (!is_paused && !g_fade_closing && !g_skip_closing) {
        return;
    }
    uintptr_t layout = static_cast<uintptr_t>(ctx->x[21]);
    if (!layout) return;

    // 1. EventFade_00: keep P_Pict_00 black at kDimOverlayAlpha while N_In_00 animates 0->255 (In) and 255->0 (Out)
    if ((is_paused || g_fade_closing) && layout == g_fade_layout) {
        uintptr_t p_pict = FindPane(layout, "P_Pict_00");
        if (p_pict) {
            SavedPane* sp = SaveFadePaneOnce(p_pict);
            uint8_t fl = *reinterpret_cast<const uint8_t*>(p_pict + kPaneFlagOff);
            *reinterpret_cast<uint8_t*>(p_pict + kPaneFlagOff) = static_cast<uint8_t>(fl | 0x11u);
            uint8_t target_alpha = kDimOverlayAlpha;
            if (g_fade_was_open && sp && sp->alpha > target_alpha) {
                target_alpha = sp->alpha;
            }
            *reinterpret_cast<uint8_t*>(p_pict + kPaneAlphaOff) = target_alpha;
            ForceMaterialBlack(p_pict);
        }
        return;
    }

    // 2. EventSkip_00 (+ embedded Pa_Skip_00 part via slash paths): clean centered "Paused" label
    if ((is_paused || g_skip_closing) && layout == g_skip_layout) {
        uintptr_t pa_pane = FindPane(layout, "Pa_Skip_00");
        if (pa_pane) {
            SaveSkipPaneOnce(pa_pane);
            *reinterpret_cast<float*>(pa_pane + kPaneTransXOff) = 0.0f;
            *reinterpret_cast<float*>(pa_pane + kPaneTransYOff) = 0.0f;
            *reinterpret_cast<float*>(pa_pane + kPaneTransZOff) = 0.0f;
            *reinterpret_cast<float*>(pa_pane + kPaneScaleXOff) = kPausedLabelScale;
            *reinterpret_cast<float*>(pa_pane + kPaneScaleYOff) = kPausedLabelScale;
            uint8_t fl = *reinterpret_cast<const uint8_t*>(pa_pane + kPaneFlagOff);
            *reinterpret_cast<uint8_t*>(pa_pane + kPaneFlagOff)  = static_cast<uint8_t>(fl | 0x11u);
            *reinterpret_cast<uint8_t*>(pa_pane + kPaneAlphaOff) = 255;
        }

        // Hide skip button icons, shadow backdrop, capture copy, and smoke glow
        static const char* const kHidePanes[] = {
            "Pa_Skip_00/N_Capture_00",
            "Pa_Skip_00/P_Sh_00",
            "Pa_Skip_00/N_Static_02",
            "Pa_Skip_00/N_Anime_01",
            "Pa_Skip_00/N_Glow_00"
        };
        for (const char* pname : kHidePanes) {
            uintptr_t p = FindPane(layout, pname);
            if (p) {
                SaveSkipPaneOnce(p);
                uint8_t fl = *reinterpret_cast<const uint8_t*>(p + kPaneFlagOff);
                *reinterpret_cast<uint8_t*>(p + kPaneFlagOff) = static_cast<uint8_t>((fl & ~0x01u) | 0x10u);
            }
        }

        // Neutralize N_All_00 & N_InOut_00 horizontal offsets (leaving N_InOut_00->mAlpha untouched for smooth In/Out fade!)
        uintptr_t n_all = FindPane(layout, "Pa_Skip_00/N_All_00");
        if (n_all) {
            SaveSkipPaneOnce(n_all);
            *reinterpret_cast<float*>(n_all + kPaneTransXOff) = 0.0f;
            *reinterpret_cast<float*>(n_all + kPaneTransYOff) = 0.0f;
            uint8_t fl = *reinterpret_cast<const uint8_t*>(n_all + kPaneFlagOff);
            *reinterpret_cast<uint8_t*>(n_all + kPaneFlagOff)  = static_cast<uint8_t>(fl | 0x11u);
            *reinterpret_cast<uint8_t*>(n_all + kPaneAlphaOff) = 255;
        }

        uintptr_t n_inout = FindPane(layout, "Pa_Skip_00/N_InOut_00");
        if (n_inout) {
            SaveSkipPaneOnce(n_inout);
            *reinterpret_cast<float*>(n_inout + kPaneTransXOff) = 0.0f;
            *reinterpret_cast<float*>(n_inout + kPaneTransYOff) = 0.0f;
            uint8_t fl = *reinterpret_cast<const uint8_t*>(n_inout + kPaneFlagOff);
            *reinterpret_cast<uint8_t*>(n_inout + kPaneFlagOff) = static_cast<uint8_t>(fl | 0x11u);
        }

        uintptr_t t_guide = FindPane(layout, "Pa_Skip_00/T_Guide_00");
        if (t_guide) {
            SaveSkipPaneOnce(t_guide);
            SaveGuideTextOnce(t_guide);
            uint8_t skip_state = g_skip_screen ? *reinterpret_cast<const uint8_t*>(g_skip_screen + kScreenStateOff) : 0;
            if (g_overlay_text_dirty || skip_state != g_last_skip_state) {
                SetTextBoxString(t_guide, kPausedText, 6);
                g_overlay_text_dirty = false;
                g_last_skip_state    = skip_state;
            }
            *reinterpret_cast<float*>(t_guide + kPaneTransXOff) = kPausedTextCenterX;
            *reinterpret_cast<float*>(t_guide + kPaneTransYOff) = 0.0f;
            uint8_t fl = *reinterpret_cast<const uint8_t*>(t_guide + kPaneFlagOff);
            *reinterpret_cast<uint8_t*>(t_guide + kPaneFlagOff)  = static_cast<uint8_t>(fl | 0x11u);
            *reinterpret_cast<uint8_t*>(t_guide + kPaneAlphaOff) = 255;
        }
    }
}

// ---- Hook 2: MoviePlayer::sendDemuxedPacket() — pause demux thread & shift PTS by paused duration ----
static void MovieSendInputCallback(InlineFloatCtx* ctx) {
    uintptr_t player = static_cast<uintptr_t>(ctx->x[19]);
    while (__atomic_load_n(&g_paused, __ATOMIC_ACQUIRE) != 0) {
        // Never deadlock if MoviePlayer requests stop/shutdown
        if (player && *reinterpret_cast<const uint8_t*>(player + 0x250) != 0) {
            break;
        }
        svcSleepThread(5000000LL); // 5 ms
    }
    uint64_t offset_us = __atomic_load_n(&g_movie_paused_us, __ATOMIC_ACQUIRE);
    if (offset_us != 0) {
        ctx->x[4] += offset_us;
    }
}

// ---- Hook 3: MoviePlayer::consumeFrame() — freeze exact displayed movie frame while paused ----
static void MovieConsumeFrameCallback(InlineFloatCtx* ctx) {
    if (__atomic_load_n(&g_paused, __ATOMIC_ACQUIRE) != 0) {
        ctx->x[23] = 0; // report 0 ready frames -> MovieController::draw keeps drawing frozen frame
    }
}

// ---- Hook 4: MovieController::play() ----
static void MoviePlayCallback(InlineFloatCtx*) {
    __atomic_store_n(&g_movie_paused_us, 0ULL, __ATOMIC_RELEASE);
    __atomic_store_n(&g_movie_active, 1u, __ATOMIC_RELEASE);
}

// ---- Hook 5: MovieController::stop() ----
static void MovieStopCallback(InlineFloatCtx*) {
    __atomic_store_n(&g_movie_active, 0u, __ATOMIC_RELEASE);
    __atomic_store_n(&g_movie_paused_us, 0ULL, __ATOMIC_RELEASE);
}

// ---- Deterministic DT_INIT hook installer ----
extern "C" {
    extern char exl_inline_float_hook_impl[];
    extern uint32_t g_hook_pool[];
}

static inline uint32_t EncodeBranch(uintptr_t from, uintptr_t to, bool link) {
    int64_t delta = static_cast<int64_t>(to - from) >> 2;
    uint32_t op = link ? 0x94000000u : 0x14000000u;
    return op | (static_cast<uint32_t>(delta) & 0x03FFFFFFu);
}

static uintptr_t FindMainBase() {
    MemoryInfo info{};
    uint32_t pageinfo = 0;
    uint64_t addr = 0;
    for (int i = 0; i < 4096; ++i) {
        if (svcQueryMemory(&info, &pageinfo, addr) != 0) {
            break;
        }
        if (info.type == 3 && info.perm == 5 && info.size >= 0x1000000ULL) {
            uint32_t word = *reinterpret_cast<const uint32_t*>(info.addr + kUiMgrCalcHookOff);
            if (word == kExpectedUiMgrCalc) {
                return static_cast<uintptr_t>(info.addr);
            }
        }
        uint64_t next = info.addr + info.size;
        if (next <= addr) {
            break;
        }
        addr = next;
    }
    return 0;
}

static uint64_t FindFreeAliasPage(uint32_t proc_handle, uint64_t src_page) {
    uint64_t aslr_base = 0, aslr_size = 0;
    if (svcGetInfo(&aslr_base, 12, 0xFFFF8001u, 0) != 0) return 0;
    if (svcGetInfo(&aslr_size, 13, 0xFFFF8001u, 0) != 0) return 0;

    uint64_t addr = aslr_base;
    uint64_t end  = aslr_base + aslr_size;
    MemoryInfo info{};
    uint32_t pageinfo = 0;

    for (int i = 0; i < 4096 && addr < end; ++i) {
        if (svcQueryMemory(&info, &pageinfo, addr) != 0) {
            break;
        }
        if (info.type == 0 && info.size >= 0x1000ULL) {
            uint64_t candidate = (info.addr + 0xFFFULL) & ~0xFFFULL;
            if (svcMapProcessMemory(candidate, proc_handle, src_page, 0x1000ULL) == 0) {
                return candidate;
            }
        }
        uint64_t next = info.addr + info.size;
        if (next <= addr) {
            break;
        }
        addr = next;
    }
    return 0;
}

static void WriteStubAndTrampoline(
    uint32_t* pool_rw,
    uintptr_t pool_rx,
    size_t    slot_words,
    uintptr_t site_addr,
    uint32_t  orig_word,
    uintptr_t callback_addr
) {
    uintptr_t stub_addr  = pool_rx + slot_words * 4;
    uintptr_t tramp_addr = pool_rx + (slot_words + 6) * 4;

    uint32_t* stub_rw  = pool_rw + slot_words;
    uint32_t* tramp_rw = pool_rw + slot_words + 6;

    stub_rw[0] = 0xF81F03FEu; // stur x30, [sp, #-0x10]
    stub_rw[1] = EncodeBranch(stub_addr + 4, reinterpret_cast<uintptr_t>(&exl_inline_float_hook_impl[0]), true);
    stub_rw[2] = 0xF85F03FEu; // ldur x30, [sp, #-0x10]
    stub_rw[3] = EncodeBranch(stub_addr + 12, tramp_addr, false);
    stub_rw[4] = static_cast<uint32_t>(callback_addr & 0xFFFFFFFFULL);
    stub_rw[5] = static_cast<uint32_t>(callback_addr >> 32);

    tramp_rw[0] = orig_word;
    int64_t back_delta = static_cast<int64_t>((site_addr + 4) - (tramp_addr + 4));
    if (back_delta >= -(1LL << 27) && back_delta < (1LL << 27)) {
        tramp_rw[1] = EncodeBranch(tramp_addr + 4, site_addr + 4, false);
    } else {
        tramp_rw[1] = 0xD503201Fu; // nop
        tramp_rw[2] = 0x58000051u; // ldr x17, #8
        tramp_rw[3] = 0xD61F0220u; // br x17
        uint64_t back = site_addr + 4;
        tramp_rw[4] = static_cast<uint32_t>(back & 0xFFFFFFFFULL);
        tramp_rw[5] = static_cast<uint32_t>(back >> 32);
    }
}

static void PatchSite(uint32_t proc_handle, uintptr_t site_addr, uintptr_t stub_addr) {
    uint64_t site_page = site_addr & ~0xFFFULL;
    uint64_t site_rw   = FindFreeAliasPage(proc_handle, site_page);
    if (!site_rw) {
        return;
    }
    uint32_t* patch_rw = reinterpret_cast<uint32_t*>(site_rw + (site_addr - site_page));
    *patch_rw = EncodeBranch(site_addr, stub_addr, false);
    svcUnmapProcessMemory(site_rw, proc_handle, site_page, 0x1000ULL);
}

struct HookSpec {
    uintptr_t offset;
    uint32_t  expected;
    void (*callback)(InlineFloatCtx*);
};

extern "C" void cutscene_pause_init() {
    uintptr_t main_base = FindMainBase();
    if (!main_base) {
        return;
    }
    g_main_base = main_base;

    uint64_t proc_handle_u64 = 0;
    if (svcGetInfo(&proc_handle_u64, 65001, 0, 0) != 0) {
        return;
    }
    uint32_t proc_handle = static_cast<uint32_t>(proc_handle_u64);

    uintptr_t pool_rx   = reinterpret_cast<uintptr_t>(&g_hook_pool[0]);
    uint64_t  pool_page = pool_rx & ~0xFFFULL;
    uint64_t  pool_rw_u = FindFreeAliasPage(proc_handle, pool_page);
    if (!pool_rw_u) {
        return;
    }
    uint32_t* pool_rw = reinterpret_cast<uint32_t*>(pool_rw_u + (pool_rx - pool_page));

    const HookSpec specs[] = {
        { kUiMgrCalcHookOff,    kExpectedUiMgrCalc,    &UiMgrCalcCallback         },
        { kCalcMtxHookOff,      kExpectedCalcMtx,      &ApplyPauseOverlayCallback },
        { kMovieSendHookOff,    kExpectedMovieSend,    &MovieSendInputCallback    },
        { kMovieConsumeHookOff, kExpectedMovieConsume, &MovieConsumeFrameCallback },
        { kMoviePlayHookOff,    kExpectedMoviePlay,    &MoviePlayCallback         },
        { kMovieStopHookOff,    kExpectedMovieStop,    &MovieStopCallback         },
    };

    bool active[6] = {};
    for (size_t i = 0; i < 6; ++i) {
        uintptr_t site = main_base + specs[i].offset;
        if (*reinterpret_cast<const uint32_t*>(site) == specs[i].expected) {
            WriteStubAndTrampoline(pool_rw, pool_rx, i * 16, site, specs[i].expected,
                                   reinterpret_cast<uintptr_t>(specs[i].callback));
            active[i] = true;
        }
    }

    svcUnmapProcessMemory(pool_rw_u, proc_handle, pool_page, 0x1000ULL);

    for (size_t i = 0; i < 6; ++i) {
        if (active[i]) {
            PatchSite(proc_handle, main_base + specs[i].offset, pool_rx + (i * 16) * 4);
        }
    }
}
