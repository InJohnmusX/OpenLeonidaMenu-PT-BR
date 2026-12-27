#include "world/world.hpp"

#include "common/picture_change.hpp"
#include "world/density.hpp"

using namespace ol;

namespace {

bool ghostTown;
bool emp;

/* Traffic can drive on without an engine, so this also takes its speed away. */
void cutPower(const Entity &vehicle) {
    constexpr float speedLeft = 0.6F;
    cutEngine(vehicle);
    Vec3 velocity = vehicle.velocity();
    velocity.x *= speedLeft;
    velocity.y *= speedLeft;
    vehicle.setVelocity(velocity);
}

/* Each counts for one frame. */
void keepEmpty() {
    constexpr NativeId densities[] = {
        menu::natives::peopleDensity,
        menu::natives::streetPeopleDensity,
        menu::natives::scenarioDensity,
        menu::natives::trafficDensity,
    };
    for (const NativeId &density : densities) {
        density.call(0.0F);
    }
}

/* --- Blackout -------------------------------------------------------------------------------- */

int32_t blackout;
constexpr const char *blackoutNames[] = {"Desligado", "Cidade", "Tudo", nullptr};
constexpr int32_t everything = 2;

/* A test of the game that is never shown. Not all of them will do: some are switched off or have a low priority. */
BorrowedChange darkness(0x68ce9624, 7);

PictureChange::Number pictureNumber(uint32_t id, float value) {
    return {.id = id, .value = value, .unknown = 0.0F};
}

/* The far lights of the city have a switch of their own. The game may turn it back, such as when it loads another part
 * of the city. */
void switchFarLights(bool out) {
    constexpr uint32_t framesBetween = 60;
    static bool applied;
    if (out != applied || (out && frameNumber() % framesBetween == 0)) {
        menu::natives::lampsOut.call(out);
        applied = out;
    }
}

constexpr const OffsetId *blackoutNeeds = needs<borrowedChangeNeeds, menu::natives::lampsOut, menu::values::pictureGlow,
                                                menu::values::pictureLamps, menu::values::pictureLights>;

void updateBlackout() {
    if (!areKnown(blackoutNeeds)) {
        return;
    }
    switchFarLights(blackout != 0);
    const auto glow = static_cast<uint32_t>(menu::values::pictureGlow.get());
    if (blackout == 0) {
        darkness.hide(pictureNumber(glow, 1.0F));
        return;
    }
    const auto lamps = static_cast<uint32_t>(menu::values::pictureLamps.get());
    const auto lights = static_cast<uint32_t>(menu::values::pictureLights.get());
    darkness.show({
        pictureNumber(glow, 0.0F),
        pictureNumber(glow + 3, 0.0F),
        pictureNumber(glow + 5, 0.0F),
        pictureNumber(lamps, 0.0F),
        pictureNumber(blackout == everything ? lights : lamps, 0.0F),
    });
}

/* --- People and traffic ---------------------------------------------------------------------- */

void init() {
    darkness.reset();
}

void frame() {
    constexpr uint32_t empFrames = 15;
    constexpr float empRadius = 100.0F; /* metres */
    static bool isEmpty;
    updateBlackout();
    if (ghostTown) {
        keepEmpty();
        if (!isEmpty) {
            clearStreets();
        }
    }
    isEmpty = ghostTown;
    if (emp && frameNumber() % empFrames == 0) {
        eachNear(EntityKind::Vehicle, empRadius, cutPower);
    }
}

constexpr Item items[] = {
    Section("Ambiente"),
    Submenu("Menu do clima", weatherPage).icon(icons::umbrella),
    Submenu("Menu da água", waterPage),
    Submenu("Menu do tempo", timePage).icon(icons::clock),
    Submenu("Céu e física", skyPage).about("Sem gravidade, meteoros, fogos, um buraco negro e mais"),
    Choice("Apagão", blackout, blackoutNames)
        .needs(blackoutNeeds)
        .about("Cidade apaga as luzes da cidade; Tudo apaga também todas as outras"),
    Section("Pessoas e trânsito"),
    Submenu("Trânsito", trafficPage).icon(icons::car),
    Number("Quantidade de pessoas (%)", peoplePercent, peopleRange)
        .needs(needs<peopleDensityNeeds>)
        .about("Acima de 100 também aumenta o limite do jogo, o que pode baixar o FPS"),
    Toggle("Ruas lotadas", packedStreets)
        .needs(needs<trafficDensityNeeds, fillNeeds>)
        .about("Tantos carros quanto o jogo permite"),
    Submenu("Modo invencível para pessoas", pedGodPage).about("Impede que outras pessoas sejam feridas"),
    Toggle("Cidade fantasma", ghostTown)
        .needs(needs<menu::natives::peopleDensity, menu::natives::streetPeopleDensity, menu::natives::scenarioDensity,
                     menu::natives::trafficDensity>)
        .about("Tira todas as pessoas e carros, e não vêm novos"),
    Action("Encher as ruas agora", fillStreets).needs(needs<fillNeeds>).about("Traz novas pessoas e carros na hora"),
    Toggle("Modo PEM", emp)
        .needs(needs<nearbyNeeds, natives::vehicleStartEngine, natives::entitySetVelocity>)
        .about("Desliga os motores de todos os veículos em até 100 m, menos o seu"),
    Submenu("Limpar área", clearPage).about("Remove carros, pessoas, animais ou objetos ao seu redor"),
    Submenu("Portas e cofres", locksPage),
    Section("Eventos especiais"),
    Submenu("Caos e zumbis", chaosPage),
};

} // namespace

void cutEngine(const Entity &vehicle) {
    natives::vehicleStartEngine.call(vehicle, false, true, false);
}

const Feature worldFeature = {.init = init, .frame = frame};

const Page worldPage = {.title = "Menu do mundo", .items = items};
