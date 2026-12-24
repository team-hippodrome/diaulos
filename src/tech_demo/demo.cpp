// The tech demo (demo.h): its fighters, camera, controls and voice.
// Tests: PORT_DEMO_SHOTS=<folder>;<every>;<last> steps it 1/30 s a picture, saves every so many pictures and ends after the
// last; PORT_DEMO_FIRST=<n> begins with the nth animal, from 0.
#include "demo.h"

#include "announcer_voice.h"
#include "arena.h"
#include "launcher_text.h"
#include "mods.h"
#include "sound_settings.h"

#include <SDL3/SDL.h>
#include <fast/Fast3dWindow.h>
#include <fast/interpreter.h>
#include <imgui.h>
#include <imgui_internal.h> // BringWindowToDisplayFront
#include <libultraship/libultraship.h>

#include <algorithm>
#include <array>
#include <chrono>
#include <cfloat>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <string>
#include <utility>
#include <vector>

namespace Fast { // the last picture read back (libultraship's interpreter.cpp)
extern std::vector<uint8_t> gPortScreenBgra;
extern uint32_t gPortScreenW, gPortScreenH;
}

namespace {

using Port::Tr;
using Port::TrF;

constexpr const char* kWhat = PORT_TR_NOOP("Not the game: a test of models, a stage and a voice made for mods. Diaulos itself plays Pokémon Stadium 2 from your own ROM.");
constexpr const char* kHint = PORT_TR_NOOP("Left / Right: attack   Up / Down: change   Esc: quit");
constexpr const char* kAnimals[] = { "realistic-octopus", "realistic-king-cobra", "realistic-hawk", "realistic-armadillo", "realistic-chimpanzee", "realistic-hercules-beetle" };
constexpr const char* kArena = "reflective-water";
constexpr float kApart = 125.0f;    // from the middle (a battle's 150 leaves room for larger Pokémon)
constexpr float kFade = 6.0f;       // frames from one clip to the next
constexpr float kLead = 24.0f;      // frames the picture stays on an attacker before it moves
constexpr float kAfter = 18.0f;     // and on its target once that has taken the hit
constexpr float kLunge = 45.0f;     // how far an attack goes: its target is in the next shot, not in this one
constexpr float kFov = 40.0f;
constexpr float kAutoPause = 3.0f;  // seconds between attacks while nobody presses anything
constexpr float kPushed = 26.0f;    // how far a hit moves its target
constexpr int kVoiceRate = 44100;

std::string Built(const char* mod) {
    return std::string(Mods::kBuiltIn) + "mods/" + mod;
}

float Smooth(float t) {
    t = std::clamp(t, 0.0f, 1.0f);
    return t * t * (3 - 2 * t);
}

// "KING COBRA" as it is written in a sentence, and as a speech engine reads a word instead of spelling it
std::string Name(const Mods::ShowPokemon& pokemon) {
    std::string name = pokemon.name;
    for (size_t i = 0; i < name.size(); i++)
        if (i > 0 && name[i - 1] != ' ' && name[i] >= 'A' && name[i] <= 'Z') name[i] += 'a' - 'A';
    return name;
}

class Voice {
  public:
    // Says it as soon as it is made; what was being said stops
    void Say(const std::string& words) {
        mWords = words;
        if (mStream != nullptr) SDL_ClearAudioStream(mStream);
        Update();
    }

    void Prepare(const std::string& words) { // so that it is there when it is needed
        std::vector<int16_t> samples;
        std::string error;
        Port::SpokenWords(words, "en", kVoiceRate, samples, error);
    }

    void Update() {
        if (mStream != nullptr) SDL_SetAudioStreamGain(mStream, Port::SoundOutputGain(false));
        if (mWords.empty()) return;
        std::vector<int16_t> samples;
        std::string error;
        if (Port::SpokenWords(mWords, "en", kVoiceRate, samples, error)) {
            Play(samples);
            mWords.clear();
        } else if (!error.empty()) {
            mError = error;
            mWords.clear();
        }
    }

    void Stop() {
        mWords.clear();
        if (mStream != nullptr) SDL_DestroyAudioStream(mStream);
        mStream = nullptr;
    }

    const std::string& Error() const { // empty: none
        return mError;
    }

  private:
    void Play(const std::vector<int16_t>& samples) {
        if (mStream == nullptr) {
            if (!SDL_WasInit(SDL_INIT_AUDIO)) SDL_InitSubSystem(SDL_INIT_AUDIO);
            const SDL_AudioSpec spec = { SDL_AUDIO_S16, 1, kVoiceRate };
            mStream = SDL_OpenAudioDeviceStream(SDL_AUDIO_DEVICE_DEFAULT_PLAYBACK, &spec, nullptr, nullptr);
            if (mStream == nullptr) {
                mError = SDL_GetError();
                return;
            }
            SDL_SetAudioStreamGain(mStream, Port::SoundOutputGain(false));
            SDL_ResumeAudioStreamDevice(mStream);
        }
        mError.clear();
        SDL_PutAudioStreamData(mStream, samples.data(), (int)(samples.size() * 2));
    }

    SDL_AudioStream* mStream = nullptr;
    std::string mWords, mError;
};

struct Fighter {
    size_t choice = 0;
    const Mods::ShowPokemon* pokemon = nullptr;
    Mods::Moment now, before; // the clip it shows, and the one it came from
    float faded = kFade;
    float attack = -1;  // frames since its attack was announced; below 0: none
    std::array<float, 3> middle{}; // of the model, standing where it does not move
    float size = 0;     // what a shot of it alone has to show
    float pushed = 1e9f; // frames since it was hit

    void Show(int clip) {
        before = now;
        now = { clip, 0 };
        faded = 0;
    }
};

class Demo {
  public:
    Demo() {
        for (const char* animal : kAnimals)
            for (auto& pokemon : Mods::ListForShow(Built(animal))) mPokemon.push_back(pokemon);
        // the player's own mods too, to look at a new one without a battle
        for (const std::string& folder : Mods::Folders()) {
            for (auto& pokemon : Mods::ListForShow(folder)) {
                const auto same = std::find_if(mPokemon.begin(), mPokemon.end(), [&](const auto& p) { return p.id == pokemon.id; });
                if (same != mPokemon.end()) *same = pokemon;
                else mPokemon.push_back(pokemon);
            }
        }
    }

    bool Start() {
        mAuto = true;
        mNext = 0;
        mTime = mQuiet = 0;
        if (mPokemon.empty() || !Mods::UseArena(Built(kArena))) return false;
        const char* const first = getenv("PORT_DEMO_FIRST");
        const size_t left = first != nullptr ? (size_t)std::max(atoi(first), 0) : 0;
        if (!Choose(0, left) || !Choose(1, left + 1)) return false;
        voice.Say(Name(*mFighters[0].pokemon) + " versus " + Name(*mFighters[1].pokemon) + "!");
        return true;
    }

    std::string Shown(int side) const {
        return Name(*mFighters[side].pokemon);
    }

    void Touched() { // somebody plays: no more attacks by themselves
        mAuto = false;
    }

    void Change(int side) {
        if (Busy() || !Choose(side, mFighters[side].choice + 1)) return;
        voice.Say("Go, " + Shown(side) + "!");
    }

    void Attack(int side) {
        if (Busy()) return;
        mFighters[side].attack = 0;
        voice.Say(AttackWords(*mFighters[side].pokemon));
        mNext = 1 - side;
    }

    void Step(float seconds) {
        const float frames = seconds * 30;
        mTime += seconds;
        mQuiet = Busy() ? 0 : mQuiet + seconds;
        for (int side = 0; side < 2; side++) {
            Fighter& f = mFighters[side];
            const Mods::Model& model = *f.pokemon->model;
            const float before = f.attack;
            f.faded += frames;
            f.pushed += frames;
            f.now.frame += frames;
            const float length = (float)model.clips[f.now.clip].frames;
            if (f.now.frame >= length) {
                if (model.loops[f.now.clip]) {
                    f.now.frame = std::fmod(f.now.frame, length);
                } else {
                    f.now.frame = length - 1;
                    f.Show(f.pokemon->idle);
                }
            }
            if (f.attack < 0) continue;
            f.attack += frames;
            const float impact = kLead + (float)f.pokemon->impact;
            Fighter& target = mFighters[1 - side];
            if (before < kLead && f.attack >= kLead) f.Show(f.pokemon->attack);
            if (before < impact && f.attack >= impact) {
                target.Show(target.pokemon->hit);
                target.pushed = 0;
            }
            const float hurt = (float)target.pokemon->model->clips[target.pokemon->hit].frames;
            if (f.attack >= std::max(impact + hurt + kAfter, kLead + (float)model.clips[f.pokemon->attack].frames)) f.attack = -1;
        }
        if (mAuto && mQuiet >= kAutoPause) Attack(mNext);
    }

    Port::DemoScene Scene() const {
        Port::DemoScene scene{};
        Shoot(scene);
        scene.fov = kFov;
        scene.frame = (unsigned)(mTime * 30);
        for (int side = 0; side < 2; side++) {
            const Fighter& f = mFighters[side];
            auto& out = scene.fighters[side];
            out.model = f.pokemon->model.get();
            out.from = f.before, out.to = f.now;
            out.blend = Smooth(f.faded / kFade);
            float x = -kApart;
            if (f.attack >= 0 && f.attack < Impact(f)) x += Lunge(f); // (it is back in its place when the picture shows it again)
            if (f.pushed < 4) x -= kPushed * Smooth(f.pushed / 4);
            else if (f.pushed < 26) x -= kPushed * (1 - Smooth((f.pushed - 4) / 22)); // back slower than it was thrown
            out.place[0] = side == 0 ? x : -x;
            out.turn = side == 0 ? 90.0f : -90.0f;
        }
        return scene;
    }

    Voice voice;

  private:
    static std::string AttackWords(const Mods::ShowPokemon& pokemon) {
        return Name(pokemon) + " used attack!";
    }

    static float Impact(const Fighter& f) { // counted as `attack` is
        return kLead + (float)f.pokemon->impact;
    }

    static float Lunge(const Fighter& f) { // how far its attack has taken it, up to the impact
        const float t = std::clamp((f.attack - kLead) / std::max(Impact(f) - kLead, 1.0f), 0.0f, 1.0f);
        return kLunge * t * t;
    }

    // Where the camera is. An attack is shown as battles show it: the attacker by itself from the front and a little to the
    // side, and at the impact a cut to its target from the same angle. Otherwise both are in the picture
    void Shoot(Port::DemoScene& scene) const {
        for (int side = 0; side < 2; side++) {
            const Fighter& attacker = mFighters[side];
            if (attacker.attack < 0) continue;
            const float impact = Impact(attacker);
            const bool struck = attacker.attack >= impact;
            const int shown = struck ? 1 - side : side;
            const Fighter& f = mFighters[shown];
            const float ahead = shown == 0 ? 1.0f : -1.0f; // the way it faces
            const float t = struck ? std::min((attacker.attack - impact) / 60, 1.0f) : attacker.attack / impact;
            const float angle = (42 - 6 * t) * 3.14159f / 180, away = f.size * (1.12f - 0.12f * t) / (2 * std::tan(kFov * 3.14159f / 360) * 0.55f);
            const float x = ahead * (f.middle[2] - kApart + (struck ? 0 : 0.8f * Lunge(f))), y = f.middle[1];
            scene.at[0] = x, scene.at[1] = y - 0.12f * f.size, scene.at[2] = 0; // (above the buttons)
            scene.eye[0] = x + ahead * away * std::cos(angle), scene.eye[1] = std::max(y + 0.14f * away, 15.0f), scene.eye[2] = away * std::sin(angle);
            return;
        }
        scene.at[0] = 0, scene.at[1] = 38, scene.at[2] = 0;
        scene.eye[0] = 100 * std::sin(mTime * 0.25f), scene.eye[1] = 95, scene.eye[2] = 440;
    }

    bool Busy() const {
        return mFighters[0].attack >= 0 || mFighters[1].attack >= 0;
    }

    bool Choose(int side, size_t choice) {
        for (size_t tries = 0; tries < mPokemon.size(); tries++, choice++) { // (past the mods with a mistake)
            Mods::ShowPokemon& pokemon = mPokemon[choice % mPokemon.size()];
            if (pokemon.model == nullptr && !Mods::LoadForShow(pokemon)) continue;
            Fighter fighter;
            fighter.choice = choice % mPokemon.size();
            fighter.pokemon = &pokemon;
            fighter.now = fighter.before = { pokemon.arrive, 0 };
            float low[3], high[3];
            Mods::Bounds(*pokemon.model, pokemon.idle, 0, low, high);
            for (int k = 0; k < 3; k++) fighter.middle[k] = (low[k] + high[k]) / 2;
            fighter.size = std::max({ high[1] - low[1], 0.8f * (high[2] - low[2]), 0.8f * (high[0] - low[0]) });
            const float bottom = low[1];
            for (int half = 1; half <= 2; half++) { // an attack can stand up taller, or reach out
                Mods::Bounds(*pokemon.model, pokemon.attack, pokemon.impact * half / 2, low, high);
                fighter.size = std::max({ fighter.size, 0.9f * (high[1] - bottom), 0.55f * (high[2] - low[2]) });
            }
            mFighters[side] = fighter;
            voice.Prepare(AttackWords(pokemon));
            return true;
        }
        return false;
    }

    std::vector<Mods::ShowPokemon> mPokemon;
    std::array<Fighter, 2> mFighters;
    bool mAuto = true;
    int mNext = 0;
    float mTime = 0, mQuiet = 0;
};

struct Held {
    bool left = false, right = false, up = false, down = false, back = false;
};

// On the keyboard or any controller
Held ReadHeld() {
    Held in;
    int count = 0;
    if (SDL_JoystickID* const ids = SDL_GetGamepads(&count)) {
        for (int i = 0; i < count; i++) {
            SDL_Gamepad* pad = SDL_GetGamepadFromID(ids[i]);
            if (pad == nullptr) pad = SDL_OpenGamepad(ids[i]); // (stays open)
            if (pad == nullptr) continue;
            const int x = SDL_GetGamepadAxis(pad, SDL_GAMEPAD_AXIS_LEFTX), y = SDL_GetGamepadAxis(pad, SDL_GAMEPAD_AXIS_LEFTY);
            in.left |= SDL_GetGamepadButton(pad, SDL_GAMEPAD_BUTTON_DPAD_LEFT) || x < -20000;
            in.right |= SDL_GetGamepadButton(pad, SDL_GAMEPAD_BUTTON_DPAD_RIGHT) || x > 20000;
            in.up |= SDL_GetGamepadButton(pad, SDL_GAMEPAD_BUTTON_DPAD_UP) || y < -20000;
            in.down |= SDL_GetGamepadButton(pad, SDL_GAMEPAD_BUTTON_DPAD_DOWN) || y > 20000;
            in.back |= SDL_GetGamepadButton(pad, SDL_GAMEPAD_BUTTON_EAST);
        }
        SDL_free(ids);
    }
    in.left |= ImGui::IsKeyDown(ImGuiKey_LeftArrow);
    in.right |= ImGui::IsKeyDown(ImGuiKey_RightArrow);
    in.up |= ImGui::IsKeyDown(ImGuiKey_UpArrow);
    in.down |= ImGui::IsKeyDown(ImGuiKey_DownArrow);
    in.back |= ImGui::IsKeyDown(ImGuiKey_Escape);
    return in;
}

// The label above the picture and the buttons under it
class DemoWindow : public Ship::GuiWindow {
  public:
    DemoWindow(Demo* demo, bool* leave) : GuiWindow("gTechDemoOpen", "Diaulos Tech Demo"), mDemo(demo), mLeave(leave) {
    }

    void Draw() override {
        const Held in = ReadHeld();
        const auto pressed = [](bool now, bool& was) { return now && !std::exchange(was, now); };
        const bool left = pressed(in.left, mWas.left), right = pressed(in.right, mWas.right), up = pressed(in.up, mWas.up),
                   down = pressed(in.down, mWas.down), back = pressed(in.back, mWas.back);
        mWas = in;
        if (left || right || up || down) mDemo->Touched();
        if (left) mDemo->Attack(0);
        if (right) mDemo->Attack(1);
        if (up) mDemo->Change(0);
        if (down) mDemo->Change(1);
        if (back) *mLeave = true;

        const ImGuiViewport* vp = ImGui::GetMainViewport();
        mScale = std::min(vp->Size.x / 960, vp->Size.y / 540);
        const float w = vp->Size.x / mScale;
        ImGui::SetNextWindowPos(ImVec2(vp->Pos.x, vp->Pos.y + vp->Size.y - kHeight * mScale));
        ImGui::SetNextWindowSize(ImVec2(vp->Size.x, kHeight * mScale));
        ImGui::SetNextWindowBgAlpha(0.6f);
        ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(0, 0));
        ImGui::PushStyleVar(ImGuiStyleVar_WindowBorderSize, 0);
        ImGui::PushStyleVar(ImGuiStyleVar_WindowMinSize, ImVec2(1, 1));
        ImGui::PushStyleVar(ImGuiStyleVar_FrameRounding, 5 * mScale);
        ImGui::Begin("##demo", nullptr, ImGuiWindowFlags_NoDecoration | ImGuiWindowFlags_NoMove | ImGuiWindowFlags_NoSavedSettings | ImGuiWindowFlags_NoNav);
        ImGui::BringWindowToDisplayFront(ImGui::GetCurrentWindow()); // (above the picture, which is a window too)
        ImFont* font = Port::DemoFont(16 * mScale);
        ImGui::PushFont(font);
        for (int side = 0; side < 2; side++) {
            const float x = side == 0 ? 16 : w - 16 - 250;
            Text(x, 8, 250, mDemo->Shown(side), side == 1);
            ImGui::PushID(side);
            if (Button(Tr("Attack"), x, 32, 120)) mDemo->Touched(), mDemo->Attack(side);
            if (Button(Tr("Change"), x + 130, 32, 120)) mDemo->Touched(), mDemo->Change(side);
            ImGui::PopID();
        }
        if (Button(Tr("Quit"), w / 2 - 60, 32, 120)) *mLeave = true;
        Text(280, 8, w - 560, Tr(kHint), false, true);
        const float below = Note(8, 26, Tr("TECH DEMO"));
        const float after = Note(below, 13, Tr(kWhat));
        if (const std::string& error = mDemo->voice.Error(); !error.empty()) Note(after + 6, 13, TrF("No voice: {0}", error));
        ImGui::PopFont();
        ImGui::End();
        ImGui::PopStyleVar(4);
    }

  protected:
    void DrawElement() override {
    }
    void UpdateElement() override {
    }

  private:
    static constexpr float kHeight = 78;

    // Text on a dark ground at the left of the picture's top; gives where the next one goes
    float Note(float y, float size, const std::string& text) {
        const ImGuiViewport* const vp = ImGui::GetMainViewport();
        const float pad = 8 * mScale, room = vp->Size.x - 6 * pad;
        ImFont* const font = Port::DemoFont(size * mScale);
        const ImVec2 at(vp->Pos.x + 2 * pad, vp->Pos.y + y * mScale + pad / 2), box = font->CalcTextSizeA(size * mScale, FLT_MAX, room, text.c_str());
        ImDrawList* const over = ImGui::GetForegroundDrawList();
        over->AddRectFilled(ImVec2(at.x - pad, at.y - pad / 2), ImVec2(at.x + box.x + pad, at.y + box.y + pad / 2), IM_COL32(0, 0, 0, 170));
        over->AddText(font, size * mScale, at, IM_COL32_WHITE, text.c_str(), nullptr, room);
        return y + (box.y + pad) / mScale;
    }

    void Size(float size) { // (whatever the font's own size, and libultraship's scale on Android)
        ImGui::SetWindowFontScale(1);
        ImGui::SetWindowFontScale(size * mScale / ImGui::GetFontSize());
    }

    // on one line, smaller if it is long
    void Text(float x, float y, float w, const std::string& text, bool atRight, bool middle = false) {
        Size(16);
        const float width = ImGui::CalcTextSize(text.c_str()).x / mScale, fit = std::min(1.0f, w / std::max(width, 1.0f));
        Size(16 * fit);
        const float spare = w - width * fit;
        ImGui::SetCursorPos(ImVec2((x + (atRight ? spare : middle ? spare / 2 : 0)) * mScale, y * mScale));
        ImGui::TextUnformatted(text.c_str());
    }

    bool Button(const char* label, float x, float y, float w) {
        Size(16);
        const float width = ImGui::CalcTextSize(label).x / mScale;
        if (width > w - 8) Size(16 * (w - 8) / width);
        ImGui::SetCursorPos(ImVec2(x * mScale, y * mScale));
        return ImGui::Button(label, ImVec2(w * mScale, 36 * mScale));
    }

    Demo* mDemo;
    bool* mLeave;
    float mScale = 1;
    Held mWas{ true, true, true, true, true }; // (what is held at the start is no press)
};

} // namespace

const std::vector<const char*>& Port::DemoTexts() {
    static const std::vector<const char*> texts = { "TECH DEMO", kWhat, kHint, "Attack", "Change", "Quit", "No voice: {0}" };
    return texts;
}

// The picture on the screen, as a .ppm
static void SavePicture(const std::shared_ptr<Fast::Fast3dWindow>& window, const std::string& path) {
    using namespace Fast;
    auto renderer = window->GetInterpreterWeak().lock();
    const uint32_t w = window->GetWidth(), h = window->GetHeight();
    std::vector<uint16_t> ignored((size_t)w * h);
    renderer->mRapi->ReadFramebufferToCPU(0, w, h, ignored.data());
    if (gPortScreenW != w || gPortScreenH != h || gPortScreenBgra.size() != ignored.size() * 4) return;
    FILE* const f = fopen(path.c_str(), "wb");
    if (f == nullptr) return;
    fprintf(f, "P6\n%u %u\n255\n", w, h);
    for (size_t i = 0; i < gPortScreenBgra.size(); i += 4)
        for (size_t k = 3; k-- > 0;) fputc(gPortScreenBgra[i + k], f);
    fclose(f);
}

bool Port::RunDemo(const std::shared_ptr<Fast::Fast3dWindow>& window) {
    static Demo& demo = *new Demo; // (kept: the renderer knows textures by their address)
    if (!demo.Start()) return false;
    std::string shots;
    int every = 1, last = 0;
    if (const char* wanted = getenv("PORT_DEMO_SHOTS")) {
        shots = wanted;
        const size_t at = shots.find(';');
        if (at == std::string::npos || sscanf(shots.c_str() + at, ";%d;%d", &every, &last) != 2 || every < 1) return false;
        shots.resize(at);
    }
    bool leave = false;
    auto controls = std::make_shared<DemoWindow>(&demo, &leave);
    controls->Init();
    window->GetGui()->AddGuiWindow(controls);
    auto then = std::chrono::steady_clock::now();
    for (int picture = 0; !leave && window->IsRunning(); picture++) {
        window->HandleEvents();
        const auto now = std::chrono::steady_clock::now();
        demo.Step(shots.empty() ? std::min(std::chrono::duration<float>(now - then).count(), 0.1f) : 1 / 30.0f);
        then = now;
        demo.voice.Update();
        window->DrawAndRunGraphicsCommands((Gfx*)Port::DemoSceneList(demo.Scene()), {});
        if (!shots.empty()) {
            if (picture % every == 0) SavePicture(window, shots + "/demo_" + std::to_string(picture) + ".ppm");
            if (picture >= last) break;
        }
    }
    demo.voice.Stop();
    return true;
}
