#include "spooner/spooner.hpp"

#include "common/map_mark.hpp"
#include "common/spawned.hpp"
#include "spooner/around.hpp"
#include "spooner/made.hpp"
#include "spooner/objects.hpp"
#include "spooner/peds.hpp"

using namespace ol;

namespace {

bool isHeld; /* whether they stay in place when something hits them */
Spawned<Entity, 64> placed;

void hold(const Entity &prop) {
    menu::natives::entityHold.call(prop, isHeld);
}

void appeared(const Entity &prop) {
    if (!prop) {
        showHelp("O objeto não carregou. Tente de novo.");
        return;
    }
    natives::entityKeep.call(prop, true, 0);
    hold(prop);
    placed.add(prop);
}

void deleteLastObject() {
    if (!placed.removeLast()) {
        showHelp("Nada para apagar.");
    }
}

void deleteLastSpawned() {
    if (!deleteLastPed()) {
        showHelp("Ninguém para apagar.");
    }
}

void deleteSpawnedPeds() {
    if (!deleteAllPeds()) {
        showHelp("Ninguém para apagar.");
    }
}

void deleteEverything() {
    placed.removeAll();
    deleteAllPeds();
}

void changeHold() {
    placed.forgetGone();
    for (const Entity &prop : placed) {
        hold(prop);
    }
}

/* --- On the map ------------------------------------------------------------------------------ */

bool isOnMap;

template <int32_t most> class Marks {
  public:
    template <typename T> void show(List<const T> entities) {
        int32_t used = 0;
        for (const T &entity : entities) {
            if (used < most) {
                marks_[used].show(objectPosition(entity.object()));
                used++;
            }
        }
        hideFrom(used);
    }

    void hide() { hideFrom(0); }

  private:
    void hideFrom(int32_t first) {
        for (int32_t i = first; i < most; i++) {
            marks_[i].hide();
        }
    }

    MapMark marks_[most];
};

Marks<64> objectMarks;
Marks<32> pedMarks;

void frame() {
    constexpr uint32_t framesBetween = 30;
    if (!isOnMap) {
        objectMarks.hide();
        pedMarks.hide();
    } else if (frameNumber() % framesBetween == 0) {
        placed.forgetGone();
        objectMarks.show<Entity>(placed);
        pedMarks.show(spawnedPeds());
    }
}

/* --- The page -------------------------------------------------------------------------------- */

extern Page objectsPage;

void openGroups(const Page & /*page*/) {
    static Catalog objects;
    objects = {
        .groups = objectGroups,
        .choose = [](const CatalogEntry &entry) { spawnObject(entry.id); },
        .needs = needs<propNeeds>,
    };
    objects.open(objectsPage);
}

Page objectsPage = {.title = "Criar objetos", .opened = openGroups};

constexpr Setting settings[] = {
    {"freeze_objects", isHeld, false},
    {"spooner_on_map", isOnMap, false},
};

constexpr const OffsetId *removeNeeds = needs<Entity::removeNeeds>;

constexpr Item items[] = {
    Submenu("Criar objetos", objectsPage),
    Submenu("Criar pessoas e animais", pedsPage),
    Submenu("Animais", animalsPage),
    Submenu("Objetos ao meu redor", aroundPage).about("Mostra o que há em até 40 m; vá até lá, copie ou apague"),
    Submenu("Tudo o que criei", madePage)
        .needs(needs<menu::natives::entityAttached>)
        .about("Vá até cada um, traga até você ou apague"),
    Section("Remover coisas"),
    Action("Apagar último objeto", deleteLastObject).needs(removeNeeds),
    Action("Apagar todos os objetos", [] { placed.removeAll(); }).needs(removeNeeds),
    Action("Apagar última pessoa", deleteLastSpawned).needs(removeNeeds),
    Action("Apagar pessoas e animais criados", deleteSpawnedPeds).needs(removeNeeds).about("Os animais da chuva também"),
    Action("Apagar tudo o que foi criado", deleteEverything)
        .needs(removeNeeds)
        .about("Todos os objetos, pessoas e animais; veículos ficam"),
    Section("Configurações"),
    Toggle("Congelar objetos criados", isHeld)
        .onChange(changeHold)
        .needs(needs<menu::natives::entityHold>)
        .about("Eles ficam no lugar quando algo bate neles"),
    Toggle("Mostrar coisas criadas no mapa", isOnMap).needs(needs<mapMarkNeeds>),
};

} // namespace

void spawnObject(uint64_t model) {
    constexpr float distance = 4.0F; /* metres */
    constexpr float below = 0.8F;
    const Player player = Player::current();
    const Vec3 forward = player.forward();
    const Vec3 step = {.x = forward.x * distance, .y = forward.y * distance, .z = -below};
    if (!requestProp({.model = model, .position = player.position() + step, .forward = forward}, appeared)) {
        showHelp("Espere o último objeto aparecer.");
    }
}

const Feature spoonerFeature = {.settings = settings, .frame = frame};

const Page spoonerPage = {.title = "Menu de objetos", .items = items};
