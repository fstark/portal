// The Portal front end: the emulator of portal/emulator, its 32 DL1416T
// cells drawn as 16-segment characters, the computer's keyboard typed as
// the Portal's, the printer's paper below (../README.md).
//
//     portal [DISK0 [DISK1 [DISK2 [DISK3]]]]      raw images (disks/README.md)
//
// With no disk given, drive 0 holds the PC-1211 (mkdisk.py): Return at
// ` PORTAL..` boots it. Clicking a drive offers the built-in disks
// (make_assets.py) and Eject; a disk image dropped on the window goes in
// drive 0. Native, or the browser through Emscripten (the `web` preset).
#define SDL_MAIN_USE_CALLBACKS 1
#include <SDL3/SDL.h>
#include <SDL3/SDL_main.h>

#include <algorithm>
#include <cmath>
#include <array>
#include <cstdint>
#include <cstring>
#include <fstream>
#include <iterator>
#include <memory>
#include <string>
#include <string_view>

#include "assets.hpp"
#include "imgui.h"
#include "imgui_impl_sdlrenderer3.h"
#include "portal.hpp"

extern const unsigned char kFont[];
extern const std::size_t kFontSize;

namespace {

// ------------------------------------------------------------ the cells

// The 16 segments: A1 A2 the top halves, B C the right, D1 D2 the bottom
// halves, E F the left, G1 G2 the middle halves, H I J the upper diagonal,
// vertical and diagonal, K L M the lower ones.
enum : uint16_t {
    A1 = 1 << 0, A2 = 1 << 1, B = 1 << 2, C = 1 << 3, D1 = 1 << 4, D2 = 1 << 5,
    E = 1 << 6, F = 1 << 7, G1 = 1 << 8, G2 = 1 << 9, H = 1 << 10, I = 1 << 11,
    J = 1 << 12, K = 1 << 13, L = 1 << 14, M = 1 << 15,
    A = A1 | A2, D = D1 | D2, G = G1 | G2,
};

// The DL1416T's 64 characters, 20H to 5FH (drawn after common 16-segment
// fonts: the datasheet's are close; [ ] O * ^ _ as the datasheet draws
// them, which the PC-1211's cursors rely on: pc1211-portal's Portal.md).
constexpr std::array<uint16_t, 64> kSegments = {
    0,                          // space
    B | C,                      // !
    F | I,                      // "
    B | C | D | G | I | L,      // #
    A | F | G | C | D | I | L,  // $
    A1 | F | I | G1 | J | K | G2 | C | D2 | L,  // %
    A1 | H | I | G1 | E | D | M,                // &
    J,                          // '
    J | M,                      // (
    H | K,                      // )
    G | H | I | J | K | L | M,  // *
    G | I | L,                  // +
    K,                          // ,
    G,                          // -
    D1,                         // .
    J | K,                      // /
    A | B | C | D | E | F | J | K,  // 0
    B | C | J,                  // 1
    A | B | G | E | D,          // 2
    A | B | C | D | G2,         // 3
    F | G | B | C,              // 4
    A | F | G1 | M | D,         // 5
    A | F | E | D | C | G,      // 6
    A | B | C,                  // 7
    A | B | C | D | E | F | G,  // 8
    A | B | C | D | F | G,      // 9
    I | L,                      // :
    I | K,                      // ;
    J | M,                      // <
    G | D,                      // =
    H | K,                      // >
    A | B | G2 | L,             // ?
    A | B | C | D | E | F | G2 | I,  // @  (with C: the inner loop)
    A | B | C | E | F | G,      // A
    A | B | C | D | I | L | G2, // B
    A | F | E | D,              // C
    A | B | C | D | I | L,      // D
    A | F | E | D | G1,         // E
    A | F | E | G1,             // F
    A | F | E | D | C | G2,     // G
    F | E | B | C | G,          // H
    A | D | I | L,              // I
    B | C | D | E,              // J
    F | E | G1 | J | M,         // K
    F | E | D,                  // L
    F | E | B | C | H | J,      // M
    F | E | B | C | H | M,      // N
    A | B | C | D | E | F,      // O
    A | B | F | E | G,          // P
    A | B | C | D | E | F | M,  // Q
    A | B | F | E | G | M,      // R
    A | F | G | C | D,          // S
    A | I | L,                  // T
    F | E | D | C | B,          // U
    F | E | K | J,              // V
    F | E | B | C | K | M,      // W
    H | J | K | M,              // X
    H | J | L,                  // Y
    A | J | K | D,              // Z
    A1 | F | E | D1,            // [
    H | M,                      // backslash
    A2 | B | C | D2,            // ]
    K | M,                      // ^
    D,                          // _
};

uint16_t segments(char ch) {
    auto c = uint8_t(ch);
    if (c < 0x20 || c >= 0x60) return 0;    // undefined: a blank (the datasheet; probe.asm)
    return kSegments[c - 0x20];
}

// How long each of a cell's 16 segments, and its dot (16), was lit in the
// last frame: 0 to 1.
using Glow = std::array<float, 17>;

ImU32 glow_colour(float level) {
    // the eye: half the time lit looks more than half as bright
    float t = std::sqrt(std::clamp(level, 0.f, 1.f));
    auto mix = [t](int off, int on) { return int(float(off) + (float(on - off)) * t); };
    return IM_COL32(mix(44, 255), mix(10, 40), mix(11, 30), 255);
}

// One character in the box at (x, y), w by h, slanted a little.
void draw_char(ImDrawList* dl, float x, float y, float w, float h, const Glow& g) {
    struct P { float x, y; };
    constexpr P TL{0, 0}, TC{.5f, 0}, TR{1, 0}, ML{0, .5f}, MC{.5f, .5f}, MR{1, .5f},
        BL{0, 1}, BC{.5f, 1}, BR{1, 1};
    constexpr std::array<std::pair<P, P>, 16> kLines = {{
        {TL, TC}, {TC, TR}, {TR, MR}, {MR, BR}, {BL, BC}, {BC, BR}, {ML, BL}, {TL, ML},
        {ML, MC}, {MC, MR}, {TL, MC}, {TC, MC}, {TR, MC}, {MC, BL}, {MC, BC}, {MC, BR},
    }};
    const float slant = w * 0.18f, thick = std::max(1.5f, w * 0.13f);
    auto at = [&](P p) { return ImVec2(x + p.x * w + (1 - p.y) * slant, y + p.y * h); };
    std::array<size_t, 16> order;               // the dimmer ones first
    for (size_t s = 0; s < order.size(); ++s) order[s] = s;
    std::stable_sort(order.begin(), order.end(), [&](size_t p, size_t q) { return g[p] < g[q]; });
    for (size_t s : order) {
        ImVec2 a = at(kLines[s].first), b = at(kLines[s].second);
        ImVec2 d(b.x - a.x, b.y - a.y);
        const float gap = 0.14f;
        ImVec2 a2(a.x + d.x * gap, a.y + d.y * gap), b2(b.x - d.x * gap, b.y - d.y * gap);
        dl->AddLine(a2, b2, glow_colour(g[s]), thick);
    }
    if (g[16] > 0)
        dl->AddCircleFilled(ImVec2(x + w * 0.5f, y + h * 0.93f), w * 0.11f, glow_colour(g[16]));
}

// What character ch lights: its segments, or the dot for the period.
void light(Glow& g, char ch, float amount) {
    if (ch == '.') {
        g[16] += amount;
        return;
    }
    uint16_t segs = segments(ch);
    for (size_t s = 0; s < 16; ++s)
        if (segs & (1u << s)) g[s] += amount;
}


// ------------------------------------------------------------ app

struct App {
    SDL_Window* window = nullptr;
    SDL_Renderer* renderer = nullptr;
    std::unique_ptr<portal::Machine> m;
    std::array<std::string, 4> names;
    bool lock = true;                   // the keyboard's lock: capitals, digits unshifted
    std::array<Glow, 32> glow{};        // the cells over the last frame
    std::string paper;
    std::string log;
    uint64_t last_ns = 0;
    const char* shot = nullptr;
    int frames = 0;
    std::string note;                   // why the last disk was refused
    int sheet = 0;                      // the built-in disk whose sheet shows; -1 none
};

// A raw image, as hxcfe makes them from the .afi dumps (disks/README.md):
// 256-byte sectors, 16 a track, 40 tracks at most. Anything else is
// refused, with the reason in a.note.
bool load(App& a, int drive, const std::string& path) {
    auto slash = path.find_last_of('/');
    std::string name = slash == std::string::npos ? path : path.substr(slash + 1);
    std::ifstream f(path, std::ios::binary);
    if (!f) {
        a.note = "cannot read " + name;
        return false;
    }
    portal::Disk d;
    d.data.assign(std::istreambuf_iterator<char>(f), {});
    if (!portal::Disk::fits(d.data.size())) {
        a.note = name + " is not a Portal disk image (raw sectors, 160 KB at most: "
                        "disks/README.md)";
        return false;
    }
    a.m->fdc.drives[size_t(drive)] = std::move(d);
    a.m->fdc.present[size_t(drive)] = true;
    a.names[size_t(drive)] = name;
    a.note.clear();
    a.sheet = -1;                       // its sheet, if it is a built-in disk
    for (size_t i = 0; i < kDiskCount; ++i) {
        const auto& data = a.m->fdc.drives[size_t(drive)].data;
        if (std::equal(data.begin(), data.end(), kDisks[i].data, kDisks[i].data + kDisks[i].size))
            a.sheet = int(i);
    }
    return true;
}

// One of the built-in disks, a fresh copy: what was written to it before
// is gone.
void insert_builtin(App& a, int drive, size_t i) {
    portal::Disk d;
    d.data.assign(kDisks[i].data, kDisks[i].data + kDisks[i].size);
    a.m->fdc.drives[size_t(drive)] = std::move(d);
    a.m->fdc.present[size_t(drive)] = true;
    a.names[size_t(drive)] = kDisks[i].name;
    a.note.clear();
    a.sheet = int(i);
}

// The cheat sheet of the disk last inserted: `# ` lines as headings.
void draw_sheet(const App& a) {
    const ImU32 heading = IM_COL32(255, 190, 90, 255);
    if (a.sheet < 0) {
        ImGui::TextDisabled("No notes for this disk.");
        return;
    }
    std::string_view text = kDisks[size_t(a.sheet)].sheet;
    while (!text.empty()) {
        size_t end = text.find('\n');
        std::string_view line = text.substr(0, end);
        if (line.starts_with("# ")) {
            ImGui::PushStyleColor(ImGuiCol_Text, heading);
            ImGui::TextUnformatted(line.data() + 2, line.data() + line.size());
            ImGui::PopStyleColor();
        } else {
            ImGui::TextUnformatted(line.data(), line.data() + line.size());
        }
        if (end == std::string_view::npos) break;
        text.remove_prefix(end + 1);
    }
}

void eject(App& a, int drive) {
    a.m->fdc.drives[size_t(drive)] = {};
    a.m->fdc.present[size_t(drive)] = false;
    a.names[size_t(drive)].clear();
}

void type(App& a, const char* s) {
    for (; *s; ++s) a.m->key(uint8_t(*s));
}

void draw(App& a, float w, float h) {
    ImDrawList* dl = ImGui::GetBackgroundDrawList();
    const float margin = 24;
    // The display: 8 DL1416T of 4 cells behind a dark red filter.
    const float cw = (w - 2 * margin) / 32.f, ch = cw * 1.45f;
    const float top = margin + 8;
    dl->AddRectFilled(ImVec2(margin - 10, top - 14), ImVec2(w - margin + 10, top + ch + 14),
                      IM_COL32(28, 6, 8, 255), 6);
    for (int i = 0; i < 32; ++i) {
        float x = margin + float(i) * cw;
        if (i % 4 == 0)
            dl->AddRect(ImVec2(x + 1, top - 6), ImVec2(x + 4 * cw - 1, top + ch + 6),
                        IM_COL32(50, 14, 16, 255), 3);
        draw_char(dl, x + cw * 0.18f, top, cw * 0.56f, ch, a.glow[size_t(i)]);
    }

    // Below: the printer's paper, the drives, the keys.
    float y = top + ch + 28;
    ImGui::SetNextWindowPos(ImVec2(margin - 10, y));
    ImGui::SetNextWindowSize(ImVec2(w - 2 * margin + 20, h - y - margin));
    ImGui::Begin("panel", nullptr,
                 ImGuiWindowFlags_NoDecoration | ImGuiWindowFlags_NoMove |
                     ImGuiWindowFlags_NoSavedSettings | ImGuiWindowFlags_NoBackground);
    if (ImGui::Button("Reset")) a.m->reset();
    ImGui::SameLine();
    if (ImGui::Button("Clear paper")) a.paper.clear();
    ImGui::SameLine();
    ImGui::Checkbox("Lock", &a.lock);
    // The drives: a click offers the built-in disks and Eject.
    for (int d = 0; d < 4; ++d) {
        ImGui::SameLine();
        ImGui::PushID(d);
        std::string label = std::to_string(d) + ": " +
                            (a.names[size_t(d)].empty() ? "empty" : a.names[size_t(d)]);
        if (ImGui::Button(label.c_str())) ImGui::OpenPopup("disk");
        if (ImGui::BeginPopup("disk")) {
            for (size_t i = 0; i < kDiskCount; ++i)
                if (ImGui::MenuItem(kDisks[i].name)) insert_builtin(a, d, i);
            ImGui::Separator();
            if (ImGui::MenuItem("Eject", nullptr, false, a.m->fdc.present[size_t(d)])) eject(a, d);
            ImGui::EndPopup();
        }
        ImGui::PopID();
    }
    ImGui::TextDisabled("Return at PORTAL.. boots drive 0. Click a drive to change its disk, "
                        "or drop a disk image (.img) on the window: drive 0.");
    if (!a.note.empty()) ImGui::TextColored(ImVec4(1.f, .45f, .35f, 1.f), "%s", a.note.c_str());
    // The paper, as wide as the printer's 48 columns (at most half the
    // panel), and beside it the cheat sheet of the disk last inserted.
    float avail = ImGui::GetContentRegionAvail().x;
    float paper_w = std::min(ImGui::CalcTextSize("M").x * 48 + 2 * ImGui::GetStyle().WindowPadding.x,
                             avail * 0.5f);
    ImGui::PushStyleColor(ImGuiCol_ChildBg, IM_COL32(236, 232, 220, 255));
    ImGui::PushStyleColor(ImGuiCol_Text, IM_COL32(40, 40, 60, 255));
    ImGui::BeginChild("paper", ImVec2(paper_w, 0), ImGuiChildFlags_Borders);
    ImGui::TextUnformatted(a.paper.data(), a.paper.data() + a.paper.size());
    if (ImGui::GetScrollY() >= ImGui::GetScrollMaxY() - 4) ImGui::SetScrollHereY(1.0f);
    ImGui::EndChild();
    ImGui::PopStyleColor(2);
    ImGui::SameLine();
    ImGui::BeginChild("sheet", ImVec2(0, 0), ImGuiChildFlags_Borders,
                      ImGuiWindowFlags_HorizontalScrollbar);
    draw_sheet(a);
    ImGui::EndChild();
    ImGui::End();
}

// A key the computer has that the text events do not give, as the
// Portal's keyboard sends it (its ROM, roms/keyboard.bin).
const char* control(SDL_Keycode key, SDL_Keymod mod) {
    if (mod & SDL_KMOD_CTRL) {
        static char c[2];
        if (key >= SDLK_A && key <= SDLK_Z) {
            // the control codes, but for six letters
            static constexpr char kOdd[][2] = {{'A', 0x1F}, {'E', 0x17}, {'W', 0x05},
                                               {'H', 0x1D}, {'J', 0x1E}, {'M', 0x1C}};
            char letter = char('A' + (key - SDLK_A));
            c[0] = char(letter - 'A' + 1);
            for (const auto& o : kOdd)
                if (o[0] == letter) c[0] = o[1];
            return c;
        }
        return nullptr;
    }
    switch (key) {
    case SDLK_RETURN: case SDLK_KP_ENTER: return "\r";    // CR
    case SDLK_ESCAPE: return "\x1b";                      // ESC
    case SDLK_TAB: return "\n";                           // LINE FEED: the Portal has no Tab
    case SDLK_BACKSPACE: case SDLK_LEFT: return "\x08";   // the ← key
    case SDLK_RIGHT: return "`";                          // SHIFT →
    case SDLK_UP: return "~";                             // ANN←
    case SDLK_DOWN: return "}";                           // ]-ANN
    case SDLK_DELETE: return "\x7f";                      // DEL
    case SDLK_INSERT: return "{";                         // INS
    default: return nullptr;
    }
}

// Port 10H bit 1: a key down, modifiers aside (seen with probe.asm).
bool any_key_down() {
    int n = 0;
    const bool* down = SDL_GetKeyboardState(&n);
    for (int s = 0; s < n; ++s)
        if (down[s] && (s < SDL_SCANCODE_LCTRL || s > SDL_SCANCODE_RGUI) &&
            s != SDL_SCANCODE_CAPSLOCK)
            return true;
    return false;
}

}  // namespace

SDL_AppResult SDL_AppInit(void** state, int argc, char** argv) {
    SDL_SetAppMetadata("Portal", "1.0", "portal");
    if (!SDL_Init(SDL_INIT_VIDEO)) return SDL_APP_FAILURE;
    auto* a = new App;
    *state = a;
    SDL_WindowFlags flags = SDL_WINDOW_RESIZABLE | SDL_WINDOW_HIGH_PIXEL_DENSITY;
#ifdef __EMSCRIPTEN__
    flags |= SDL_WINDOW_FILL_DOCUMENT;              // the whole page, scaled with it
#endif
    if (!SDL_CreateWindowAndRenderer("Micral Portal", 1200, 680, flags, &a->window, &a->renderer))
        return SDL_APP_FAILURE;
    SDL_SetRenderVSync(a->renderer, 1);
    SDL_StartTextInput(a->window);

    IMGUI_CHECKVERSION();
    ImGui::CreateContext();
    ImGuiIO& io = ImGui::GetIO();
    io.IniFilename = nullptr;
    ImFontConfig cfg;
    cfg.FontDataOwnedByAtlas = false;
    io.Fonts->AddFontFromMemoryTTF(const_cast<unsigned char*>(kFont), int(kFontSize), 15, &cfg);
    ImGui_ImplSDLRenderer3_Init(a->renderer);

    a->m = std::make_unique<portal::Machine>(std::span<const uint8_t>(kRom, kRomSize));
    if (argc <= 1) insert_builtin(*a, 0, 0);
    for (int i = 1; i < argc && i <= 4; ++i) {
        if (!load(*a, i - 1, argv[i])) {
            SDL_Log("%s", a->note.c_str());
            return SDL_APP_FAILURE;
        }
    }
    a->last_ns = SDL_GetTicksNS();
    // For checking: PORTAL_KEYS typed at start (| for Return), PORTAL_SHOT
    // the window saved (BMP) after about four seconds.
    a->shot = SDL_getenv("PORTAL_SHOT");
    if (const char* keys = SDL_getenv("PORTAL_KEYS")) {
        for (const char* k = keys; *k; ++k) a->m->key(*k == '|' ? '\r' : uint8_t(*k));
    }
    return SDL_APP_CONTINUE;
}

SDL_AppResult SDL_AppEvent(void* state, SDL_Event* e) {
    App& a = *static_cast<App*>(state);
    SDL_ConvertEventToRenderCoordinates(a.renderer, e);
    switch (e->type) {
    case SDL_EVENT_QUIT:
        return SDL_APP_SUCCESS;
    case SDL_EVENT_KEY_DOWN:
        if (const char* s = control(e->key.key, e->key.mod)) type(a, s);
        a.m->held = any_key_down();
        break;
    case SDL_EVENT_KEY_UP:
        a.m->held = any_key_down();
        break;
    case SDL_EVENT_TEXT_INPUT:
        if (SDL_GetModState() & SDL_KMOD_CTRL) break;
        for (const char* s = e->text.text; *s; ++s) {
            uint8_t c = uint8_t(*s);
            if (c >= 0x80) continue;
            if (a.lock && c >= 'a' && c <= 'z') c = uint8_t(c - 'a' + 'A');
            a.m->key(c);
        }
        break;
    case SDL_EVENT_DROP_FILE:
        if (e->drop.data) load(a, 0, e->drop.data);
        break;
    default:
        break;
    }
    ImGuiIO& io = ImGui::GetIO();
    if (e->type == SDL_EVENT_MOUSE_MOTION) io.AddMousePosEvent(e->motion.x, e->motion.y);
    if (e->type == SDL_EVENT_MOUSE_BUTTON_DOWN || e->type == SDL_EVENT_MOUSE_BUTTON_UP)
        io.AddMouseButtonEvent(e->button.button == SDL_BUTTON_LEFT ? 0 : 1,
                               e->type == SDL_EVENT_MOUSE_BUTTON_DOWN);
    if (e->type == SDL_EVENT_MOUSE_WHEEL) io.AddMouseWheelEvent(e->wheel.x, e->wheel.y);
    return SDL_APP_CONTINUE;
}

SDL_AppResult SDL_AppIterate(void* state) {
    App& a = *static_cast<App*>(state);
    uint64_t now = SDL_GetTicksNS();
    double dt = std::min(double(now - a.last_ns) / 1e9, 0.1);
    a.last_ns = now;
    // The machine in steps of a millisecond, the cells looked at after
    // each: a segment glows as long as it was lit, as the eye sees the
    // DL1416T (cursors flip characters every 10 ms: the PC-1211's do).
    const uint64_t step = portal::kCpuHz / 1000, end = a.m->cycles() + uint64_t(dt * double(portal::kCpuHz));
    std::array<Glow, 32> glow{};
    int looks = 0;
    do {
        if (a.m->cycles() < end) a.m->run(std::min(step, end - a.m->cycles()));
        const auto& cells = a.m->cells();
        for (size_t i = 0; i < 32; ++i) light(glow[i], cells[i], 1.f);
        ++looks;
    } while (a.m->cycles() < end);
    for (auto& g : glow)
        for (float& v : g) v /= float(looks);
    a.glow = glow;
    // The paper shows what prints: line feeds, and characters from space
    // on; NUL, CR and the other control codes show nothing (a guess:
    // ../README.md section 6).
    for (char c : a.m->printed)
        if (c == '\n' || uint8_t(c) >= 0x20) a.paper += c;
    a.m->printed.clear();
    a.m->serial.clear();                    // the serial line: not shown
    if (std::string l = a.m->take_log(); !l.empty()) SDL_Log("%s", l.c_str());

    int w, h;
    SDL_GetCurrentRenderOutputSize(a.renderer, &w, &h);
    float scale = SDL_GetWindowDisplayScale(a.window);
    ImGuiIO& io = ImGui::GetIO();
    io.DisplaySize = ImVec2(float(w), float(h));
    io.DisplayFramebufferScale = ImVec2(1, 1);
    io.DeltaTime = float(std::max(dt, 1e-4));
    ImGui::GetStyle().FontScaleDpi = scale;
    ImGui_ImplSDLRenderer3_NewFrame();
    ImGui::NewFrame();
    draw(a, float(w), float(h));
    ImGui::Render();
    SDL_SetRenderDrawColor(a.renderer, 52, 50, 48, 255);
    SDL_RenderClear(a.renderer);
    ImGui_ImplSDLRenderer3_RenderDrawData(ImGui::GetDrawData(), a.renderer);
    if (a.shot && ++a.frames > 240) {
        if (SDL_Surface* s = SDL_RenderReadPixels(a.renderer, nullptr)) {
            SDL_SaveBMP(s, a.shot);
            SDL_DestroySurface(s);
        }
        return SDL_APP_SUCCESS;
    }
    SDL_RenderPresent(a.renderer);
    return SDL_APP_CONTINUE;
}

void SDL_AppQuit(void* state, SDL_AppResult) {
    auto* a = static_cast<App*>(state);
    if (!a) return;
    ImGui_ImplSDLRenderer3_Shutdown();
    ImGui::DestroyContext();
    delete a;
}
