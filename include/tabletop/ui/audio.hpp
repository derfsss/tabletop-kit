// Sound effects and looping music through SDL 3 audio streams. Everything is
// optional: with no audio device, or a missing file, the game runs silently.
// Each game names its own effects; it plays them by their index in that list.
#pragma once
#include <SDL3/SDL.h>

#include <string>
#include <vector>

namespace tabletop {

class Audio {
public:
    ~Audio();
    // Loads <assetRoot><name>.wav for each effect, and <assetRoot><music>.wav
    // if music is not empty. All effects must share one format.
    bool init(const std::string& assetRoot, const std::vector<std::string>& effects, const std::string& music = {});
    void play(int effect);
    void update();                           // keeps the music queued; call every frame
    void setVolumes(int music, int effects); // 0..10 each
    bool available() const { return dev_ != 0; }

private:
    struct Clip {
        Uint8* data = nullptr;
        Uint32 len = 0;
        SDL_AudioSpec spec{};
    };
    static constexpr int kVoices = 6;
    bool load(Clip& c, const std::string& path);

    SDL_AudioDeviceID dev_ = 0;
    std::vector<Clip> clips_;
    Clip music_;
    SDL_AudioStream* musicStream_ = nullptr;
    SDL_AudioStream* voices_[kVoices]{};
    int nextVoice_ = 0;
    float musicGain_ = 0.5f, sfxGain_ = 0.7f;
};

} // namespace tabletop
