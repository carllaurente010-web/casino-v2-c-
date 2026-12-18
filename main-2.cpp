// NEON ARCADE DELUXE - BEGINNER CODE MAP (SDL3 / one C++ file)
//
// READ THIS FIRST (super simple):
// Think of this file like a small arcade building.
// Renderer = painter: draws the window, shapes, text, colors and glow.
// Input = fingers/keyboard: tells the game where the player tapped.
// UI = buttons and sliders: draws controls and checks presses.
// Audio = speaker: creates music and sound effects.
// SaveSystem = notebook: stores player progress and settings.
// MiniGame = rulebook used by every mini-game.
// GameManager = arcade worker: starts games, pauses them and gives rewards.
// Game = boss of the app: changes screens and connects all systems.
// main() = power switch: starts SDL and keeps the app running.
//
// FEATURES ALREADY PRESENT IN THE CODE BELOW:
// 1) Ten games: Neon Reaction, Memory Master, Color Rush, Block Puzzle,
//    Neon Pinball, Rhythm Beats, Maze Runner, Target Zone, Speed Racer, Lucky Lights.
// 2) Main menu, game collection grid and game selection.
// 3) Ready/countdown/play/game-over flow, pause, resume, restart and menu controls.
// 4) Scores, personal bests, XP, player levels, credits and run rewards.
// 5) Save/load with validation, CRC, backup and safer file writing.
// 6) Settings: master/music/SFX volume, mute and classic/neon font choice.
// 7) Profile and cosmetics: four themes and four backgrounds, unlock, preview and equip.
// 8) Daily challenge: complete 3 arcade runs, then claim 100 credits.
// 9) Weekly challenge: earn 10,000 score, then claim 500 credits.
// 10) Ten achievements with saved unlock flags and one-time credit rewards.
// 11) Statistics: total runs/score, best score, credits, play time, launches,
//     and each game's run count and best score.
// 12) Visual effects: particles, glow, gradients, screen shake, transitions,
//     stars/ripples and responsive touch-friendly layout.
// 13) Procedural audio and game-specific sound/music behavior.
//
// HOW TO EDIT:
// - Change a game's rules in that game's onStart() or onUpdate() function.
// - Change how a game looks in its onDraw() function.
// - Change a game's name or instructions in name(), hint1() and hint2().
// - Change menus/screens in Game::layout(), Game::update() and Game::draw().
// - Change pause, score saving and rewards in GameManager methods.
// - Change saved player information in SaveData. If its layout changes, also
//   update the save version and migration code so old saves stay compatible.
// - Change sounds in Audio methods. Change shared buttons in UI methods.
// - If adding a game, update kGameCount, the game list, names and launch logic.
// - Keep variable names unique inside the same { } code block.
// - Compile with SDL3 after edits. Saving code does NOT mean it was tested.
//
// TINY C++ DICTIONARY:
// class = recipe; object = thing made from recipe; function = a job.
// variable = named box; if = choose; for = repeat; return = send result back.
// const = don't change it here; std::array = fixed row of boxes.
// dt = seconds since last frame; SDL_FRect = rectangle (x, y, width, height).
// Pointer = current touch/mouse state.
//
// This map describes the systems found below. It does not claim a fresh build
// or real-device test has been completed.

#include <SDL3/SDL.h>
#include <algorithm>
#include <array>
#include <cctype>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <ctime>
#include <memory>
#include <string>
#include <type_traits>
#include <utility>
#include <vector>
#include <SDL3/SDL_main.h>

// ===== Renderer.h =====

struct Color { Uint8 r, g, b, a; };
namespace Palette {
constexpr Color Cyan{0, 240, 255, 255};
constexpr Color Purple{170, 70, 255, 255};
constexpr Color Gold{255, 205, 70, 255};
constexpr Color BgDark{8, 6, 20, 255};
constexpr Color White{235, 240, 255, 255};
}

// Owns window + renderer. Draws in a "virtual" space that is always
// kVirtualHeight tall; virtual width follows the screen aspect ratio.
class Renderer {
public:
    static constexpr float kVirtualHeight = 720.0f;
    Renderer() = default;
    ~Renderer();
    Renderer(const Renderer&) = delete;
    Renderer& operator=(const Renderer&) = delete;

    bool init(const char* title, int w, int h);
    void beginFrame();   // updates metrics, clears
    void endFrame();

    float width() const { return m_vw; }
    float height() const { return kVirtualHeight; }
    SDL_FRect safeArea() const { return m_safe; }       // virtual coords
    // window-space (event) coordinates -> virtual coordinates
    void windowToVirtual(float wx, float wy, float& vx, float& vy) const;

    void fillRect(const SDL_FRect& r, Color c);
    void strokeRect(const SDL_FRect& r, Color c);
    void glowRect(const SDL_FRect& r, Color c, float intensity);
    void gradientRect(const SDL_FRect& r, Color top, Color bottom);
    void fillCircle(float cx, float cy, float rad, Color c);
    void thickLine(float x1, float y1, float x2, float y2, float thick, Color c);
    void ring(float cx, float cy, float radius, float thick, Color c);
    void additive(bool on);
    // 8x8 bitmap font scaled by `size` (pixel height of a glyph)
    void geometry(const SDL_Vertex* v, int n);                       // one batched triangle-list draw
    void quadGradient(const SDL_FRect& r, Color tl, Color tr, Color br, Color bl);
    void beam(float x, float y, float angle, float spread, float length, Color c, float apexAlpha);
    void vignette(float strength);
    void setClassicFont(bool on) { m_classic = on; }
    // Neon vector font (or the classic SDL debug font). glow > 0 adds a soft halo.
    void text(const std::string& s, float x, float y, float size, Color c, float glow = 0.0f);
    float textWidth(const std::string& s, float size) const { return (float)s.size() * size; }
    void textCentered(const std::string& s, float cx, float y, float size, Color c, float glow = 0.0f);

private:
    struct WinDel { void operator()(SDL_Window* w) const { if (w) SDL_DestroyWindow(w); } };
    struct RenDel { void operator()(SDL_Renderer* r) const { if (r) SDL_DestroyRenderer(r); } };
    std::unique_ptr<SDL_Window, WinDel> m_window;
    std::unique_ptr<SDL_Renderer, RenDel> m_renderer;
    float m_scale = 1.0f, m_vw = 1280.0f, m_density = 1.0f;
    int m_pw = 1280, m_ph = 720, m_ww = 1280, m_wh = 720;
    SDL_FRect m_safe{0, 0, 1280, 720};
    std::vector<SDL_Vertex> m_verts, m_textVerts;
    bool m_classic = false;
};

// Largest text size (<= maxSize) so that `chars` glyphs fit into maxW pixels.
inline float fitText(size_t chars, float maxW, float maxSize) {
    return std::min(maxSize, maxW / (float)std::max<size_t>(1, chars));
}


// ===== Input.h =====
class Renderer;

// Unified pointer (mouse or first finger) with double-tap debounce.
struct Pointer {
    float x = -1000, y = -1000;
    bool down = false, pressed = false, released = false;  // pressed/released: this frame only
};

class Input {
public:
    void beginFrame() { m_ptr.pressed = m_ptr.released = false; m_back = false; }
    void handle(const SDL_Event& e, const Renderer& r);
    const Pointer& pointer() const { return m_ptr; }
    bool backPressed() const { return m_back; }
private:
    void press(float wx, float wy, const Renderer& r);
    void move(float wx, float wy, const Renderer& r);
    void release(float wx, float wy, const Renderer& r);
    Pointer m_ptr;
    bool m_back = false;
    Uint64 m_lastPressNs = 0;
    SDL_FingerID m_finger = 0;
    bool m_fingerActive = false;
};


// ===== ParticleSystem.h =====

// Fixed-size pool (no per-frame allocation, hard cap) drawn as ONE batched geometry call.
class ParticleSystem {
public:
    ParticleSystem() { m_verts.reserve(kMax * 12); }
    // kind: 0 square, 1 streak (stretched along velocity), 2 soft glow mote
    void emit(float x, float y, int count, Color c, float speed, float life, float size);
    void emitEx(float x, float y, int count, Color c, float speed, float life, float size, float gravity, int kind);
    void confetti(float width, int count);
    void ambient(float dt, float w, float h);
    void update(float dt);
    void draw(Renderer& r) const;
private:
    struct P { float x, y, vx, vy, ay, life, maxLife, size; Color c; int kind; bool alive; };
    static constexpr int kMax = 400;
    std::array<P, kMax> m_p{};
    mutable std::vector<SDL_Vertex> m_verts;
    int m_next = 0;
    float m_ambientTimer = 0;
    Uint32 m_rng = 12345u;
    float rnd();
    void spawn(float x, float y, float vx, float vy, float ay, float life, float size, Color c, int kind);
};


// ===== UI.h =====

inline float easeOutCubic(float t) { float u = 1.0f - t; return 1.0f - u * u * u; }
inline float easeOutBack(float t) { const float c1 = 1.70158f, c3 = c1 + 1.0f; float u = t - 1.0f; return 1.0f + c3 * u * u * u + c1 * u * u; }

class Button {
public:
    Button(std::string label, Color accent) : m_label(std::move(label)), m_accent(accent) {}
    void setRect(const SDL_FRect& r) { m_rect = r; }
    const SDL_FRect& rect() const { return m_rect; }
    // Returns true when a tap/click completes on this button.
    bool update(const Pointer& p, float dt);
    void draw(Renderer& r, float appear /*0..1 entrance*/, float timeSec) const;
    void setLabelSize(float s) { m_labelSize = s; }
    void setLabel(const std::string& s) { m_label = s; }
private:
    bool contains(float x, float y) const;
    std::string m_label;
    Color m_accent;
    SDL_FRect m_rect{0, 0, 100, 50};
    float m_hover = 0, m_press = 0, m_labelSize = 28;
    bool m_armed = false;
};

// Horizontal drag slider, value 0..1. Large touch area (full row).
class Slider {
public:
    Slider(std::string label, Color accent, float value) : m_label(std::move(label)), m_accent(accent), m_value(value) {}
    void setRect(const SDL_FRect& r) { m_rect = r; }
    void setValue(float v) { m_value = v < 0 ? 0 : (v > 1 ? 1 : v); }
    float value() const { return m_value; }
    void update(const Pointer& p, float dt);
    bool changed() const { return m_changed; }     // value moved this frame
    bool finished() const { return m_finished; }   // finger/mouse released this frame
    void draw(Renderer& r, float appear, float timeSec) const;
private:
    std::string m_label;
    Color m_accent;
    SDL_FRect m_rect{0, 0, 100, 80};
    float m_value, m_glow = 0;
    bool m_drag = false, m_changed = false, m_finished = false;
};


// ===== Audio.h =====

enum class Sfx { Click, Back, Select, Achievement, Hit, Miss, Coin, GameOver, Whoosh, Tick, Bumper, Flip, Combo, Place, Clear, Kick, Hat, Start, LevelUp, NewBest,
           Note0, Note1, Note2, Note3, Note4, Note5, Note6, Note7, Note8, Count };
inline Sfx noteSfx(int i) { return (Sfx)((int)Sfx::Note0 + (i < 0 ? 0 : (i > 8 ? 8 : i))); }

// Procedural audio: every sound effect is synthesized once at startup into a
// float buffer (no asset files). Music is a small live sequencer.
// An SDL audio-stream callback mixes everything on the audio thread.
class Audio {
public:
    Audio() = default;
    ~Audio();
    Audio(const Audio&) = delete;
    Audio& operator=(const Audio&) = delete;

    bool init();   // false -> game continues silently
    void play(Sfx id, float gain = 1.0f);
    void playDelayed(Sfx id, float gain, float delaySec);
    void setVolumes(float master, float music, float sfx, bool muted);
    bool ready() const { return m_stream != nullptr; }
    // on=false silences the background track; intense adds a soft kick/hat groove (used in-game)
    void setMusic(bool on, bool intense);

private:
    struct Voice { const std::vector<float>* buf = nullptr; size_t pos = 0; float gain = 0; int delay = 0; bool music = false; };
    static void SDLCALL streamCallback(void* userdata, SDL_AudioStream* stream, int additional, int total);
    void mix(float* out, int frames);
    float nextMusicSample();
    void playLocked(Sfx id, float gain, float delaySec, bool music);
    void buildSounds();

    SDL_AudioStream* m_stream = nullptr;
    SDL_Mutex* m_mutex = nullptr;
    std::array<std::vector<float>, (size_t)Sfx::Count> m_sounds;
    std::array<Voice, 16> m_voices;
    size_t m_nextVoice = 0;
    float m_master = 0.8f, m_music = 0.6f, m_sfx = 0.8f;
    bool m_muted = false, m_musicOn = true, m_intense = false, m_stepAdvanced = false;
    std::array<float, 512> m_tmp{};
    int m_step = 0, m_stepPos = 0;
    float m_bassPhase = 0, m_arpPhase = 0;
};


// ===== SaveSystem.h =====

constexpr int kGameCount = 10;

struct SaveData {
    uint32_t level = 1, xp = 0, credits = 0;
    uint8_t masterVol = 80, musicVol = 60, sfxVol = 80, muted = 0;
    uint32_t achievements = 0, themes = 1, backgrounds = 1;
    uint32_t highScores[kGameCount] = {};
    uint32_t gamesPlayed[kGameCount] = {};
    uint32_t launches = 0, playTimeSec = 0;
    uint64_t totalScore = 0;
    uint8_t lastGame = 0;
    uint8_t classicFont = 0;
    uint32_t dailyStamp=0,weeklyStamp=0,dailyProgress=0,weeklyProgress=0;
    uint8_t dailyClaimed=0,weeklyClaimed=0,selectedTheme=0,selectedBackground=0;
};
static_assert(std::is_trivially_copyable<SaveData>::value, "SaveData must be POD-like");

inline uint32_t xpForNextLevel(uint32_t level) { return 100u + (level - 1u) * 50u; }

// Binary save with magic/version/size/CRC32, atomic write (tmp -> rename),
// read-back verification and a rolling backup file.
class SaveSystem {
public:
    SaveData data;
    bool load();          // true if a valid save (or backup) was read
    bool save();
    bool saveIfDirty();
    void markDirty() { m_dirty = true; }
    void reset();         // factory defaults (does not write)
    bool usedBackup() const { return m_usedBackup; }
private:
    struct Header { uint32_t magic, version, size, crc; };
    bool readFile(const std::string& path, SaveData& out) const;
    static void sanitize(SaveData& d);
    std::string m_dir;
    bool m_dirty = false, m_usedBackup = false;
};


// ===== MiniGame.h =====

namespace Neon {
constexpr Color Magenta{255, 50, 170, 255};
constexpr Color Green{60, 255, 140, 255};
constexpr Color Red{255, 60, 80, 255};
constexpr Color Blue{70, 130, 255, 255};
constexpr Color Orange{255, 150, 50, 255};
constexpr Color Yellow{255, 225, 70, 255};
inline Color alpha(Color c, float a) { return {c.r, c.g, c.b, (Uint8)std::clamp(a, 0.0f, 255.0f)}; }
inline Color scale(Color c, float k) {
    return {(Uint8)std::clamp(c.r * k, 0.0f, 255.0f), (Uint8)std::clamp(c.g * k, 0.0f, 255.0f), (Uint8)std::clamp(c.b * k, 0.0f, 255.0f), c.a};
}
}  // namespace Neon

struct GameContext {
    Renderer& r;
    Audio& audio;
    ParticleSystem& fx;
};

// Base class for every mini-game. GameManager owns HUD, pause, game-over and rewards.
class MiniGame {
public:
    virtual ~MiniGame() = default;
    virtual const char* name() const = 0;
    virtual const char* hint1() const = 0;
    virtual const char* hint2() const = 0;
    virtual std::string status() const { return ""; }
    virtual bool silencesMusic() const { return false; }   // game plays its own rhythm

    void start();
    void tick(float dt, const Pointer& p, GameContext& c, const SDL_FRect& area);
    void render(GameContext& c, const SDL_FRect& area);   // area may be shifted by screen shake

    uint32_t score() const { return m_score; }
    bool isOver() const { return m_over; }
    float shake() const { return m_shake; }

protected:
    virtual void onStart() = 0;
    virtual void onUpdate(float dt, const Pointer& p, GameContext& c) = 0;
    virtual void onDraw(GameContext& c, const SDL_FRect& area) = 0;

    void addScore(uint32_t pts) { m_score += pts; }
    void popup(float x, float y, const char* text, Color c, float size = 28.0f);
    void addShake(float amount) { m_shake = std::max(m_shake, amount); }
    void finish() { m_over = true; }
    float rnd();            // [0,1)
    int rndInt(int n);      // [0,n)

    uint32_t m_score = 0;
    bool m_over = false;
    float m_shake = 0, m_time = 0;
    SDL_FRect m_area{0, 0, 1280, 640};   // unshifted play area for hit-testing

private:
    struct Popup { float x, y, life; char text[24]; Color c; float size; };
    std::array<Popup, 16> m_popups{};
    int m_nextPopup = 0;
    uint32_t m_rng = 1u;
};


// ===== NeonReaction.h =====

class NeonReaction : public MiniGame {
public:
    const char* name() const override { return "NEON REACTION"; }
    const char* hint1() const override { return "Tap the instant the ring flashes cyan"; }
    const char* hint2() const override { return "Ignore magenta decoys. 3 lives."; }
    std::string status() const override { return "LIVES " + std::to_string(m_lives) + "   ROUND " + std::to_string(m_round); }
private:
    enum class Phase { Wait, Go, Decoy, Feedback };
    void onStart() override;
    void onUpdate(float dt, const Pointer& p, GameContext& c) override;
    void onDraw(GameContext& c, const SDL_FRect& area) override;
    void beginRound();
    void fail(const char* msg, GameContext& c);
    Phase m_phase = Phase::Wait;
    int m_round = 1, m_lives = 3, m_streak = 0, m_lastMs = 0;
    float m_timer = 0, m_delay = 1, m_window = 1;
    bool m_decoy = false, m_good = false;
    char m_msg[24] = {};
};


// ===== MemoryMaster.h =====

class MemoryMaster : public MiniGame {
public:
    const char* name() const override { return "MEMORY MASTER"; }
    const char* hint1() const override { return "Watch the tiles light up in order"; }
    const char* hint2() const override { return "Then repeat the pattern. 3 lives."; }
    std::string status() const override { return "LIVES " + std::to_string(m_lives) + "   ROUND " + std::to_string(m_round); }
private:
    enum class Phase { Show, Input, Correct, Mistake };
    void onStart() override;
    void onUpdate(float dt, const Pointer& p, GameContext& c) override;
    void onDraw(GameContext& c, const SDL_FRect& area) override;
    void setupRound();
    void beginShow();
    void light(int tile, float dur, GameContext& c);
    SDL_FRect tileRect(const SDL_FRect& a, int i) const;
    std::array<int, 80> m_seq{};
    int m_len = 0, m_round = 1, m_lives = 3, m_tiles = 4, m_cols = 2, m_rows = 2;
    int m_showIdx = 0, m_inputIdx = 0, m_lit = -1;
    float m_litT = 0, m_timer = 0, m_interval = 0.6f;
    Phase m_phase = Phase::Show;
};


// ===== ColorRush.h =====

class ColorRush : public MiniGame {
public:
    const char* name() const override { return "COLOR RUSH"; }
    const char* hint1() const override { return "Tap the button matching the INK color"; }
    const char* hint2() const override { return "Words can lie! Be fast. 3 lives."; }
    std::string status() const override { return "LIVES " + std::to_string(m_lives) + "   COMBO " + std::to_string(m_combo); }
private:
    struct Q { int ink = 0, word = 0; };
    void onStart() override;
    void onUpdate(float dt, const Pointer& p, GameContext& c) override;
    void onDraw(GameContext& c, const SDL_FRect& area) override;
    Q makeQ();
    void advance();
    void wrong(const char* msg, GameContext& c);
    SDL_FRect buttonRect(const SDL_FRect& a, int i) const;
    int numColors() const { return m_answered >= 12 ? 6 : 4; }
    std::array<Q, 4> m_queue{};
    int m_lives = 3, m_combo = 0, m_answered = 0;
    float m_timer = 0, m_limit = 2.0f, m_flash = 0;
    bool m_flashGood = true;
};


// ===== BlockPuzzle.h =====

class BlockPuzzle : public MiniGame {
public:
    const char* name() const override { return "BLOCK PUZZLE"; }
    const char* hint1() const override { return "Drag pieces onto the 8x8 board"; }
    const char* hint2() const override { return "Fill rows or columns to clear them."; }
    std::string status() const override { return "COMBO x" + std::to_string(m_combo) + "   LINES " + std::to_string(m_lines); }
private:
    static constexpr int N = 8;
    struct Shape { int w = 0, h = 0, cells = 0; bool c[5][5] = {}; };
    struct Slot { Shape s; int color = 0; bool used = true; };
    struct Lay { float cell, gx, gy, tx, tw, sh, ty, tcell; };
    void onStart() override;
    void onUpdate(float dt, const Pointer& p, GameContext& c) override;
    void onDraw(GameContext& c, const SDL_FRect& area) override;
    Lay layout(const SDL_FRect& a) const;
    static Shape parse(const char* s);
    bool canPlace(const Shape& s, int r, int c) const;
    bool fitsAnywhere(const Shape& s) const;
    void refill();
    void place(int slot, int r, int c, GameContext& ctx, const Lay& L);
    bool snapCell(const Lay& L, const Shape& s, int& r, int& c) const;
    int m_grid[N][N] = {};
    float m_flash[N][N] = {};
    Slot m_slots[3];
    int m_drag = -1, m_combo = 0, m_lines = 0;
    float m_dx = 0, m_dy = 0;
};


// ===== NeonPinball.h =====

class NeonPinball : public MiniGame {
public:
    const char* name() const override { return "NEON PINBALL"; }
    const char* hint1() const override { return "Hold left/right half of screen to flip"; }
    const char* hint2() const override { return "Tap to launch. Light 3 lanes for multiplier."; }
    std::string status() const override { return "BALLS " + std::to_string(m_balls) + "   MULT x" + std::to_string(m_mult); }
private:
    struct V2 { float x = 0, y = 0; };
    struct Xf { float s, ox, oy; };
    struct Flipper { float px, py, len, rest, active, ang, side; V2 tip, prevTip; };
    void onStart() override;
    void onUpdate(float dt, const Pointer& p, GameContext& c) override;
    void onDraw(GameContext& c, const SDL_FRect& area) override;
    Xf xf(const SDL_FRect& a) const;
    void spawnBall();
    void step(float h, bool left, bool right, GameContext& c);
    bool collideSeg(float ax, float ay, float bx, float by, float rest, float extra, V2 vsB);
    void updateFlipperTip(Flipper& f);
    void ballLost(GameContext& c);
    void award(uint32_t base, float fx, float fy, GameContext& c);
    V2 m_p, m_v;
    std::array<V2, 12> m_trail{};
    int m_trailN = 0;
    Flipper m_fl[2];
    float m_bumpFlash[5] = {};
    bool m_light[3] = {};
    int m_balls = 3, m_mult = 1;
    bool m_leftOn = false, m_rightOn = false;
};


// ===== RhythmBeats.h =====

class RhythmBeats : public MiniGame {
public:
    const char* name() const override { return "RHYTHM BEATS"; }
    const char* hint1() const override { return "Tap a lane as notes cross the line"; }
    const char* hint2() const override { return "Stay on the beat. Misses drain health."; }
    std::string status() const override { return "COMBO " + std::to_string(m_combo) + "   HEALTH " + std::to_string((int)m_health) + "%"; }
    bool silencesMusic() const override { return true; }
private:
    struct Note { float t = 0; int lane = 0; bool active = false; };
    static constexpr float kStep = 0.25f;   // 8th note at 120 BPM
    void onStart() override;
    void onUpdate(float dt, const Pointer& p, GameContext& c) override;
    void onDraw(GameContext& c, const SDL_FRect& area) override;
    float fallTime() const;
    float laneW(const SDL_FRect& a) const { return std::min(160.0f, a.w * 0.2f); }
    float laneX(const SDL_FRect& a, int i) const { return a.x + (a.w - 4 * laneW(a)) * 0.5f + (float)i * laneW(a); }
    int laneAt(const SDL_FRect& a, float x) const;
    void judge(int lane, GameContext& c);
    void miss(GameContext& c, const Note& n);
    std::array<Note, 48> m_notes{};
    float m_song = 0, m_health = 100, m_beat = 0;
    float m_flash[4] = {};
    long m_noteStep = 8, m_drumStep = 0;
    int m_combo = 0, m_maxCombo = 0, m_level = 1, m_lastLane = -1;
};


// ===== MazeRunner.h =====

class MazeRunner : public MiniGame {
public:
    const char* name() const override { return "MAZE RUNNER"; }
    const char* hint1() const override { return "Hold your finger where you want to go"; }
    const char* hint2() const override { return "Reach the green exit before time runs out."; }
    std::string status() const override { return "LEVEL " + std::to_string(m_level) + "   TIME " + std::to_string((int)std::ceil(m_time_left)); }
private:
    enum { N = 1, E = 2, S = 4, W = 8 };
    void onStart() override;
    void onUpdate(float dt, const Pointer& p, GameContext& c) override;
    void onDraw(GameContext& c, const SDL_FRect& area) override;
    void build();
    bool open(int r, int c, int dir) const { return !(m_walls[(size_t)(r * m_cols + c)] & dir); }
    void geometry(const SDL_FRect& a, float& cell, float& mx, float& my) const;
    std::vector<uint8_t> m_walls;
    std::vector<char> m_gem;
    int m_level = 1, m_cols = 9, m_rows = 5;
    int m_pr = 0, m_pc = 0, m_tr = 0, m_tc = 0;
    bool m_moving = false, m_clearing = false;
    float m_mt = 0, m_time_left = 30, m_time_max = 30, m_clearT = 0;
    std::array<std::pair<float, float>, 10> m_trail{};
};


// ===== TargetZone.h =====

class TargetZone : public MiniGame {
public:
    const char* name() const override { return "TARGET ZONE"; }
    const char* hint1() const override { return "Tap moving targets - aim for the bullseye"; }
    const char* hint2() const override { return "Gold = bonus. Red bombs cost time!"; }
    std::string status() const override { return "TIME " + std::to_string((int)std::ceil(m_timeLeft)) + "   COMBO " + std::to_string(m_combo); }
private:
    struct T { float x = 0, y = 0, vx = 0, vy = 0, r = 30, life = 0, maxLife = 1; int kind = 0; bool active = false; };
    void onStart() override;
    void onUpdate(float dt, const Pointer& p, GameContext& c) override;
    void onDraw(GameContext& c, const SDL_FRect& area) override;
    void spawn();
    std::array<T, 8> m_t{};
    float m_timeLeft = 30, m_spawn = 0;
    int m_hits = 0, m_combo = 0, m_level = 1;
};


// ===== SpeedRacer.h =====

class SpeedRacer : public MiniGame {
public:
    const char* name() const override { return "SPEED RACER"; }
    const char* hint1() const override { return "Drag left/right to steer your car"; }
    const char* hint2() const override { return "Dodge traffic, grab coins and green boosts."; }
    std::string status() const override { return "LIVES " + std::to_string(m_lives) + "   TRACK " + std::to_string(m_level) + "   " + std::to_string((int)m_speedKmh) + " KM/H"; }
private:
    enum Type { Obstacle, Boost, Coin };
    struct Ent { float lane = 0, y = 0; int type = 0, color = 0; bool active = false; };
    struct Road { float x, w, laneW, carY, carW, carH; };
    static constexpr int kLanes = 5;
    void onStart() override;
    void onUpdate(float dt, const Pointer& p, GameContext& c) override;
    void onDraw(GameContext& c, const SDL_FRect& area) override;
    Road road(const SDL_FRect& a) const;
    void spawnRow(const SDL_FRect& a);
    void add(int type, int lane, float y, int color);
    std::array<Ent, 48> m_e{};
    float m_carU = 0.5f, m_targetU = 0.5f, m_dist = 0, m_rowAcc = 0, m_boost = 0, m_invuln = 0, m_speedKmh = 0, m_exhaust = 0;
    uint32_t m_paid = 0;
    int m_lives = 3, m_level = 1, m_prevFree = 2, m_coins = 0;
};


// ===== LuckyLights.h =====

class LuckyLights : public MiniGame {
public:
    const char* name() const override { return "LUCKY LIGHTS"; }
    const char* hint1() const override { return "Tap when the racing light hits a numbered bulb"; }
    const char* hint2() const override { return "Hit them in order 1,2,3. Avoid red bulbs."; }
    std::string status() const override { return "LIVES " + std::to_string(m_lives) + "   ROUND " + std::to_string(m_round); }
private:
    void onStart() override;
    void onUpdate(float dt, const Pointer& p, GameContext& c) override;
    void onDraw(GameContext& c, const SDL_FRect& area) override;
    void newRound();
    void loseLife(const char* msg, GameContext& c);
    int bulbCount() const { return m_round >= 6 ? 16 : 12; }
    int runnerBulb() const;
    std::array<int, 4> m_targets{};
    std::array<int, 3> m_decoys{};
    int m_seqLen = 1, m_decoyCount = 0, m_next = 1, m_lives = 3, m_round = 1, m_streak = 0, m_n = 12;
    float m_pos = 0, m_dir = 1, m_timeLeft = 8, m_timeMax = 8, m_flipT = 2, m_flash = 0;
    bool m_flashGood = true;
};


// ===== GameManager.h =====

// Runs one mini-game at a time and owns everything around it:
// HUD, ready screen, pause, game-over, rewards, personal bests, saving.
class GameManager {
public:
    GameManager(Renderer& r, Audio& a, ParticleSystem& fx, SaveSystem& save)
        : m_r(r), m_audio(a), m_fx(fx), m_save(save) {}
    static const char* gameName(int i);
    static bool isImplemented(int i);

    bool launch(int index);
    void layout(const SDL_FRect& safe);
    // Returns true when the player wants to leave the game.
    bool update(float dt, const Pointer& p, bool backPressed);
    void draw(float time);
    void pause();
    int index() const { return m_index; }

private:
    enum class State { Ready, Countdown, Playing, Paused, Over };
    struct Results { bool newBest = false, leveled = false; uint32_t best = 0, xp = 0, credits = 0, level = 1; };
    void restart();
    void finishRun();
    void dim(float a);
    SDL_FRect playArea() const;

    Renderer& m_r;
    Audio& m_audio;
    ParticleSystem& m_fx;
    SaveSystem& m_save;
    std::unique_ptr<MiniGame> m_game;
    int m_index = -1;
    State m_state = State::Ready;
    Results m_res;
    float m_stateTime = 0, m_time = 0, m_shown = 0, m_pop = 0;
    uint32_t m_prevScore = 0;
    int m_lastNum = 4;
    SDL_FRect m_safe{0, 0, 1280, 720};
    Button m_pauseBtn{"II", Palette::Cyan};
    Button m_resumeBtn{"RESUME", Palette::Cyan};
    Button m_restartBtn{"RESTART", Palette::Gold};
    Button m_quitBtn{"QUIT TO MENU", Palette::Purple};
    Button m_againBtn{"PLAY AGAIN", Palette::Gold};
    Button m_menuBtn{"MENU", Palette::Purple};
};


// ===== Game.h =====

class Game {
public:
    Game() = default;
    ~Game();
    bool init();
    void handleEvent(const SDL_Event& e);
    // Returns false when the app should quit.
    bool frame();
private:
    enum class Screen { Menu, Settings, Profile, Collection, Playing, Stub, Achievements, Statistics, Challenges };
    void layout();
    void update(float dt);
    void updateSettings(const Pointer& p, float dt);
    void draw();
    void drawBackground();
    void drawTransition();
    void drawOverlayFx(const Pointer& p);
    void drawProfile(const SDL_FRect& s);
    void drawCollection(const SDL_FRect& s);
    void drawIcon(int game, float cx, float cy, float r);
    void startGame(int index);
    void goTo(Screen s);
    void applyAudio();
    void syncSettingsUi();

    Renderer m_renderer;
    Input m_input;
    ParticleSystem m_particles;
    Audio m_audio;
    SaveSystem m_save;
    GameManager m_manager{m_renderer, m_audio, m_particles, m_save};
    std::vector<Button> m_menu;
    std::vector<Button> m_cards;
    std::vector<Slider> m_sliders;   // master, music, sfx
    Button m_back{"BACK", Palette::Gold};
    Button m_muteBtn{"SOUND: ON", Palette::Cyan};
    Button m_resetBtn{"RESET PROGRESS", Palette::Purple};
    Button m_fontBtn{"FONT: NEON", Palette::Gold};
    Button m_dailyClaim{"CLAIM DAILY",Palette::Gold},m_weeklyClaim{"CLAIM WEEKLY",Palette::Purple};
    Button m_themePrev{"< THEME",Palette::Cyan},m_themeNext{"THEME >",Palette::Cyan};
    Button m_bgPrev{"< BACKGROUND",Palette::Purple},m_bgNext{"BACKGROUND >",Palette::Purple};
    Button m_themeEquip{"EQUIP THEME",Palette::Gold},m_bgEquip{"EQUIP BG",Palette::Gold};
    struct Star { float x, y, size, phase; };
    struct Ripple { float x = 0, y = 0, age = 9; };
    std::array<Star, 70> m_stars{};
    std::array<Ripple, 6> m_ripples{};
    int m_nextRipple = 0;
    Screen m_screen = Screen::Menu;
    int m_selected = 0, m_previewTheme = 0, m_previewBackground = 0;
    float m_time = 0, m_screenTime = 0;
    float m_fade = 1.0f;       // 1 = black, eases to 0
    int m_pendingScreen = -1;  // transition target
    Uint64 m_lastNs = 0;
    float m_layoutW = 0, m_layoutH = 0;
    float m_resetArm = 0, m_playAccum = 0, m_saveTimer = 0;
    bool m_quit = false;
};


// ===== Renderer.cpp =====

Renderer::~Renderer() = default;

bool Renderer::init(const char* title, int w, int h) {
    SDL_Window* win = nullptr;
    SDL_Renderer* ren = nullptr;
    if (!SDL_CreateWindowAndRenderer(title, w, h, SDL_WINDOW_RESIZABLE | SDL_WINDOW_HIGH_PIXEL_DENSITY, &win, &ren)) {
        SDL_Log("CreateWindowAndRenderer failed: %s", SDL_GetError());
        return false;
    }
    m_window.reset(win);
    m_renderer.reset(ren);
    SDL_SetRenderVSync(ren, 1);
    SDL_SetRenderDrawBlendMode(ren, SDL_BLENDMODE_BLEND);
    m_verts.reserve(256);
    m_textVerts.reserve(4096);
    return true;
}

void Renderer::beginFrame() {
    SDL_Renderer* r = m_renderer.get();
    SDL_GetCurrentRenderOutputSize(r, &m_pw, &m_ph);
    SDL_GetWindowSize(m_window.get(), &m_ww, &m_wh);
    if (m_ph < 1) m_ph = 1;
    if (m_wh < 1) m_wh = 1;
    m_scale = (float)m_ph / kVirtualHeight;
    m_vw = (float)m_pw / m_scale;
    m_density = (float)m_pw / (float)std::max(1, m_ww);
    SDL_SetRenderScale(r, m_scale, m_scale);

    SDL_Rect sa{0, 0, m_ww, m_wh};
    SDL_GetWindowSafeArea(m_window.get(), &sa);
    float k = m_density / m_scale;  // window units -> virtual units
    m_safe = {sa.x * k, sa.y * k, sa.w * k, sa.h * k};
    if (m_safe.w <= 0 || m_safe.h <= 0) m_safe = {0, 0, m_vw, kVirtualHeight};

    SDL_SetRenderDrawColor(r, Palette::BgDark.r, Palette::BgDark.g, Palette::BgDark.b, 255);
    SDL_RenderClear(r);
}

void Renderer::endFrame() { SDL_RenderPresent(m_renderer.get()); }

void Renderer::windowToVirtual(float wx, float wy, float& vx, float& vy) const {
    float k = m_density / m_scale;
    vx = wx * k;
    vy = wy * k;
}

void Renderer::fillRect(const SDL_FRect& rc, Color c) {
    SDL_SetRenderDrawColor(m_renderer.get(), c.r, c.g, c.b, c.a);
    SDL_RenderFillRect(m_renderer.get(), &rc);
}
void Renderer::strokeRect(const SDL_FRect& rc, Color c) {
    SDL_SetRenderDrawColor(m_renderer.get(), c.r, c.g, c.b, c.a);
    SDL_RenderRect(m_renderer.get(), &rc);
}
void Renderer::additive(bool on) {
    SDL_SetRenderDrawBlendMode(m_renderer.get(), on ? SDL_BLENDMODE_ADD : SDL_BLENDMODE_BLEND);
}
void Renderer::glowRect(const SDL_FRect& rc, Color c, float intensity) {
    additive(true);
    for (int i = 0; i < 7; ++i) {
        float e = (float)i * 3.0f;
        SDL_FRect g{rc.x - e, rc.y - e, rc.w + 2 * e, rc.h + 2 * e};
        float a = intensity * 120.0f / (float)(i * i + 1);
        strokeRect(g, {c.r, c.g, c.b, (Uint8)std::clamp(a, 0.0f, 255.0f)});
    }
    additive(false);
}
void Renderer::gradientRect(const SDL_FRect& rc, Color top, Color bot) {
    SDL_FColor t{top.r / 255.f, top.g / 255.f, top.b / 255.f, top.a / 255.f};
    SDL_FColor b{bot.r / 255.f, bot.g / 255.f, bot.b / 255.f, bot.a / 255.f};
    SDL_Vertex v[4] = {
        {{rc.x, rc.y}, t, {0, 0}}, {{rc.x + rc.w, rc.y}, t, {0, 0}},
        {{rc.x + rc.w, rc.y + rc.h}, b, {0, 0}}, {{rc.x, rc.y + rc.h}, b, {0, 0}}};
    const int idx[6] = {0, 1, 2, 0, 2, 3};
    SDL_RenderGeometry(m_renderer.get(), nullptr, v, 4, idx, 6);
}
void Renderer::fillCircle(float cx, float cy, float rad, Color c) {
    constexpr int kSeg = 20;
    SDL_FColor col{c.r / 255.f, c.g / 255.f, c.b / 255.f, c.a / 255.f};
    m_verts.clear();
    for (int i = 0; i < kSeg; ++i) {
        float a0 = 6.2831853f * i / kSeg, a1 = 6.2831853f * (i + 1) / kSeg;
        m_verts.push_back({{cx, cy}, col, {0, 0}});
        m_verts.push_back({{cx + std::cos(a0) * rad, cy + std::sin(a0) * rad}, col, {0, 0}});
        m_verts.push_back({{cx + std::cos(a1) * rad, cy + std::sin(a1) * rad}, col, {0, 0}});
    }
    SDL_RenderGeometry(m_renderer.get(), nullptr, m_verts.data(), (int)m_verts.size(), nullptr, 0);
}
namespace {
struct Glyph { std::vector<std::vector<std::pair<int, int>>> strokes; };
struct GlyphDef { char ch; const char* d; };
// Strokes on a 4 x 6 grid (x right, y down). Tokens are "xy" pairs, strokes separated by '|'.
const GlyphDef kDefs[] = {
    {'A', "06 02 10 30 42 46|03 43"}, {'B', "06 00 30 41 42 33 03|33 44 45 36 06"},
    {'C', "41 30 10 01 05 16 36 45"}, {'D', "06 00 30 41 45 36 06"},
    {'E', "40 00 06 46|03 33"}, {'F', "40 00 06|03 33"},
    {'G', "41 30 10 01 05 16 36 45 43 23"}, {'H', "00 06|40 46|03 43"},
    {'I', "10 30|20 26|16 36"}, {'J', "40 45 36 16 05"},
    {'K', "00 06|40 03 46"}, {'L', "00 06 46"},
    {'M', "06 00 22 40 46"}, {'N', "06 00 46 40"},
    {'O', "10 30 41 45 36 16 05 01 10"}, {'P', "06 00 30 41 42 33 03"},
    {'Q', "10 30 41 45 36 16 05 01 10|24 46"}, {'R', "06 00 30 41 42 33 03|23 46"},
    {'S', "41 30 10 01 02 13 33 44 45 36 16 05"}, {'T', "00 40|20 26"},
    {'U', "00 05 16 36 45 40"}, {'V', "00 26 40"},
    {'W', "00 16 23 36 40"}, {'X', "00 46|40 06"},
    {'Y', "00 23 40|23 26"}, {'Z', "00 40 06 46"},
    {'0', "10 30 41 45 36 16 05 01 10|15 31"}, {'1', "11 20 26|16 36"},
    {'2', "01 10 30 41 42 06 46"}, {'3', "01 10 30 41 42 33 23|33 44 45 36 16 05"},
    {'4', "30 04 44|30 36"}, {'5', "40 00 03 33 44 45 36 16 05"},
    {'6', "30 10 01 05 16 36 45 44 33 03"}, {'7', "00 40 26"},
    {'8', "10 30 41 42 33 13 02 01 10|13 04 05 16 36 45 44 33"}, {'9', "10 30 41 42 33 13 02 01 10|41 45 36 16"},
    {'.', "25 26"}, {',', "25 16"}, {':', "22 23|25 26"}, {'!', "20 24|25 26"},
    {'?', "01 10 30 41 42 23 24|25 26"}, {'-', "03 43"}, {'+', "03 43|21 25"},
    {'/', "06 40"}, {'%', "00 01 11 10 00|45 46 36 35 45|06 40"}, {'(', "30 12 14 36"},
    {')', "10 32 34 16"}, {'*', "10 36|30 16|03 43"}, {'\'', "20 22"}, {'>', "00 43 06"},
    {'<', "40 03 46"}, {'=', "02 42|04 44"}, {'#', "10 16|30 36|01 41|05 45"}, {'_', "06 46"},
    {'"', "10 12|30 32"}};

std::array<Glyph, 128>& glyphTable() {
    static std::array<Glyph, 128> table = [] {
        std::array<Glyph, 128> t;
        for (const GlyphDef& g : kDefs) {
            Glyph& out = t[(size_t)(unsigned char)g.ch];
            std::vector<std::pair<int, int>> cur;
            const char* p = g.d;
            while (true) {
                if (*p == ' ') { ++p; continue; }
                if (*p == '|' || *p == 0) {
                    if (!cur.empty()) out.strokes.push_back(cur);
                    cur.clear();
                    if (*p == 0) break;
                    ++p;
                    continue;
                }
                cur.push_back({p[0] - '0', p[1] - '0'});
                p += 2;
            }
        }
        return t;
    }();
    return table;
}

void addSegment(std::vector<SDL_Vertex>& v, float x0, float y0, float x1, float y1, float th, SDL_FColor col) {
    float dx = x1 - x0, dy = y1 - y0, len = std::sqrt(dx * dx + dy * dy);
    if (len < 0.0001f) { dx = 1; dy = 0; len = 1; }
    float ux = dx / len, uy = dy / len, e = th * 0.5f;
    x0 -= ux * e; y0 -= uy * e; x1 += ux * e; y1 += uy * e;
    float nx = -uy * e, ny = ux * e;
    const SDL_FPoint p[6] = {{x0 + nx, y0 + ny}, {x0 - nx, y0 - ny}, {x1 - nx, y1 - ny},
                             {x0 + nx, y0 + ny}, {x1 - nx, y1 - ny}, {x1 + nx, y1 + ny}};
    for (const auto& pt : p) v.push_back({pt, col, {0, 0}});
}
}  // namespace

void Renderer::geometry(const SDL_Vertex* v, int n) {
    if (n > 0) SDL_RenderGeometry(m_renderer.get(), nullptr, v, n, nullptr, 0);
}

void Renderer::quadGradient(const SDL_FRect& rc, Color tl, Color tr, Color br, Color bl) {
    auto f = [](Color c) { return SDL_FColor{c.r / 255.f, c.g / 255.f, c.b / 255.f, c.a / 255.f}; };
    SDL_Vertex v[6] = {{{rc.x, rc.y}, f(tl), {0, 0}}, {{rc.x + rc.w, rc.y}, f(tr), {0, 0}}, {{rc.x + rc.w, rc.y + rc.h}, f(br), {0, 0}},
                       {{rc.x, rc.y}, f(tl), {0, 0}}, {{rc.x + rc.w, rc.y + rc.h}, f(br), {0, 0}}, {{rc.x, rc.y + rc.h}, f(bl), {0, 0}}};
    SDL_RenderGeometry(m_renderer.get(), nullptr, v, 6, nullptr, 0);
}

void Renderer::beam(float x, float y, float angle, float spread, float length, Color c, float apexAlpha) {
    SDL_FColor a{c.r / 255.f, c.g / 255.f, c.b / 255.f, std::clamp(apexAlpha, 0.0f, 255.0f) / 255.f};
    SDL_FColor b{a.r, a.g, a.b, 0.0f};
    SDL_Vertex v[3] = {{{x, y}, a, {0, 0}},
                       {{x + std::cos(angle - spread) * length, y + std::sin(angle - spread) * length}, b, {0, 0}},
                       {{x + std::cos(angle + spread) * length, y + std::sin(angle + spread) * length}, b, {0, 0}}};
    SDL_RenderGeometry(m_renderer.get(), nullptr, v, 3, nullptr, 0);
}

void Renderer::vignette(float strength) {
    Uint8 a = (Uint8)std::clamp(255.0f * strength, 0.0f, 255.0f);
    Color d{0, 0, 6, a}, z{0, 0, 6, 0};
    float w = m_vw, h = kVirtualHeight, bh = h * 0.16f, bw = w * 0.09f;
    quadGradient({0, 0, w, bh}, d, d, z, z);
    quadGradient({0, h - bh, w, bh}, z, z, d, d);
    quadGradient({0, 0, bw, h}, d, z, z, d);
    quadGradient({w - bw, 0, bw, h}, z, d, d, z);
}

void Renderer::text(const std::string& s, float x, float y, float size, Color c, float glow) {
    if (s.empty()) return;
    SDL_Renderer* r = m_renderer.get();
    if (m_classic) {
        float k = size / (float)SDL_DEBUG_TEXT_FONT_CHARACTER_SIZE;
        SDL_SetRenderDrawColor(r, c.r, c.g, c.b, c.a);
        SDL_SetRenderScale(r, m_scale * k, m_scale * k);
        SDL_RenderDebugText(r, x / k, y / k, s.c_str());
        SDL_SetRenderScale(r, m_scale, m_scale);
        return;
    }
    const auto& tbl = glyphTable();
    float gw = size * 0.62f, gh = size * 0.82f, padX = size * 0.19f, padY = size * 0.09f;
    float th = std::max(1.4f, size * 0.12f);
    auto build = [&](float thick, SDL_FColor col) {
        m_textVerts.clear();
        float ox = x;
        for (char ch : s) {
            unsigned char u = (unsigned char)std::toupper((unsigned char)ch);
            if (u != ' ') {
                const Glyph* g = (u < 128 && !tbl[u].strokes.empty()) ? &tbl[u] : &tbl[(size_t)'?'];
                for (const auto& st : g->strokes)
                    for (size_t k = 0; k + 1 < st.size(); ++k)
                        addSegment(m_textVerts, ox + padX + (float)st[k].first * gw / 4.0f, y + padY + (float)st[k].second * gh / 6.0f,
                                   ox + padX + (float)st[k + 1].first * gw / 4.0f, y + padY + (float)st[k + 1].second * gh / 6.0f, thick, col);
            }
            ox += size;
        }
        SDL_RenderGeometry(r, nullptr, m_textVerts.data(), (int)m_textVerts.size(), nullptr, 0);
    };
    if (glow > 0.0f) {
        additive(true);
        build(th * 3.2f, {c.r / 255.f, c.g / 255.f, c.b / 255.f, std::min(1.0f, 0.14f * glow * c.a / 255.f)});
        additive(false);
    }
    build(th, {c.r / 255.f, c.g / 255.f, c.b / 255.f, c.a / 255.f});
}

void Renderer::textCentered(const std::string& s, float cx, float y, float size, Color c, float glow) {
    text(s, cx - textWidth(s, size) * 0.5f, y, size, c, glow);
}

void Renderer::thickLine(float x1, float y1, float x2, float y2, float thick, Color c) {
    float dx = x2 - x1, dy = y2 - y1, len = std::sqrt(dx * dx + dy * dy);
    if (len < 0.001f) return;
    float nx = -dy / len * thick * 0.5f, ny = dx / len * thick * 0.5f;
    SDL_FColor col{c.r / 255.f, c.g / 255.f, c.b / 255.f, c.a / 255.f};
    m_verts.clear();
    const SDL_FPoint p[6] = {{x1 + nx, y1 + ny}, {x1 - nx, y1 - ny}, {x2 - nx, y2 - ny},
                             {x1 + nx, y1 + ny}, {x2 - nx, y2 - ny}, {x2 + nx, y2 + ny}};
    for (const auto& pt : p) m_verts.push_back({pt, col, {0, 0}});
    SDL_RenderGeometry(m_renderer.get(), nullptr, m_verts.data(), 6, nullptr, 0);
}
void Renderer::ring(float cx, float cy, float radius, float thick, Color c) {
    constexpr int kSeg = 32;
    SDL_FColor col{c.r / 255.f, c.g / 255.f, c.b / 255.f, c.a / 255.f};
    float ro = radius + thick * 0.5f, ri = std::max(0.0f, radius - thick * 0.5f);
    m_verts.clear();
    for (int i = 0; i < kSeg; ++i) {
        float a0 = 6.2831853f * i / kSeg, a1 = 6.2831853f * (i + 1) / kSeg;
        SDL_FPoint o0{cx + std::cos(a0) * ro, cy + std::sin(a0) * ro}, o1{cx + std::cos(a1) * ro, cy + std::sin(a1) * ro};
        SDL_FPoint i0{cx + std::cos(a0) * ri, cy + std::sin(a0) * ri}, i1{cx + std::cos(a1) * ri, cy + std::sin(a1) * ri};
        m_verts.push_back({o0, col, {0, 0}}); m_verts.push_back({i0, col, {0, 0}}); m_verts.push_back({i1, col, {0, 0}});
        m_verts.push_back({o0, col, {0, 0}}); m_verts.push_back({i1, col, {0, 0}}); m_verts.push_back({o1, col, {0, 0}});
    }
    SDL_RenderGeometry(m_renderer.get(), nullptr, m_verts.data(), (int)m_verts.size(), nullptr, 0);
}


// ===== Input.cpp =====

namespace { constexpr Uint64 kDebounceNs = 120ULL * 1000000ULL; }

void Input::press(float wx, float wy, const Renderer& r) {
    Uint64 now = SDL_GetTicksNS();
    r.windowToVirtual(wx, wy, m_ptr.x, m_ptr.y);
    m_ptr.down = true;
    if (now - m_lastPressNs >= kDebounceNs) { m_ptr.pressed = true; m_lastPressNs = now; }
}
void Input::move(float wx, float wy, const Renderer& r) { r.windowToVirtual(wx, wy, m_ptr.x, m_ptr.y); }
void Input::release(float wx, float wy, const Renderer& r) {
    r.windowToVirtual(wx, wy, m_ptr.x, m_ptr.y);
    m_ptr.down = false;
    m_ptr.released = true;
}

void Input::handle(const SDL_Event& e, const Renderer& r) {
    switch (e.type) {
    case SDL_EVENT_MOUSE_BUTTON_DOWN:
        if (e.button.which != SDL_TOUCH_MOUSEID && e.button.button == SDL_BUTTON_LEFT) press(e.button.x, e.button.y, r);
        break;
    case SDL_EVENT_MOUSE_MOTION:
        if (e.motion.which != SDL_TOUCH_MOUSEID) move(e.motion.x, e.motion.y, r);
        break;
    case SDL_EVENT_MOUSE_BUTTON_UP:
        if (e.button.which != SDL_TOUCH_MOUSEID && e.button.button == SDL_BUTTON_LEFT) release(e.button.x, e.button.y, r);
        break;
    // Finger events are normalized 0..1 over the window.
    case SDL_EVENT_FINGER_DOWN:
        if (!m_fingerActive) {
            m_fingerActive = true; m_finger = e.tfinger.fingerID;
            int w = 0, h = 0;
            SDL_Window* win = SDL_GetWindowFromEvent(&e);
            if (win) SDL_GetWindowSize(win, &w, &h);
            press(e.tfinger.x * (float)w, e.tfinger.y * (float)h, r);
        }
        break;
    case SDL_EVENT_FINGER_MOTION:
        if (m_fingerActive && e.tfinger.fingerID == m_finger) {
            int w = 0, h = 0;
            SDL_Window* win = SDL_GetWindowFromEvent(&e);
            if (win) SDL_GetWindowSize(win, &w, &h);
            move(e.tfinger.x * (float)w, e.tfinger.y * (float)h, r);
        }
        break;
    case SDL_EVENT_FINGER_UP:
    case SDL_EVENT_FINGER_CANCELED:
        if (m_fingerActive && e.tfinger.fingerID == m_finger) {
            m_fingerActive = false;
            int w = 0, h = 0;
            SDL_Window* win = SDL_GetWindowFromEvent(&e);
            if (win) SDL_GetWindowSize(win, &w, &h);
            release(e.tfinger.x * (float)w, e.tfinger.y * (float)h, r);
        }
        break;
    case SDL_EVENT_KEY_DOWN:
        if (e.key.key == SDLK_AC_BACK || e.key.key == SDLK_ESCAPE) m_back = true;
        break;
    default: break;
    }
}


// ===== ParticleSystem.cpp =====

float ParticleSystem::rnd() {
    m_rng = m_rng * 1664525u + 1013904223u;
    return (float)((m_rng >> 8) & 0xFFFF) / 65535.0f;
}
void ParticleSystem::spawn(float x, float y, float vx, float vy, float ay, float life, float size, Color c, int kind) {
    P& p = m_p[(size_t)m_next];
    m_next = (m_next + 1) % kMax;   // overwrites the oldest particle: bounded
    p = {x, y, vx, vy, ay, life, life, size, c, kind, true};
}
void ParticleSystem::emitEx(float x, float y, int count, Color c, float speed, float life, float size, float gravity, int kind) {
    for (int i = 0; i < count; ++i) {
        float a = rnd() * 6.2831853f, s = speed * (0.3f + 0.7f * rnd());
        spawn(x, y, std::cos(a) * s, std::sin(a) * s, gravity, life * (0.6f + 0.4f * rnd()), size, c, kind);
    }
}
void ParticleSystem::emit(float x, float y, int count, Color c, float speed, float life, float size) {
    for (int i = 0; i < count; ++i) {
        float t = rnd();
        int kind = t < 0.55f ? 1 : (t < 0.8f ? 0 : 2);
        emitEx(x, y, 1, c, speed, life, kind == 2 ? size * 1.6f : size, 120.0f, kind);
    }
}
void ParticleSystem::confetti(float width, int count) {
    const Color cs[5] = {Palette::Cyan, Palette::Purple, Palette::Gold, {255, 50, 170, 255}, {60, 255, 140, 255}};
    for (int i = 0; i < count; ++i)
        spawn(rnd() * width, -10.0f - rnd() * 60.0f, (rnd() - 0.5f) * 160.0f, 120.0f + rnd() * 160.0f, 260.0f, 2.2f + rnd(), 5.0f + rnd() * 4.0f, cs[(int)(rnd() * 4.99f)], 0);
}
void ParticleSystem::ambient(float dt, float w, float h) {
    m_ambientTimer += dt;
    while (m_ambientTimer > 0.06f) {
        m_ambientTimer -= 0.06f;
        float t = rnd();
        Color c = t < 0.5f ? Palette::Cyan : (t < 0.85f ? Palette::Purple : Palette::Gold);
        spawn(rnd() * w, h + 5.0f, (rnd() - 0.5f) * 20.0f, -(20.0f + rnd() * 50.0f), 0.0f, 6.0f + rnd() * 4.0f, 2.0f + rnd() * 3.0f, c, 2);
    }
}
void ParticleSystem::update(float dt) {
    float drag = std::max(0.0f, 1.0f - 1.6f * dt);
    for (auto& p : m_p) {
        if (!p.alive) continue;
        p.life -= dt;
        if (p.life <= 0) { p.alive = false; continue; }
        if (p.kind != 2 || p.ay != 0.0f) { p.vx *= drag; }
        p.vy += p.ay * dt;
        p.x += p.vx * dt;
        p.y += p.vy * dt;
    }
}

namespace {
void pushQuad(std::vector<SDL_Vertex>& v, float cx, float cy, float ux, float uy, float hl, float hw, SDL_FColor col) {
    float nx = -uy * hw, ny = ux * hw, lx = ux * hl, ly = uy * hl;
    const SDL_FPoint p[6] = {{cx - lx + nx, cy - ly + ny}, {cx - lx - nx, cy - ly - ny}, {cx + lx - nx, cy + ly - ny},
                             {cx - lx + nx, cy - ly + ny}, {cx + lx - nx, cy + ly - ny}, {cx + lx + nx, cy + ly + ny}};
    for (const auto& pt : p) v.push_back({pt, col, {0, 0}});
}
}

void ParticleSystem::draw(Renderer& r) const {
    m_verts.clear();
    for (const auto& p : m_p) {
        if (!p.alive) continue;
        float k = p.life / p.maxLife;
        float a = (k < 0.3f ? k / 0.3f : 1.0f) * 0.68f;
        SDL_FColor col{p.c.r / 255.f, p.c.g / 255.f, p.c.b / 255.f, a};
        if (p.kind == 1) {
            float sp = std::sqrt(p.vx * p.vx + p.vy * p.vy);
            float len = std::clamp(sp * 0.05f, p.size, 22.0f);
            float ux = sp > 1.0f ? p.vx / sp : 1.0f, uy = sp > 1.0f ? p.vy / sp : 0.0f;
            pushQuad(m_verts, p.x, p.y, ux, uy, len * 0.5f, p.size * 0.35f, col);
        } else if (p.kind == 2) {
            pushQuad(m_verts, p.x, p.y, 1, 0, p.size * 0.5f, p.size * 0.5f, col);
            pushQuad(m_verts, p.x, p.y, 1, 0, p.size * 1.4f, p.size * 1.4f, {col.r, col.g, col.b, a * 0.22f});
        } else {
            pushQuad(m_verts, p.x, p.y, 1, 0, p.size * 0.5f, p.size * 0.5f, col);
        }
    }
    r.additive(true);
    r.geometry(m_verts.data(), (int)m_verts.size());
    r.additive(false);
}


// ===== UI.cpp =====

bool Button::contains(float x, float y) const {
    return x >= m_rect.x && x <= m_rect.x + m_rect.w && y >= m_rect.y && y <= m_rect.y + m_rect.h;
}

bool Button::update(const Pointer& p, float dt) {
    bool over = contains(p.x, p.y);
    if (p.pressed && over) m_armed = true;
    bool clicked = false;
    if (p.released) {
        clicked = m_armed && over;
        m_armed = false;
    }
    float target = (over && (p.down || m_armed)) ? 1.0f : 0.0f;
    float hoverTarget = over ? 1.0f : 0.0f;
    float k = std::min(1.0f, dt * 14.0f);
    m_press += (target - m_press) * k;
    m_hover += (hoverTarget - m_hover) * k;
    return clicked;
}

void Button::draw(Renderer& r, float appear, float t) const {
    if (appear <= 0.0f) return;
    float s = easeOutBack(std::min(1.0f, appear)) * (1.0f - 0.05f * m_press);
    float w = m_rect.w * s, h = m_rect.h * s;
    SDL_FRect rc{m_rect.x + (m_rect.w - w) * 0.5f, m_rect.y + (m_rect.h - h) * 0.5f, w, h};
    Uint8 a = (Uint8)(255.0f * std::min(1.0f, appear));
    Color top{30, 20, 70, a}, bot{12, 8, 36, a};
    r.gradientRect(rc, top, bot);
    {   // light sweep across the button
        float ph = std::fmod(t * 0.35f + m_rect.x * 0.002f + m_rect.y * 0.003f, 2.4f);
        if (ph < 1.0f) {
            float sw = rc.w * 0.16f, sx = rc.x - sw + ph * (rc.w + sw);
            float x0 = std::max(sx, rc.x), x1 = std::min(sx + sw, rc.x + rc.w);
            if (x1 > x0) {
                r.additive(true);
                r.fillRect({x0, rc.y + 1, x1 - x0, rc.h - 2}, {255, 255, 255, (Uint8)(34 * std::min(1.0f, appear))});
                r.additive(false);
            }
        }
    }
    float pulse = 0.65f + 0.35f * std::sin(t * 3.0f + m_rect.x * 0.01f);
    r.glowRect(rc, m_accent, (0.5f + 0.8f * m_hover + 0.6f * m_press) * pulse);
    r.strokeRect(rc, {m_accent.r, m_accent.g, m_accent.b, a});
    float fit = (m_rect.w - 24.0f) / std::max<float>(1.0f, (float)m_label.size());
    float ts = std::min(m_labelSize, fit) * s;
    r.textCentered(m_label, rc.x + rc.w * 0.5f, rc.y + (rc.h - ts) * 0.5f, ts, {Palette::White.r, Palette::White.g, Palette::White.b, a});
}

void Slider::update(const Pointer& p, float dt) {
    m_changed = m_finished = false;
    bool inside = p.x >= m_rect.x && p.x <= m_rect.x + m_rect.w && p.y >= m_rect.y && p.y <= m_rect.y + m_rect.h;
    if (p.pressed && inside) m_drag = true;
    if (m_drag && (p.down || p.released)) {
        float trackX = m_rect.x + 24.0f, trackW = m_rect.w - 48.0f;
        float nv = std::clamp((p.x - trackX) / trackW, 0.0f, 1.0f);
        if (std::fabs(nv - m_value) > 0.0001f) { m_value = nv; m_changed = true; }
    }
    if (m_drag && p.released) { m_drag = false; m_finished = true; }
    m_glow += ((m_drag ? 1.0f : 0.0f) - m_glow) * std::min(1.0f, dt * 12.0f);
}

void Slider::draw(Renderer& r, float appear, float t) const {
    if (appear <= 0.0f) return;
    Uint8 a = (Uint8)(255.0f * std::min(1.0f, appear));
    float slide = (1.0f - easeOutCubic(std::min(1.0f, appear))) * 60.0f;
    SDL_FRect rc{m_rect.x + slide, m_rect.y, m_rect.w, m_rect.h};
    r.gradientRect(rc, {26, 18, 60, (Uint8)(a * 0.8f)}, {12, 8, 34, (Uint8)(a * 0.8f)});
    r.strokeRect(rc, {m_accent.r, m_accent.g, m_accent.b, (Uint8)(a * 0.6f)});
    r.text(m_label, rc.x + 24, rc.y + 10, 22, {Palette::White.r, Palette::White.g, Palette::White.b, a});
    std::string pct = std::to_string((int)(m_value * 100.0f + 0.5f)) + "%";
    r.text(pct, rc.x + rc.w - 24 - r.textWidth(pct, 22), rc.y + 10, 22, {Palette::Gold.r, Palette::Gold.g, Palette::Gold.b, a});
    float trackX = rc.x + 24, trackW = rc.w - 48, ty = rc.y + rc.h * 0.68f;
    r.fillRect({trackX, ty - 5, trackW, 10}, {40, 34, 80, a});
    float fillW = trackW * m_value;
    r.gradientRect({trackX, ty - 5, std::max(fillW, 1.0f), 10}, {m_accent.r, m_accent.g, m_accent.b, a}, {Palette::Purple.r, Palette::Purple.g, Palette::Purple.b, a});
    float kx = trackX + fillW;
    float pulse = 1.0f + 0.1f * std::sin(t * 4.0f);
    r.additive(true);
    r.fillCircle(kx, ty, (22.0f + 8.0f * m_glow) * pulse, {m_accent.r, m_accent.g, m_accent.b, (Uint8)(60 + 80 * m_glow)});
    r.additive(false);
    r.fillCircle(kx, ty, 14.0f, {Palette::White.r, Palette::White.g, Palette::White.b, a});
}


// ===== Audio.cpp =====

namespace {
constexpr float kRate = 44100.0f;
constexpr float kTau = 6.2831853f;
constexpr int kStepSamples = 11025;   // 8th note at 120 BPM

float midiHz(int m) { return 440.0f * std::pow(2.0f, (float)(m - 69) / 12.0f); }

// wave: 0 sine, 1 square, 2 saw, 3 noise
void appendTone(std::vector<float>& v, float f0, float f1, float dur, int wave, float vol) {
    int n = (int)(dur * kRate);
    float ph = 0;
    Uint32 rng = 2463534242u;
    for (int i = 0; i < n; ++i) {
        float t = (float)i / (float)n;
        ph += (f0 + (f1 - f0) * t) / kRate;
        ph -= std::floor(ph);
        float s;
        switch (wave) {
        case 0: s = std::sin(kTau * ph); break;
        case 1: s = ph < 0.5f ? 1.0f : -1.0f; break;
        case 2: s = 2.0f * ph - 1.0f; break;
        default:
            rng ^= rng << 13; rng ^= rng >> 17; rng ^= rng << 5;
            s = (float)(rng & 0xFFFF) / 32768.0f - 1.0f;
        }
        float att = std::min(1.0f, (float)i / (0.004f * kRate));
        v.push_back(s * vol * att * (1.0f - t) * (1.0f - t));
    }
}
}  // namespace

void Audio::buildSounds() {
    auto& s = m_sounds;
    appendTone(s[(size_t)Sfx::Click], 900, 600, 0.06f, 1, 0.30f);
    appendTone(s[(size_t)Sfx::Back], 500, 300, 0.09f, 0, 0.45f);
    appendTone(s[(size_t)Sfx::Select], 600, 1200, 0.13f, 0, 0.45f);
    for (float f : {523.0f, 659.0f, 784.0f, 1047.0f}) appendTone(s[(size_t)Sfx::Achievement], f, f, 0.13f, 1, 0.28f);
    appendTone(s[(size_t)Sfx::Hit], 320, 110, 0.15f, 1, 0.35f);
    appendTone(s[(size_t)Sfx::Miss], 200, 70, 0.30f, 2, 0.35f);
    appendTone(s[(size_t)Sfx::Coin], 988, 988, 0.06f, 1, 0.28f);
    appendTone(s[(size_t)Sfx::Coin], 1319, 1319, 0.16f, 1, 0.28f);
    for (float f : {392.0f, 330.0f, 262.0f, 196.0f}) appendTone(s[(size_t)Sfx::GameOver], f, f * 0.97f, 0.22f, 2, 0.30f);
    appendTone(s[(size_t)Sfx::Whoosh], 0, 0, 0.22f, 3, 0.25f);
    appendTone(s[(size_t)Sfx::Tick], 800, 800, 0.07f, 0, 0.45f);
    appendTone(s[(size_t)Sfx::Bumper], 400, 800, 0.09f, 1, 0.28f);
    appendTone(s[(size_t)Sfx::Flip], 180, 90, 0.06f, 3, 0.30f);
    appendTone(s[(size_t)Sfx::Combo], 700, 1500, 0.20f, 0, 0.40f);
    appendTone(s[(size_t)Sfx::Place], 320, 240, 0.08f, 0, 0.45f);
    for (float f : {660.0f, 880.0f, 1100.0f}) appendTone(s[(size_t)Sfx::Clear], f, f, 0.07f, 1, 0.25f);
    appendTone(s[(size_t)Sfx::Kick], 150, 45, 0.14f, 0, 0.7f);
    appendTone(s[(size_t)Sfx::Hat], 0, 0, 0.04f, 3, 0.25f);
    appendTone(s[(size_t)Sfx::Start], 300, 900, 0.25f, 1, 0.28f);
    for (float f : {523.0f, 659.0f, 784.0f, 1047.0f, 1319.0f}) appendTone(s[(size_t)Sfx::LevelUp], f, f, 0.10f, 0, 0.40f);
    for (float f : {523.0f, 659.0f, 784.0f, 1047.0f, 784.0f, 1047.0f}) appendTone(s[(size_t)Sfx::NewBest], f, f, f > 1000 ? 0.22f : 0.12f, 2, 0.26f);
    const float notes[9] = {262, 294, 330, 392, 440, 523, 587, 659, 784};
    for (int i = 0; i < 9; ++i) appendTone(s[(size_t)Sfx::Note0 + i], notes[i], notes[i], 0.30f, 0, 0.40f);
}

bool Audio::init() {
    m_mutex = SDL_CreateMutex();
    if (!m_mutex) return false;
    buildSounds();
    SDL_AudioSpec spec;
    spec.format = SDL_AUDIO_F32;
    spec.channels = 1;
    spec.freq = (int)kRate;
    m_stream = SDL_OpenAudioDeviceStream(SDL_AUDIO_DEVICE_DEFAULT_PLAYBACK, &spec, &Audio::streamCallback, this);
    if (!m_stream) {
        SDL_Log("Audio unavailable: %s", SDL_GetError());
        return false;
    }
    SDL_ResumeAudioStreamDevice(m_stream);
    return true;
}

Audio::~Audio() {
    if (m_stream) SDL_DestroyAudioStream(m_stream);   // closes device, stops callback
    if (m_mutex) SDL_DestroyMutex(m_mutex);
}

void Audio::setVolumes(float master, float music, float sfx, bool muted) {
    if (!m_mutex) return;
    SDL_LockMutex(m_mutex);
    m_master = master; m_music = music; m_sfx = sfx; m_muted = muted;
    SDL_UnlockMutex(m_mutex);
}

void Audio::setMusic(bool on, bool intense) {
    if (!m_mutex) return;
    SDL_LockMutex(m_mutex);
    m_musicOn = on;
    m_intense = intense;
    SDL_UnlockMutex(m_mutex);
}

void Audio::playLocked(Sfx id, float gain, float delaySec, bool music) {
    const auto& buf = m_sounds[(size_t)id];
    if (buf.empty()) return;
    size_t slot = m_nextVoice;
    for (size_t i = 0; i < m_voices.size(); ++i)
        if (!m_voices[i].buf) { slot = i; break; }
    m_nextVoice = (m_nextVoice + 1) % m_voices.size();
    m_voices[slot] = {&buf, 0, gain, (int)(delaySec * kRate), music};
}

void Audio::play(Sfx id, float gain) {
    if (!m_stream) return;
    SDL_LockMutex(m_mutex);
    playLocked(id, gain, 0.0f, false);
    SDL_UnlockMutex(m_mutex);
}

void Audio::playDelayed(Sfx id, float gain, float delaySec) {
    if (!m_stream) return;
    SDL_LockMutex(m_mutex);
    playLocked(id, gain, delaySec, false);
    SDL_UnlockMutex(m_mutex);
}

float Audio::nextMusicSample() {
    static const int kRoot[4] = {45, 41, 48, 43};          // Am F C G
    static const int kMinor[4] = {0, 3, 7, 12};
    static const int kMajor[4] = {0, 4, 7, 12};
    int chord = (m_step / 4) % 4;
    const int* iv = chord == 0 ? kMinor : kMajor;
    float bassHz = midiHz(kRoot[chord]);
    float arpHz = midiHz(kRoot[chord] + 24 + iv[m_step % 4]);
    float t = (float)m_stepPos / (float)kStepSamples;
    float env = (1.0f - t) * (1.0f - t);
    m_bassPhase += bassHz / kRate; m_bassPhase -= std::floor(m_bassPhase);
    m_arpPhase += arpHz / kRate;  m_arpPhase -= std::floor(m_arpPhase);
    float bass = 4.0f * std::fabs(m_bassPhase - 0.5f) - 1.0f;
    float arp = m_arpPhase < 0.5f ? 1.0f : -1.0f;
    if (++m_stepPos >= kStepSamples) { m_stepPos = 0; m_step = (m_step + 1) % 16; m_stepAdvanced = true; }
    return bass * 0.30f * (0.6f + 0.4f * env) + arp * 0.10f * env;
}

void Audio::mix(float* out, int frames) {
    SDL_LockMutex(m_mutex);
    float musicGain = (m_muted || !m_musicOn) ? 0.0f : m_master * m_music;
    float sfxGain = m_muted ? 0.0f : m_master * m_sfx;
    for (int i = 0; i < frames; ++i) {
        float s = nextMusicSample() * musicGain;
        if (m_stepAdvanced) {
            m_stepAdvanced = false;
            if (m_intense && m_musicOn) playLocked(m_step % 2 == 0 ? Sfx::Kick : Sfx::Hat, m_step % 2 == 0 ? 0.55f : 0.40f, 0.0f, true);
        }
        for (auto& v : m_voices) {
            if (!v.buf) continue;
            if (v.delay > 0) { --v.delay; continue; }
            s += (*v.buf)[v.pos++] * v.gain * (v.music ? musicGain : sfxGain);
            if (v.pos >= v.buf->size()) v.buf = nullptr;
        }
        out[i] = std::clamp(s, -1.0f, 1.0f);
    }
    SDL_UnlockMutex(m_mutex);
}

void SDLCALL Audio::streamCallback(void* userdata, SDL_AudioStream* stream, int additional, int) {
    Audio* a = static_cast<Audio*>(userdata);
    int frames = additional / (int)sizeof(float);
    while (frames > 0) {
        int n = std::min(frames, (int)a->m_tmp.size());
        a->mix(a->m_tmp.data(), n);
        SDL_PutAudioStreamData(stream, a->m_tmp.data(), n * (int)sizeof(float));
        frames -= n;
    }
}


// ===== SaveSystem.cpp =====

namespace {
constexpr uint32_t kMagic = 0x4E454F4Eu;   // "NEON"
constexpr uint32_t kVersion = 4;
struct LegacySaveDataV3 {
 uint32_t level=1,xp=0,credits=0;uint8_t masterVol=80,musicVol=60,sfxVol=80,muted=0;
 uint32_t achievements=0,themes=1,backgrounds=1;uint32_t highScores[kGameCount]={};uint32_t gamesPlayed[kGameCount]={};
 uint32_t launches=0,playTimeSec=0;uint64_t totalScore=0;uint8_t lastGame=0,classicFont=0;
};
uint32_t crc32(const uint8_t* p, size_t n) {
    uint32_t c = 0xFFFFFFFFu;
    for (size_t i = 0; i < n; ++i) {
        c ^= p[i];
        for (int k = 0; k < 8; ++k) c = (c >> 1) ^ (0xEDB88320u & (0u - (c & 1u)));
    }
    return ~c;
}
}  // namespace

void SaveSystem::sanitize(SaveData& d) {
    d.level = std::clamp<uint32_t>(d.level, 1u, 999u);
    d.masterVol = std::min<uint8_t>(d.masterVol, 100);
    d.musicVol = std::min<uint8_t>(d.musicVol, 100);
    d.sfxVol = std::min<uint8_t>(d.sfxVol, 100);
    d.muted = d.muted ? 1 : 0;
    d.classicFont = d.classicFont ? 1 : 0;
    if (d.lastGame >= kGameCount) d.lastGame = 0;
    d.themes|=1u;d.backgrounds|=1u;d.selectedTheme=std::min<uint8_t>(d.selectedTheme,3);d.selectedBackground=std::min<uint8_t>(d.selectedBackground,3);if(d.xp>=xpForNextLevel(d.level))d.xp=0;
}

bool SaveSystem::readFile(const std::string& path, SaveData& out) const {
    size_t sz = 0;
    void* raw = SDL_LoadFile(path.c_str(), &sz);
    if (!raw) return false;
    std::unique_ptr<void, void (*)(void*)> guard(raw, &SDL_free);
    if(sz<sizeof(Header))return false;const uint8_t* bytes=static_cast<const uint8_t*>(raw);Header h;std::memcpy(&h,bytes,sizeof h);if(h.magic!=kMagic)return false;
    if(h.version==3&&h.size==sizeof(LegacySaveDataV3)&&sz==sizeof(Header)+sizeof(LegacySaveDataV3)){
      if(crc32(bytes+sizeof h,sizeof(LegacySaveDataV3))!=h.crc)return false;LegacySaveDataV3 o{};std::memcpy(&o,bytes+sizeof h,sizeof o);out=SaveData{};
      out.level=o.level;out.xp=o.xp;out.credits=o.credits;out.masterVol=o.masterVol;out.musicVol=o.musicVol;out.sfxVol=o.sfxVol;out.muted=o.muted;
      out.achievements=o.achievements;out.themes=o.themes;out.backgrounds=o.backgrounds;std::memcpy(out.highScores,o.highScores,sizeof o.highScores);std::memcpy(out.gamesPlayed,o.gamesPlayed,sizeof o.gamesPlayed);
      out.launches=o.launches;out.playTimeSec=o.playTimeSec;out.totalScore=o.totalScore;out.lastGame=o.lastGame;out.classicFont=o.classicFont;sanitize(out);return true;}
    if(h.version!=kVersion||h.size!=sizeof(SaveData)||sz!=sizeof(Header)+sizeof(SaveData))return false;
    if(crc32(bytes+sizeof h,sizeof(SaveData))!=h.crc)return false;std::memcpy(&out,bytes+sizeof h,sizeof(SaveData));sanitize(out);return true;
}

bool SaveSystem::load() {
    char* pref = SDL_GetPrefPath("NeonArcade", "NeonArcadeDeluxe");
    if (pref) { m_dir = pref; SDL_free(pref); }
    SaveData tmp;
    m_usedBackup = false;
    if (readFile(m_dir + "save.dat", tmp)) { data = tmp; return true; }
    if (readFile(m_dir + "save.bak", tmp)) { data = tmp; m_usedBackup = true; m_dirty = true; return true; }
    data = SaveData{};
    return false;
}

void SaveSystem::reset() { data = SaveData{}; m_dirty = true; }

bool SaveSystem::save() {
    std::vector<uint8_t> buf(sizeof(Header) + sizeof(SaveData));
    Header h{kMagic, kVersion, (uint32_t)sizeof(SaveData), 0};
    std::memcpy(buf.data() + sizeof h, &data, sizeof(SaveData));
    h.crc = crc32(buf.data() + sizeof h, sizeof(SaveData));
    std::memcpy(buf.data(), &h, sizeof h);

    std::string tmp = m_dir + "save.tmp", dat = m_dir + "save.dat", bak = m_dir + "save.bak";
    if (!SDL_SaveFile(tmp.c_str(), buf.data(), buf.size())) return false;
    SaveData verify;
    if (!readFile(tmp, verify)) { SDL_RemovePath(tmp.c_str()); return false; }
    SDL_RemovePath(bak.c_str());
    SDL_RenamePath(dat.c_str(), bak.c_str());      // fails harmlessly on first save
    if (!SDL_RenamePath(tmp.c_str(), dat.c_str())) return false;
    m_dirty = false;
    return true;
}

bool SaveSystem::saveIfDirty() { return m_dirty ? save() : true; }


// ===== MiniGame.cpp =====

void MiniGame::start() {
    m_score = 0;
    m_over = false;
    m_shake = 0;
    m_time = 0;
    for (auto& p : m_popups) p.life = 0;
    m_rng = (uint32_t)SDL_GetTicksNS() | 1u;
    onStart();
}

float MiniGame::rnd() {
    m_rng = m_rng * 1664525u + 1013904223u;
    return (float)(m_rng >> 8) / 16777216.0f;
}
int MiniGame::rndInt(int n) { return n <= 1 ? 0 : std::min(n - 1, (int)(rnd() * (float)n)); }

void MiniGame::popup(float x, float y, const char* text, Color c, float size) {
    Popup& p = m_popups[(size_t)m_nextPopup];
    m_nextPopup = (m_nextPopup + 1) % (int)m_popups.size();
    p.x = x; p.y = y; p.life = 1.0f; p.c = c; p.size = size;
    std::snprintf(p.text, sizeof p.text, "%s", text);
}

void MiniGame::tick(float dt, const Pointer& p, GameContext& c, const SDL_FRect& area) {
    m_area = area;
    m_time += dt;
    m_shake = std::max(0.0f, m_shake - dt * 40.0f);
    for (auto& pp : m_popups) {
        if (pp.life <= 0) continue;
        pp.life -= dt;
        pp.y -= 70.0f * dt;
    }
    if (!m_over) onUpdate(dt, p, c);
}

void MiniGame::render(GameContext& c, const SDL_FRect& area) {
    onDraw(c, area);
    float dx = area.x - m_area.x, dy = area.y - m_area.y;
    for (const auto& pp : m_popups) {
        if (pp.life <= 0) continue;
        float a = std::min(1.0f, pp.life / 0.4f);
        float pop = 1.0f + 0.35f * std::max(0.0f, pp.life - 0.8f) * 5.0f;
        c.r.textCentered(pp.text, pp.x + dx, pp.y + dy, pp.size * pop, Neon::alpha(pp.c, 255.0f * a));
    }
}


// ===== NeonReaction.cpp =====

void NeonReaction::onStart() {
    m_round = 1; m_lives = 3; m_streak = 0; m_lastMs = 0;
    beginRound();
}

void NeonReaction::beginRound() {
    m_phase = Phase::Wait;
    m_timer = 0;
    m_delay = 0.7f + rnd() * 1.7f;
    m_decoy = m_round >= 6 && rnd() < 0.3f;
    m_window = std::max(0.32f, 0.95f - 0.045f * (float)m_round);
}

void NeonReaction::fail(const char* msg, GameContext& c) {
    m_lives--;
    m_streak = 0;
    m_round++;
    m_good = false;
    std::snprintf(m_msg, sizeof m_msg, "%s", msg);
    addShake(12);
    c.audio.play(Sfx::Miss);
    popup(m_area.x + m_area.w * 0.5f, m_area.y + m_area.h * 0.18f, msg, Neon::Magenta, 34);
    m_phase = Phase::Feedback;
    m_timer = 0;
}

void NeonReaction::onUpdate(float dt, const Pointer& p, GameContext& c) {
    float cx = m_area.x + m_area.w * 0.5f, cy = m_area.y + m_area.h * 0.5f;
    m_timer += dt;
    switch (m_phase) {
    case Phase::Wait:
        if (p.pressed) { fail("TOO EARLY!", c); }
        else if (m_timer >= m_delay) {
            m_phase = m_decoy ? Phase::Decoy : Phase::Go;
            m_timer = 0;
            c.audio.play(m_decoy ? Sfx::Tick : Sfx::Whoosh);
        }
        break;
    case Phase::Go:
        if (p.pressed) {
            float k = 1.0f - m_timer / m_window;
            m_lastMs = (int)(m_timer * 1000.0f);
            uint32_t pts = 50 + (uint32_t)(150.0f * k) + 10u * (uint32_t)std::min(m_streak, 10);
            addScore(pts);
            m_streak++;
            m_round++;
            m_good = true;
            std::snprintf(m_msg, sizeof m_msg, "%d ms", m_lastMs);
            char buf[24]; std::snprintf(buf, sizeof buf, "+%u", pts);
            popup(cx, cy - m_area.h * 0.30f, buf, Palette::Gold, 38);
            c.fx.emit(cx, cy, 36, Palette::Cyan, 340, 0.9f, 5);
            c.audio.play(Sfx::Coin);
            m_phase = Phase::Feedback;
            m_timer = 0;
        } else if (m_timer > m_window) {
            fail("TOO SLOW!", c);
        }
        break;
    case Phase::Decoy:
        if (p.pressed) { fail("DECOY!", c); }
        else if (m_timer > 0.65f) {
            addScore(25);
            m_round++;
            m_good = true;
            std::snprintf(m_msg, sizeof m_msg, "NICE!");
            popup(cx, cy - m_area.h * 0.30f, "+25 PATIENCE", Neon::Green, 30);
            c.audio.play(Sfx::Select);
            m_phase = Phase::Feedback;
            m_timer = 0;
        }
        break;
    case Phase::Feedback:
        if (m_timer > 0.9f) {
            if (m_lives <= 0) finish(); else beginRound();
        }
        break;
    }
}

void NeonReaction::onDraw(GameContext& c, const SDL_FRect& a) {
    Renderer& r = c.r;
    float cx = a.x + a.w * 0.5f, cy = a.y + a.h * 0.5f;
    float R = std::min(a.w, a.h) * 0.26f;
    Color col = Palette::Purple;
    const char* label = "WAIT...";
    float rad = R * (1.0f + 0.04f * std::sin(m_time * 4.0f));
    bool solid = false;
    switch (m_phase) {
    case Phase::Wait: col = Neon::scale(Palette::Purple, 0.7f); break;
    case Phase::Go: col = Palette::Cyan; label = "TAP!"; solid = true; break;
    case Phase::Decoy: col = Neon::Magenta; label = "DON'T!"; solid = true; break;
    case Phase::Feedback: col = m_good ? Neon::Green : Neon::Red; label = m_msg; break;
    }
    r.additive(true);
    for (int k = 4; k >= 1; --k) r.fillCircle(cx, cy, rad + k * 12.0f, Neon::alpha(col, solid ? 34.0f : 14.0f));
    r.additive(false);
    if (solid) r.fillCircle(cx, cy, rad, Neon::alpha(col, 230));
    r.ring(cx, cy, rad, 8.0f, col);
    if (m_phase == Phase::Go || m_phase == Phase::Decoy) {
        float lim = m_phase == Phase::Go ? m_window : 0.65f;
        float k = 1.0f - std::min(1.0f, m_timer / lim);
        r.ring(cx, cy, R * (1.0f + 0.7f * k), 4.0f, Neon::alpha(Palette::Gold, 200));
    }
    float ts = fitText(std::string(label).size(), R * 1.6f, 44.0f);
    r.textCentered(label, cx, cy - ts * 0.5f, ts, solid ? Palette::BgDark : Palette::White);

    for (int i = 0; i < 3; ++i) {
        float x = a.x + 34.0f + i * 40.0f, y = a.y + 30.0f;
        if (i < m_lives) { r.fillCircle(x, y, 13, Neon::Magenta); r.ring(x, y, 17, 3, Neon::alpha(Neon::Magenta, 120)); }
        else r.ring(x, y, 13, 3, {90, 80, 120, 255});
    }
    r.text("STREAK " + std::to_string(m_streak), a.x + a.w - 24.0f - r.textWidth("STREAK " + std::to_string(m_streak), 22), a.y + 18.0f, 22, Palette::Gold);
    if (m_lastMs > 0) r.textCentered("LAST " + std::to_string(m_lastMs) + " ms", cx, a.y + a.h - 40.0f, 24, Palette::White);
}


// ===== MemoryMaster.cpp =====

namespace {
const Color kTile[9] = {Palette::Cyan, Palette::Purple, Palette::Gold, Neon::Magenta, Neon::Green, Neon::Orange, Neon::Blue, Neon::Red, Neon::Yellow};
}

void MemoryMaster::onStart() {
    m_round = 1; m_lives = 3;
    for (auto& v : m_seq) v = rndInt(9);
    setupRound();
    beginShow();
}

void MemoryMaster::setupRound() {
    m_len = std::min((int)m_seq.size(), m_round + 1);
    m_tiles = m_round < 4 ? 4 : (m_round < 8 ? 6 : 9);
    m_cols = m_tiles == 4 ? 2 : 3;
    m_rows = m_tiles == 9 ? 3 : 2;
    m_interval = std::max(0.30f, 0.65f - 0.025f * (float)m_round);
}

void MemoryMaster::beginShow() {
    m_phase = Phase::Show;
    m_showIdx = 0;
    m_inputIdx = 0;
    m_timer = -0.7f;
    m_lit = -1;
}

void MemoryMaster::light(int tile, float dur, GameContext& c) {
    m_lit = tile;
    m_litT = dur;
    c.audio.play(noteSfx(tile));
}

SDL_FRect MemoryMaster::tileRect(const SDL_FRect& a, int i) const {
    const float gap = 16.0f;
    float availH = a.h - 110.0f, availW = a.w * 0.9f;
    float ts = std::min({(availH - gap * (m_rows - 1)) / (float)m_rows, (availW - gap * (m_cols - 1)) / (float)m_cols, 210.0f});
    float gw = m_cols * ts + (m_cols - 1) * gap, gh = m_rows * ts + (m_rows - 1) * gap;
    float x0 = a.x + (a.w - gw) * 0.5f, y0 = a.y + 56.0f + (availH - gh) * 0.5f;
    return {x0 + (float)(i % m_cols) * (ts + gap), y0 + (float)(i / m_cols) * (ts + gap), ts, ts};
}

void MemoryMaster::onUpdate(float dt, const Pointer& p, GameContext& c) {
    if (m_litT > 0) { m_litT -= dt; if (m_litT <= 0) m_lit = -1; }
    switch (m_phase) {
    case Phase::Show:
        m_timer += dt;
        if (m_timer >= m_interval) {
            m_timer = 0;
            if (m_showIdx < m_len) light(m_seq[(size_t)m_showIdx++] % m_tiles, m_interval * 0.75f, c);
            else { m_phase = Phase::Input; m_inputIdx = 0; m_lit = -1; }
        }
        break;
    case Phase::Input:
        if (p.pressed) {
            for (int i = 0; i < m_tiles; ++i) {
                SDL_FRect t = tileRect(m_area, i);
                if (p.x < t.x || p.x > t.x + t.w || p.y < t.y || p.y > t.y + t.h) continue;
                if (i == m_seq[(size_t)m_inputIdx] % m_tiles) {
                    light(i, 0.25f, c);
                    addScore(10u * (uint32_t)m_round);
                    c.fx.emit(t.x + t.w * 0.5f, t.y + t.h * 0.5f, 14, kTile[i], 220, 0.6f, 4);
                    if (++m_inputIdx >= m_len) {
                        uint32_t bonus = 50u * (uint32_t)m_round;
                        addScore(bonus);
                        std::string s = "ROUND CLEAR +" + std::to_string(bonus);
                        popup(m_area.x + m_area.w * 0.5f, m_area.y + 30.0f, s.c_str(), Palette::Gold, 30);
                        c.audio.play(Sfx::Achievement);
                        m_phase = Phase::Correct;
                        m_timer = 0;
                    }
                } else {
                    m_lit = -1;
                    m_lives--;
                    addShake(14);
                    c.audio.play(Sfx::Miss);
                    popup(t.x + t.w * 0.5f, t.y, "WRONG!", Neon::Red, 34);
                    m_phase = Phase::Mistake;
                    m_timer = 0;
                }
                break;
            }
        }
        break;
    case Phase::Correct:
        m_timer += dt;
        if (m_timer > 0.9f) { m_round++; setupRound(); beginShow(); }
        break;
    case Phase::Mistake:
        m_timer += dt;
        if (m_timer > 1.0f) {
            if (m_lives <= 0) finish(); else beginShow();
        }
        break;
    }
}

void MemoryMaster::onDraw(GameContext& c, const SDL_FRect& a) {
    Renderer& r = c.r;
    const char* head = "WATCH";
    Color hc = Palette::Cyan;
    if (m_phase == Phase::Input) { head = "YOUR TURN"; hc = Palette::Gold; }
    else if (m_phase == Phase::Correct) { head = "PERFECT!"; hc = Neon::Green; }
    else if (m_phase == Phase::Mistake) { head = "TRY AGAIN"; hc = Neon::Red; }
    r.textCentered(head, a.x + a.w * 0.5f, a.y + 14.0f, 30, hc);
    for (int i = 0; i < m_tiles; ++i) {
        SDL_FRect t = tileRect(a, i);
        bool on = (i == m_lit);
        float grow = on ? 6.0f : 0.0f;
        SDL_FRect d{t.x - grow, t.y - grow, t.w + 2 * grow, t.h + 2 * grow};
        r.gradientRect(d, Neon::scale(kTile[i], on ? 1.0f : 0.30f), Neon::scale(kTile[i], on ? 0.65f : 0.16f));
        r.glowRect(d, kTile[i], on ? 1.6f : 0.35f);
        r.strokeRect(d, Neon::scale(kTile[i], on ? 1.0f : 0.6f));
        if (on) {
            r.additive(true);
            r.fillRect(d, Neon::alpha(kTile[i], 90));
            r.additive(false);
        }
    }
    float cx = a.x + a.w * 0.5f, y = a.y + a.h - 30.0f;
    float step = std::min(22.0f, (a.w * 0.8f) / (float)std::max(1, m_len));
    float x0 = cx - step * (float)(m_len - 1) * 0.5f;
    for (int i = 0; i < m_len; ++i) {
        bool done = (m_phase == Phase::Input || m_phase == Phase::Correct) && i < m_inputIdx;
        if (m_phase == Phase::Correct) done = true;
        r.fillCircle(x0 + step * (float)i, y, 6.0f, done ? Palette::Gold : Color{70, 60, 110, 255});
    }
}


// ===== ColorRush.cpp =====

namespace {
const Color kCol[6] = {Neon::Red, Neon::Blue, Neon::Green, Neon::Yellow, Palette::Purple, Neon::Orange};
const char* kName[6] = {"RED", "BLUE", "GREEN", "YELLOW", "PURPLE", "ORANGE"};
}

ColorRush::Q ColorRush::makeQ() {
    Q q;
    q.ink = rndInt(numColors());
    q.word = (m_answered >= 5 && rnd() < 0.7f) ? rndInt(numColors()) : q.ink;
    return q;
}

void ColorRush::onStart() {
    m_lives = 3; m_combo = 0; m_answered = 0; m_flash = 0;
    for (auto& q : m_queue) q = makeQ();
    m_timer = 0;
    m_limit = 2.0f;
}

void ColorRush::advance() {
    for (size_t i = 0; i + 1 < m_queue.size(); ++i) m_queue[i] = m_queue[i + 1];
    m_queue.back() = makeQ();
    m_answered++;
    m_timer = 0;
    m_limit = std::max(0.65f, 2.0f - 0.07f * (float)m_answered);
}

void ColorRush::wrong(const char* msg, GameContext& c) {
    m_lives--;
    m_combo = 0;
    m_flash = 1; m_flashGood = false;
    addShake(12);
    c.audio.play(Sfx::Miss);
    popup(m_area.x + m_area.w * 0.5f, m_area.y + m_area.h * 0.12f, msg, Neon::Red, 34);
    advance();
    if (m_lives <= 0) finish();
}

SDL_FRect ColorRush::buttonRect(const SDL_FRect& a, int i) const {
    int n = numColors();
    const float gap = 14.0f;
    float w = std::min(200.0f, (a.w - 24.0f - gap * (float)(n - 1)) / (float)n);
    float h = std::min(150.0f, a.h * 0.32f);
    float total = w * (float)n + gap * (float)(n - 1);
    return {a.x + (a.w - total) * 0.5f + (float)i * (w + gap), a.y + a.h - h - 8.0f, w, h};
}

void ColorRush::onUpdate(float dt, const Pointer& p, GameContext& c) {
    m_flash = std::max(0.0f, m_flash - dt * 3.0f);
    m_timer += dt;
    if (m_timer > m_limit) { wrong("TIME!", c); return; }
    if (!p.pressed) return;
    for (int i = 0; i < numColors(); ++i) {
        SDL_FRect b = buttonRect(m_area, i);
        if (p.x < b.x || p.x > b.x + b.w || p.y < b.y || p.y > b.y + b.h) continue;
        if (i == m_queue[0].ink) {
            m_combo++;
            int mult = std::min(5, 1 + m_combo / 5);
            uint32_t pts = (uint32_t)(10 * mult) + (uint32_t)(30.0f * (1.0f - m_timer / m_limit));
            addScore(pts);
            m_flash = 1; m_flashGood = true;
            char buf[24]; std::snprintf(buf, sizeof buf, "+%u", pts);
            popup(b.x + b.w * 0.5f, b.y - 10.0f, buf, Palette::Gold, 32);
            c.fx.emit(b.x + b.w * 0.5f, b.y, 18, kCol[i], 260, 0.7f, 4);
            c.audio.play(m_combo % 5 == 0 ? Sfx::Combo : Sfx::Hit);
            advance();
        } else {
            wrong("WRONG!", c);
        }
        break;
    }
}

void ColorRush::onDraw(GameContext& c, const SDL_FRect& a) {
    Renderer& r = c.r;
    float cx = a.x + a.w * 0.5f;
    float wordY = a.y + a.h * 0.22f;
    const char* w = kName[m_queue[0].word];
    float ts = fitText(std::string(w).size(), a.w * 0.7f, 96.0f);
    if (m_flash > 0) {
        r.additive(true);
        r.fillRect({a.x, a.y, a.w, a.h * 0.6f}, Neon::alpha(m_flashGood ? Neon::Green : Neon::Red, 40.0f * m_flash));
        r.additive(false);
    }
    r.textCentered(w, cx + 3, wordY + 3, ts, {0, 0, 0, 160});
    r.textCentered(w, cx, wordY, ts, kCol[m_queue[0].ink]);
    // time bar
    float bw = std::min(a.w * 0.6f, 620.0f), by = wordY + ts + 24.0f;
    float k = 1.0f - std::min(1.0f, m_timer / m_limit);
    r.fillRect({cx - bw * 0.5f, by, bw, 14}, {40, 34, 80, 255});
    r.gradientRect({cx - bw * 0.5f, by, std::max(1.0f, bw * k), 14}, k > 0.3f ? Palette::Cyan : Neon::Red, k > 0.3f ? Palette::Purple : Neon::Orange);
    r.strokeRect({cx - bw * 0.5f, by, bw, 14}, Palette::Cyan);
    // upcoming sequence
    r.textCentered("NEXT", cx, by + 30.0f, 18, {160, 150, 200, 255});
    for (int i = 1; i < 4; ++i) {
        float x = cx + ((float)i - 2.0f) * 44.0f, y = by + 76.0f;
        r.fillCircle(x, y, 14.0f - (float)i * 2.0f, kCol[m_queue[(size_t)i].ink]);
    }
    for (int i = 0; i < numColors(); ++i) {
        SDL_FRect b = buttonRect(a, i);
        r.gradientRect(b, Neon::scale(kCol[i], 1.0f), Neon::scale(kCol[i], 0.55f));
        r.glowRect(b, kCol[i], 0.9f);
        r.strokeRect(b, Palette::White);
        float nts = fitText(std::string(kName[i]).size(), b.w - 12.0f, 20.0f);
        r.textCentered(kName[i], b.x + b.w * 0.5f, b.y + b.h * 0.5f - nts * 0.5f, nts, Palette::BgDark);
    }
}


// ===== BlockPuzzle.cpp =====

namespace {
const char* kShapes[] = {"X", "XX", "X/X", "XXX", "X/X/X", "XX/XX", "XX/X", "XX/.X", "X/XX", ".X/XX",
                         "XXXX", "X/X/X/X", "X/X/XX", "XXX/X", "XX/.X/.X", "..X/XXX", "XXX/XXX", "XX/XX/XX",
                         "XXXXX", "X/X/X/X/X", "XXX/XXX/XXX", "XXX/.X.", "XX./.XX", ".XX/XX."};
constexpr int kShapeCount = (int)(sizeof(kShapes) / sizeof(kShapes[0]));
const Color kBlock[6] = {Palette::Cyan, Palette::Purple, Palette::Gold, Neon::Magenta, Neon::Green, Neon::Orange};
}

BlockPuzzle::Shape BlockPuzzle::parse(const char* s) {
    Shape sh;
    int r = 0, c = 0;
    for (; *s; ++s) {
        if (*s == '/') { r++; c = 0; continue; }
        if (*s == 'X' && r < 5 && c < 5) { sh.c[r][c] = true; sh.cells++; }
        c++;
        sh.w = std::max(sh.w, c);
        sh.h = std::max(sh.h, r + 1);
    }
    return sh;
}

BlockPuzzle::Lay BlockPuzzle::layout(const SDL_FRect& a) const {
    Lay L;
    float trayW0 = 0.0f;
    L.cell = std::min((a.h - 12.0f) / (float)N, (a.w * 0.62f) / (float)N);
    L.tw = L.cell * 2.7f + 20.0f;
    trayW0 = L.tw;
    float total = L.cell * N + 28.0f + trayW0;
    float ox = a.x + (a.w - total) * 0.5f;
    L.gx = ox;
    L.gy = a.y + (a.h - L.cell * N) * 0.5f;
    L.tx = ox + L.cell * N + 28.0f;
    L.sh = a.h / 3.0f;
    L.ty = a.y;
    L.tcell = std::min(L.cell * 0.5f, (L.tw - 16.0f) / 5.0f);
    return L;
}

bool BlockPuzzle::canPlace(const Shape& s, int r, int c) const {
    for (int y = 0; y < s.h; ++y)
        for (int x = 0; x < s.w; ++x) {
            if (!s.c[y][x]) continue;
            int rr = r + y, cc = c + x;
            if (rr < 0 || cc < 0 || rr >= N || cc >= N || m_grid[rr][cc]) return false;
        }
    return true;
}

bool BlockPuzzle::fitsAnywhere(const Shape& s) const {
    for (int r = 0; r < N; ++r)
        for (int c = 0; c < N; ++c)
            if (canPlace(s, r, c)) return true;
    return false;
}

void BlockPuzzle::refill() {
    for (auto& sl : m_slots) {
        int maxIdx = std::min(kShapeCount, 10 + (int)(m_score / 120));
        for (int tries = 0; tries < 12; ++tries) {
            sl.s = parse(kShapes[rndInt(maxIdx)]);
            if (fitsAnywhere(sl.s)) break;
        }
        sl.color = rndInt(6);
        sl.used = false;
    }
}

void BlockPuzzle::onStart() {
    for (auto& row : m_grid) for (int& v : row) v = 0;
    for (auto& row : m_flash) for (float& v : row) v = 0;
    m_combo = 0; m_lines = 0; m_drag = -1;
    refill();
}

bool BlockPuzzle::snapCell(const Lay& L, const Shape& s, int& r, int& c) const {
    float tlx = m_dx - (float)s.w * L.cell * 0.5f;
    float tly = m_dy - L.cell * 1.6f - (float)s.h * L.cell * 0.5f;
    c = (int)std::lround((tlx - L.gx) / L.cell);
    r = (int)std::lround((tly - L.gy) / L.cell);
    return canPlace(s, r, c);
}

void BlockPuzzle::place(int si, int r, int c, GameContext& ctx, const Lay& L) {
    Slot& sl = m_slots[si];
    for (int y = 0; y < sl.s.h; ++y)
        for (int x = 0; x < sl.s.w; ++x)
            if (sl.s.c[y][x]) m_grid[r + y][c + x] = sl.color + 1;
    addScore((uint32_t)sl.s.cells);
    sl.used = true;
    ctx.audio.play(Sfx::Place);

    bool rowFull[N], colFull[N];
    int lines = 0;
    for (int i = 0; i < N; ++i) {
        rowFull[i] = colFull[i] = true;
        for (int j = 0; j < N; ++j) {
            if (!m_grid[i][j]) rowFull[i] = false;
            if (!m_grid[j][i]) colFull[i] = false;
        }
        lines += (rowFull[i] ? 1 : 0) + (colFull[i] ? 1 : 0);
    }
    if (lines > 0) {
        for (int i = 0; i < N; ++i)
            for (int j = 0; j < N; ++j)
                if (rowFull[i] || colFull[j]) {
                    ctx.fx.emit(L.gx + ((float)j + 0.5f) * L.cell, L.gy + ((float)i + 0.5f) * L.cell, 3, kBlock[(m_grid[i][j] - 1) % 6], 260, 0.7f, 5);
                    m_flash[i][j] = 1.0f;
                    m_grid[i][j] = 0;
                }
        m_combo++;
        m_lines += lines;
        uint32_t pts = (uint32_t)(20 * lines * lines + 10 * m_combo * lines);
        addScore(pts);
        char buf[32];
        std::snprintf(buf, sizeof buf, "+%u%s", pts, m_combo > 1 ? " COMBO!" : "");
        popup(L.gx + L.cell * N * 0.5f, L.gy + L.cell * N * 0.4f, buf, Palette::Gold, 36);
        ctx.audio.play(m_combo > 1 ? Sfx::Combo : Sfx::Clear);
        addShake(lines >= 2 ? 12.0f : 6.0f);
    } else {
        m_combo = 0;
    }
    bool all = true;
    for (const auto& s : m_slots) if (!s.used) all = false;
    if (all) refill();
    bool any = false;
    for (const auto& s : m_slots) if (!s.used && fitsAnywhere(s.s)) any = true;
    if (!any) finish();
}

void BlockPuzzle::onUpdate(float dt, const Pointer& p, GameContext& c) {
    for (auto& row : m_flash) for (float& v : row) v = std::max(0.0f, v - dt * 2.5f);
    Lay L = layout(m_area);
    if (p.pressed && m_drag < 0 && p.x >= L.tx - 10.0f && p.x <= L.tx + L.tw + 10.0f) {
        for (int i = 0; i < 3; ++i) {
            float y0 = L.ty + (float)i * L.sh;
            if (!m_slots[i].used && p.y >= y0 && p.y < y0 + L.sh) { m_drag = i; c.audio.play(Sfx::Tick); }
        }
    }
    if (m_drag >= 0) {
        m_dx = p.x; m_dy = p.y;
        if (p.released) {
            int r, cc;
            if (snapCell(L, m_slots[m_drag].s, r, cc)) place(m_drag, r, cc, c, L);
            else c.audio.play(Sfx::Back);
            m_drag = -1;
        }
    }
}

void BlockPuzzle::onDraw(GameContext& c, const SDL_FRect& a) {
    Renderer& r = c.r;
    Lay L = layout(a);
    SDL_FRect board{L.gx - 6, L.gy - 6, L.cell * N + 12, L.cell * N + 12};
    r.gradientRect(board, {22, 14, 54, 255}, {10, 8, 28, 255});
    r.glowRect(board, Palette::Cyan, 0.7f);
    r.strokeRect(board, Palette::Cyan);
    for (int i = 0; i < N; ++i)
        for (int j = 0; j < N; ++j) {
            SDL_FRect cell{L.gx + (float)j * L.cell + 2, L.gy + (float)i * L.cell + 2, L.cell - 4, L.cell - 4};
            if (!m_grid[i][j]) { r.fillRect(cell, {26, 20, 60, 255}); }
            else {
                Color col = kBlock[(m_grid[i][j] - 1) % 6];
                r.gradientRect(cell, col, Neon::scale(col, 0.55f));
                r.fillRect({cell.x + 3, cell.y + 3, cell.w - 6, 5}, Neon::alpha(Palette::White, 90));
            }
            if (m_flash[i][j] > 0) {
                r.additive(true);
                r.fillRect(cell, Neon::alpha(Palette::White, 255.0f * m_flash[i][j]));
                r.additive(false);
            }
        }
    // ghost preview
    if (m_drag >= 0) {
        const Slot& sl = m_slots[m_drag];
        int rr, cc;
        if (snapCell(L, sl.s, rr, cc)) {
            for (int y = 0; y < sl.s.h; ++y)
                for (int x = 0; x < sl.s.w; ++x)
                    if (sl.s.c[y][x])
                        r.fillRect({L.gx + (float)(cc + x) * L.cell + 2, L.gy + (float)(rr + y) * L.cell + 2, L.cell - 4, L.cell - 4}, Neon::alpha(kBlock[sl.color], 90));
        }
    }
    // tray
    for (int i = 0; i < 3; ++i) {
        float y0 = L.ty + (float)i * L.sh;
        SDL_FRect slot{L.tx, y0 + 4, L.tw, L.sh - 8};
        r.gradientRect(slot, {22, 14, 54, 200}, {12, 8, 30, 200});
        r.strokeRect(slot, {90, 70, 160, 255});
        const Slot& sl = m_slots[i];
        if (sl.used || m_drag == i) continue;
        float px = slot.x + (slot.w - (float)sl.s.w * L.tcell) * 0.5f, py = slot.y + (slot.h - (float)sl.s.h * L.tcell) * 0.5f;
        for (int y = 0; y < sl.s.h; ++y)
            for (int x = 0; x < sl.s.w; ++x)
                if (sl.s.c[y][x]) {
                    SDL_FRect cell{px + (float)x * L.tcell + 1, py + (float)y * L.tcell + 1, L.tcell - 2, L.tcell - 2};
                    r.gradientRect(cell, kBlock[sl.color], Neon::scale(kBlock[sl.color], 0.55f));
                }
    }
    if (m_drag >= 0) {
        const Slot& sl = m_slots[m_drag];
        float px = m_dx - (float)sl.s.w * L.cell * 0.5f, py = m_dy - L.cell * 1.6f - (float)sl.s.h * L.cell * 0.5f;
        for (int y = 0; y < sl.s.h; ++y)
            for (int x = 0; x < sl.s.w; ++x)
                if (sl.s.c[y][x]) {
                    SDL_FRect cell{px + (float)x * L.cell + 2, py + (float)y * L.cell + 2, L.cell - 4, L.cell - 4};
                    r.glowRect(cell, kBlock[sl.color], 0.6f);
                    r.gradientRect(cell, kBlock[sl.color], Neon::scale(kBlock[sl.color], 0.55f));
                }
    }
}


// ===== NeonPinball.cpp =====

namespace {
constexpr float kW = 400.0f, kH = 700.0f, kBallR = 9.0f;
struct Seg { float ax, ay, bx, by, rest; };
const Seg kSegs[] = {
    {0, 90, 0, 520, 0.4f}, {0, 90, 60, 0, 0.4f}, {60, 0, 340, 0, 0.4f}, {340, 0, 400, 100, 0.5f},
    {400, 100, 400, 690, 0.3f}, {355, 170, 355, 690, 0.3f}, {355, 690, 400, 690, 0.1f},
    {0, 520, 110, 610, 0.3f}, {355, 520, 290, 610, 0.3f},
    {55, 400, 105, 370, 0.7f}, {295, 370, 340, 400, 0.7f}};
struct Bump { float x, y, r; uint32_t pts; };
const Bump kBumps[5] = {{140, 190, 28, 100}, {260, 190, 28, 100}, {200, 290, 28, 100}, {70, 260, 14, 50}, {330, 260, 14, 50}};
const float kLightX[3] = {130, 200, 270};
constexpr float kLightY = 70.0f;
}

NeonPinball::Xf NeonPinball::xf(const SDL_FRect& a) const {
    float s = std::min(a.h / kH, a.w / (kW + 20.0f));
    return {s, a.x + (a.w - kW * s) * 0.5f, a.y + (a.h - kH * s) * 0.5f};
}

void NeonPinball::updateFlipperTip(Flipper& f) {
    f.tip.x = f.px + f.side * std::cos(f.ang) * f.len;
    f.tip.y = f.py + std::sin(f.ang) * f.len;
}

void NeonPinball::spawnBall() {
    m_p = {377, 668};
    m_v = {0, 0};
    m_trailN = 0;
    m_mult = 1;
    for (bool& l : m_light) l = false;
}

void NeonPinball::onStart() {
    m_balls = 3; m_mult = 1;
    m_fl[0] = {110, 610, 85, 0.52f, -0.52f, 0.52f, 1.0f, {}, {}};
    m_fl[1] = {290, 610, 85, 0.52f, -0.52f, 0.52f, -1.0f, {}, {}};
    for (auto& f : m_fl) { updateFlipperTip(f); f.prevTip = f.tip; }
    for (float& b : m_bumpFlash) b = 0;
    m_leftOn = m_rightOn = false;
    spawnBall();
}

bool NeonPinball::collideSeg(float ax, float ay, float bx, float by, float rest, float extra, V2 vsB) {
    float dx = bx - ax, dy = by - ay, len2 = dx * dx + dy * dy;
    float t = len2 > 0 ? ((m_p.x - ax) * dx + (m_p.y - ay) * dy) / len2 : 0.0f;
    t = std::clamp(t, 0.0f, 1.0f);
    float qx = ax + dx * t, qy = ay + dy * t;
    float nx = m_p.x - qx, ny = m_p.y - qy;
    float rr = kBallR + extra, d2 = nx * nx + ny * ny;
    if (d2 >= rr * rr) return false;
    float d = std::sqrt(d2);
    if (d > 0.0001f) { nx /= d; ny /= d; }
    else { float l = std::sqrt(len2); nx = -dy / l; ny = dx / l; }
    m_p.x = qx + nx * rr;
    m_p.y = qy + ny * rr;
    float sx = vsB.x * t, sy = vsB.y * t;
    float rvx = m_v.x - sx, rvy = m_v.y - sy;
    float vn = rvx * nx + rvy * ny;
    if (vn < 0) {
        rvx -= (1.0f + rest) * vn * nx;
        rvy -= (1.0f + rest) * vn * ny;
        m_v.x = rvx + sx;
        m_v.y = rvy + sy;
    }
    return true;
}

void NeonPinball::award(uint32_t base, float fx, float fy, GameContext& c) {
    uint32_t pts = base * (uint32_t)m_mult;
    addScore(pts);
    Xf t = xf(m_area);
    char buf[24];
    std::snprintf(buf, sizeof buf, "+%u", pts);
    popup(t.ox + fx * t.s, t.oy + fy * t.s - 20.0f, buf, Palette::Gold, 26);
    (void)c;
}

void NeonPinball::ballLost(GameContext& c) {
    m_balls--;
    addShake(10);
    c.audio.play(Sfx::Miss);
    if (m_balls <= 0) finish(); else spawnBall();
}

void NeonPinball::step(float h, bool left, bool right, GameContext& c) {
    const float rate = 16.0f;
    for (int i = 0; i < 2; ++i) {
        Flipper& f = m_fl[i];
        float target = (i == 0 ? left : right) ? f.active : f.rest;
        float dAng = std::clamp(target - f.ang, -rate * h, rate * h);
        f.prevTip = f.tip;
        f.ang += dAng;
        updateFlipperTip(f);
    }
    float g = 1000.0f + std::min(300.0f, (float)m_score / 40.0f);   // difficulty ramps with score
    m_v.y += g * h;
    m_p.x += m_v.x * h;
    m_p.y += m_v.y * h;
    float sp = std::sqrt(m_v.x * m_v.x + m_v.y * m_v.y);
    if (sp > 1500.0f) { m_v.x *= 1500.0f / sp; m_v.y *= 1500.0f / sp; }

    for (const Seg& s : kSegs) collideSeg(s.ax, s.ay, s.bx, s.by, s.rest, 0.0f, {0, 0});
    for (int i = 0; i < 2; ++i) {
        const Flipper& f = m_fl[i];
        V2 vt{(f.tip.x - f.prevTip.x) / h, (f.tip.y - f.prevTip.y) / h};
        if (collideSeg(f.px, f.py, f.tip.x, f.tip.y, 0.25f, 6.0f, vt) && std::fabs(vt.y) > 200.0f) c.audio.play(Sfx::Hit);
    }
    float kick = 420.0f + std::min(200.0f, (float)m_score / 60.0f);
    for (int i = 0; i < 5; ++i) {
        const Bump& b = kBumps[i];
        float nx = m_p.x - b.x, ny = m_p.y - b.y, rr = b.r + kBallR, d2 = nx * nx + ny * ny;
        if (d2 >= rr * rr) continue;
        float d = std::max(0.001f, std::sqrt(d2));
        nx /= d; ny /= d;
        m_p.x = b.x + nx * rr;
        m_p.y = b.y + ny * rr;
        float vn = m_v.x * nx + m_v.y * ny;
        if (vn < 0) { m_v.x -= 2 * vn * nx; m_v.y -= 2 * vn * ny; }
        vn = m_v.x * nx + m_v.y * ny;
        if (vn < kick) { m_v.x += nx * (kick - vn); m_v.y += ny * (kick - vn); }
        m_bumpFlash[i] = 1.0f;
        award(b.pts, b.x, b.y, c);
        Xf t = xf(m_area);
        c.fx.emit(t.ox + b.x * t.s, t.oy + b.y * t.s, 10, Palette::Cyan, 240, 0.5f, 4);
        c.audio.play(Sfx::Bumper);
        addShake(3);
    }
    for (int i = 0; i < 3; ++i) {
        if (m_light[i]) continue;
        float dx = m_p.x - kLightX[i], dy = m_p.y - kLightY;
        if (dx * dx + dy * dy < 22.0f * 22.0f) {
            m_light[i] = true;
            award(25, kLightX[i], kLightY, c);
            c.audio.play(Sfx::Coin);
            if (m_light[0] && m_light[1] && m_light[2]) {
                m_mult = std::min(5, m_mult + 1);
                for (bool& l : m_light) l = false;
                award(500, 200, 140, c);
                c.audio.play(Sfx::Combo);
                Xf t = xf(m_area);
                popup(t.ox + 200 * t.s, t.oy + 170 * t.s, ("MULTIPLIER x" + std::to_string(m_mult)).c_str(), Neon::Green, 32);
            }
        }
    }
    if (m_p.y > kH + 30.0f) ballLost(c);
}

void NeonPinball::onUpdate(float dt, const Pointer& p, GameContext& c) {
    float h = std::min(dt, 1.0f / 30.0f);
    bool left = false, right = false;
    if (p.down) { if (p.x < m_area.x + m_area.w * 0.5f) left = true; else right = true; }
    if ((left && !m_leftOn) || (right && !m_rightOn)) c.audio.play(Sfx::Flip);
    m_leftOn = left; m_rightOn = right;
    bool ready = m_p.x > 355.0f && m_p.y > 640.0f && std::fabs(m_v.x) + std::fabs(m_v.y) < 30.0f;
    if (p.pressed && ready) {
        m_v.x = -20.0f + rnd() * 20.0f;
        m_v.y = -(1200.0f + rnd() * 60.0f);
        c.audio.play(Sfx::Whoosh);
    }
    const int sub = 6;
    for (int i = 0; i < sub && !m_over; ++i) step(h / (float)sub, left, right, c);
    for (float& b : m_bumpFlash) b = std::max(0.0f, b - dt * 4.0f);
    for (size_t i = m_trail.size() - 1; i > 0; --i) m_trail[i] = m_trail[i - 1];
    m_trail[0] = m_p;
    m_trailN = std::min((int)m_trail.size(), m_trailN + 1);
}

void NeonPinball::onDraw(GameContext& c, const SDL_FRect& a) {
    Renderer& r = c.r;
    Xf t = xf(a);
    auto X = [&](float x) { return t.ox + x * t.s; };
    auto Y = [&](float y) { return t.oy + y * t.s; };
    SDL_FRect field{X(0), Y(0), kW * t.s, kH * t.s};
    r.gradientRect(field, {16, 10, 40, 255}, {6, 4, 18, 255});
    // playfield decoration: faint concentric guides
    r.additive(true);
    r.ring(X(200), Y(240), 150.0f * t.s, 2.0f, {170, 70, 255, 40});
    r.ring(X(200), Y(240), 110.0f * t.s, 2.0f, {0, 240, 255, 30});
    for (const Seg& s : kSegs) r.thickLine(X(s.ax), Y(s.ay), X(s.bx), Y(s.by), 12.0f * t.s, {0, 240, 255, 40});
    r.additive(false);
    for (const Seg& s : kSegs) r.thickLine(X(s.ax), Y(s.ay), X(s.bx), Y(s.by), 3.5f * t.s, Palette::Cyan);

    for (int i = 0; i < 3; ++i) {
        Color col = m_light[i] ? Palette::Gold : Color{70, 60, 110, 255};
        r.fillCircle(X(kLightX[i]), Y(kLightY), 11.0f * t.s, col);
        if (m_light[i]) {
            r.additive(true);
            r.fillCircle(X(kLightX[i]), Y(kLightY), 22.0f * t.s, {255, 205, 70, 70});
            r.additive(false);
        }
    }
    for (int i = 0; i < 5; ++i) {
        const Bump& b = kBumps[i];
        float f = m_bumpFlash[i];
        Color col = i < 3 ? Palette::Purple : Neon::Magenta;
        r.additive(true);
        r.fillCircle(X(b.x), Y(b.y), (b.r + 14.0f + 8.0f * f) * t.s, Neon::alpha(col, 40.0f + 90.0f * f));
        r.additive(false);
        r.fillCircle(X(b.x), Y(b.y), b.r * t.s, Neon::scale(col, 0.6f + 0.4f * f));
        r.ring(X(b.x), Y(b.y), b.r * t.s, 4.0f * t.s, f > 0 ? Palette::White : Palette::Cyan);
    }
    for (const Flipper& f : m_fl) {
        r.additive(true);
        r.thickLine(X(f.px), Y(f.py), X(f.tip.x), Y(f.tip.y), 24.0f * t.s, {255, 205, 70, 60});
        r.additive(false);
        r.thickLine(X(f.px), Y(f.py), X(f.tip.x), Y(f.tip.y), 13.0f * t.s, Palette::Gold);
        r.fillCircle(X(f.px), Y(f.py), 8.0f * t.s, Palette::White);
    }
    for (int i = m_trailN - 1; i > 0; --i) {
        float k = 1.0f - (float)i / (float)m_trail.size();
        r.additive(true);
        r.fillCircle(X(m_trail[(size_t)i].x), Y(m_trail[(size_t)i].y), kBallR * t.s * k, {0, 240, 255, (Uint8)(70 * k)});
        r.additive(false);
    }
    r.additive(true);
    r.fillCircle(X(m_p.x), Y(m_p.y), kBallR * 2.2f * t.s, {0, 240, 255, 60});
    r.additive(false);
    r.fillCircle(X(m_p.x), Y(m_p.y), kBallR * t.s, Palette::White);
    r.textCentered("x" + std::to_string(m_mult), X(200), Y(24), 24.0f * std::max(0.7f, t.s), Palette::Gold);
    bool ready = m_p.x > 355.0f && m_p.y > 640.0f && std::fabs(m_v.x) + std::fabs(m_v.y) < 30.0f;
    if (ready) {
        float pulse = 0.5f + 0.5f * std::sin(m_time * 6.0f);
        r.textCentered("TAP", X(377), Y(600), 16.0f * std::max(0.8f, t.s), Neon::alpha(Palette::Gold, 120 + 130 * pulse));
    }
}


// ===== RhythmBeats.cpp =====

namespace {
const Color kLaneCol[4] = {Palette::Cyan, Palette::Purple, Palette::Gold, Neon::Magenta};
const int kLaneNote[4] = {2, 4, 5, 7};
const int kBass[4] = {0, 3, 2, 4};
constexpr float kWindow = 0.20f;
}

float RhythmBeats::fallTime() const { return std::max(1.0f, 1.7f - 0.05f * (float)m_level); }

int RhythmBeats::laneAt(const SDL_FRect& a, float x) const {
    for (int i = 0; i < 4; ++i)
        if (x >= laneX(a, i) && x < laneX(a, i) + laneW(a)) return i;
    return -1;
}

void RhythmBeats::onStart() {
    for (auto& n : m_notes) n.active = false;
    for (float& f : m_flash) f = 0;
    m_song = 0; m_health = 100; m_beat = 0;
    m_noteStep = 8; m_drumStep = 0;
    m_combo = m_maxCombo = 0; m_level = 1; m_lastLane = -1;
}

void RhythmBeats::miss(GameContext& c, const Note& n) {
    m_health -= 12.0f;
    m_combo = 0;
    addShake(6);
    c.audio.play(Sfx::Miss, 0.6f);
    popup(laneX(m_area, n.lane) + laneW(m_area) * 0.5f, m_area.y + m_area.h * 0.7f, "MISS", Neon::Red, 28);
    if (m_health <= 0) finish();
}

void RhythmBeats::judge(int lane, GameContext& c) {
    int best = -1;
    float bestAbs = kWindow;
    for (size_t i = 0; i < m_notes.size(); ++i) {
        const Note& n = m_notes[i];
        if (!n.active || n.lane != lane) continue;
        float d = std::fabs(n.t - m_song);
        if (d < bestAbs) { bestAbs = d; best = (int)i; }
    }
    float lx = laneX(m_area, lane) + laneW(m_area) * 0.5f, hy = m_area.y + m_area.h * 0.82f;
    m_flash[lane] = 1.0f;
    if (best < 0) return;
    m_notes[(size_t)best].active = false;
    const char* txt = "GOOD"; uint32_t base = 30; Color col = Palette::White;
    if (bestAbs < 0.05f) { txt = "PERFECT!"; base = 100; col = Palette::Gold; }
    else if (bestAbs < 0.10f) { txt = "GREAT"; base = 60; col = Palette::Cyan; }
    m_combo++;
    m_maxCombo = std::max(m_maxCombo, m_combo);
    uint32_t mult = (uint32_t)std::min(4, 1 + m_combo / 10);
    addScore(base * mult);
    m_health = std::min(100.0f, m_health + 2.0f);
    popup(lx, hy - 60.0f, txt, col, 30);
    c.fx.emit(lx, hy, base >= 60 ? 22 : 10, kLaneCol[lane], 280, 0.6f, 5);
    c.audio.play(noteSfx(kLaneNote[lane]), 0.9f);
}

void RhythmBeats::onUpdate(float dt, const Pointer& p, GameContext& c) {
    m_song += dt;
    m_level = 1 + (int)(m_song / 15.0f);
    m_beat = std::max(0.0f, m_beat - dt * 4.0f);
    for (float& f : m_flash) f = std::max(0.0f, f - dt * 5.0f);
    // own drum track: kick on beats, hat on off-beats, bass accents
    while ((float)m_drumStep * kStep <= m_song) {
        int s = (int)(m_drumStep % 8);
        if (s % 2 == 0) { c.audio.play(Sfx::Kick, 0.9f); m_beat = 1.0f; }
        else c.audio.play(Sfx::Hat, 0.7f);
        if (s == 0 || s == 5) c.audio.play(noteSfx(kBass[(m_drumStep / 8) % 4]), 0.45f);
        m_drumStep++;
    }
    // schedule upcoming notes on the 8th-note grid
    float density = std::min(0.70f, 0.28f + 0.04f * (float)m_level);
    while ((float)m_noteStep * kStep < m_song + fallTime() + 0.05f) {
        if (rnd() < density) {
            int lane = rndInt(4);
            for (int tries = 0; tries < 4 && lane == m_lastLane && rnd() < 0.75f; ++tries) lane = rndInt(4);
            for (auto& n : m_notes)
                if (!n.active) { n = {(float)m_noteStep * kStep, lane, true}; break; }
            m_lastLane = lane;
        }
        m_noteStep++;
    }
    if (p.pressed) {
        int lane = laneAt(m_area, p.x);
        if (lane >= 0) judge(lane, c);
    }
    for (auto& n : m_notes) {
        if (n.active && n.t < m_song - kWindow) { n.active = false; miss(c, n); if (m_over) return; }
    }
}

void RhythmBeats::onDraw(GameContext& c, const SDL_FRect& a) {
    Renderer& r = c.r;
    float lw = laneW(a), hitY = a.y + a.h * 0.82f;
    for (int i = 0; i < 4; ++i) {
        SDL_FRect lane{laneX(a, i), a.y, lw, a.h};
        r.gradientRect(lane, {14, 10, 36, 255}, Neon::scale(kLaneCol[i], 0.20f + 0.10f * m_beat));
        r.strokeRect(lane, Neon::alpha(kLaneCol[i], 90));
        if (m_flash[i] > 0) {
            r.additive(true);
            r.fillRect({lane.x, hitY - 120.0f, lane.w, 140.0f}, Neon::alpha(kLaneCol[i], 110.0f * m_flash[i]));
            r.additive(false);
        }
    }
    float x0 = laneX(a, 0);
    r.additive(true);
    r.thickLine(x0, hitY, x0 + 4 * lw, hitY, 14.0f, {255, 255, 255, (Uint8)(50 + 60 * m_beat)});
    r.additive(false);
    r.thickLine(x0, hitY, x0 + 4 * lw, hitY, 4.0f, Palette::White);
    for (int i = 0; i < 4; ++i) {
        float cx = laneX(a, i) + lw * 0.5f;
        r.ring(cx, hitY, lw * 0.30f, 4.0f, Neon::alpha(kLaneCol[i], 200));
    }
    float fall = fallTime(), travel = hitY - a.y;
    for (const auto& n : m_notes) {
        if (!n.active) continue;
        float k = (n.t - m_song) / fall;
        if (k > 1.05f) continue;
        float y = hitY - k * travel, cx = laneX(a, n.lane) + lw * 0.5f;
        r.additive(true);
        r.fillCircle(cx, y, lw * 0.42f, Neon::alpha(kLaneCol[n.lane], 60));
        r.additive(false);
        r.fillCircle(cx, y, lw * 0.28f, kLaneCol[n.lane]);
        r.fillCircle(cx, y, lw * 0.14f, Palette::White);
    }
    // health bar
    SDL_FRect hb{a.x + 18.0f, a.y + 20.0f, 18.0f, a.h * 0.6f};
    r.fillRect(hb, {40, 34, 80, 255});
    float k = std::clamp(m_health / 100.0f, 0.0f, 1.0f);
    r.gradientRect({hb.x, hb.y + hb.h * (1 - k), hb.w, hb.h * k}, k > 0.3f ? Neon::Green : Neon::Red, k > 0.3f ? Palette::Cyan : Neon::Orange);
    r.strokeRect(hb, Palette::Cyan);
    if (m_combo >= 5) r.textCentered(std::to_string(m_combo) + " COMBO", a.x + a.w * 0.5f, a.y + 12.0f, 28, Palette::Gold);
    if (m_song < 2.0f) r.textCentered("GET READY", a.x + a.w * 0.5f, a.y + a.h * 0.4f, 36, Neon::alpha(Palette::White, 255.0f * (1.0f - m_song / 2.0f)));
}


// ===== MazeRunner.cpp =====

namespace { constexpr float kStepTime = 0.11f; }

void MazeRunner::geometry(const SDL_FRect& a, float& cell, float& mx, float& my) const {
    float availH = a.h - 46.0f;
    cell = std::min(a.w * 0.96f / (float)m_cols, availH / (float)m_rows);
    mx = a.x + (a.w - cell * (float)m_cols) * 0.5f;
    my = a.y + 42.0f + (availH - cell * (float)m_rows) * 0.5f;
}

void MazeRunner::build() {
    m_cols = std::min(25, 7 + 2 * m_level);
    m_rows = std::min(13, 4 + m_level);
    size_t total = (size_t)(m_cols * m_rows);
    m_walls.assign(total, 15);
    m_gem.assign(total, 0);
    std::vector<char> seen(total, 0);
    std::vector<int> stack;
    stack.reserve(total);
    stack.push_back(0);
    seen[0] = 1;
    while (!stack.empty()) {
        int cur = stack.back(), r = cur / m_cols, c = cur % m_cols;
        int opts[4], n = 0;
        if (r > 0 && !seen[(size_t)(cur - m_cols)]) opts[n++] = N;
        if (c < m_cols - 1 && !seen[(size_t)(cur + 1)]) opts[n++] = E;
        if (r < m_rows - 1 && !seen[(size_t)(cur + m_cols)]) opts[n++] = S;
        if (c > 0 && !seen[(size_t)(cur - 1)]) opts[n++] = W;
        if (n == 0) { stack.pop_back(); continue; }
        int d = opts[rndInt(n)], nxt = cur;
        switch (d) {
        case N: nxt = cur - m_cols; m_walls[(size_t)cur] &= (uint8_t)~N; m_walls[(size_t)nxt] &= (uint8_t)~S; break;
        case E: nxt = cur + 1; m_walls[(size_t)cur] &= (uint8_t)~E; m_walls[(size_t)nxt] &= (uint8_t)~W; break;
        case S: nxt = cur + m_cols; m_walls[(size_t)cur] &= (uint8_t)~S; m_walls[(size_t)nxt] &= (uint8_t)~N; break;
        default: nxt = cur - 1; m_walls[(size_t)cur] &= (uint8_t)~W; m_walls[(size_t)nxt] &= (uint8_t)~E; break;
        }
        seen[(size_t)nxt] = 1;
        stack.push_back(nxt);
    }
    // BFS for shortest path length -> time limit
    std::vector<int> dist(total, -1), q;
    q.reserve(total);
    q.push_back(0);
    dist[0] = 0;
    for (size_t h = 0; h < q.size(); ++h) {
        int cur = q[h], r = cur / m_cols, c = cur % m_cols;
        const int dr[4] = {-1, 0, 1, 0}, dc[4] = {0, 1, 0, -1}, dirs[4] = {N, E, S, W};
        for (int k = 0; k < 4; ++k) {
            if (!open(r, c, dirs[k])) continue;
            int nx = (r + dr[k]) * m_cols + (c + dc[k]);
            if (dist[(size_t)nx] < 0) { dist[(size_t)nx] = dist[(size_t)cur] + 1; q.push_back(nx); }
        }
    }
    int shortest = dist[total - 1];
    float factor = std::max(0.30f, 0.60f - 0.03f * (float)m_level);
    m_time_max = (float)shortest * factor + 8.0f;
    m_time_left = m_time_max;
    for (int g = 0; g < 3; ++g) {
        int cell = 1 + rndInt((int)total - 2);
        m_gem[(size_t)cell] = 1;
    }
    m_pr = m_pc = m_tr = m_tc = 0;
    m_moving = false;
    m_clearing = false;
    for (auto& t : m_trail) t = {-1000.0f, -1000.0f};
}

void MazeRunner::onStart() {
    m_level = 1;
    build();
}

void MazeRunner::onUpdate(float dt, const Pointer& p, GameContext& c) {
    float cell, mx, my;
    geometry(m_area, cell, mx, my);
    float cxp = mx + ((float)(m_moving ? m_pc + (m_tc - m_pc) * m_mt : m_pc) + 0.5f) * cell;
    float cyp = my + ((float)(m_moving ? m_pr + (m_tr - m_pr) * m_mt : m_pr) + 0.5f) * cell;
    for (size_t i = m_trail.size() - 1; i > 0; --i) m_trail[i] = m_trail[i - 1];
    m_trail[0] = {cxp, cyp};

    if (m_clearing) {
        m_clearT += dt;
        if (m_clearT > 0.9f) { m_level++; build(); }
        return;
    }
    m_time_left -= dt;
    if (m_time_left <= 0) { m_time_left = 0; c.audio.play(Sfx::Miss); finish(); return; }

    if (m_moving) {
        m_mt += dt / kStepTime;
        if (m_mt >= 1.0f) {
            m_pr = m_tr; m_pc = m_tc; m_moving = false; m_mt = 0;
            size_t idx = (size_t)(m_pr * m_cols + m_pc);
            float gx = mx + ((float)m_pc + 0.5f) * cell, gy = my + ((float)m_pr + 0.5f) * cell;
            if (m_gem[idx]) {
                m_gem[idx] = 0;
                m_time_left = std::min(m_time_max, m_time_left + 2.0f);
                addScore(50);
                popup(gx, gy - cell * 0.5f, "+50  +2s", Palette::Gold, 24);
                c.fx.emit(gx, gy, 14, Palette::Gold, 200, 0.6f, 4);
                c.audio.play(Sfx::Coin);
            }
            if (m_pr == m_rows - 1 && m_pc == m_cols - 1) {
                uint32_t pts = (uint32_t)(100 * m_level) + (uint32_t)(m_time_left * 10.0f);
                addScore(pts);
                char buf[32]; std::snprintf(buf, sizeof buf, "LEVEL CLEAR +%u", pts);
                popup(m_area.x + m_area.w * 0.5f, m_area.y + m_area.h * 0.45f, buf, Neon::Green, 36);
                c.fx.emit(gx, gy, 50, Neon::Green, 380, 1.0f, 5);
                c.audio.play(Sfx::Achievement);
                m_clearing = true;
                m_clearT = 0;
            }
        }
        return;
    }
    if (!p.down) return;
    float dx = p.x - cxp, dy = p.y - cyp, th = cell * 0.3f;
    int dirs[2], nd = 0;
    bool horizFirst = std::fabs(dx) >= std::fabs(dy);
    auto push = [&](bool horiz) {
        if (horiz && std::fabs(dx) > th) dirs[nd++] = dx > 0 ? E : W;
        if (!horiz && std::fabs(dy) > th) dirs[nd++] = dy > 0 ? S : N;
    };
    push(horizFirst);
    push(!horizFirst);
    for (int i = 0; i < nd; ++i) {
        int d = dirs[i];
        if (!open(m_pr, m_pc, d)) continue;
        m_tr = m_pr + (d == S ? 1 : (d == N ? -1 : 0));
        m_tc = m_pc + (d == E ? 1 : (d == W ? -1 : 0));
        m_moving = true;
        m_mt = 0;
        break;
    }
}

void MazeRunner::onDraw(GameContext& c, const SDL_FRect& a) {
    Renderer& r = c.r;
    float cell, mx, my;
    geometry(a, cell, mx, my);
    // time bar
    float k = std::clamp(m_time_left / m_time_max, 0.0f, 1.0f);
    SDL_FRect tb{a.x + a.w * 0.2f, a.y + 8.0f, a.w * 0.6f, 14.0f};
    r.fillRect(tb, {40, 34, 80, 255});
    r.gradientRect({tb.x, tb.y, std::max(1.0f, tb.w * k), tb.h}, k > 0.25f ? Palette::Cyan : Neon::Red, k > 0.25f ? Palette::Purple : Neon::Orange);
    r.strokeRect(tb, Palette::Cyan);
    SDL_FRect board{mx, my, cell * (float)m_cols, cell * (float)m_rows};
    r.fillRect(board, {10, 8, 28, 255});
    // exit
    float ex = mx + ((float)m_cols - 0.5f) * cell, ey = my + ((float)m_rows - 0.5f) * cell;
    float pulse = 0.5f + 0.5f * std::sin(m_time * 4.0f);
    r.additive(true);
    r.fillCircle(ex, ey, cell * (0.45f + 0.1f * pulse), Neon::alpha(Neon::Green, 90));
    r.additive(false);
    r.fillCircle(ex, ey, cell * 0.25f, Neon::Green);
    for (int rr = 0; rr < m_rows; ++rr)
        for (int cc = 0; cc < m_cols; ++cc)
            if (m_gem[(size_t)(rr * m_cols + cc)]) {
                float gx = mx + ((float)cc + 0.5f) * cell, gy = my + ((float)rr + 0.5f) * cell;
                r.additive(true);
                r.fillCircle(gx, gy, cell * (0.3f + 0.06f * pulse), {255, 205, 70, 80});
                r.additive(false);
                r.fillCircle(gx, gy, cell * 0.17f, Palette::Gold);
            }
    // walls
    float th = std::max(2.0f, cell * 0.08f);
    r.additive(true);
    for (int rr = 0; rr < m_rows; ++rr)
        for (int cc = 0; cc < m_cols; ++cc) {
            uint8_t w = m_walls[(size_t)(rr * m_cols + cc)];
            float x = mx + (float)cc * cell, y = my + (float)rr * cell;
            if (w & N) r.thickLine(x, y, x + cell, y, th * 3.0f, {0, 240, 255, 30});
            if (w & W) r.thickLine(x, y, x, y + cell, th * 3.0f, {0, 240, 255, 30});
            if (rr == m_rows - 1 && (w & S)) r.thickLine(x, y + cell, x + cell, y + cell, th * 3.0f, {0, 240, 255, 30});
            if (cc == m_cols - 1 && (w & E)) r.thickLine(x + cell, y, x + cell, y + cell, th * 3.0f, {0, 240, 255, 30});
        }
    r.additive(false);
    for (int rr = 0; rr < m_rows; ++rr)
        for (int cc = 0; cc < m_cols; ++cc) {
            uint8_t w = m_walls[(size_t)(rr * m_cols + cc)];
            float x = mx + (float)cc * cell, y = my + (float)rr * cell;
            if (w & N) r.thickLine(x, y, x + cell, y, th, Palette::Cyan);
            if (w & W) r.thickLine(x, y, x, y + cell, th, Palette::Cyan);
            if (rr == m_rows - 1 && (w & S)) r.thickLine(x, y + cell, x + cell, y + cell, th, Palette::Cyan);
            if (cc == m_cols - 1 && (w & E)) r.thickLine(x + cell, y, x + cell, y + cell, th, Palette::Cyan);
        }
    // trail + player
    for (size_t i = m_trail.size(); i-- > 1;) {
        if (m_trail[i].first < -500.0f) continue;
        float f = 1.0f - (float)i / (float)m_trail.size();
        r.additive(true);
        r.fillCircle(m_trail[i].first, m_trail[i].second, cell * 0.2f * f, Neon::alpha(Palette::Purple, 140.0f * f));
        r.additive(false);
    }
    float px = mx + ((m_moving ? (float)m_pc + (float)(m_tc - m_pc) * m_mt : (float)m_pc) + 0.5f) * cell;
    float py = my + ((m_moving ? (float)m_pr + (float)(m_tr - m_pr) * m_mt : (float)m_pr) + 0.5f) * cell;
    r.additive(true);
    r.fillCircle(px, py, cell * 0.42f, {0, 240, 255, 70});
    r.additive(false);
    r.fillCircle(px, py, cell * 0.24f, Palette::Cyan);
    r.fillCircle(px, py, cell * 0.11f, Palette::White);
}


// ===== TargetZone.cpp =====

void TargetZone::onStart() {
    for (auto& t : m_t) t.active = false;
    m_timeLeft = 30; m_spawn = 0.3f; m_hits = 0; m_combo = 0; m_level = 1;
}

void TargetZone::spawn() {
    int maxActive = std::min(4, 1 + m_level / 2);
    int n = 0;
    for (const auto& t : m_t) if (t.active) n++;
    if (n >= maxActive) return;
    for (auto& t : m_t) {
        if (t.active) continue;
        t.r = std::max(26.0f, 58.0f - 3.0f * (float)m_level);
        t.x = m_area.x + t.r + rnd() * (m_area.w - 2 * t.r);
        t.y = m_area.y + 60.0f + t.r + rnd() * (m_area.h - 60.0f - 2 * t.r);
        float sp = (30.0f + 12.0f * (float)m_level) * (0.5f + rnd());
        float ang = rnd() * 6.2831853f;
        t.vx = std::cos(ang) * sp; t.vy = std::sin(ang) * sp;
        t.maxLife = t.life = std::max(0.9f, 2.6f - 0.12f * (float)m_level);
        t.kind = (m_level >= 3 && rnd() < 0.18f) ? 2 : (rnd() < 0.08f ? 1 : 0);
        t.active = true;
        return;
    }
}

void TargetZone::onUpdate(float dt, const Pointer& p, GameContext& c) {
    m_timeLeft -= dt;
    if (m_timeLeft <= 0) { m_timeLeft = 0; c.audio.play(Sfx::GameOver); finish(); return; }
    m_spawn -= dt;
    if (m_spawn <= 0) { spawn(); m_spawn = std::max(0.45f, 1.1f - 0.06f * (float)m_level); }
    float top = m_area.y + 60.0f;
    for (auto& t : m_t) {
        if (!t.active) continue;
        t.x += t.vx * dt; t.y += t.vy * dt;
        if (t.x < m_area.x + t.r) { t.x = m_area.x + t.r; t.vx = std::fabs(t.vx); }
        if (t.x > m_area.x + m_area.w - t.r) { t.x = m_area.x + m_area.w - t.r; t.vx = -std::fabs(t.vx); }
        if (t.y < top + t.r) { t.y = top + t.r; t.vy = std::fabs(t.vy); }
        if (t.y > m_area.y + m_area.h - t.r) { t.y = m_area.y + m_area.h - t.r; t.vy = -std::fabs(t.vy); }
        t.life -= dt;
        if (t.life <= 0) {
            t.active = false;
            if (t.kind != 2) {
                m_timeLeft -= 3.0f; m_combo = 0;
                addShake(6);
                c.audio.play(Sfx::Miss, 0.7f);
                popup(t.x, t.y, "MISS -3s", Neon::Red, 26);
            }
        }
    }
    if (!p.pressed) return;
    int best = -1;
    float bestD = 1e9f;
    for (size_t i = 0; i < m_t.size(); ++i) {
        const T& t = m_t[i];
        if (!t.active) continue;
        float d = std::sqrt((p.x - t.x) * (p.x - t.x) + (p.y - t.y) * (p.y - t.y));
        if (d <= t.r + 12.0f && d < bestD) { bestD = d; best = (int)i; }
    }
    if (best < 0) {
        m_timeLeft -= 1.0f; m_combo = 0;
        c.audio.play(Sfx::Back, 0.6f);
        popup(p.x, p.y - 20.0f, "-1s", Neon::Orange, 22);
        return;
    }
    T& t = m_t[(size_t)best];
    t.active = false;
    if (t.kind == 2) {
        m_timeLeft -= 4.0f; m_combo = 0;
        addShake(12);
        c.audio.play(Sfx::Miss);
        c.fx.emit(t.x, t.y, 30, Neon::Red, 320, 0.8f, 5);
        popup(t.x, t.y, "BOMB -4s", Neon::Red, 30);
        return;
    }
    float ratio = std::min(1.0f, bestD / t.r);
    uint32_t pts = ratio < 0.25f ? 100 : (ratio < 0.6f ? 60 : 30);
    pts += (uint32_t)(20.0f * t.life / t.maxLife);
    if (t.kind == 1) pts *= 3;
    uint32_t mult = (uint32_t)std::min(5, 1 + m_combo / 5);
    pts *= mult;
    addScore(pts);
    m_combo++;
    m_hits++;
    m_level = 1 + m_hits / 8;
    m_timeLeft = std::min(60.0f, m_timeLeft + (ratio < 0.25f ? 1.5f : 0.5f) + (t.kind == 1 ? 3.0f : 0.0f));
    char buf[32];
    std::snprintf(buf, sizeof buf, "%s+%u", ratio < 0.25f ? "BULLSEYE " : "", pts);
    popup(t.x, t.y - t.r, buf, ratio < 0.25f ? Palette::Gold : Palette::Cyan, ratio < 0.25f ? 34.0f : 26.0f);
    c.fx.emit(t.x, t.y, ratio < 0.25f ? 28 : 12, t.kind == 1 ? Palette::Gold : Palette::Cyan, 300, 0.6f, 5);
    c.audio.play(ratio < 0.25f ? Sfx::Combo : Sfx::Hit);
}

void TargetZone::onDraw(GameContext& c, const SDL_FRect& a) {
    Renderer& r = c.r;
    float k = std::clamp(m_timeLeft / 60.0f, 0.0f, 1.0f);
    SDL_FRect tb{a.x + a.w * 0.15f, a.y + 8.0f, a.w * 0.7f, 16.0f};
    r.fillRect(tb, {40, 34, 80, 255});
    r.gradientRect({tb.x, tb.y, std::max(1.0f, tb.w * k), tb.h}, m_timeLeft > 8 ? Palette::Cyan : Neon::Red, m_timeLeft > 8 ? Palette::Purple : Neon::Orange);
    r.strokeRect(tb, Palette::Cyan);
    for (const auto& t : m_t) {
        if (!t.active) continue;
        Color main = t.kind == 1 ? Palette::Gold : (t.kind == 2 ? Neon::Red : Palette::Cyan);
        Color alt = t.kind == 2 ? Color{40, 0, 10, 255} : Palette::White;
        r.additive(true);
        r.fillCircle(t.x, t.y, t.r * 1.35f, Neon::alpha(main, 40));
        r.additive(false);
        r.fillCircle(t.x, t.y, t.r, Neon::scale(main, 0.45f));
        r.ring(t.x, t.y, t.r * 0.97f, 4.0f, main);
        r.fillCircle(t.x, t.y, t.r * 0.6f, alt);
        r.fillCircle(t.x, t.y, t.r * 0.45f, main);
        r.fillCircle(t.x, t.y, t.r * 0.25f, t.kind == 2 ? Palette::White : Neon::Red);
        float lf = t.life / t.maxLife;
        r.ring(t.x, t.y, t.r * (1.0f + 0.4f * lf) + 4.0f, 2.5f, Neon::alpha(Palette::Gold, 220));
        if (t.kind == 2) r.textCentered("!", t.x, t.y - t.r * 0.25f, t.r * 0.6f, Palette::BgDark);
    }
}


// ===== SpeedRacer.cpp =====

namespace {
const Color kTrack[5] = {Palette::Cyan, Palette::Purple, Neon::Magenta, Neon::Green, Neon::Orange};
const Color kCar[4] = {Neon::Red, Neon::Orange, Neon::Blue, Neon::Magenta};
constexpr float kPxPerMeter = 12.0f;
}

SpeedRacer::Road SpeedRacer::road(const SDL_FRect& a) const {
    Road r;
    r.w = std::min(a.w * 0.55f, 560.0f);
    r.x = a.x + (a.w - r.w) * 0.5f;
    r.laneW = r.w / (float)kLanes;
    r.carW = r.laneW * 0.5f;
    r.carH = r.carW * 1.9f;
    r.carY = a.y + a.h * 0.78f;
    return r;
}

void SpeedRacer::onStart() {
    for (auto& e : m_e) e.active = false;
    m_carU = m_targetU = 0.5f;
    m_dist = m_rowAcc = m_boost = m_invuln = m_exhaust = 0;
    m_lives = 3; m_level = 1; m_prevFree = 2; m_coins = 0; m_speedKmh = 0; m_paid = 0;
}

void SpeedRacer::add(int type, int lane, float y, int color) {
    for (auto& e : m_e)
        if (!e.active) { e = {(float)lane, y, type, color, true}; return; }
}

void SpeedRacer::spawnRow(const SDL_FRect& a) {
    int free = std::clamp(m_prevFree + rndInt(5) - 2, 0, kLanes - 1);
    m_prevFree = free;
    float y = a.y - 80.0f;
    float p = std::min(0.65f, 0.25f + 0.06f * (float)m_level);
    for (int l = 0; l < kLanes; ++l) {
        if (l == free) continue;
        if (rnd() < p) add(Obstacle, l, y, rndInt(4));
    }
    float q = rnd();
    if (q < 0.12f) add(Boost, free, y, 0);
    else if (q < 0.55f) add(Coin, free, y, 0);
}

void SpeedRacer::onUpdate(float dt, const Pointer& p, GameContext& c) {
    Road R = road(m_area);
    m_level = 1 + (int)(m_dist / 800.0f);
    float base = 380.0f + 22.0f * (float)(m_level - 1);
    if (m_boost > 0) m_boost -= dt;
    if (m_invuln > 0) m_invuln -= dt;
    float v = base * (m_boost > 0 ? 1.6f : 1.0f);
    m_speedKmh = v * 0.4f;
    float prevDist = m_dist;
    m_dist += v * dt / kPxPerMeter;
    if ((int)(m_dist / 800.0f) > (int)(prevDist / 800.0f)) {
        popup(m_area.x + m_area.w * 0.5f, m_area.y + m_area.h * 0.3f, ("TRACK " + std::to_string(1 + (int)(m_dist / 800.0f))).c_str(), kTrack[(int)(m_dist / 800.0f) % 5], 44);
        c.audio.play(Sfx::Achievement);
    }
    if (p.down) m_targetU = std::clamp((p.x - R.x) / R.w, 0.0f, 1.0f);
    m_carU += (m_targetU - m_carU) * std::min(1.0f, dt * 12.0f);
    float minU = (R.carW * 0.5f) / R.w;
    m_carU = std::clamp(m_carU, minU, 1.0f - minU);

    m_rowAcc += v * dt;
    float rowDist = std::max(240.0f, 480.0f - 18.0f * (float)m_level);
    while (m_rowAcc >= rowDist) { m_rowAcc -= rowDist; spawnRow(m_area); }

    float carX = R.x + m_carU * R.w;
    SDL_FRect car{carX - R.carW * 0.4f, R.carY - R.carH * 0.4f, R.carW * 0.8f, R.carH * 0.8f};
    for (auto& e : m_e) {
        if (!e.active) continue;
        e.y += v * dt;
        if (e.y > m_area.y + m_area.h + 100.0f) { e.active = false; continue; }
        float ex = R.x + (e.lane + 0.5f) * R.laneW;
        float ew = e.type == Obstacle ? R.carW * 0.8f : R.carW * 0.6f, eh = e.type == Obstacle ? R.carH * 0.8f : R.carW * 0.6f;
        SDL_FRect er{ex - ew * 0.5f, e.y - eh * 0.5f, ew, eh};
        bool hit = car.x < er.x + er.w && car.x + car.w > er.x && car.y < er.y + er.h && car.y + car.h > er.y;
        if (!hit) continue;
        if (e.type == Obstacle) {
            if (m_invuln > 0) continue;
            e.active = false;
            m_lives--;
            m_invuln = 1.5f;
            addShake(16);
            c.audio.play(Sfx::Miss);
            c.fx.emit(carX, R.carY, 30, Neon::Orange, 360, 0.8f, 5);
            popup(carX, R.carY - 60.0f, "CRASH!", Neon::Red, 34);
            if (m_lives <= 0) { finish(); return; }
        } else if (e.type == Boost) {
            e.active = false;
            m_boost = 2.0f;
            m_invuln = std::max(m_invuln, 2.0f);
            addScore(50);
            popup(carX, R.carY - 60.0f, "BOOST +50", Neon::Green, 30);
            c.audio.play(Sfx::Combo);
        } else {
            e.active = false;
            m_coins++;
            addScore(10);
            c.audio.play(Sfx::Coin);
            c.fx.emit(ex, e.y, 8, Palette::Gold, 200, 0.5f, 4);
        }
    }
    uint32_t distPts = (uint32_t)(m_dist / 5.0f);   // 1 point per 5 m
    if (distPts > m_paid) { addScore(distPts - m_paid); m_paid = distPts; }
    m_exhaust += dt;
    if (m_exhaust > 0.04f) {
        m_exhaust = 0;
        c.fx.emit(carX, R.carY + R.carH * 0.5f, m_boost > 0 ? 3 : 1, m_boost > 0 ? Neon::Orange : Color{120, 120, 160, 255}, 120, 0.4f, 3);
    }
}

void SpeedRacer::onDraw(GameContext& c, const SDL_FRect& a) {
    Renderer& r = c.r;
    Road R = road(a);
    Color acc = kTrack[(m_level - 1) % 5];
    // verge + road
    r.gradientRect({a.x, a.y, a.w, a.h}, {8, 6, 20, 255}, Neon::scale(acc, 0.10f));
    r.fillRect({R.x, a.y, R.w, a.h}, {18, 16, 36, 255});
    float scroll = std::fmod(m_dist * kPxPerMeter, 80.0f);
    // side posts
    for (float y = a.y - 80.0f + scroll; y < a.y + a.h; y += 80.0f) {
        r.fillRect({R.x - 26.0f, y, 8, 30}, Neon::alpha(acc, 200));
        r.fillRect({R.x + R.w + 18.0f, y, 8, 30}, Neon::alpha(acc, 200));
    }
    for (int i = 1; i < kLanes; ++i) {
        float x = R.x + (float)i * R.laneW;
        for (float y = a.y - 80.0f + scroll; y < a.y + a.h; y += 80.0f) r.fillRect({x - 2.0f, y, 4, 40}, {90, 80, 150, 255});
    }
    r.additive(true);
    r.thickLine(R.x, a.y, R.x, a.y + a.h, 14.0f, Neon::alpha(acc, 50));
    r.thickLine(R.x + R.w, a.y, R.x + R.w, a.y + a.h, 14.0f, Neon::alpha(acc, 50));
    r.additive(false);
    r.thickLine(R.x, a.y, R.x, a.y + a.h, 4.0f, acc);
    r.thickLine(R.x + R.w, a.y, R.x + R.w, a.y + a.h, 4.0f, acc);

    for (const auto& e : m_e) {
        if (!e.active) continue;
        float ex = R.x + (e.lane + 0.5f) * R.laneW;
        if (e.type == Obstacle) {
            float w = R.carW * 0.8f, h = R.carH * 0.8f;
            SDL_FRect body{ex - w * 0.5f, e.y - h * 0.5f, w, h};
            r.glowRect(body, kCar[e.color], 0.5f);
            r.gradientRect(body, kCar[e.color], Neon::scale(kCar[e.color], 0.5f));
            r.fillRect({body.x + w * 0.15f, body.y + h * 0.55f, w * 0.7f, h * 0.22f}, {20, 16, 40, 255});
        } else if (e.type == Boost) {
            float s = R.carW * 0.35f;
            r.additive(true);
            r.fillCircle(ex, e.y, s * 1.8f, {60, 255, 140, 60});
            r.additive(false);
            for (int k = 0; k < 2; ++k) {
                float y = e.y + (float)k * s * 0.7f;
                r.thickLine(ex - s, y + s * 0.5f, ex, y - s * 0.3f, 6, Neon::Green);
                r.thickLine(ex + s, y + s * 0.5f, ex, y - s * 0.3f, 6, Neon::Green);
            }
        } else {
            float wob = std::fabs(std::sin(m_time * 6.0f + e.y * 0.02f));
            r.additive(true);
            r.fillCircle(ex, e.y, R.carW * 0.45f, {255, 205, 70, 60});
            r.additive(false);
            r.fillCircle(ex, e.y, R.carW * 0.26f, Palette::Gold);
            r.fillCircle(ex, e.y, R.carW * 0.26f * (0.3f + 0.4f * wob), {255, 245, 190, 255});
        }
    }
    // player car
    float cx = R.x + m_carU * R.w;
    bool blink = m_invuln > 0 && ((int)(m_time * 14.0f) % 2 == 0);
    if (!blink) {
        SDL_FRect body{cx - R.carW * 0.5f, R.carY - R.carH * 0.5f, R.carW, R.carH};
        r.glowRect(body, Palette::Cyan, 1.0f);
        r.gradientRect(body, Palette::Cyan, {0, 120, 160, 255});
        r.fillRect({body.x + R.carW * 0.15f, body.y + R.carH * 0.25f, R.carW * 0.7f, R.carH * 0.22f}, {10, 8, 30, 255});
        r.fillRect({body.x + R.carW * 0.4f, body.y + R.carH * 0.05f, R.carW * 0.2f, R.carH * 0.9f}, Neon::alpha(Palette::White, 120));
    }
    if (m_boost > 0) {
        r.additive(true);
        r.fillRect({cx - R.carW * 0.3f, R.carY + R.carH * 0.5f, R.carW * 0.6f, R.carH * 0.7f * (0.7f + 0.3f * std::sin(m_time * 40.0f))}, {255, 150, 50, 130});
        r.additive(false);
    }
    // distance HUD
    r.text(std::to_string((int)m_dist) + " m", a.x + 20.0f, a.y + 14.0f, 26, Palette::Gold);
    r.text("COINS " + std::to_string(m_coins), a.x + 20.0f, a.y + 48.0f, 20, Palette::White);
    for (int i = 0; i < 3; ++i) {
        float x = a.x + a.w - 40.0f - (float)i * 36.0f, y = a.y + 30.0f;
        if (i < m_lives) r.fillCircle(x, y, 12, Neon::Red); else r.ring(x, y, 12, 3, {90, 80, 120, 255});
    }
}


// ===== LuckyLights.cpp =====

namespace {
constexpr float kLampTau = 6.2831853f;
Color hue(float h) {
    h = h - std::floor(h);
    float r = std::clamp(std::fabs(h * 6.0f - 3.0f) - 1.0f, 0.0f, 1.0f);
    float g = std::clamp(2.0f - std::fabs(h * 6.0f - 2.0f), 0.0f, 1.0f);
    float b = std::clamp(2.0f - std::fabs(h * 6.0f - 4.0f), 0.0f, 1.0f);
    return {(Uint8)(60 + 195 * r), (Uint8)(60 + 195 * g), (Uint8)(60 + 195 * b), 255};
}
}

int LuckyLights::runnerBulb() const {
    int b = (int)std::lround(m_pos) % m_n;
    return b < 0 ? b + m_n : b;
}

void LuckyLights::newRound() {
    m_n = bulbCount();
    m_seqLen = std::min(4, 1 + (m_round - 1) / 3);
    m_decoyCount = std::min(3, (m_round - 1) / 3);
    m_next = 1;
    std::array<bool, 16> used{};
    int rb = runnerBulb();
    used[(size_t)rb] = true;
    auto pick = [&]() {
        for (int tries = 0; tries < 60; ++tries) {
            int b = rndInt(m_n);
            bool ok = !used[(size_t)b];
            for (int d = 1; d <= 1 && ok; ++d) {
                if (used[(size_t)((b + d) % m_n)] || used[(size_t)((b - d + m_n) % m_n)]) ok = false;
            }
            if (ok) { used[(size_t)b] = true; return b; }
        }
        for (int b = 0; b < m_n; ++b) if (!used[(size_t)b]) { used[(size_t)b] = true; return b; }
        return 0;
    };
    for (int i = 0; i < m_seqLen; ++i) m_targets[(size_t)i] = pick();
    for (int i = 0; i < m_decoyCount; ++i) m_decoys[(size_t)i] = pick();
    m_timeMax = std::max(4.0f, 8.0f - 0.25f * (float)m_round);
    m_timeLeft = m_timeMax;
    m_flipT = 1.5f + rnd() * 2.0f;
}

void LuckyLights::onStart() {
    m_lives = 3; m_round = 1; m_streak = 0; m_pos = 0; m_dir = 1; m_n = 12; m_flash = 0;
    newRound();
}

void LuckyLights::loseLife(const char* msg, GameContext& c) {
    m_lives--;
    m_streak = 0;
    m_flash = 1; m_flashGood = false;
    addShake(12);
    c.audio.play(Sfx::Miss);
    popup(m_area.x + m_area.w * 0.5f, m_area.y + m_area.h * 0.12f, msg, Neon::Red, 34);
    if (m_lives <= 0) { finish(); return; }
    m_next = 1;
    m_timeLeft = m_timeMax;
}

void LuckyLights::onUpdate(float dt, const Pointer& p, GameContext& c) {
    m_flash = std::max(0.0f, m_flash - dt * 3.0f);
    float speed = std::min(11.0f, 4.5f + 0.6f * (float)m_round);
    m_pos += m_dir * speed * dt;
    if (m_pos < 0) m_pos += (float)m_n;
    if (m_pos >= (float)m_n) m_pos -= (float)m_n;
    if (m_round >= 4) {
        m_flipT -= dt;
        if (m_flipT <= 0) { m_dir = -m_dir; m_flipT = 1.5f + rnd() * 2.0f; c.audio.play(Sfx::Tick, 0.6f); }
    }
    m_timeLeft -= dt;
    if (m_timeLeft <= 0) { loseLife("TOO SLOW!", c); return; }
    if (!p.pressed) return;
    int b = runnerBulb();
    float ang = -kLampTau * 0.25f + kLampTau * (float)b / (float)m_n;
    float R = std::min(m_area.w, m_area.h) * 0.36f;
    float bx = m_area.x + m_area.w * 0.5f + std::cos(ang) * R, by = m_area.y + m_area.h * 0.5f + std::sin(ang) * R;
    if (b == m_targets[(size_t)(m_next - 1)]) {
        uint32_t pts = 100u + 20u * (uint32_t)std::min(m_streak, 20) + (uint32_t)(m_timeLeft * 5.0f);
        addScore(pts);
        m_streak++;
        m_flash = 1; m_flashGood = true;
        char buf[24]; std::snprintf(buf, sizeof buf, "+%u", pts);
        popup(bx, by - 30.0f, buf, Palette::Gold, 30);
        c.fx.emit(bx, by, 24, Palette::Gold, 300, 0.7f, 5);
        c.audio.play(noteSfx(2 + m_next));
        if (++m_next > m_seqLen) {
            uint32_t bonus = 50u * (uint32_t)m_seqLen;
            addScore(bonus);
            popup(m_area.x + m_area.w * 0.5f, m_area.y + m_area.h * 0.5f, ("ROUND CLEAR +" + std::to_string(bonus)).c_str(), Neon::Green, 34);
            c.audio.play(Sfx::Achievement);
            m_round++;
            newRound();
        }
    } else {
        bool decoy = false;
        for (int i = 0; i < m_decoyCount; ++i) if (b == m_decoys[(size_t)i]) decoy = true;
        loseLife(decoy ? "RED BULB!" : "MISSED!", c);
    }
}

void LuckyLights::onDraw(GameContext& c, const SDL_FRect& a) {
    Renderer& r = c.r;
    float cx = a.x + a.w * 0.5f, cy = a.y + a.h * 0.5f;
    float R = std::min(a.w, a.h) * 0.36f, br = std::max(14.0f, R * 0.11f);
    if (m_flash > 0) {
        r.additive(true);
        r.fillCircle(cx, cy, R * 1.2f, Neon::alpha(m_flashGood ? Neon::Green : Neon::Red, 40.0f * m_flash));
        r.additive(false);
    }
    r.ring(cx, cy, R, 3.0f, {60, 50, 110, 255});
    int rb = runnerBulb();
    for (int i = 0; i < m_n; ++i) {
        float ang = -kLampTau * 0.25f + kLampTau * (float)i / (float)m_n;
        float x = cx + std::cos(ang) * R, y = cy + std::sin(ang) * R;
        Color col = hue((float)i / (float)m_n);
        int tIdx = -1;
        for (int k = 0; k < m_seqLen; ++k) if (m_targets[(size_t)k] == i) tIdx = k;
        bool decoy = false;
        for (int k = 0; k < m_decoyCount; ++k) if (m_decoys[(size_t)k] == i) decoy = true;
        float lit = i == rb ? 1.0f : 0.0f;
        if (tIdx >= 0) {
            bool done = tIdx + 1 < m_next;
            Color tc = done ? Neon::Green : Palette::Gold;
            float pulse = tIdx + 1 == m_next ? 0.6f + 0.4f * std::sin(m_time * 8.0f) : 0.5f;
            r.additive(true);
            r.fillCircle(x, y, br * 2.0f, Neon::alpha(tc, 90.0f * pulse));
            r.additive(false);
            r.fillCircle(x, y, br * 1.35f, Neon::scale(tc, 0.35f + 0.65f * pulse));
            r.ring(x, y, br * 1.35f, 3, tc);
            r.textCentered(std::to_string(tIdx + 1), x, y - br * 0.55f, br * 1.1f, Palette::BgDark);
        } else if (decoy) {
            r.fillCircle(x, y, br * 1.1f, Neon::scale(Neon::Red, 0.6f));
            r.ring(x, y, br * 1.1f, 3, Neon::Red);
            r.textCentered("X", x, y - br * 0.5f, br, Palette::White);
        } else {
            r.fillCircle(x, y, br, Neon::scale(col, 0.30f));
        }
        if (lit > 0) {
            r.additive(true);
            r.fillCircle(x, y, br * 2.2f, {255, 255, 255, 90});
            r.additive(false);
            r.fillCircle(x, y, br * 0.8f, Palette::White);
        }
    }
    // comet trail
    float ang = -kLampTau * 0.25f + kLampTau * m_pos / (float)m_n;
    for (int k = 0; k < 6; ++k) {
        float a2 = ang - m_dir * (float)k * 0.10f;
        float f = 1.0f - (float)k / 6.0f;
        r.additive(true);
        r.fillCircle(cx + std::cos(a2) * R, cy + std::sin(a2) * R, br * 0.9f * f, {255, 255, 255, (Uint8)(140 * f)});
        r.additive(false);
    }
    std::string msg = "HIT  " + std::to_string(m_next) + "  OF  " + std::to_string(m_seqLen);
    r.textCentered(msg, cx, cy - 30.0f, fitText(msg.size(), R * 1.3f, 30.0f), Palette::White);
    r.textCentered("STREAK " + std::to_string(m_streak), cx, cy + 14.0f, 22, Palette::Gold);
    float k = std::clamp(m_timeLeft / m_timeMax, 0.0f, 1.0f);
    SDL_FRect tb{a.x + a.w * 0.3f, a.y + a.h - 26.0f, a.w * 0.4f, 12.0f};
    r.fillRect(tb, {40, 34, 80, 255});
    r.gradientRect({tb.x, tb.y, std::max(1.0f, tb.w * k), tb.h}, k > 0.3f ? Palette::Cyan : Neon::Red, Palette::Purple);
    r.strokeRect(tb, Palette::Cyan);
}


// ===== CasinoTableGames.cpp =====
// Ten casino-inspired, non-wagering skill and chance games. All scoring is
// arcade score only: there are no bets, cash-outs or real-money mechanics.
class CasinoTableGame final : public MiniGame {
public:
    explicit CasinoTableGame(int type) : m_type(std::clamp(type, 0, 9)) {}
    const char* name() const override { return kNames[m_type]; }
    const char* hint1() const override { return kHint1[m_type]; }
    const char* hint2() const override { return kHint2[m_type]; }
    std::string status() const override {
        return "ROUND " + std::to_string(m_round) + "   LIVES " + std::to_string(m_lives) +
               "   SCORE " + std::to_string(m_score);
    }
private:
    static constexpr const char* kNames[10] = {
        "BLACKJACK 21", "POKER DRAW", "ROULETTE", "BACCARAT", "DICE TABLE",
        "NEON SLOTS", "PRIZE WHEEL", "KENO 5", "HIGH OR LOW", "NEON PLINKO"
    };
    static constexpr const char* kHint1[10] = {
        "Tap HIT to draw or STAND to hold your total",
        "Select cards, then DRAW to improve your hand",
        "Predict RED, BLACK or GREEN before the wheel stops",
        "Choose PLAYER or BANKER, then reveal both hands",
        "Choose HIGH or LOW before the animated dice roll",
        "Tap each reel to stop it and reveal the symbol line",
        "Tap the wheel to stop the moving pointer",
        "Pick five numbers, then reveal the draw",
        "Predict if the next card is HIGHER or LOWER",
        "Tap DROP and watch the ball bounce through the board"
    };
    static constexpr const char* kHint2[10] = {
        "Reach 21 without going over. No wagering.",
        "Pairs, three of a kind and better score more.",
        "This is a score challenge only. No betting.",
        "Compare hand totals. Closest to nine wins.",
        "Seven or higher counts as HIGH.",
        "Matching symbols earn combo score. No credits wagered.",
        "Land on a bright segment for a score bonus.",
        "Match drawn numbers for a bigger score.",
        "Ace is low here. Ties give a small bonus.",
        "Aim for the center lanes for a higher score."
    };
    void onStart() override {
        m_round=1; m_lives=3; m_stage=0; m_timer=0; m_flash=0;
        m_total=0; m_player=0; m_dealer=0; m_choice=-1; m_stopped=0;
        m_selected.fill(false); m_cards.fill(0); m_drawn.fill(0);
        m_ballY=0; m_ballX=0.5f; m_ballV=0; m_wheelAngle=0; m_reel.fill(0);
        setupRound();
    }
    int cardValue() { return 1 + rndInt(13); }
    int blackjackValue(int c) const { return c > 10 ? 10 : c; }
    void setupRound() {
        m_stage=0; m_timer=0; m_choice=-1; m_stopped=0; m_selected.fill(false); m_reelStop.fill(false);
        m_total=0; m_player=0; m_dealer=0; m_flash=0;
        for(int i=0;i<5;++i){m_cards[i]=cardValue();m_drawn[i]=cardValue();}
        for(int i=0;i<3;++i)m_reel[i]=rndInt(6);
        m_ballY=0; m_ballX=0.5f; m_ballV=0;
        if(m_type==0){m_total=blackjackValue(cardValue())+blackjackValue(cardValue());m_dealer=blackjackValue(cardValue())+blackjackValue(cardValue());}
        if(m_type==3){m_player=(cardValue()%10)+(cardValue()%10);m_dealer=(cardValue()%10)+(cardValue()%10);m_player%=10;m_dealer%=10;}
        if(m_type==8)m_current=cardValue();
        if(m_type==6)m_wheelAngle=0;
    }
    void awardRound(int points, bool good, GameContext& c, const char* msg) {
        if(good){addScore((uint32_t)std::max(0,points));c.audio.play(Sfx::Coin);c.fx.emit(m_area.x+m_area.w*.5f,m_area.y+m_area.h*.48f,30,Gold,260,0.8f,4);popup(m_area.x+m_area.w*.5f,m_area.y+m_area.h*.18f,msg,Gold,34);}
        else {--m_lives;c.audio.play(Sfx::Miss);addShake(8);popup(m_area.x+m_area.w*.5f,m_area.y+m_area.h*.18f,msg,Red,32);}
        m_stage=2;m_timer=0;
        if(m_lives<=0)finish();
    }
    void nextRound() {
        if(m_round>=10){finish();return;}
        ++m_round;setupRound();
    }
    bool inside(float x,float y,float rx,float ry,float rw,float rh) const {
        return x>=rx&&x<=rx+rw&&y>=ry&&y<=ry+rh;
    }
    void onUpdate(float dt,const Pointer& p,GameContext& c) override {
        m_flash=std::max(0.0f,m_flash-dt*2.5f);
        m_timer+=dt;
        const float x=p.x,y=p.y, left=m_area.x, top=m_area.y, w=m_area.w,h=m_area.h;
        const float cx=left+w*.5f;
        if(m_stage==2){if(m_timer>1.25f)nextRound();return;}
        if(m_type==6&&m_stage==0)m_wheelAngle+=dt*(2.0f+std::min(8.0f,m_timer*.45f));
        if(m_type==2&&m_stage==1&&m_timer>1.55f){
            int landed=m_result%3;
            bool win=m_choice==landed;
            awardRound(win?260:0,win,c,win?"COLOR MATCH!":"WRONG COLOR");
            return;
        }
        if(m_type==9&&m_stage==1){
            m_ballY+=dt*.72f;
            m_ballX+=std::sin(m_timer*7.0f)*dt*.12f;
            m_ballX=std::clamp(m_ballX,.08f,.92f);
            if(m_ballY>=1.0f){
                int slot=std::clamp((int)(m_ballX*7.0f),0,6);
                const int values[7]={40,70,110,180,110,70,40};
                awardRound(values[slot],slot>=2&&slot<=4,c,slot>=2&&slot<=4?"CENTER DROP!":"OUTER SLOT");
            }
            return;
        }
        if(!p.pressed)return;
        if(m_type==0){
            if(inside(x,y,left,top+h*.70f,w*.48f,h*.25f)){
                m_total+=blackjackValue(cardValue());m_flash=1;
                if(m_total>21)awardRound(0,false,c,"BUST!");
                else {c.audio.play(Sfx::Select);popup(cx,top+h*.2f,"CARD DRAWN",Cyan,26);}
            } else if(inside(x,y,left+w*.52f,top+h*.70f,w*.48f,h*.25f)){
                int dealer=m_dealer;while(dealer<17)dealer+=blackjackValue(cardValue());
                bool win=m_total<=21&&(dealer>21||m_total>=dealer);
                awardRound(win?220+(m_total==21?100:0):0,win, c,win?"BLACKJACK WIN":"DEALER WINS");
            }
        } else if(m_type==1){
            if(y<top+h*.65f){
                int i=std::clamp((int)((x-left)/std::max(1.0f,w/5.0f)),0,4);
                m_selected[i]=!m_selected[i];c.audio.play(Sfx::Select);m_flash=1;
            }else{
                int counts[14]={};int pairs=0,three=0,four=0;
                for(int i=0;i<5;++i){int v=m_selected[i]?m_drawn[i]:m_cards[i];++counts[v];}
                for(int v=1;v<=13;++v){if(counts[v]==2)++pairs;if(counts[v]==3)++three;if(counts[v]==4)++four;}
                bool good=pairs>0||three>0||four>0;
                int pts=four?650:three?400:pairs>=2?300:pairs?160:35;
                awardRound(pts,good||m_round%3==0,c, four?"FOUR KIND!":three?"THREE KIND!":pairs>=2?"TWO PAIR":pairs?"PAIR!":"HIGH CARD");
            }
        } else if(m_type==2){
            if(y<top+h*.57f){m_choice=std::clamp((int)(((x-left)/std::max(1.0f,w))*3.0f),0,2);c.audio.play(Sfx::Select);}
            else if(m_choice>=0){m_stage=1;m_timer=0;m_result=rndInt(38);m_flash=1;}
        } else if(m_type==3){
            if(y<top+h*.62f)m_choice=x<cx?0:1;
            else if(m_choice>=0){int a=m_player%10,b=m_dealer%10;bool win=m_choice==0?a>b:a<b;bool tie=a==b;awardRound(tie?70:(win?230:0),win||tie,c,tie?"TIE ROUND":win?"CORRECT PICK":"WRONG PICK");}
        } else if(m_type==4){
            if(y<top+h*.62f)m_choice=x<cx?0:1;
            else if(m_choice>=0){int a=1+rndInt(6),b=1+rndInt(6),sum=a+b;bool win=m_choice==(sum>=7?1:0);m_dieA=a;m_dieB=b;awardRound(win?190+sum*8:0,win,c,win?"DICE MASTER":"NOT THIS TIME");}
        } else if(m_type==5){
            if(y>top+h*.26f&&y<top+h*.72f&&m_stopped<3){int i=std::clamp((int)((x-left)/std::max(1.0f,w/3.0f)),0,2);m_reel[i]=rndInt(6);m_reelStop[i]=true;++m_stopped;c.audio.play(Sfx::Select);m_flash=1;}
            if(y>=top+h*.72f&&m_stopped>=3){bool all=m_reel[0]==m_reel[1]&&m_reel[1]==m_reel[2];bool pair=m_reel[0]==m_reel[1]||m_reel[1]==m_reel[2]||m_reel[0]==m_reel[2];awardRound(all?500:pair?220:0,all||pair,c,all?"TRIPLE MATCH!":pair?"DOUBLE MATCH":"NO MATCH");}
        } else if(m_type==6){
            if(m_stage==0){m_stage=1;m_timer=0;int seg=((int)(m_wheelAngle*3.0f))%8;m_result=(seg+8)%8;bool win=m_result==1||m_result==2||m_result==5||m_result==6;awardRound(win?250:0,win,c,win?"LUCKY LANDING":"TRY AGAIN");}
        } else if(m_type==7){
            if(y<top+h*.72f){int col=std::clamp((int)((x-left)/std::max(1.0f,w/5.0f)),0,4);int row=std::clamp((int)(((y-top-h*.12f)/(h*.55f))*4),0,3);int n=row*5+col+1;if(n>=1&&n<=20){m_selected[n-1]=!m_selected[n-1];int count=0;for(bool v:m_selected)if(v)++count;if(count>5)m_selected[n-1]=false;}}
            else {int hits=0;for(int i=0;i<5;++i){int n=1+rndInt(20);if(m_selected[n-1])++hits;}awardRound(hits*110,hits>=1,c,hits>=3?"KENO HOT STREAK":hits?"NUMBERS HIT":"NO MATCH");}
        } else if(m_type==8){
            if(y<top+h*.66f){m_choice=x<cx?0:1;int next=cardValue();bool higher=next>m_current,lower=next<m_current;bool win=(m_choice==1&&higher)||(m_choice==0&&lower);bool tie=next==m_current;m_current=next;awardRound(tie?60:(win?180:0),win||tie,c,win?"GOOD READ":tie?"PUSH":"WRONG CALL");}
        } else if(m_type==9){
            if(m_stage==0){m_stage=1;m_timer=0;m_ballY=.02f;m_ballX=std::clamp((x-left)/std::max(1.0f,w),.08f,.92f);m_ballV=(rnd()-.5f)*.35f;c.audio.play(Sfx::Whoosh);}
        }
    }
    void drawCard(Renderer& r,float x,float y,float w,float h,int value,bool selected,float t) {
        float flip=std::fabs(std::sin(t*2.0f));float cw=w*(.82f+.18f*flip);
        SDL_FRect q{x+(w-cw)*.5f,y,cw,h};
        r.gradientRect(q,selected?Color{255,244,200,255}:Color{248,249,255,255},selected?Color{255,205,95,255}:Color{190,205,230,255});
        r.glowRect(q,selected?Gold:Cyan,selected?1.0f:.25f);r.strokeRect(q,selected?Gold:Color{80,105,145,255});
        if(flip>.22f){const char* suits[4]={"♠","♥","♦","♣"};int v=std::clamp(value,1,13);char label[8];std::snprintf(label,sizeof label,"%s",v==1?"A":v==11?"J":v==12?"Q":v==13?"K":std::to_string(v).c_str());Color ink=(v%2)?Red:Color{25,35,60,255};r.text(label,q.x+7,q.y+8,19,ink);r.textCentered(suits[(value+1)%4],q.x+q.w*.5f,q.y+q.h*.38f,26,ink);r.textCentered(label,q.x+q.w*.5f,q.y+q.h*.64f,20,ink);}
    }
    void button(Renderer& r,const SDL_FRect& a,float x,float y,float w,float h,const char* label,Color col) {
        SDL_FRect b{x,y,w,h};r.gradientRect(b,Color{23,30,60,245},Color{7,10,27,250});r.glowRect(b,col,.8f);r.strokeRect(b,col);r.textCentered(label,x+w*.5f,y+h*.5f-12,22,White,.3f);
    }
    void onDraw(GameContext& c,const SDL_FRect& a) override {
        Renderer& r=c.r;const float cx=a.x+a.w*.5f, y=a.y, w=a.w,h=a.h;
        const Color felt{5,48,43,255},felt2{8,75,61,255};
        r.gradientRect({a.x+5,y+5,w-10,h-10},felt,felt2);
        r.glowRect({a.x+8,y+8,w-16,h-16},Gold,.22f);r.strokeRect({a.x+8,y+8,w-16,h-16},Color{205,157,65,255});
        for(int i=0;i<18;++i){float px=a.x+std::fmod(i*83.0f+m_time*17.0f,w);float py=y+24.0f+std::fmod(i*47.0f,h-48.0f);r.fillCircle(px,py,1.6f,Color{90,180,145,75});}
        r.textCentered(kNames[m_type],cx,y+24,fitText(std::strlen(kNames[m_type]),w*.8f,28),Gold,.5f);
        if(m_type==0){
            r.textCentered("YOUR HAND",cx,y+h*.18f,19,Cyan);
            for(int i=0;i<2;++i)drawCard(r,cx-85+i*90,y+h*.25f,78,112,(i==0?m_total%13+1:m_dealer%13+1),false,m_time+i);
            r.textCentered("TOTAL  "+std::to_string(m_total),cx,y+h*.53f,26,White,.3f);
            button(r,a,a.x+12,y+h*.73f,w*.46f,h*.18f,"HIT",Cyan);button(r,a,cx+5,y+h*.73f,w*.46f,h*.18f,"STAND",Gold);
        } else if(m_type==1){
            for(int i=0;i<5;++i)drawCard(r,a.x+8+i*(w-16)/5.0f,y+h*.28f,(w-30)/5.0f,h*.32f,m_cards[i],m_selected[i],m_time+i*.2f);
            r.textCentered("TAP CARDS TO HOLD",cx,y+h*.65f,18,White);
            button(r,a,a.x+w*.22f,y+h*.75f,w*.56f,h*.15f,"DRAW HAND",Gold);
        } else if(m_type==2){
            const Color colors[3]={Red,Color{22,25,38,255},Color{25,155,95,255}};
            const char* labels[3]={"RED","BLACK","GREEN"};
            for(int i=0;i<3;++i){float bw=(w-48)/3.0f;SDL_FRect b{a.x+12+i*(bw+12),y+h*.28f,bw,h*.22f};r.fillRect(b,colors[i]);r.strokeRect(b,m_choice==i?Gold:White);r.textCentered(labels[i],b.x+b.w*.5f,b.y+b.h*.5f-10,19,White);}
            if(m_stage==1){r.fillCircle(cx,y+h*.58f,42,Gold);r.ring(cx,y+h*.58f,47,5,White);for(int i=0;i<12;++i){float an=m_time*9+i*6.28318f/12;r.thickLine(cx+std::cos(an)*48,y+h*.58f+std::sin(an)*48,cx+std::cos(an)*75,y+h*.58f+std::sin(an)*75,3,Gold);}}
            button(r,a,a.x+w*.25f,y+h*.68f,w*.5f,h*.17f,"SPIN",Gold);
        } else if(m_type==3){
            r.textCentered("PICK THE WINNING HAND",cx,y+h*.20f,19,White);
            button(r,a,a.x+12,y+h*.34f,w*.44f,h*.22f,"PLAYER",Cyan);button(r,a,cx+4,y+h*.34f,w*.44f,h*.22f,"BANKER",Purple);
            r.textCentered("PLAYER  "+std::to_string(m_player%10)+"     BANKER  "+std::to_string(m_dealer%10),cx,y+h*.64f,23,Gold);
            button(r,a,a.x+w*.25f,y+h*.74f,w*.5f,h*.14f,"REVEAL",Gold);
        } else if(m_type==4){
            r.textCentered("PREDICT THE DICE TOTAL",cx,y+h*.20f,19,White);
            button(r,a,a.x+12,y+h*.32f,w*.44f,h*.2f,"LOW  2 TO 6",Cyan);button(r,a,cx+4,y+h*.32f,w*.44f,h*.2f,"HIGH  7 TO 12",Purple);
            for(int i=0;i<2;++i){float dx=cx+(i?42:-42),dy=y+h*.62f;r.fillRect({dx-29,dy-29,58,58},Color{245,245,255,255});r.strokeRect({dx-29,dy-29,58,58},Gold);int v=i?m_dieB:m_dieA;for(int d=0;d<v;++d)r.fillCircle(dx-12+(d%3)*12,dy-12+(d/3)*12,3,Color{20,30,50,255});}
            button(r,a,a.x+w*.25f,y+h*.76f,w*.5f,h*.13f,"ROLL DICE",Gold);
        } else if(m_type==5){
            const char* sym[6]={"7","★","◆","●","♠","♥"};for(int i=0;i<3;++i){float rw=w*.27f;SDL_FRect q{cx-w*.42f+i*(rw+8),y+h*.32f,rw,h*.32f};r.gradientRect(q,Color{245,247,255,255},Color{155,175,215,255});r.glowRect(q,Gold,.65f);r.strokeRect(q,Gold);r.textCentered(sym[m_reel[i]],q.x+q.w*.5f,q.y+q.h*.5f-22,38,Color{20,30,55,255},.3f);if(m_reelStop[i])r.ring(q.x+q.w*.5f,q.y+q.h*.5f, q.w*.43f,3,Cyan);}
            r.textCentered("TAP EACH REEL TO STOP",cx,y+h*.70f,18,White);button(r,a,a.x+w*.25f,y+h*.78f,w*.5f,h*.12f,"CHECK LINE",Gold);
        } else if(m_type==6){
            r.fillCircle(cx,y+h*.53f,std::min(w*.25f,h*.32f),Color{18,26,48,255});r.ring(cx,y+h*.53f,std::min(w*.25f,h*.32f),8,Gold);
            for(int i=0;i<8;++i){float an=m_wheelAngle+i*6.28318f/8;r.thickLine(cx,y+h*.53f,cx+std::cos(an)*std::min(w*.24f,h*.30f),y+h*.53f+std::sin(an)*std::min(w*.24f,h*.30f),5,(i%2)?Cyan:Purple);r.fillCircle(cx+std::cos(an)*std::min(w*.19f,h*.24f),y+h*.53f+std::sin(an)*std::min(w*.19f,h*.24f),12,(i%2)?Gold:Red);}
            r.fillCircle(cx,y+h*.53f,18,White);r.textCentered("TAP TO STOP",cx,y+h*.86f,22,Gold,.4f);
        } else if(m_type==7){
            for(int i=0;i<20;++i){int col=i%5,row=i/5;float bw=(w-54)/5.0f,bh=h*.105f;SDL_FRect q{a.x+8+col*(bw+8),y+h*.20f+row*(bh+7),bw,bh};bool sel=m_selected[i];r.fillRect(q,sel?Color{190,130,35,255}:Color{18,35,55,255});r.glowRect(q,sel?Gold:Cyan,sel?.8f:.2f);r.strokeRect(q,sel?Gold:Cyan);r.textCentered(std::to_string(i+1),q.x+q.w*.5f,q.y+q.h*.5f-9,18,White);}
            button(r,a,a.x+w*.25f,y+h*.77f,w*.5f,h*.14f,"DRAW NUMBERS",Gold);
        } else if(m_type==8){
            drawCard(r,cx-48,y+h*.28f,96,h*.36f,m_current,false,m_time);
            r.textCentered("NEXT CARD?",cx,y+h*.19f,19,White);
            button(r,a,a.x+12,y+h*.72f,w*.44f,h*.17f,"LOWER",Cyan);button(r,a,cx+4,y+h*.72f,w*.44f,h*.17f,"HIGHER",Gold);
        } else if(m_type==9){
            float bx=a.x+w*.5f, topY=y+h*.20f, boardH=h*.56f;
            for(int row=0;row<6;++row)for(int col=0;col<=row;++col){float px=bx+(col-row*.5f)*w*.105f,py=topY+row*boardH/6.0f;r.fillCircle(px,py,5,Cyan);r.glowRect({px-5,py-5,10,10},Cyan,.35f);}
            for(int i=0;i<7;++i){float sw=w*.105f;r.fillRect({bx+(i-3.5f)*sw,y+h*.80f,sw-2,h*.08f},i>=2&&i<=4?Gold:Purple);}
            if(m_stage==1){float px=a.x+m_ballX*w,py=topY+m_ballY*boardH;r.fillCircle(px,py,12,Gold);r.ring(px,py,16,3,White);}
            else {r.fillCircle(bx,y+h*.12f,13,Gold);button(r,a,a.x+w*.25f,y+h*.68f,w*.5f,h*.14f,"DROP BALL",Gold);}
        }
        if(m_stage==2)r.textCentered("ROUND COMPLETE",cx,y+h*.93f,17,Gold,.4f);
        r.textCentered("ARCADE SCORE ONLY  •  NO WAGERS",cx,y+h-24,13,Color{185,215,205,255});
    }
    static constexpr Color Gold{255,205,70,255};
    static constexpr Color Cyan{0,240,255,255};
    static constexpr Color Purple{170,70,255,255};
    static constexpr Color White{235,240,255,255};
    static constexpr Color Red{255,70,100,255};
    int m_type=0,m_round=1,m_lives=3,m_stage=0,m_total=0,m_dealer=0,m_player=0,m_choice=-1,m_result=0,m_stopped=0,m_current=7,m_dieA=1,m_dieB=1;
    float m_timer=0,m_flash=0,m_ballY=0,m_ballX=.5f,m_ballV=0,m_wheelAngle=0;
    std::array<bool,5> m_selected{};
    std::array<int,5> m_cards{},m_drawn{};
    std::array<int,3> m_reel{};
    std::array<bool,3> m_reelStop{};
};

// ===== GameManager.cpp =====

namespace {
const char* kGameNames[kGameCount] = {"BLACKJACK 21", "POKER DRAW", "ROULETTE", "BACCARAT", "DICE TABLE",
                                      "NEON SLOTS", "PRIZE WHEEL", "KENO 5", "HIGH OR LOW", "NEON PLINKO"};
constexpr float kHud = 72.0f;

std::unique_ptr<MiniGame> makeGame(int i) {
    if (i < 0 || i >= kGameCount) return nullptr;
    return std::make_unique<CasinoTableGame>(i);
}
}  // namespace

const char* GameManager::gameName(int i) { return (i >= 0 && i < kGameCount) ? kGameNames[i] : ""; }
bool GameManager::isImplemented(int i) { return i >= 0 && i < kGameCount; }

SDL_FRect GameManager::playArea() const {
    return {m_safe.x + 8.0f, m_safe.y + kHud, m_safe.w - 16.0f, m_safe.h - kHud - 8.0f};
}

bool GameManager::launch(int index) {
    auto g = makeGame(index);
    if (!g) return false;
    m_game = std::move(g);
    m_index = index;
    m_save.data.lastGame = (uint8_t)index;
    m_save.markDirty();
    restart();
    return true;
}

void GameManager::restart() {
    m_game->start();
    m_audio.setMusic(!m_game->silencesMusic(), true);
    m_state = State::Ready;
    m_stateTime = 0;
    m_res = Results{};
    m_shown = 0; m_pop = 0; m_prevScore = 0; m_lastNum = 4;
}

void GameManager::layout(const SDL_FRect& s) {
    m_safe = s;
    float cx = s.x + s.w * 0.5f, cy = s.y + s.h * 0.5f;
    m_pauseBtn.setRect({s.x + s.w - 80.0f, s.y + 4.0f, 72, 64});
    m_pauseBtn.setLabelSize(28);
    float bw = std::min(380.0f, s.w - 40.0f);
    m_resumeBtn.setRect({cx - bw * 0.5f, cy - 70.0f, bw, 72});
    m_restartBtn.setRect({cx - bw * 0.5f, cy + 18.0f, bw, 72});
    m_quitBtn.setRect({cx - bw * 0.5f, cy + 106.0f, bw, 72});
    float hw = std::min(260.0f, (s.w - 60.0f) * 0.5f);
    m_againBtn.setRect({cx - hw - 10.0f, cy + 96.0f, hw, 76});
    m_menuBtn.setRect({cx + 10.0f, cy + 96.0f, hw, 76});
    for (Button* b : {&m_resumeBtn, &m_restartBtn, &m_quitBtn, &m_againBtn, &m_menuBtn}) b->setLabelSize(28);
}

void GameManager::pause() {
    if (m_state == State::Playing) { m_state = State::Paused; m_stateTime = 0; }
}

namespace {
uint32_t s6day(){std::time_t t=std::time(nullptr);return t>0?(uint32_t)(t/86400):0u;}
void s6refresh(SaveData& d){uint32_t day=s6day(),week=day/7;if(d.dailyStamp!=day){d.dailyStamp=day;d.dailyProgress=0;d.dailyClaimed=0;}if(d.weeklyStamp!=week){d.weeklyStamp=week;d.weeklyProgress=0;d.weeklyClaimed=0;}}
void s6unlock(SaveData& d,int id,uint32_t reward){uint32_t b=1u<<id;if(!(d.achievements&b)){d.achievements|=b;d.credits+=reward;}}
void s6achieve(SaveData& d){uint32_t runs=0,unique=0;for(int i=0;i<10;++i){runs+=d.gamesPlayed[i];if(d.gamesPlayed[i])++unique;}
 if(runs>=1)s6unlock(d,0,20);if(runs>=10)s6unlock(d,1,50);if(runs>=50)s6unlock(d,2,100);if(d.totalScore>=1000)s6unlock(d,3,50);if(d.totalScore>=10000)s6unlock(d,4,150);
 if(d.level>=5)s6unlock(d,5,100);if(d.level>=10)s6unlock(d,6,250);if(d.launches>=10)s6unlock(d,7,75);if(d.playTimeSec>=3600)s6unlock(d,8,150);if(unique>=10)s6unlock(d,9,300);
 if(d.level>=3)d.themes|=2;if(d.level>=5)d.themes|=4;if(d.level>=10)d.themes|=8;if(d.totalScore>=1000)d.backgrounds|=2;if(d.totalScore>=5000)d.backgrounds|=4;if(d.totalScore>=15000)d.backgrounds|=8;}
}
void GameManager::finishRun() {
    SaveData& d = m_save.data;
    uint32_t sc = m_game->score();
    s6refresh(d);
    int i = m_index;
    m_res = Results{};
    m_res.newBest = sc > d.highScores[i];
    if (m_res.newBest) d.highScores[i] = sc;
    m_res.best = d.highScores[i];
    d.gamesPlayed[i]++;
    d.totalScore += sc;
    d.dailyProgress=std::min(3u,d.dailyProgress+1u);d.weeklyProgress=std::min(10000u,d.weeklyProgress+sc);
    m_res.xp = 10u + std::min(sc / 20u, 150u);
    m_res.credits = 5u + std::min(sc / 40u, 100u);
    d.xp += m_res.xp;
    d.credits += m_res.credits;
    while (d.xp >= xpForNextLevel(d.level) && d.level < 999) {
        d.xp -= xpForNextLevel(d.level);
        d.level++;
        d.credits += 25;
        m_res.leveled = true;
    }
    m_res.level = d.level;
    s6achieve(d);m_save.markDirty();m_save.save();
    m_audio.setMusic(true, false);
    if (m_res.newBest) { m_audio.play(Sfx::NewBest); m_fx.confetti(m_r.width(), 90); }
    else m_audio.play(Sfx::GameOver);
    if (m_res.leveled) m_audio.playDelayed(Sfx::LevelUp, 1.0f, 1.3f);
    m_state = State::Over;
    m_stateTime = 0;
}

bool GameManager::update(float dt, const Pointer& p, bool back) {
    if (!m_game) return true;
    m_time += dt;
    m_stateTime += dt;
    GameContext ctx{m_r, m_audio, m_fx};
    switch (m_state) {
    case State::Ready:
        if (back) { m_audio.setMusic(true, false); return true; }
        if (m_stateTime > 0.35f && p.pressed) { m_state = State::Countdown; m_stateTime = 0; m_lastNum = 4; m_audio.play(Sfx::Whoosh); }
        break;
    case State::Countdown: {
        if (back) { m_state = State::Ready; m_stateTime = 0.35f; break; }
        int num = 3 - (int)(m_stateTime / 0.7f);
        if (num != m_lastNum) { m_lastNum = num; m_audio.play(num > 0 ? Sfx::Tick : Sfx::Start); }
        if (m_stateTime >= 2.8f) { m_state = State::Playing; m_stateTime = 0; }
        break;
    }
    case State::Playing: {
        if (m_pauseBtn.update(p, dt) || back) { m_audio.play(Sfx::Click); pause(); break; }
        Pointer gp = p;
        const SDL_FRect& pr = m_pauseBtn.rect();
        if (p.x >= pr.x - 8 && p.y <= pr.y + pr.h + 8 && p.x <= pr.x + pr.w + 8) { gp.pressed = false; gp.down = false; }
        m_game->tick(dt, gp, ctx, playArea());
        uint32_t sc = m_game->score();
        if (sc > m_prevScore) { m_pop = 1.0f; m_prevScore = sc; }
        m_pop = std::max(0.0f, m_pop - dt * 5.0f);
        m_shown += ((float)sc - m_shown) * std::min(1.0f, dt * 12.0f);
        if (std::fabs((float)sc - m_shown) < 0.5f) m_shown = (float)sc;
        if (m_game->isOver()) finishRun();
        break;
    }
    case State::Paused:
        if (m_resumeBtn.update(p, dt) || back) { m_audio.play(Sfx::Select); m_state = State::Playing; }
        else if (m_restartBtn.update(p, dt)) { m_audio.play(Sfx::Select); restart(); }
        else if (m_quitBtn.update(p, dt)) { m_audio.setMusic(true, false); m_audio.play(Sfx::Back); return true; }
        break;
    case State::Over:
        if (m_stateTime < 0.6f) break;
        if (m_againBtn.update(p, dt)) { m_audio.play(Sfx::Select); restart(); }
        else if (m_menuBtn.update(p, dt) || back) { m_audio.setMusic(true, false); m_audio.play(Sfx::Back); return true; }
        break;
    }
    return false;
}

void GameManager::dim(float a) {
    m_r.fillRect({0, 0, m_r.width(), m_r.height()}, {0, 0, 8, (Uint8)(200.0f * std::min(1.0f, a))});
}

void GameManager::draw(float time) {
    if (!m_game) return;
    GameContext ctx{m_r, m_audio, m_fx};
    SDL_FRect pa = playArea();
    float sh = m_game->shake();
    SDL_FRect shaken = pa;
    if (sh > 0.01f && m_state == State::Playing) {
        shaken.x += std::sin(time * 90.0f) * sh;
        shaken.y += std::cos(time * 77.0f) * sh;
    }
    m_game->render(ctx, shaken);

    const SDL_FRect& s = m_safe;
    float cx = s.x + s.w * 0.5f, cy = s.y + s.h * 0.5f;
    // HUD
    m_r.gradientRect({s.x, s.y, s.w, kHud}, {10, 6, 28, 230}, {10, 6, 28, 0});
    std::string nm = m_game->name();
    m_r.text(nm, s.x + 20.0f, s.y + 12.0f, fitText(nm.size(), s.w * 0.28f, 22.0f), Palette::Cyan);
    m_r.text(m_game->status(), s.x + 20.0f, s.y + 42.0f, fitText(m_game->status().size(), s.w * 0.30f, 18.0f), Palette::White);
    m_r.textCentered("SCORE", cx, s.y + 6.0f, 16, {160, 150, 200, 255});
    {
        float pop = 1.0f + 0.25f * m_pop, sz = 36.0f * pop;
        std::string sc = std::to_string((uint32_t)std::lround(m_shown));
        m_r.textCentered(sc, cx, s.y + 26.0f - (sz - 36.0f) * 0.5f, sz, Palette::Gold, 0.8f + m_pop);
    }
    std::string best = "BEST " + std::to_string(std::max(m_save.data.highScores[m_index], m_game->score()));
    m_r.text(best, s.x + s.w - 96.0f - m_r.textWidth(best, 20), s.y + 26.0f, 20, Palette::Purple);
    m_pauseBtn.draw(m_r, 1.0f, time);

    if (m_state == State::Countdown) {
        dim(0.35f);
        int num = 3 - (int)(m_stateTime / 0.7f);
        float local = std::fmod(m_stateTime, 0.7f);
        float k = easeOutBack(std::min(1.0f, local * 4.0f));
        std::string t = num > 0 ? std::to_string(num) : "GO!";
        float sz = 150.0f * (0.5f + 0.5f * k);
        m_r.textCentered(t, cx, cy - sz * 0.45f, sz, num > 0 ? Palette::Cyan : Palette::Gold, 2.0f);
        m_r.ring(cx, cy, 120.0f + local * 160.0f, 4.0f, Neon::alpha(num > 0 ? Palette::Cyan : Palette::Gold, 200.0f * (1.0f - local / 0.7f)));
    } else if (m_state == State::Ready) {
        dim(m_stateTime * 4.0f);
        float k = easeOutCubic(std::min(1.0f, m_stateTime * 2.5f));
        float w = s.w - 40.0f;
        m_r.textCentered(nm, cx, cy - 110.0f - (1 - k) * 30.0f, fitText(nm.size(), w, 52.0f), Palette::Cyan, 1.2f);
        std::string h1 = m_game->hint1(), h2 = m_game->hint2();
        m_r.textCentered(h1, cx, cy - 30.0f, fitText(h1.size(), w, 24.0f), Palette::White);
        m_r.textCentered(h2, cx, cy + 6.0f, fitText(h2.size(), w, 24.0f), Palette::White);
        m_r.textCentered("PERSONAL BEST " + std::to_string(m_save.data.highScores[m_index]), cx, cy + 56.0f, 22, Palette::Purple);
        float blink = 0.55f + 0.45f * std::sin(time * 5.0f);
        m_r.textCentered("TAP TO START", cx, cy + 100.0f, 32, {255, 205, 70, (Uint8)(255 * blink)});
    } else if (m_state == State::Paused) {
        dim(1.0f);
        m_r.textCentered("PAUSED", cx, cy - 150.0f, 52, Palette::Cyan, 1.2f);
        m_resumeBtn.draw(m_r, 1.0f, time);
        m_restartBtn.draw(m_r, 1.0f, time);
        m_quitBtn.draw(m_r, 1.0f, time);
    } else if (m_state == State::Over) {
        dim(m_stateTime * 3.0f);
        float k = easeOutBack(std::min(1.0f, m_stateTime * 2.0f));
        m_r.textCentered("GAME OVER", cx, cy - 190.0f * k - 10.0f * (1 - k), 52, Neon::Magenta, 1.4f);
        {
            float roll = easeOutCubic(std::min(1.0f, m_stateTime / 1.0f));
            m_r.textCentered(std::to_string((uint32_t)((float)m_game->score() * roll)), cx, cy - 130.0f, 64, Palette::Gold, 1.2f);
        }
        if (m_res.newBest) {
            float p = 0.6f + 0.4f * std::sin(time * 8.0f);
            m_r.textCentered("NEW PERSONAL BEST!", cx, cy - 56.0f, 28, {255, 205, 70, (Uint8)(255 * p)});
        } else {
            m_r.textCentered("BEST " + std::to_string(m_res.best), cx, cy - 56.0f, 26, Palette::Purple);
        }
        m_r.textCentered("+" + std::to_string(m_res.xp) + " XP     +" + std::to_string(m_res.credits) + " CREDITS", cx, cy - 12.0f, 24, Palette::Cyan);
        if (m_res.leveled) m_r.textCentered("LEVEL UP! NOW LEVEL " + std::to_string(m_res.level) + "  (+25 CREDITS)", cx, cy + 28.0f, 24, Neon::Green);
        if (m_stateTime >= 0.6f) { m_againBtn.draw(m_r, 1.0f, time); m_menuBtn.draw(m_r, 1.0f, time); }
    }
}


// ===== Game.cpp =====

namespace {
const char* kNames[7] = {"PLAY", "GAME COLLECTION", "DAILY CHALLENGES", "ACHIEVEMENTS", "STATISTICS", "PROFILE", "SETTINGS"};
const char* kStage[7] = {"", "", "Challenges: Stage 6", "Achievements: Stage 6", "Statistics: Stage 6", "", ""};
}

Game::~Game() { m_save.saveIfDirty(); }

bool Game::init() {
    SDL_SetHint(SDL_HINT_ORIENTATIONS, "LandscapeLeft LandscapeRight");
    SDL_SetHint(SDL_HINT_TOUCH_MOUSE_EVENTS, "0");   // no synthetic mouse from touch -> no double taps
    if (!m_renderer.init("Neon Arcade Deluxe", 1600, 720)) return false;

    m_save.load();
    m_save.data.launches++;
    s6achieve(m_save.data);
    m_save.markDirty();
    m_save.saveIfDirty();

    m_audio.init();
    const Color accents[7] = {Palette::Gold, Palette::Cyan, Palette::Purple, Palette::Gold, Palette::Cyan, Palette::Purple, Palette::Cyan};
    for (int i = 0; i < 7; ++i) m_menu.emplace_back(kNames[i], accents[i]);
    for (int i = 0; i < kGameCount; ++i) m_cards.emplace_back("", GameManager::isImplemented(i) ? Palette::Cyan : Color{90, 80, 130, 255});
    m_sliders.emplace_back("MASTER VOLUME", Palette::Cyan, 0.8f);
    m_sliders.emplace_back("MUSIC VOLUME", Palette::Purple, 0.6f);
    m_sliders.emplace_back("EFFECTS VOLUME", Palette::Gold, 0.8f);
    Uint32 seed = 987654321u;
    auto frand = [&seed]() { seed = seed * 1664525u + 1013904223u; return (float)((seed >> 8) & 0xFFFF) / 65535.0f; };
    for (auto& st : m_stars) st = {frand(), frand() * 0.62f, 1.0f + frand() * 2.0f, frand() * 6.28f};
    m_previewTheme=m_save.data.selectedTheme;m_previewBackground=m_save.data.selectedBackground;
    syncSettingsUi();
    applyAudio();
    m_audio.setMusic(true, false);
    m_lastNs = SDL_GetTicksNS();
    return true;
}

void Game::syncSettingsUi() {
    const SaveData& d = m_save.data;
    m_sliders[0].setValue(d.masterVol / 100.0f);
    m_sliders[1].setValue(d.musicVol / 100.0f);
    m_sliders[2].setValue(d.sfxVol / 100.0f);
    m_muteBtn.setLabel(d.muted ? "SOUND: OFF" : "SOUND: ON");
    m_fontBtn.setLabel(d.classicFont ? "FONT: CLASSIC" : "FONT: NEON");
    m_renderer.setClassicFont(d.classicFont != 0);
}

void Game::applyAudio() {
    const SaveData& d = m_save.data;
    m_audio.setVolumes(d.masterVol / 100.0f, d.musicVol / 100.0f, d.sfxVol / 100.0f, d.muted != 0);
}

void Game::handleEvent(const SDL_Event& e) {
    switch (e.type) {
    case SDL_EVENT_QUIT:
    case SDL_EVENT_TERMINATING:
        m_save.saveIfDirty();
        m_quit = true;
        break;
    case SDL_EVENT_WILL_ENTER_BACKGROUND:
    case SDL_EVENT_DID_ENTER_BACKGROUND:
        m_manager.pause();
        m_save.saveIfDirty();   // Android may kill the app while backgrounded
        break;
    default: break;
    }
    m_input.handle(e, m_renderer);
}

void Game::layout() {
    SDL_FRect s = m_renderer.safeArea();
    float cx = s.x + s.w * 0.5f;
    float pad = 16.0f;
    float rowW = std::min(s.w - 2 * pad, 900.0f);
    float gap = 18.0f;
    float smallW = (rowW - 2 * gap) / 3.0f;
    float bigH = std::max(70.0f, s.h * 0.17f), smallH = std::max(64.0f, s.h * 0.14f);
    float top = s.y + s.h * 0.30f;
    m_menu[0].setRect({cx - rowW * 0.5f, top, rowW, bigH});
    m_menu[0].setLabelSize(40);
    float y1 = top + bigH + gap, y2 = y1 + smallH + gap;
    for (int i = 1; i <= 6; ++i) {
        int col = (i - 1) % 3, row = (i - 1) / 3;
        m_menu[i].setRect({cx - rowW * 0.5f + col * (smallW + gap), row ? y2 : y1, smallW, smallH});
        m_menu[i].setLabelSize(24.0f);
    }
    m_back.setRect({s.x + pad, s.y + pad, 200, 64});

    float setW = std::min(s.w - 2 * pad, 760.0f), x0 = cx - setW * 0.5f;
    float y = s.y + std::max(90.0f, s.h * 0.16f);
    for (int i = 0; i < 3; ++i) m_sliders[i].setRect({x0, y + i * 96.0f, setW, 84});
    float by = y + 3 * 96.0f + 6.0f, half = (setW - 18.0f) * 0.5f;
    m_muteBtn.setRect({x0, by, half, 70});
    m_resetBtn.setRect({x0 + half + 18.0f, by, half, 70});
    m_fontBtn.setRect({x0,by+84.0f,setW,64});float ay=s.y+s.h-160.0f,aw=std::min(220.0f,(s.w-60)*.22f);
    m_dailyClaim.setRect({cx-180.0f,s.y+280.0f,360.0f,58.0f});m_weeklyClaim.setRect({cx-180.0f,s.y+500.0f,360.0f,58.0f});
    float cw=std::min(170.0f,(s.w-80.0f)/3.0f),left=cx-1.5f*cw-12.0f;
    m_themePrev.setRect({left,ay,cw,56});m_themeEquip.setRect({left+cw+12,ay,cw,56});m_themeNext.setRect({left+2*(cw+12),ay,cw,56});
    m_bgPrev.setRect({left,ay+62,cw,56});m_bgEquip.setRect({left+cw+12,ay+62,cw,56});m_bgNext.setRect({left+2*(cw+12),ay+62,cw,56});
    for(Button* b:{&m_dailyClaim,&m_weeklyClaim,&m_themePrev,&m_themeNext,&m_bgPrev,&m_bgNext,&m_themeEquip,&m_bgEquip})b->setLabelSize(17);m_muteBtn.setLabelSize(24);
    m_resetBtn.setLabelSize(24);
    m_fontBtn.setLabelSize(24);
    // game collection grid: 5 x 2 cards
    float colW = std::min(s.w - 2 * pad, 1300.0f), cgap = 16.0f;
    float cardW = (colW - 4 * cgap) / 5.0f; // card width; separate from the theme-button cw above
    float ch = std::min(cardW * 1.1f, (s.h - 110.0f - cgap - pad) * 0.5f);
    float cx0 = cx - colW * 0.5f, cy0 = s.y + 96.0f;
    for (int i = 0; i < kGameCount; ++i)
        m_cards[(size_t)i].setRect({cx0 + (float)(i % 5) * (cardW + cgap), cy0 + (float)(i / 5) * (ch + cgap), cardW, ch});
    m_manager.layout(s);
    m_layoutW = s.w;
    m_layoutH = s.h;
}

void Game::startGame(int index) {
    if (m_manager.launch(index)) goTo(Screen::Playing);
}

void Game::goTo(Screen s) {
    if (m_pendingScreen < 0) m_pendingScreen = (int)s;
}

void Game::updateSettings(const Pointer& p, float dt) {
    SaveData& d = m_save.data;
    for (int i = 0; i < 3; ++i) {
        Slider& sl = m_sliders[i];
        sl.update(p, dt);
        if (sl.changed()) {
            uint8_t v = (uint8_t)std::lround(sl.value() * 100.0f);
            (i == 0 ? d.masterVol : (i == 1 ? d.musicVol : d.sfxVol)) = v;
            applyAudio();
            m_save.markDirty();
        }
        if (sl.finished()) {
            m_audio.play(Sfx::Click);
            m_save.saveIfDirty();
        }
    }
    if (m_muteBtn.update(p, dt)) {
        d.muted = d.muted ? 0 : 1;
        syncSettingsUi();
        applyAudio();
        m_save.markDirty();
        m_save.saveIfDirty();
        m_audio.play(Sfx::Select);
    }
    if (m_fontBtn.update(p, dt)) {
        d.classicFont = d.classicFont ? 0 : 1;
        syncSettingsUi();
        m_save.markDirty();
        m_save.saveIfDirty();
        m_audio.play(Sfx::Select);
    }
    if (m_resetArm > 0.0f) {
        m_resetArm -= dt;
        if (m_resetArm <= 0.0f) m_resetBtn.setLabel("RESET PROGRESS");
    }
    if (m_resetBtn.update(p, dt)) {
        if (m_resetArm > 0.0f) {
            m_save.reset();
            m_save.data.launches = 1;
            m_save.save();
            m_resetArm = 0.0f;
            m_resetBtn.setLabel("RESET PROGRESS");
            syncSettingsUi();
            applyAudio();
            m_audio.play(Sfx::Miss);
        } else {
            m_resetArm = 3.0f;
            m_resetBtn.setLabel("TAP AGAIN TO CONFIRM");
            m_audio.play(Sfx::Tick);
        }
    }
}

void Game::update(float dt) {
    m_time += dt;
    m_screenTime += dt;
    m_particles.ambient(dt, m_renderer.width(), m_renderer.height());
    m_particles.update(dt);

    m_playAccum += dt;
    while (m_playAccum >= 1.0f) { m_playAccum -= 1.0f; m_save.data.playTimeSec++; s6achieve(m_save.data); m_save.markDirty(); }
    m_saveTimer += dt;
    if (m_saveTimer >= 15.0f) { m_saveTimer = 0; m_save.saveIfDirty(); }

    SDL_FRect s = m_renderer.safeArea();
    if (std::fabs(s.w - m_layoutW) > 0.5f || std::fabs(s.h - m_layoutH) > 0.5f) layout();

    const Pointer& p = m_input.pointer();
    for (auto& rp : m_ripples) rp.age += dt;
    if (p.pressed && m_screen != Screen::Playing) {
        m_ripples[(size_t)m_nextRipple] = {p.x, p.y, 0.0f};
        m_nextRipple = (m_nextRipple + 1) % (int)m_ripples.size();
    }
    if (m_pendingScreen >= 0) {                 // fading out
        m_fade += dt * 4.0f;
        if (m_fade >= 1.0f) {
            m_fade = 1.0f;
            m_screen = (Screen)m_pendingScreen;
            m_pendingScreen = -1;
            m_screenTime = 0;
        }
        return;
    }
    m_fade = std::max(0.0f, m_fade - dt * 3.5f);

    if (m_screen == Screen::Menu) {
        for (int i = 0; i < 7; ++i) {
            if (m_menu[i].update(p, dt)) {
                m_selected = i;
                const SDL_FRect& r = m_menu[i].rect();
                m_particles.emit(r.x + r.w * 0.5f, r.y + r.h * 0.5f, 30, Palette::Cyan, 220, 0.8f, 4);
                m_audio.play(Sfx::Select);
                if (i == 0) startGame(m_save.data.lastGame < kGameCount ? m_save.data.lastGame : 0);
                else if(i==1)goTo(Screen::Collection);else if(i==2)goTo(Screen::Challenges);else if(i==3)goTo(Screen::Achievements);else if(i==4)goTo(Screen::Statistics);else if(i==5)goTo(Screen::Profile);else goTo(Screen::Settings);
            }
        }
        if (m_input.backPressed()) m_quit = true;
    } else if (m_screen == Screen::Playing) {
        if (m_manager.update(dt, p, m_input.backPressed())) { m_save.saveIfDirty(); goTo(Screen::Collection); }
    } else {
        if(m_screen==Screen::Settings)updateSettings(p,dt);
        if(m_screen==Screen::Challenges){s6refresh(m_save.data);SaveData& d=m_save.data;if(m_dailyClaim.update(p,dt)&&d.dailyProgress>=3&&!d.dailyClaimed){d.dailyClaimed=1;d.credits+=100;m_save.markDirty();m_save.saveIfDirty();}if(m_weeklyClaim.update(p,dt)&&d.weeklyProgress>=10000&&!d.weeklyClaimed){d.weeklyClaimed=1;d.credits+=500;m_save.markDirty();m_save.saveIfDirty();}}
        if(m_screen==Screen::Profile){SaveData& d=m_save.data;if(m_themePrev.update(p,dt))m_previewTheme=(m_previewTheme+3)%4;if(m_themeNext.update(p,dt))m_previewTheme=(m_previewTheme+1)%4;if(m_bgPrev.update(p,dt))m_previewBackground=(m_previewBackground+3)%4;if(m_bgNext.update(p,dt))m_previewBackground=(m_previewBackground+1)%4;if(m_themeEquip.update(p,dt)&&(d.themes&(1u<<m_previewTheme))){d.selectedTheme=(uint8_t)m_previewTheme;m_save.markDirty();m_save.saveIfDirty();}if(m_bgEquip.update(p,dt)&&(d.backgrounds&(1u<<m_previewBackground))){d.selectedBackground=(uint8_t)m_previewBackground;m_save.markDirty();m_save.saveIfDirty();}}
        if (m_screen == Screen::Collection) {
            for (int i = 0; i < kGameCount; ++i) {
                if (!GameManager::isImplemented(i)) continue;
                if (m_cards[(size_t)i].update(p, dt)) {
                    m_audio.play(Sfx::Select);
                    const SDL_FRect& r = m_cards[(size_t)i].rect();
                    m_particles.emit(r.x + r.w * 0.5f, r.y + r.h * 0.5f, 24, Palette::Gold, 220, 0.7f, 4);
                    startGame(i);
                    break;
                }
            }
        }
        if (m_back.update(p, dt) || m_input.backPressed()) {
            m_audio.play(Sfx::Back);
            m_save.saveIfDirty();
            goTo(Screen::Menu);
        }
    }
}

void Game::drawBackground() {
    Renderer& g = m_renderer;
    float w = g.width(), h = g.height();
    const SaveData& sd=m_save.data;const Color top[4]={{20,8,48,255},{4,24,48,255},{48,12,28,255},{5,4,22,255}},bot[4]={{4,4,14,255},{2,8,24,255},{18,5,18,255},{0,0,8,255}};int bg=std::clamp<int>(sd.selectedBackground,0,3);g.gradientRect({0,0,w,h},top[bg],bot[bg]);
    float horizon = h * 0.62f;
    // twinkling stars with slow parallax drift
    for (const Star& st : m_stars) {
        float x = std::fmod(st.x * w + m_time * 4.0f * st.size, w);
        float tw = 0.5f + 0.5f * std::sin(m_time * 2.0f + st.phase);
        g.fillRect({x, st.y * h, st.size, st.size}, {200, 220, 255, (Uint8)(60 + 150 * tw)});
    }
    // retro sun rising over the horizon, with sliced bands
    float cx = w * 0.5f, rad = h * 0.17f;
    g.additive(true);
    g.fillCircle(cx, horizon, rad * 1.7f, {255, 60, 160, 18});
    g.additive(false);
    for (float dy = -rad; dy < 0.0f; dy += 3.0f) {
        float k = (dy + rad) / rad;
        int idx = (int)((dy + rad) / 3.0f);
        if (k > 0.40f && (idx % 8) < (int)(k * 6.0f)) continue;
        float half = std::sqrt(std::max(0.0f, rad * rad - dy * dy));
        g.fillRect({cx - half, horizon + dy, half * 2.0f, 3.0f}, {255, (Uint8)(210 - 130 * k), (Uint8)(70 + 110 * k), 190});
    }
    // sweeping light beams
    g.additive(true);
    const Color ca[4]={Palette::Cyan,{40,220,255,255},{255,130,70,255},{140,90,255,255}},cb[4]={Palette::Purple,{60,120,255,255},{255,60,150,255},{40,20,100,255}};int th=std::clamp<int>(sd.selectedTheme,0,3);
    g.beam(w*.18f,-10,1.57f+.4f*std::sin(m_time*.45f),.09f,h*1.2f,ca[th],42);g.beam(w*.82f,-10,1.57f+.4f*std::sin(m_time*.38f+2),.09f,h*1.2f,cb[th],42);
    // perspective grid
    float off = std::fmod(m_time * 40.0f, 40.0f);
    for (float y = horizon + off; y < h; y += 40.0f) {
        float k = (y - horizon) / (h - horizon);
        g.fillRect({0,y,w,1.5f},Neon::alpha(cb[th],20+60*k));
    }
    for (float x = -w; x < 2 * w; x += 90.0f) {
        SDL_FRect col{w * 0.5f + (x - w * 0.5f) * 2.2f, horizon, 1.5f, h - horizon};
        if (col.x > -10 && col.x < w + 10) g.fillRect(col, {0, 240, 255, 28});
    }
    g.fillRect({0, horizon - 1.0f, w, 2.0f}, {255, 90, 200, 110});
    g.additive(false);
}

void Game::drawTransition() {
    if (m_fade <= 0.0f) return;
    constexpr int kBars = 14;
    float w = m_renderer.width(), h = m_renderer.height(), bw = w / (float)kBars;
    for (int i = 0; i < kBars; ++i) {
        float stagger = (float)i / (float)(kBars - 1) * 0.4f;
        float k = std::clamp((m_fade - stagger) / 0.6f, 0.0f, 1.0f);
        k = easeOutCubic(k);
        if (k <= 0.0f) continue;
        float x = (float)i * bw;
        m_renderer.fillRect({x, 0, bw * k + 1.0f, h}, {6, 4, 18, 255});
        if (k < 1.0f) {
            m_renderer.additive(true);
            m_renderer.fillRect({x + bw * k - 2.0f, 0, 5.0f, h}, {0, 240, 255, 200});
            m_renderer.additive(false);
        }
    }
}

void Game::drawOverlayFx(const Pointer& p) {
    if (m_screen == Screen::Playing) return;
    m_renderer.additive(true);
    for (const Ripple& rp : m_ripples) {
        if (rp.age > 0.5f) continue;
        float k = rp.age / 0.5f;
        m_renderer.ring(rp.x, rp.y, 12.0f + 70.0f * easeOutCubic(k), 4.0f, {0, 240, 255, (Uint8)(190 * (1.0f - k))});
    }
    if (p.down && m_pendingScreen < 0) m_renderer.fillCircle(p.x, p.y, 64.0f, {0, 240, 255, 22});
    m_renderer.additive(false);
}

void Game::drawProfile(const SDL_FRect& s) {
    const SaveData& d = m_save.data;
    float cx = s.x + s.w * 0.5f;
    float pw = std::min(s.w - 32.0f, 760.0f), ph = 380.0f;
    SDL_FRect panel{cx - pw * 0.5f, s.y + std::max(90.0f, s.h * 0.2f), pw, ph};
    float a = easeOutCubic(std::min(1.0f, m_screenTime * 3.0f));
    m_renderer.gradientRect(panel, {26, 18, 60, (Uint8)(230 * a)}, {12, 8, 34, (Uint8)(230 * a)});
    m_renderer.glowRect(panel, Palette::Purple, 0.8f * a);
    m_renderer.strokeRect(panel, Palette::Purple);
    float x = panel.x + 28.0f, y = panel.y + 22.0f;
    m_renderer.text("LEVEL " + std::to_string(d.level), x, y, 48, Palette::Gold);
    uint32_t need = xpForNextLevel(d.level);
    float frac = std::clamp((float)d.xp / (float)need, 0.0f, 1.0f) * a;
    SDL_FRect bar{x, y + 80.0f, pw - 56.0f, 26.0f};
    m_renderer.fillRect(bar, {40, 34, 80, 255});
    m_renderer.gradientRect({bar.x, bar.y, std::max(1.0f, bar.w * frac), bar.h}, Palette::Cyan, Palette::Purple);
    m_renderer.strokeRect(bar, Palette::Cyan);
    m_renderer.text("XP " + std::to_string(d.xp) + " / " + std::to_string(need), x, y + 116.0f, 22, Palette::White);
    uint32_t played = 0;
    for (int i = 0; i < kGameCount; ++i) played += d.gamesPlayed[i];
    char tbuf[32];
    std::snprintf(tbuf, sizeof tbuf, "%02u:%02u:%02u", d.playTimeSec / 3600u, (d.playTimeSec / 60u) % 60u, d.playTimeSec % 60u);
    const std::string rows[4] = {"ARCADE CREDITS  " + std::to_string(d.credits), "GAMES PLAYED    " + std::to_string(played),
                                 std::string("PLAY TIME       ") + tbuf, "LAUNCHES        " + std::to_string(d.launches)};
    for (int i = 0; i < 4; ++i) m_renderer.text(rows[i], x, y + 170.0f + i * 42.0f, 24, i == 0 ? Palette::Gold : Palette::White);
}

void Game::drawIcon(int game, float cx, float cy, float r) {
    Renderer& g = m_renderer;
    float t = m_time;
    switch (game) {
    case 0: {
        float k = std::fmod(t * 0.8f, 1.0f);
        g.ring(cx, cy, r * (0.4f + 0.6f * k), 4, Neon::alpha(Palette::Cyan, 255 * (1 - k)));
        g.fillCircle(cx, cy, r * 0.35f, Palette::Cyan);
        break;
    }
    case 1: {
        int lit = (int)(t * 2.0f) % 4;
        const Color cs[4] = {Palette::Cyan, Palette::Purple, Palette::Gold, Neon::Magenta};
        for (int i = 0; i < 4; ++i)
            g.fillRect({cx - r * 0.75f + (float)(i % 2) * r * 0.8f, cy - r * 0.75f + (float)(i / 2) * r * 0.8f, r * 0.7f, r * 0.7f}, Neon::scale(cs[i], i == lit ? 1.0f : 0.35f));
        break;
    }
    case 2: {
        const Color cs[4] = {Neon::Red, Neon::Blue, Neon::Green, Neon::Yellow};
        for (int i = 0; i < 4; ++i) g.fillCircle(cx + ((float)i - 1.5f) * r * 0.5f, cy + std::sin(t * 3.0f + (float)i) * r * 0.2f, r * 0.2f, cs[i]);
        break;
    }
    case 3: {
        const Color cs[3] = {Palette::Cyan, Palette::Gold, Palette::Purple};
        float s = r * 0.42f;
        for (int i = 0; i < 3; ++i) g.fillRect({cx - s * 1.5f + (float)i * s, cy + s * 0.2f, s - 3, s - 3}, cs[i]);
        g.fillRect({cx - s * 1.5f, cy - s * 0.8f, s - 3, s - 3}, Neon::Magenta);
        break;
    }
    case 4: {
        g.fillCircle(cx, cy, r * 0.35f, Palette::Purple);
        g.ring(cx, cy, r * 0.35f, 3, Palette::Cyan);
        g.fillCircle(cx + std::cos(t * 3.0f) * r * 0.7f, cy + std::sin(t * 3.0f) * r * 0.7f, r * 0.12f, Palette::White);
        break;
    }
    case 5:
        for (int i = 0; i < 4; ++i) {
            float y = cy - r + std::fmod(t * 60.0f + (float)i * 31.0f, r * 2.0f);
            g.fillCircle(cx + ((float)i - 1.5f) * r * 0.5f, y, r * 0.14f, i % 2 ? Palette::Gold : Palette::Cyan);
        }
        break;
    case 6:
        g.strokeRect({cx - r * 0.8f, cy - r * 0.8f, r * 1.6f, r * 1.6f}, Palette::Cyan);
        g.strokeRect({cx - r * 0.4f, cy - r * 0.4f, r * 0.8f, r * 0.8f}, Palette::Purple);
        g.fillCircle(cx, cy, r * 0.12f, Palette::Gold);
        break;
    case 7:
        for (int i = 3; i >= 1; --i) g.ring(cx, cy, r * 0.28f * (float)i, 3, i % 2 ? Neon::Red : Palette::White);
        break;
    case 8:
        g.fillRect({cx - r * 0.7f, cy - r, r * 1.4f, r * 2.0f}, {30, 26, 60, 255});
        for (int i = 0; i < 4; ++i) g.fillRect({cx - 2, cy - r + std::fmod(t * 80.0f + (float)i * r * 0.5f, r * 2.0f), 4, r * 0.25f}, Palette::Gold);
        g.fillRect({cx - r * 0.2f, cy + r * 0.2f, r * 0.4f, r * 0.7f}, Neon::Red);
        break;
    default:
        for (int i = 0; i < 3; ++i) g.fillCircle(cx + ((float)i - 1.0f) * r * 0.6f, cy, r * 0.22f, Neon::scale(Neon::Yellow, ((int)(t * 3.0f) % 3 == i) ? 1.0f : 0.3f));
        break;
    }
}

void Game::drawCollection(const SDL_FRect& s) {
    float cx = s.x + s.w * 0.5f;
    m_renderer.textCentered("GAME COLLECTION", cx, s.y + 28.0f, 40, Palette::Cyan, 1.2f);
    for (int i = 0; i < kGameCount; ++i) {
        Button& b = m_cards[(size_t)i];
        float a = std::clamp((m_screenTime - (float)i * 0.04f) * 5.0f, 0.0f, 1.0f);
        b.draw(m_renderer, a, m_time);
        if (a < 0.99f) continue;
        const SDL_FRect& r = b.rect();
        bool ok = GameManager::isImplemented(i);
        float bx = r.x + r.w * 0.5f;
        Color tc = ok ? Palette::White : Color{130, 120, 170, 255};
        if (ok) drawIcon(i, bx, r.y + r.h * 0.34f, std::min(r.w, r.h) * 0.26f);
        else m_renderer.ring(bx, r.y + r.h * 0.34f, std::min(r.w, r.h) * 0.2f, 3, {90, 80, 130, 255});
        m_renderer.text(std::to_string(i + 1), r.x + 10.0f, r.y + 8.0f, 18, ok ? Palette::Gold : tc);
        std::string nm = GameManager::gameName(i);
        m_renderer.textCentered(nm, bx, r.y + r.h * 0.64f, fitText(nm.size(), r.w - 14.0f, 22.0f), tc);
        std::string sub = ok ? "BEST " + std::to_string(m_save.data.highScores[i]) : "COMING SOON";
        m_renderer.textCentered(sub, bx, r.y + r.h * 0.82f, fitText(sub.size(), r.w - 14.0f, 18.0f), ok ? Palette::Gold : Color{100, 90, 140, 255});
    }
}

void Game::draw() {
    m_renderer.beginFrame();
    drawBackground();
    m_particles.draw(m_renderer);
    SDL_FRect s = m_renderer.safeArea();
    float cx = s.x + s.w * 0.5f;
    if (m_screen == Screen::Menu) {
        float ts = std::clamp(s.w / 16.0f, 28.0f, 64.0f);
        float intro = easeOutCubic(std::min(1.0f, m_screenTime * 2.0f));
        float ty = s.y + s.h * 0.08f - (1.0f - intro) * 40.0f;
        float glow = 0.6f + 0.4f * std::sin(m_time * 2.5f);
        const std::string title = "NEON ARCADE";
        float tx0 = cx - m_renderer.textWidth(title, ts) * 0.5f;
        for (size_t k = 0; k < title.size(); ++k) {
            float bob = std::sin(m_time * 2.2f + (float)k * 0.55f) * ts * 0.06f;
            std::string ch(1, title[k]);
            m_renderer.text(ch, tx0 + (float)k * ts + 3.0f, ty + bob + 3.0f, ts, {170, 70, 255, 150});
            m_renderer.text(ch, tx0 + (float)k * ts, ty + bob, ts, Palette::Cyan, 1.3f);
        }
        m_renderer.textCentered("D E L U X E", cx, ty + ts * 1.3f, ts * 0.5f, {255, 205, 70, (Uint8)(150 + 100 * glow)}, 1.0f);
        for (int i = 0; i < 7; ++i) {
            float a = std::clamp((m_screenTime - 0.15f - i * 0.07f) * 4.0f, 0.0f, 1.0f);
            m_menu[i].draw(m_renderer, a, m_time);
        }
    } else if (m_screen == Screen::Settings) {
        m_renderer.textCentered("SETTINGS", cx, s.y + 28.0f, 40, Palette::Cyan, 1.2f);
        for (int i = 0; i < 3; ++i)
            m_sliders[i].draw(m_renderer, std::clamp((m_screenTime - i * 0.08f) * 4.0f, 0.0f, 1.0f), m_time);
        float a = std::clamp((m_screenTime - 0.3f) * 4.0f, 0.0f, 1.0f);
        m_muteBtn.draw(m_renderer, a, m_time);
        m_resetBtn.draw(m_renderer, a, m_time);
        m_fontBtn.draw(m_renderer, a, m_time);
        m_back.draw(m_renderer, 1.0f, m_time);
    } else if (m_screen == Screen::Collection) {
        drawCollection(s);
        m_back.draw(m_renderer, 1.0f, m_time);
    } else if (m_screen == Screen::Playing) {
        m_manager.draw(m_time);
    } else if(m_screen==Screen::Profile){
      m_renderer.textCentered("PROFILE + COSMETICS",cx,s.y+22,34,Palette::Cyan);drawProfile(s);const SaveData& d=m_save.data;const char* tn[4]={"NEON","CYBER","SUNSET","VOID"};const char* bn[4]={"ARCADE GRID","STARFIELD","AURORA","DEEP SPACE"};
      m_renderer.textCentered(std::string("THEME: ")+tn[m_previewTheme]+((d.themes&(1u<<m_previewTheme))?" UNLOCKED":" LOCKED"),cx,s.y+s.h-185,18,Palette::Gold);m_renderer.textCentered(std::string("BACKGROUND: ")+bn[m_previewBackground]+((d.backgrounds&(1u<<m_previewBackground))?" UNLOCKED":" LOCKED"),cx,s.y+s.h-123,18,Palette::Purple);
      m_themePrev.draw(m_renderer,1,m_time);m_themeNext.draw(m_renderer,1,m_time);m_bgPrev.draw(m_renderer,1,m_time);m_bgNext.draw(m_renderer,1,m_time);m_themeEquip.draw(m_renderer,1,m_time);m_bgEquip.draw(m_renderer,1,m_time);m_back.draw(m_renderer,1,m_time);
    } else if(m_screen==Screen::Challenges){
      s6refresh(m_save.data);const SaveData& d=m_save.data;m_renderer.textCentered("DAILY + WEEKLY CHALLENGES",cx,s.y+30,36,Palette::Cyan);m_renderer.textCentered("DAILY: COMPLETE 3 ARCADE RUNS",cx,s.y+145,25,Palette::Gold);m_renderer.textCentered(std::to_string(d.dailyProgress)+" / 3 RUNS",cx,s.y+190,28,Palette::White);
      m_renderer.fillRect({cx-220,s.y+230,440,16},{40,34,80,255});m_renderer.gradientRect({cx-220,s.y+230,440.0f*std::min(1.0f,d.dailyProgress/3.0f),16},Palette::Gold,Palette::Cyan);m_dailyClaim.setLabel(d.dailyClaimed?"DAILY CLAIMED":"CLAIM DAILY 100 CREDITS");m_dailyClaim.draw(m_renderer,1,m_time);
      m_renderer.textCentered("WEEKLY: EARN 10,000 SCORE",cx,s.y+350,25,Palette::Purple);m_renderer.textCentered(std::to_string(d.weeklyProgress)+" / 10000 SCORE",cx,s.y+395,28,Palette::White);m_renderer.fillRect({cx-220,s.y+435,440,16},{40,34,80,255});m_renderer.gradientRect({cx-220,s.y+435,440.0f*std::min(1.0f,d.weeklyProgress/10000.0f),16},Palette::Purple,Palette::Cyan);m_weeklyClaim.setLabel(d.weeklyClaimed?"WEEKLY CLAIMED":"CLAIM WEEKLY 500 CREDITS");m_weeklyClaim.draw(m_renderer,1,m_time);m_back.draw(m_renderer,1,m_time);
    } else if(m_screen==Screen::Achievements){
      const SaveData& d=m_save.data;const char* nm[10]={"FIRST RUN","ARCADE REGULAR","ARCADE VETERAN","SCORE HUNTER","SCORE LEGEND","LEVEL FIVE","LEVEL TEN","LOYAL PLAYER","ONE HOUR CLUB","FULL COLLECTION"};const char* ds[10]={"Complete 1 game","Complete 10 games","Complete 50 games","Earn 1,000 score","Earn 10,000 score","Reach level 5","Reach level 10","Launch 10 times","Play for 1 hour","Play all 10 games"};m_renderer.textCentered("ACHIEVEMENTS",cx,s.y+25,38,Palette::Gold);
      for(int i=0;i<10;++i){float x=cx-430+(i%2)*440,y=s.y+90+(i/2)*108;bool ok=(d.achievements&(1u<<i))!=0;SDL_FRect r{x,y,420,92};m_renderer.gradientRect(r,ok?Color{34,28,70,245}:Color{15,13,32,230},{8,7,22,240});m_renderer.strokeRect(r,ok?Palette::Gold:Color{75,65,105,255});m_renderer.text(nm[i],x+12,y+10,20,ok?Palette::Gold:Palette::White);m_renderer.text(ds[i],x+12,y+48,15,Palette::White);m_renderer.text(ok?"UNLOCKED":"LOCKED",x+310,y+12,14,ok?Neon::Green:Palette::Purple);}m_back.draw(m_renderer,1,m_time);
    } else if(m_screen==Screen::Statistics){
      const SaveData& d=m_save.data;uint32_t runs=0,best=0;for(int i=0;i<10;++i){runs+=d.gamesPlayed[i];best=std::max(best,d.highScores[i]);}char tb[32];std::snprintf(tb,sizeof tb,"%02u:%02u:%02u",d.playTimeSec/3600u,(d.playTimeSec/60u)%60u,d.playTimeSec%60u);m_renderer.textCentered("ARCADE STATISTICS",cx,s.y+25,38,Palette::Cyan);
      std::string rows[6]={"TOTAL RUNS "+std::to_string(runs),"TOTAL SCORE "+std::to_string(d.totalScore),"BEST SCORE "+std::to_string(best),"CREDITS "+std::to_string(d.credits),"PLAY TIME "+std::string(tb),"LAUNCHES "+std::to_string(d.launches)};for(int i=0;i<6;++i)m_renderer.text(rows[i],cx-300,s.y+90+i*45,22,i==0?Palette::Gold:Palette::White);m_renderer.textCentered("PER GAME RECORDS",cx,s.y+390,24,Palette::Purple);
      for(int i=0;i<10;++i){float x=cx-440+(i%5)*178,y=s.y+430+(i/5)*62;m_renderer.text(GameManager::gameName(i),x,y,14,Palette::White);m_renderer.text("RUNS "+std::to_string(d.gamesPlayed[i])+" BEST "+std::to_string(d.highScores[i]),x,y+22,12,Palette::Gold);}m_back.draw(m_renderer,1,m_time);
    } else {m_renderer.textCentered("ARCADE",cx,s.y+s.h*.3f,40,Palette::Gold);m_back.draw(m_renderer,1,m_time);}

    drawOverlayFx(m_input.pointer());
    m_renderer.vignette(0.55f);
    drawTransition();
    m_renderer.endFrame();
}

bool Game::frame() {
    Uint64 now = SDL_GetTicksNS();
    float dt = std::min(0.05f, (float)(now - m_lastNs) / 1.0e9f);   // clamp for pauses
    m_lastNs = now;
    update(dt);
    m_input.beginFrame();
    draw();
    return !m_quit;
}


// ===== main.cpp =====

int main(int, char**) {
    if (!SDL_Init(SDL_INIT_VIDEO | SDL_INIT_AUDIO | SDL_INIT_EVENTS)) {
        SDL_Log("SDL_Init failed: %s", SDL_GetError());
        return 1;
    }
    int rc = 0;
    {
        Game game;
        if (!game.init()) {
            rc = 1;
        } else {
            bool running = true;
            while (running) {
                SDL_Event e;
                while (SDL_PollEvent(&e)) game.handleEvent(e);
                running = game.frame();
            }
        }
    }   // Game (and its window/renderer) destroyed before SDL_Quit
    SDL_Quit();
    return rc;
}
