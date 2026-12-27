#include "self/self.hpp"

#include "particles/particles.hpp"

using namespace ol;

namespace {

bool positionFrozen;
int32_t swimSpeed;
bool seatbelt;
int32_t explosion;
int32_t aura;
int32_t auraRange;

constexpr const char *swimNames[] = {"Desligado", "x2", "x3", "x4", nullptr};

/* --- Light ----------------------------------------------------------------------------------- */

struct Color {
    uint8_t red;
    uint8_t green;
    uint8_t blue;
};

constexpr const char *auraNames[] = {
    "Desligado", "Branco", "Vermelho", "Verde", "Azul", "Roxo", "Arco-íris", "Polícia", "Piscando", nullptr,
};
constexpr Color auraColors[] = {
    {.red = 255, .green = 255, .blue = 255}, {.red = 255, .green = 40, .blue = 40},
    {.red = 40, .green = 255, .blue = 40},   {.red = 60, .green = 90, .blue = 255},
    {.red = 180, .green = 60, .blue = 255},
};
constexpr int32_t rainbowAura = 6;
constexpr int32_t policeAura = 7;
constexpr int32_t flickeringAura = 8;

/* One of the colours while the light goes around red, green and blue. */
uint8_t rainbow(uint32_t shift) {
    constexpr uint32_t speed = 4;
    constexpr uint32_t shades = 256;
    const uint32_t at = ((frameNumber() * speed) + (shift * shades)) % (3 * shades);
    if (at >= 2 * shades) {
        return 0;
    }
    return static_cast<uint8_t>(at < shades ? at : (2 * shades) - 1 - at);
}

Color auraColor() {
    constexpr uint32_t blinkFrames = 12;
    if (aura == rainbowAura) {
        return {.red = rainbow(0), .green = rainbow(1), .blue = rainbow(2)};
    }
    if (aura == policeAura) {
        constexpr Color red = {.red = 255, .green = 0, .blue = 0};
        constexpr Color blue = {.red = 0, .green = 0, .blue = 255};
        return (frameNumber() / blinkFrames) % 2 == 0 ? red : blue;
    }
    if (aura == flickeringAura) {
        return auraColors[0];
    }
    return auraColors[aura - 1];
}

/* Like a lamp with a bad contact: it stays on or off for a moment, never for the same time. */
bool isFlickeredOff() {
    constexpr uint32_t shortest = 6; /* frames */
    constexpr int32_t longer = 18;
    static bool isOff;
    static uint32_t changesAt;
    if (frameNumber() >= changesAt) {
        isOff = !isOff;
        changesAt = frameNumber() + shortest + static_cast<uint32_t>(randomBelow(longer));
    }
    return isOff;
}

void shine(const Player &player) {
    constexpr float strength = 4.0F;
    if (aura == flickeringAura && isFlickeredOff()) {
        return;
    }
    const Color color = auraColor();
    menu::natives::light.call(player.position(), color.red, color.green, color.blue, static_cast<float>(auraRange),
                              strength);
}

/* --- The player ------------------------------------------------------------------------------ */

/* A frozen player can still walk, so this puts them back. */
void holdInPlace(const Player &player) {
    static Vec3 place;
    static Player held;
    if (!positionFrozen || !player || player.vehicle()) {
        held = {};
        return;
    }
    if (player != held) {
        held = player;
        place = player.position();
    }
    player.setPosition(place);
}

/* Keeps the player in the seat in a crash. */
void applySeatbelt(const Entity &player, bool on) {
    constexpr int32_t seatbeltFlag = 3;
    natives::pedKeepSeat.call(player, on);
    natives::pedSetFlag.call(player, seatbeltFlag, on);
}

EntitySwitch switches[] = {
    {positionFrozen, [](const Entity &player, bool on) { player.setFrozen(on); }},
    {seatbelt, applySeatbelt},
};

void swimFaster(const Player &player) {
    if (menu::natives::pedSwimming.call<bool>(player)) {
        player.moveBy(player.velocity() * (static_cast<float>(swimSpeed) * frameSeconds()));
    }
}

void frame() {
    const Player player = Player::current();
    holdInPlace(player);
    for (EntitySwitch &each : switches) {
        each.update(player);
    }
    if (!player) {
        return;
    }
    if (aura != 0) {
        shine(player);
    }
    if (swimSpeed != 0) {
        swimFaster(player);
    }
}

void fallOver() {
    constexpr Vec3 below = {.z = 0.5F};
    const Player player = Player::current();
    if (player.vehicle()) {
        showHelp("Saia do veículo primeiro.");
    } else {
        knockOverAt(player.position() - below);
    }
}

void explode() {
    if (explosion != 0) {
        explodeAt(Player::current().position(), chosenExplosion(explosion), 1.0F);
    }
}

constexpr IntRange auraRanges = {.min = 1, .max = 30, .step = 1, .initial = 8};

constexpr Setting settings[] = {
    {"light_aura", aura, auraNames, 0},
    {"light_aura_range", auraRange, auraRanges},
    {"seatbelt", seatbelt, false},
    {"swim_speed", swimSpeed, swimNames, 0},
};

constexpr Item items[] = {
    Toggle("Super-homem (R1 sobe, L1 desce, L3 rápido)", superman)
        .needs(needs<Entity::moveNeeds, natives::entityFreeze>)
        .about("Voe com o analógico esq. para onde olha; paredes e chão param você"),
    Toggle("Mochila a jato (R1 sobe, L1 desce, L3 rápido)", jetpack)
        .needs(needs<Entity::moveNeeds, natives::entityFreeze, natives::entityHeight, particleNeeds>)
        .about("Segure R1 para subir e guie com o analógico esq.; você pousa no chão"),
    Toggle("Congelar posição", positionFrozen)
        .needs(needs<natives::entityFreeze, natives::entityMove>)
        .about("Você fica onde está e nada move você; não vale em veículo"),
    Choice("Nado rápido", swimSpeed, swimNames)
        .withoutPosition()
        .needs(needs<Entity::moveNeeds, menu::natives::pedSwimming>),
    Action("Cair agora", fallOver).needs(needs<natives::explosion>).about("Você cai no chão; só funciona a pé"),
    Toggle("Cinto de segurança", seatbelt)
        .needs(needs<natives::pedKeepSeat, natives::pedSetFlag>)
        .about("Você fica no banco em uma batida"),
    Submenu("Andar na água / no ar, voo", flightPage),
    Submenu("Corpo, visual, som", lookPage),
    Section("Poderes"),
    Toggle("Motoqueiro em chamas", ghostRider)
        .needs(needs<particleNeeds>)
        .about("Chamas em você e no veículo; elas não queimam nada"),
    Choice("Me explodir (mortal)", explosion, explosionNames)
        .onConfirm(explode)
        .needs(needs<natives::pedExplosion>)
        .about("X faz esta explosão onde você está"),
    Toggle("Hulk: invencível, pulo, soco", hulk)
        .needs(
            needs<Entity::invincibleNeeds, Entity::moveNeeds, menu::natives::pedJumping, menu::natives::pedMeleeTarget>)
        .about("Nada machuca, você pula alto e seus socos jogam pessoas e carros"),
    Choice("Aura de luz", aura, auraNames).needs(needs<menu::natives::light>).about("Uma luz que se move com você"),
    Number("Alcance da aura (m)", auraRange, auraRanges).needs(needs<menu::natives::light>),
};

} // namespace

bool hulk;

const Feature abilitiesFeature = {.settings = settings, .frame = frame};

const Page abilitiesPage = {.title = "Habilidades", .items = items};
