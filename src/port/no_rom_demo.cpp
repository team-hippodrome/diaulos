// The demo without a ROM (no_rom_demo.h): its fighters, camera, controls and voice.
// Tests: PORT_DEMO=1 opens it from the launcher; PORT_DEMO_SHOTS=<folder>;<every>;<last> steps it 1/30 s a picture, saves
// every so many pictures and ends the program after the last; PORT_DEMO_FIRST=<n> begins with the nth animal, from 0.
#include "no_rom_demo.h"

#include "Engine.h"
#include "announcer_voice.h"
#include "arena.h"
#include "enhancements/overlay_draw.h"
#include "launcher.h"
#include "launcher_text.h"
#include "mods.h"
#include "sound_settings.h"

#include <SDL3/SDL.h>
#include <fast/Fast3dWindow.h>
#include <imgui.h>
#include <imgui_internal.h> // BringWindowToDisplayFront
#include <libultraship/bridge/consolevariablebridge.h>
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

namespace {

using Port::Tr;
using Port::TrF;

constexpr const char* kAnimals[] = { "realistic-octopus", "realistic-king-cobra", "realistic-hawk", "realistic-armadillo", "realistic-chimpanzee", "realistic-hercules-beetle" };
constexpr const char* kArena = "reflective-water";
constexpr float kApart = 125.0f;    // from the middle (a battle's 150 leaves room for larger Pokémon)
constexpr float kFade = 6.0f;       // frames from one clip to the next
constexpr float kReturn = 26.0f;    // frames an attacker takes to go back
constexpr float kAutoPause = 3.0f;  // seconds between attacks while nobody presses anything
constexpr float kPushed = 16.0f;    // how far a hit moves its target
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
    float attack = -1;  // frames since its attack began; below 0: none
    float advance = 0;  // how far that attack takes it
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
        mTime = mQuiet = mCloser = mAside = 0;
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
        Fighter &from = mFighters[side], &to = mFighters[1 - side];
        const Mods::ShowPokemon &a = *from.pokemon, &b = *to.pokemon;
        float low[3], high[3], ignored[3], front[3];
        Mods::Bounds(*a.model, a.attack, a.impact, low, high);
        Mods::Bounds(*b.model, b.idle, 0, ignored, front);
        from.advance = std::max(0.0f, 2 * kApart - high[2] - 0.6f * front[2]);
        from.attack = 0;
        from.Show(a.attack);
        voice.Say(AttackWords(a));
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
            const float impact = (float)f.pokemon->impact;
            if (before < impact && f.attack >= impact) {
                Fighter& hit = mFighters[1 - side];
                hit.Show(hit.pokemon->hit);
                hit.pushed = 0;
            }
            if (f.attack >= std::max(impact + kReturn, (float)model.clips[f.pokemon->attack].frames)) f.attack = -1;
        }
        if (mAuto && mQuiet >= kAutoPause) Attack(mNext);

        // the camera sways, and comes closer to whoever is about to be hit
        float closer = 0, aside = 0;
        for (int side = 0; side < 2; side++) {
            if (mFighters[side].attack < 0) continue;
            closer = 1;
            aside = side == 0 ? 40.0f : -40.0f;
        }
        const float follow = 1 - std::exp(-seconds * 3.5f);
        mCloser += (closer - mCloser) * follow;
        mAside += (aside - mAside) * follow;
    }

    Port::DemoScene Scene() const {
        Port::DemoScene scene{};
        const float sway = std::sin(mTime * 0.25f);
        const float eye[3] = { 100 * sway + mAside, 95 - 10 * mCloser, 440 - 70 * mCloser }, at[3] = { mAside, 38, 0 };
        std::copy(eye, eye + 3, scene.eye);
        std::copy(at, at + 3, scene.at);
        scene.fov = 40;
        scene.frame = (unsigned)(mTime * 30);
        for (int side = 0; side < 2; side++) {
            const Fighter& f = mFighters[side];
            auto& out = scene.fighters[side];
            out.model = f.pokemon->model.get();
            out.from = f.before, out.to = f.now;
            out.blend = Smooth(f.faded / kFade);
            float x = -kApart;
            if (f.attack >= 0) {
                const float impact = (float)f.pokemon->impact;
                x += f.advance * (f.attack < impact ? Smooth(f.attack / std::max(impact, 1.0f)) : 1 - Smooth((f.attack - impact - 4) / (kReturn - 4)));
            }
            if (f.pushed < 20) x -= kPushed * std::sin(f.pushed / 20 * 3.14159f);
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
    float mTime = 0, mQuiet = 0, mCloser = 0, mAside = 0;
};

// The buttons under the picture
class DemoWindow : public Ship::GuiWindow {
  public:
    DemoWindow(Demo* demo, bool* leave) : GuiWindow("gNoRomDemoOpen", "Diaulos demo"), mDemo(demo), mLeave(leave) {
    }

    void Draw() override {
        const Port::NavInput in = Port::ReadNavInput();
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
        ImFont* font = Port::CardFont(16 * mScale);
        if (font != nullptr) ImGui::PushFont(font);
        for (int side = 0; side < 2; side++) {
            const float x = side == 0 ? 16 : w - 16 - 250;
            Text(x, 8, 250, mDemo->Shown(side), side == 1);
            ImGui::PushID(side);
            if (Button(Tr("Attack"), x, 32, 120)) mDemo->Touched(), mDemo->Attack(side);
            if (Button(Tr("Change"), x + 130, 32, 120)) mDemo->Touched(), mDemo->Change(side);
            ImGui::PopID();
        }
        if (Button(Tr("Back"), w / 2 - 60, 32, 120)) *mLeave = true;
        Text(280, 8, w - 560, Tr("Left / Right: attack   Up / Down: change   B: back"), false, true);
        if (const std::string& error = mDemo->voice.Error(); !error.empty()) { // at the top of the picture
            const std::string text = TrF("No voice: {0}", error);
            const float size = 16 * mScale, pad = 8 * mScale, room = vp->Size.x - 6 * pad;
            const ImVec2 at(vp->Pos.x + 2 * pad, vp->Pos.y + 2 * pad), box = ImGui::GetFont()->CalcTextSizeA(size, FLT_MAX, room, text.c_str());
            ImDrawList* const over = ImGui::GetForegroundDrawList();
            over->AddRectFilled(ImVec2(at.x - pad, at.y - pad), ImVec2(at.x + box.x + pad, at.y + box.y + pad), IM_COL32(0, 0, 0, 170), 5 * mScale);
            over->AddText(ImGui::GetFont(), size, at, IM_COL32_WHITE, text.c_str(), nullptr, room);
        }
        if (font != nullptr) ImGui::PopFont();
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
    Port::NavInput mWas{ true, true, true, true, true, true }; // (what is held at the start is no press)
};

} // namespace

bool Port::RunNoRomDemo(const std::shared_ptr<Fast::Fast3dWindow>& window) {
    static Demo& demo = *new Demo; // (kept: the renderer knows textures by their address)
    if (!demo.Start()) {
        SDL_ShowSimpleMessageBox(SDL_MESSAGEBOX_ERROR, "Diaulos", Tr("The demo's files could not be read."), nullptr);
        return window->IsRunning();
    }
    std::string shots;
    int every = 1, last = 0;
    if (const char* wanted = getenv("PORT_DEMO_SHOTS")) {
        shots = wanted;
        const size_t at = shots.find(';');
        if (at == std::string::npos || sscanf(shots.c_str() + at, ";%d;%d", &every, &last) != 2 || every < 1) return false;
        shots.resize(at);
    }
    const int aspect = Port::AspectSetting(); // the player's setting is for the game: the demo fills a wide window
    CVarSetInteger("gPort.Aspect", 1);
    Port::ApplyAspect();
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
            if (picture % every == 0) Port::SaveScreen((shots + "/demo_" + std::to_string(picture) + ".ppm").c_str());
            if (picture >= last) break;
        }
    }
    window->GetGui()->RemoveGuiWindow(controls->GetName());
    demo.voice.Stop();
    CVarSetInteger("gPort.Aspect", aspect);
    Port::ApplyAspect();
    return shots.empty() && window->IsRunning();
}
