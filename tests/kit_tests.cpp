// tabletop-kit's own tests: the random number generator, and (with the UI
// built) the QOI decoder, font loading and drawing on SDL's software
// renderer, with no window.
#include <cstdio>
#include <string>
#include <vector>

#include "tabletop/rng.hpp"

#ifdef TABLETOP_TEST_UI
#include <SDL3/SDL.h>
#include <SDL3/SDL_main.h>

#include "tabletop/ui/qoi.hpp"
#include "tabletop/ui/render.hpp"
#endif

static int g_fail = 0;
#define CHECK(c)                                                                                                       \
    do {                                                                                                               \
        if (!(c)) {                                                                                                    \
            std::printf("FAIL %s:%d: %s\n", __FILE__, __LINE__, #c);                                                   \
            ++g_fail;                                                                                                  \
        }                                                                                                              \
    } while (0)

static void testRng() {
    tabletop::Rng a(12345), b(12345), c(54321);
    bool same = true, differs = false;
    for (int i = 0; i < 1000; ++i) {
        const auto x = a.next(), y = b.next(), z = c.next();
        same = same && x == y;
        differs = differs || x != z;
    }
    CHECK(same);
    CHECK(differs);
    // The sequence is part of the save format of every game: it must never
    // change. Seed 1's first output, as Pioneer Strategy Game has always made it.
    tabletop::Rng one(1);
    CHECK(one.next() == 0xB3F2AF6D0FC710C5ull);
    int counts[6] = {};
    tabletop::Rng r(7);
    for (int i = 0; i < 6000; ++i) {
        const int v = r.below(6);
        CHECK(v >= 0 && v < 6);
        if (v >= 0 && v < 6) ++counts[v];
    }
    for (int n : counts) CHECK(n > 800 && n < 1200);
    std::vector<int> deck(52);
    for (int i = 0; i < 52; ++i) deck[static_cast<size_t>(i)] = i;
    r.shuffle(deck);
    std::vector<bool> seen(52, false);
    for (int v : deck) seen[static_cast<size_t>(v)] = true;
    bool all = true;
    for (bool s : seen) all = all && s;
    CHECK(all);
}

#ifdef TABLETOP_TEST_UI
static void testUi() {
    const std::string root = TABLETOP_TEST_ASSETS;
    size_t size = 0;
    void* data = SDL_LoadFile((root + "font18.qoi").c_str(), &size);
    CHECK(data != nullptr);
    if (data) {
        int w = 0, h = 0;
        std::vector<std::uint8_t> rgba;
        CHECK(tabletop::qoiDecode(static_cast<const std::uint8_t*>(data), size, w, h, rgba));
        CHECK(w > 0 && h > 0 && rgba.size() == static_cast<size_t>(w) * static_cast<size_t>(h) * 4);
        SDL_free(data);
    }
    const std::uint8_t junk[30] = {'n', 'o', 'p', 'e'};
    int w = 0, h = 0;
    std::vector<std::uint8_t> rgba;
    CHECK(!tabletop::qoiDecode(junk, sizeof junk, w, h, rgba));

    SDL_Surface* surf = SDL_CreateSurface(320, 120, SDL_PIXELFORMAT_RGBA32);
    CHECK(surf != nullptr);
    if (!surf) return;
    SDL_Renderer* sr = SDL_CreateSoftwareRenderer(surf);
    CHECK(sr != nullptr);
    if (!sr) return;
    tabletop::Renderer gfx;
    CHECK(gfx.init(sr, root));
    CHECK(gfx.textWidth("Card Table") > 40);
    CHECK(gfx.lineHeight(tabletop::Font::Big) > gfx.lineHeight(tabletop::Font::Small));
    gfx.fillRect(0, 0, 320, 120, {0, 0, 0});
    gfx.text("Card Table", 10, 10, {255, 255, 255});
    tabletop::Input in;
    in.mx = 50;
    in.my = 80;
    in.click = true;
    CHECK(gfx.button(in, 20, 60, 120, 40, "Play"));
    CHECK(gfx.takeClicked());
    CHECK(!gfx.takeClicked());
    CHECK(!gfx.button(in, 200, 60, 100, 40, "Quit"));
    SDL_RenderPresent(sr);
    // Some text pixels are white, and the button's fill is the theme's hover colour.
    int white = 0;
    const auto* px = static_cast<const std::uint8_t*>(surf->pixels);
    for (int y = 0; y < 40; ++y)
        for (int x = 0; x < 200; ++x) {
            const std::uint8_t* p = px + y * surf->pitch + x * 4;
            if (p[0] > 200 && p[1] > 200 && p[2] > 200) ++white;
        }
    CHECK(white > 30);
    const std::uint8_t* b = px + 70 * surf->pitch + 30 * 4;
    CHECK(b[0] == gfx.theme.buttonHover.r && b[1] == gfx.theme.buttonHover.g && b[2] == gfx.theme.buttonHover.b);
    // Missing textures are reported, not fatal.
    CHECK(gfx.tex("no_such_image") == nullptr);
    SDL_DestroyRenderer(sr);
    SDL_DestroySurface(surf);
}
#endif

int main(int, char**) {
    testRng();
#ifdef TABLETOP_TEST_UI
    testUi();
#endif
    if (g_fail) {
        std::printf("%d check(s) failed\n", g_fail);
        return 1;
    }
    std::printf("all kit tests passed\n");
    return 0;
}
