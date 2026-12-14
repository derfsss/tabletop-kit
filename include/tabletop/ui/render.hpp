// Drawing helpers over SDL 3's 2D renderer: textures from a game's assets
// folder, bitmap fonts, filled shapes, and a small immediate-mode input
// state for buttons. From Pioneer Strategy Game.
#pragma once
#include <SDL3/SDL.h>

#include <map>
#include <string>
#include <vector>

namespace tabletop {

struct Color {
    Uint8 r, g, b, a = 255;
};

// A piece of text in one colour, for textRunsWrapped.
struct TextRun {
    std::string s;
    Color c;
    Color bg{0, 0, 0, 0}; // a filled box behind the piece, when bg.a > 0
};

// The three font atlases every game ships (font14, font18, font28b in the
// kit's assets folder).
enum class Font { Small, Normal, Big };

struct Input {
    float mx = 0, my = 0;
    bool click = false; // left button pressed this frame
    bool rclick = false;
    bool down = false;
    float wheel = 0;
    std::string typed; // text typed this frame
    bool backspace = false, enter = false, escape = false;
    SDL_Keycode key = 0; // last key pressed this frame
    bool in(float x, float y, float w, float h) const { return mx >= x && mx < x + w && my >= y && my < y + h; }
    // Clears the per-frame fields (call after drawing a frame).
    void endFrame() {
        click = rclick = false;
        wheel = 0;
        typed.clear();
        backspace = enter = escape = false;
        key = 0;
    }
    // Updates from one SDL event (already in render coordinates).
    void handle(const SDL_Event& e);
};

// Colours of buttons and panels; each game may set its own.
struct Theme {
    Color button{92, 70, 46}, buttonHover{120, 92, 58}, buttonSelected{196, 140, 52}, buttonDisabled{70, 66, 60, 200};
    Color buttonEdge{230, 200, 140}, buttonEdgeDisabled{120, 110, 100};
    Color buttonText{255, 246, 225}, buttonTextDisabled{150, 142, 130};
    // Space a button keeps clear beside its label, both sides together.
    float buttonPadding = 12;
};

class Renderer {
public:
    // assetRoot ends with a path separator, e.g. "assets/".
    bool init(SDL_Renderer* r, const std::string& assetRoot);
    // After the SDL renderer was replaced (its textures went with the old one):
    // forget them and load again on the new one.
    bool reset(SDL_Renderer* r) {
        cache_.clear();
        for (FontData& f : fonts_) f.tex = nullptr;
        return init(r, root_);
    }
    SDL_Renderer* sdl() const { return r_; }
    Theme theme;

    // Textures by asset name ("card_back" loads assets/card_back.qoi); nullptr if missing.
    SDL_Texture* tex(const std::string& name);
    void image(const std::string& name, float x, float y, float w = -1, float h = -1, Color tint = {255, 255, 255},
               float alpha = 1.0f);

    float textWidth(const std::string& s, Font f = Font::Normal) const;
    float lineHeight(Font f = Font::Normal) const;
    void text(const std::string& s, float x, float y, Color c, Font f = Font::Normal);
    void textCentered(const std::string& s, float cx, float y, Color c, Font f = Font::Normal);
    // Word-wraps into width w; returns the height used.
    float textWrapped(const std::string& s, float x, float y, float w, Color c, Font f = Font::Small, bool draw = true);
    // Text with a 1-pixel edge in `edge` all round, so any colour reads on any background.
    void textOutlined(const std::string& s, float x, float y, Color c, Font f = Font::Normal, Color edge = {0, 0, 0});
    // Word-wraps runs of differently coloured text into width w, as one paragraph
    // (a word may span runs); returns the height used. A run with a bg colour
    // gets a filled box behind it (one box across the spaces of a run of
    // several words). With edge.a > 0 the other pieces are drawn with textOutlined.
    float textRunsWrapped(const std::vector<TextRun>& runs, float x, float y, float w, Font f = Font::Small,
                          bool draw = true, Color edge = {0, 0, 0, 0});

    void fillRect(float x, float y, float w, float h, Color c);
    void rect(float x, float y, float w, float h, Color c);
    void panel(float x, float y, float w, float h, Color fill, Color edge);
    void line(float x0, float y0, float x1, float y1, float thick, Color c);
    void circle(float cx, float cy, float rad, Color c);
    void ring(float cx, float cy, float rad, float thick, Color c);
    void polygon(const std::vector<SDL_FPoint>& pts, Color c); // convex, filled
    void polyline(const std::vector<SDL_FPoint>& pts, float thick, Color c, bool closed = true);

    // Immediate-mode button. Returns true when clicked.
    bool button(const Input& in, float x, float y, float w, float h, const std::string& label, bool enabled = true,
                bool selected = false, Font f = Font::Normal);
    // True once after any button was clicked (for the click sound).
    void markClicked() { clicked_ = true; }
    bool takeClicked() {
        bool c = clicked_;
        clicked_ = false;
        return c;
    }

private:
    struct Glyph {
        int x = 0, y = 0, w = 0, h = 0, xoff = 0, yoff = 0, adv = 0;
    };
    struct FontData {
        SDL_Texture* tex = nullptr;
        int lineHeight = 0, ascent = 0;
        Glyph glyphs[128];
    };
    bool loadFont(FontData& f, const std::string& name);
    const FontData& font(Font f) const { return fonts_[static_cast<int>(f)]; }

    SDL_Renderer* r_ = nullptr;
    std::string root_;
    std::map<std::string, SDL_Texture*> cache_;
    FontData fonts_[3];
    bool clicked_ = false;
};

} // namespace tabletop
