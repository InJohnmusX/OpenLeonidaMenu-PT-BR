#include "animations/animations.hpp"

#include "animations/behaviour.hpp"
#include "animations/clip.hpp"
#include "animations/clips.hpp"
#include "animations/favourites.hpp"
#include "animations/paired.hpp"
#include "animations/people.hpp"

using namespace ol;

namespace {

bool loop;
int32_t blend;

Clip chosen;

/* What the menu shows about the clip that was played last. */
class NowPlaying {
  public:
    void start() { seenAt_ = frameNumber(); }
    void stop() { progress_ = -1.0F; }

    /* Call it in every frame. */
    void update() {
        const Person person = animated::firstOfPeople();
        const bool canAsk = chosen && person && areKnown(needs<menu::natives::animationProgress>);
        const float progress = canAsk ? chosen.progress(person) : 0.0F;
        if (progress > 0) {
            seenAt_ = frameNumber();
            progress_ = progress;
        } else if (frameNumber() - seenAt_ > patience) {
            stop();
        }
    }

    void write(TextWriter &out) const {
        if (progress_ < 0) {
            out.append("Nada");
            return;
        }
        out.append(nameOf(chosen), ", ", static_cast<int32_t>(progress_ * 100.0F), " %");
    }

  private:
    static constexpr uint32_t patience = 10; /* frames, as it is at 0 between two rounds */

    float progress_ = -1.0F;
    uint32_t seenAt_ = 0;
};

NowPlaying nowPlaying;

void start() {
    constexpr float blendSeconds[] = {0.25F, 0.5F, 1.0F};
    const List<const Person> people = animated::choosePeople();
    for (const Person &person : people) {
        chosen.play(person, blendSeconds[blend], loop);
    }
    nowPlaying.start();
    if (people.size() == 0) {
        showHelp("Não há ninguém a pé para fazer isso.");
    }
}

ClipLoader loader(start);

void stop() {
    loader.cancel();
    nowPlaying.stop();
    animated::stopPeople();
}

void choose(const CatalogEntry &entry) {
    chosen = Clip::of(entry);
    loader.load(chosen);
}

void reset() {
    loader.cancel();
    nowPlaying.stop();
    chosen = {};
    animated::forgetPeople();
}

constexpr const char *blendNames[] = {"Desligado", "Suave", "Muito suave", nullptr};

constexpr Setting settings[] = {
    {"animation_on", animated::playOn, animated::target::names, animated::target::me},
    {"animation_radius", animated::radius, animated::radiusRange},
    {"animation_loop", loop, true},
    {"animation_blend", blend, blendNames, 1},
    {"favourite_clips", favouriteClips::numbers},
};

constexpr const OffsetId *playNeeds = needs<clipNeeds, natives::pedStopTasks, nearbyNeeds>;

constexpr Item favouriteItem = Action("Pôr ou tirar a última animação das favoritas", [] {
                                   favouriteClips::change(chosen);
                               }).about("A animação que você usou por último");

void openClips(const Page &page);

Page clipsPage = {.title = "Clipes", .opened = openClips};

void openClips(const Page & /*page*/) {
    static Catalog clips;
    clips = {
        .groups = clipGroups,
        .choose = choose,
        .needs = playNeeds,
        .above = &favouriteItem,
    };
    clips.open(clipsPage);
}

void openFavourites(const Page &page);

Page favouritesPage = {.title = "Clipes favoritos", .opened = openFavourites};

void openFavourites(const Page & /*page*/) {
    static CatalogEntry entries[favouriteClips::most];
    static CatalogGroup group;
    static Catalog favourites;
    const int32_t size = favouriteClips::size();
    for (int32_t i = 0; i < size; i++) {
        const Clip clip = favouriteClips::at(i);
        entries[i] = {.name = nameOf(clip), .id = clip.id()};
    }
    group.entries = {entries, size};
    favourites = {.groups = {&group, 1}, .choose = choose, .needs = playNeeds};
    favourites.openGroup(favouritesPage, 0);
    if (size == 0) {
        showHelp("Você ainda não tem animações favoritas.");
    }
}

constexpr Item items[] = {
    Action("Parar animação", stop).needs(needs<natives::pedStopTasks>),
    Info("Em uso agora", [](TextWriter &out) { nowPlaying.write(out); }).needs(needs<menu::natives::animationProgress>),
    Choice("Usar em", animated::playOn, animated::target::names)
        .about("Quem faz as animações; todos precisam estar a pé"),
    Number("Raio (m)", animated::radius, animated::radiusRange).about("Para Usar em: todas as pessoas próximas"),
    Submenu("Clipes", clipsPage),
    Submenu("Clipes favoritos", favouritesPage),
    favouriteItem,
    Submenu("Animações em dupla", pairedPage).about("Você e a pessoa mais próxima fazem uma juntos"),
    Submenu("Coisas para fazer", thingsToDoPage).about("Fumar, sentar, treinar ou trabalhar, até você parar"),
    Submenu("Rosto e andar", facePage),
    Section("Como as animações são feitas"),
    Toggle("Repetir", loop).about("Repete a animação até você parar"),
    Choice("Transição", blend, blendNames).about("Suavidade na passagem de um movimento para outro"),
};

} // namespace

const Feature animationsFeature = {
    .settings = settings,
    .init = reset,
    .frame =
        [] {
            loader.update();
            nowPlaying.update();
        },
};

const Page animationsPage = {.title = "Menu de animações", .items = items};
