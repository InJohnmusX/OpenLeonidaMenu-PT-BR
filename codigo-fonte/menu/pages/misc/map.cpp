#include "misc/minimap_shape.hpp"
#include "misc/misc.hpp"

#include "common/map_mark.hpp"
#include "common/second_press.hpp"
#include "teleport/teleport.hpp"

using namespace ol;

namespace {

/* --- Minimap --------------------------------------------------------------------------------- */

constexpr uint32_t zooms[] = {0, 0x3589012a, 0x111bf7a4}; /* the game's own names for 60 and 30% */
static_assert(count(minimapZoomNames) == count(zooms) + 1, "one name for each zoom");

constexpr int32_t unknownZoom = -1;
int32_t appliedZoom;

/* Missions may change it too. */
void keepZoom() {
    constexpr uint32_t applyFrames = 60;
    if (isMinimapRound()) {
        appliedZoom = unknownZoom;
        return;
    }
    const bool isTime = minimapZoom != 0 && frameNumber() % applyFrames == 0;
    if (minimapZoom != appliedZoom || isTime) {
        menu::natives::minimapZoom.call(zooms[minimapZoom]);
        appliedZoom = minimapZoom;
    }
}

/* --- The part that is not discovered yet ----------------------------------------------------- */

/* The map has hundreds of areas, which the game uncovers when the player gets there. This visits all of them, over
 * some seconds. */
class MapRevealer {
  public:
    /* It is saved with the game, so the first press only asks. */
    void press() {
        if (isRunning() || !question_.confirms("Isso fica no seu save. Aperte de novo para revelar o mapa todo.")) {
            return;
        }
        next_ = 0;
        showHelp("Revelando o mapa...");
    }

    void update() {
        constexpr int32_t placesPerFrame = 500;
        if (!isRunning()) {
            return;
        }
        const int32_t end = clamp(next_ + placesPerFrame, 0, places);
        for (; next_ < end; next_++) {
            reveal(next_);
        }
        if (!isRunning()) {
            showHelp("O mapa todo foi revelado.");
        }
    }

    void reset() { *this = {}; }

  private:
    /* Even twice this step finds all the areas. */
    static constexpr float step = 50.0F; /* metres */
    static constexpr float west = -10400.0F;
    static constexpr float south = -10400.0F;
    static constexpr int32_t columns = 261;
    static constexpr int32_t rows = 381;
    static constexpr int32_t places = columns * rows;

    [[nodiscard]] bool isRunning() const { return next_ < places; }

    static void reveal(int32_t place) {
        constexpr uint32_t mainMap = 0x36548962;
        const auto column = static_cast<float>(place % columns);
        const auto row = static_cast<float>(place / columns); // NOLINT(bugprone-integer-division): whole rows
        menu::natives::mapReveal.call(Vec3{.x = west + (column * step), .y = south + (row * step)}, mainMap);
    }

    int32_t next_ = places;
    SecondPress question_;
};

MapRevealer revealer;

/* --- Marks of the menu ----------------------------------------------------------------------- */

void removeMarks() {
    showHelp(removeAllMapMarks() > 0 ? "As marcas do menu sumiram." : "Não há marcas do menu.");
}

/* --- The page -------------------------------------------------------------------------------- */

constexpr Setting settings[] = {
    {"minimap_zoom", minimapZoom, minimapZoomNames, 0},
};

constexpr Item items[] = {
    minimapShapeItem,
    Choice("Zoom do minimapa", minimapZoom, minimapZoomNames)
        .needs(needs<menu::natives::minimapZoom>)
        .about("Longe mostra mais do mapa; não faz nada com o formato Círculo"),
    Action("Revelar o mapa todo (para sempre)", [] { revealer.press(); })
        .needs(needs<menu::natives::mapReveal>)
        .about("Fica no seu save, por isso é preciso apertar duas vezes"),
    Toggle("Mostrar o nome de cada área", showsAreaNames)
        .needs(needs<areaNamesNeeds>)
        .about("Quando você chega a outra parte do mapa"),
    Action("Tirar marcas deixadas pelo menu", removeMarks)
        .needs(needs<mapMarkNeeds, menu::addresses::mapMarks>)
        .about("Para marcas que ficaram no mapa depois de fechar o menu"),
};

} // namespace

const Feature mapFeature = {
    .settings = settings,
    .init =
        [] {
            appliedZoom = unknownZoom;
            revealer.reset();
        },
    .frame =
        [] {
            keepZoom();
            revealer.update();
        },
};

const Page mapPage = {.title = "Menu do mapa", .items = items};
