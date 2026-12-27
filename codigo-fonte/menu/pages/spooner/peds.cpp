#include "spooner/peds.hpp"

#include "common/open_place.hpp"
#include "common/people.hpp"
#include "common/spawned.hpp"

using namespace ol;

namespace {

constexpr int32_t mostRain = 30;

constexpr const char *animalNames[] = {"Cachorros", "Gatos", "Pássaros", "Vida marinha", "Répteis", "Fazenda", "Selvagens", nullptr};
static_assert(count(animalNames) == peopleGroup::animals + 1, "one name for each group of animals");

int32_t animal;
bool isRaining;
int32_t rainAmount;

Spawned<Person, 32> peds;
Spawned<Person, mostRain> rain;

uint64_t randomAnimal() {
    return randomModel(peopleGroups[peopleGroup::firstAnimals + animal]);
}

void appeared(const Person &person) {
    if (person) {
        peds.add(person);
    } else {
        showHelp("Eles não carregaram. Tente de novo.");
    }
}

void frame() {
    constexpr uint32_t framesBetween = 20;
    constexpr float nearest = 3.0F; /* metres */
    constexpr float farthest = 14.0F;
    constexpr Vec3 sky = {.z = 15.0F};
    if (!isRaining || frameNumber() % framesBetween != 0) {
        return;
    }
    rain.forgetGone();
    while (rain.size() >= rainAmount) {
        rain.remove(0);
    }
    const Player player = Player::current();
    const PersonRequest request = {
        .model = randomAnimal(),
        .position = randomAround(player.position(), nearest, farthest) + sky,
        .forward = player.forward(),
    };
    requestPerson(request, [](const Person &fallen) {
        if (fallen) {
            rain.add(fallen);
        }
    });
}

void reset() {
    peds.forgetAll();
    rain.forgetAll();
}

constexpr IntRange rainRange = {.min = 4, .max = mostRain, .step = 2, .initial = 16};

constexpr Setting settings[] = {
    {"animal_rain_max", rainAmount, rainRange},
};

void openGroups(const Page & /*page*/) {
    static Catalog everybody;
    everybody = {
        .groups = peopleGroups,
        .choose = [](const CatalogEntry &entry) { spawnPed(entry.id); },
        .needs = needs<personNeeds>,
        .gameNameOf = guideNameOf,
    };
    everybody.open(pedsPage);
}

constexpr Item animalItems[] = {
    Choice("Animal", animal, animalNames).about("O tipo de animal para as linhas abaixo"),
    Action("Criar animal", [] { spawnPed(randomAnimal()); }).needs(needs<personNeeds>),
    Toggle("Chuva de animais", isRaining).needs(needs<personNeeds>).about("Eles caem do céu ao seu redor"),
    Number("Máximo da chuva", rainAmount, rainRange).about("Quando há mais, os mais antigos somem"),
};

} // namespace

void spawnPed(uint64_t model) {
    constexpr float distance = 3.0F; /* metres */
    const Player player = Player::current();
    const Vec3 forward = player.forward().horizontal();
    const PersonRequest request = {
        .model = model,
        .position = openPlaceAlong(player, forward * distance),
        .forward = forward * -1.0F,
    };
    if (!requestPerson(request, appeared)) {
        showHelp("Espere o último aparecer.");
    }
}

List<const Person> spawnedPeds() {
    peds.forgetGone();
    return peds;
}

bool deleteLastPed() {
    return peds.removeLast();
}

bool deleteAllPeds() {
    const bool any = peds.removeAll();
    return rain.removeAll() || any;
}

const Feature pedsFeature = {.settings = settings, .init = reset, .frame = frame};

Page pedsPage = {.title = "Pessoas e animais", .opened = openGroups};

const Page animalsPage = {.title = "Animais", .items = animalItems};
