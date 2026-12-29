// Hooks for default.xbe (Frogger: Ancient Shadow, USA).
#ifdef _WIN32
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#else
#include "common/keyboard.h"  // GetTickCount64
#endif

#include <atomic>
#include <cstdint>
#include <cstring>
#include <vector>

#include "app/app.h"
#include "common/game_options.h"
#include "cpu/x86_context.h"

bool g_skip_logos = kSkipLogosDefault;
bool g_skip_intro = kSkipIntroDefault;
uint32_t g_console_language = 1;
std::atomic<uint64_t> g_options_frame{0}, g_options_since{0};

namespace {

uint32_t R32(uint8_t* base, uint32_t va) {
    uint32_t v;
    std::memcpy(&v, base + va, 4);
    return v;
}
float RF(uint8_t* base, uint32_t va) {
    float v;
    std::memcpy(&v, base + va, 4);
    return v;
}
void WF(uint8_t* base, uint32_t va, float v) { std::memcpy(base + va, &v, 4); }

constexpr float kWide = (16.0f / 9.0f) / (4.0f / 3.0f);
constexpr float kScreenWidth = 640.0f;

}  // namespace

// [[hook]] at 0x116F58, before the boot task's call RequestScene(2, 1, 0, 0, 0): the menu scene, screen 0, which
// shows the Konami and Dolby logos and then asks for screen 4, the title (0x16C35A: RequestScene(2, 1, 0, 4, 1)).
// Asking for the title's menu here leaves the logos out.
// The logo screen is also where the game settles its language (0x166329: XGetLanguage, then its language byte
// 0x27E06C is 4 for the console's Spanish and 1, English, for anything else), so that is done here in its place.
void SkipLogos(X86Context& ctx, uint8_t* base) {
    if (!g_skip_logos) return;
    base[0x27E06C] = g_console_language == 5 ? 4 : 1;
    const uint32_t screen = 4, first = 1;
    std::memcpy(base + ctx.esp + 0x0C, &screen, 4);
    std::memcpy(base + ctx.esp + 0x10, &first, 4);
}

// [[hook]] at 0x15E58E, the title scene leaving for what its menu chose: RequestScene's five arguments are on the
// stack. A new story asks for (2, 1, 8, 0, 0), the opening cutscene, and when that ends 0x1147B0 asks for
// (2, 1, 0, 0, 6), what follows it. Asking for that here leaves the cutscene out.
void SkipIntro(X86Context& ctx, uint8_t* base) {
    if (!g_skip_intro) return;
    const uint32_t cutscene[5] = {2, 1, 8, 0, 0}, after[5] = {2, 1, 0, 0, 6};
    if (std::memcmp(base + ctx.esp, cutscene, sizeof cutscene) == 0) std::memcpy(base + ctx.esp, after, sizeof after);
}

// [[hook]] at 0x15E046: the title scene's state machine (its jump on the task's state byte) calls 0x15D220, the
// Options screen, once a frame while that screen is up.
void OptionsFrame(X86Context&, uint8_t*) {
    uint64_t now = GetTickCount64();
    if (now - g_options_frame > 500) g_options_since = now;  // just opened
    g_options_frame = now;
}

// up, and past its fade in
bool OptionsScreenUp() {
    uint64_t now = GetTickCount64();
    return now - g_options_frame < 250 && now - g_options_since > 700;
}

// [[hook]] at 0x1BDB33 in RwCameraSetViewWindow(camera esi, view window eax), ecx the window's x about to be stored.
// A perspective camera with a 4:3 window gets a 16:9 one, same height: more to the sides, and RenderWare's own
// frustum planes follow, so nothing is culled at the old edges.
void WideViewWindow(X86Context& ctx, uint8_t* base) {
    if (!app::Widescreen() || R32(base, ctx.esi + 0x14) != 1) return;
    float x, y = RF(base, ctx.eax + 4);
    std::memcpy(&x, &ctx.ecx, 4);
    if (!(y > 0) || x / y < 1.25f || x / y > 1.42f) return;
    x *= kWide;
    std::memcpy(&ctx.ecx, &x, 4);
}

// RwIm2DRenderPrimitive(type, vertices, count) at 0x1D0050 and RwIm2DRenderIndexedPrimitive(type, vertices, count,
// indices, count) at 0x1D0080 draw the HUD, text and menus in 640x480 screen pixels, 28 byte vertices with x first.
// Shown 16:9 they would be a third wider, so each vertex is pulled in around the middle of the screen while the
// draw is copied out and put back after. A vertex on the left or right edge of the screen stays there: fades and
// backdrops still fill the screen, and a frame's side bars still reach its edges.
namespace {
// The same two functions also draw into textures, the blob shadow's for one, in that texture's own pixels: those
// draws are left alone. The D3D device's render target (D3D_Device 0x2159A0, target at +0x1A04) is the screen when
// it has the screen's size, which a surface keeps at +0x10: width - 1 in the low 12 bits, height - 1 in the next.
bool DrawingToScreen(uint8_t* base) {
    uint32_t target = R32(base, 0x2159A0 + 0x1A04);
    if (!target) return false;
    uint32_t size = R32(base, target + 0x10);
    return (size & 0xFFF) + 1 == 640 && (size >> 12 & 0xFFF) + 1 == 480;
}

uint32_t g_im2d_va = 0;
std::vector<float> g_im2d_x;
}  // namespace

// The in-game HUD (lives, coins, counters) is laid out for the corners of a 4:3 screen. Pulled in around the middle
// like everything else it would sit a sixth of the screen in from each side, so a HUD sprite is pulled in around
// the side edge it is nearer instead: it keeps its size and its distance from that edge, in the 16:9 picture's
// corner. All 2D sprites are drawn from one list: 0x21820 walks it and calls 0x20C40 for each, and the hooks
// SpriteBegin and SpriteEnd around that call say which sprite a 2D draw belongs to. Its sort priority
// at +8 is 0x00011xxx for the HUD's sprites; dialogue, menus, the pause screen and fades have others and stay
// centred. The title's logo has the HUD's priority too, but spans the middle, which also stays centred.
// While a conversation is up the game shows the level in a framed window in the middle of the screen, HUD included,
// and anything outside that window is covered: the conversation's own sprites being drawn says so, and the HUD
// then stays where the window is.
namespace {
enum class Anchor { Centre, Left, Right };
std::atomic<uint64_t> g_window_seen{0};  // when a conversation sprite was last drawn
uint32_t g_sprite = 0;  // the sprite 0x20C40 is drawing, 0 outside it

Anchor HudAnchor(uint8_t* base, uint32_t va, uint32_t n) {
    uint32_t sprite = g_sprite;
    if (!sprite) return Anchor::Centre;
    float x0 = 1e9f, x1 = -1e9f, y0 = 1e9f, y1 = -1e9f;
    for (uint32_t i = 0; i < n; i++) {
        float x = RF(base, va + i * 28), y = RF(base, va + i * 28 + 4);
        x0 = x < x0 ? x : x0;
        x1 = x > x1 ? x : x1;
        y0 = y < y0 ? y : y0;
        y1 = y > y1 ? y : y1;
    }
    uint32_t priority = R32(base, sprite + 8);
    // the conversation's frame (0x202F) and its panel, portrait and text (0x2030), when on the screen and not
    // faded out: the frame's bars wait just off the screen's edges while no conversation is up
    if ((priority >> 16 == 0x202F || priority >> 16 == 0x2030) && R32(base, sprite + 0x28) >> 24 &&
        x1 > 1.0f && x0 < kScreenWidth - 1.0f && y1 > 1.0f && y0 < 479.0f) {
        g_window_seen = GetTickCount64();
    }
    if ((priority & 0xFFFFF000) != 0x00011000) return Anchor::Centre;
    if (GetTickCount64() - g_window_seen < 200) return Anchor::Centre;
    if (x1 <= kScreenWidth / 2) return Anchor::Left;
    if (x0 >= kScreenWidth / 2) return Anchor::Right;
    return Anchor::Centre;
}
}  // namespace

// [[hook]] at 0x21873, push esi / call 0x20C40 in the sprite list's walk, esi the sprite; and at 0x21879, after it
void SpriteBegin(X86Context& ctx, uint8_t*) { g_sprite = ctx.esi; }
void SpriteEnd(X86Context&, uint8_t*) { g_sprite = 0; }

void Im2DNarrow(X86Context& ctx, uint8_t* base) {
    g_im2d_va = 0;
    if (!app::Widescreen() || !DrawingToScreen(base)) return;
    uint32_t va = R32(base, ctx.esp + 8), n = R32(base, ctx.esp + 0x0C);
    if (!va || !n || n > 0x10000) return;
    Anchor anchor = HudAnchor(base, va, n);
    g_im2d_x.resize(n);
    for (uint32_t i = 0; i < n; i++) {
        float x = g_im2d_x[i] = RF(base, va + i * 28);
        if (anchor == Anchor::Left) WF(base, va + i * 28, x / kWide);
        else if (anchor == Anchor::Right) WF(base, va + i * 28, kScreenWidth - (kScreenWidth - x) / kWide);
        else if (x > 1.0f && x < kScreenWidth - 1.0f) WF(base, va + i * 28, kScreenWidth / 2 + (x - kScreenWidth / 2) / kWide);
    }
    g_im2d_va = va;
}

void Im2DRestore(X86Context&, uint8_t* base) {
    if (!g_im2d_va) return;
    for (uint32_t i = 0; i < g_im2d_x.size(); i++) WF(base, g_im2d_va + i * 28, g_im2d_x[i]);
    g_im2d_va = 0;
}
