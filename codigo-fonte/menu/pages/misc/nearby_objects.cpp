#include "misc/nearby_pages.hpp"
#include "misc/nearby_pick.hpp"
#include "spooner/spooner.hpp"

using namespace ol;

namespace {

constinit NearbyPick pick(EntityKind::Object);

/* --- Once ------------------------------------------------------------------------------------ */

/* The game leaves objects asleep until something touches them. */
void push(const Entity &object, const Vec3 &velocity) {
    menu::natives::entityHold.call(object, false);
    menu::natives::entityWake.call(object);
    object.setVelocity(velocity);
}

void launch(const Entity &object) {
    constexpr Vec3 velocity = {.z = 40.0F};
    push(object, velocity);
}

void jump(const Entity &object) {
    constexpr Vec3 velocity = {.z = 6.0F};
    push(object, velocity);
}

void kick(const Entity &object) {
    constexpr float speed = 18.0F; /* metres per second */
    constexpr Vec3 upwards = {.z = 0.4F};
    const Vec3 away = (object.position() - Player::current().position()).horizontal().normalized();
    push(object, (away + upwards) * speed);
}

Vec3 inFrontOfPlayer(float distance) {
    const Player player = Player::current();
    return player.position() + (player.forward().horizontal() * distance);
}

void bring(const Entity &object) {
    constexpr float distance = 2.5F; /* metres */
    object.setPosition(inFrontOfPlayer(distance));
}

void goThere() {
    constexpr Vec3 beside = {.x = 1.5F, .z = 1.0F};
    if (const Entity object = pick.one()) {
        Player::teleport(objectPosition(object.object()) + beside);
    } else {
        showHelp("Não há nada por perto em que usar isso.");
    }
}

void putOnGround(const Entity &object) {
    constexpr Vec3 above = {.z = 0.5F};
    const Vec3 place = objectPosition(object.object());
    float ground = 0.0F;
    if (surfaceBelow(place + above, ground)) {
        const float below = propBounds(object).min.z;
        object.setPosition({.x = place.x, .y = place.y, .z = ground - below});
    }
}

void copy() {
    if (const Entity object = pick.one()) {
        spawnObject(object.model());
    } else {
        showHelp("Não há nada por perto em que usar isso.");
    }
}

/* --- What stays on --------------------------------------------------------------------------- */

void letThrough(const Entity &object, bool on) {
    menu::natives::entityCollision.call(object, !on, 0, 1);
}

/* It follows the player at the height of the chest. */
void carry(const Entity &object, bool on) {
    constexpr float distance = 2.0F; /* metres */
    constexpr float followSpeed = 8.0F;
    constexpr Vec3 above = {.z = 0.3F};
    if (on) {
        push(object, (inFrontOfPlayer(distance) + above - objectPosition(object.object())) * followSpeed);
    } else {
        object.setVelocity({});
    }
}

void orbit(const Entity &object, bool on) {
    constexpr float distance = 4.0F; /* metres from the player */
    constexpr float speed = 9.0F;    /* metres per second */
    constexpr float correction = 4.0F;
    if (!on) {
        object.setVelocity({});
        return;
    }
    const Vec3 way = objectPosition(object.object()) - Player::current().position();
    const Vec3 outwards = way.horizontal().normalized();
    const Vec3 around = {.x = -outwards.y, .y = outwards.x};
    const Vec3 back = outwards * ((distance - way.horizontalLength()) * correction);
    push(object, (around * speed) + back + Vec3{.z = -way.z * correction});
}

constexpr uint32_t pullFrames = 3;

constinit NearbySwitch frozen(pick, nearbyActs::hold);
constinit NearbySwitch passable(pick, letThrough);
constinit NearbySwitch invisible(pick, nearbyActs::setInvisible);
constinit NearbySwitch seeThrough(pick, nearbyActs::setSeeThrough);
constinit NearbySwitch floating(pick, nearbyActs::floatInPlace, NearbySwitch::everyFrame);
constinit NearbySwitch spinning(pick, nearbyActs::spin, NearbySwitch::everyFrame);
constinit NearbySwitch pulled(pick, nearbyActs::pullToPlayer, pullFrames);
constinit NearbySwitch carried(pick, carry, NearbySwitch::everyFrame);
constinit NearbySwitch orbiting(pick, orbit, NearbySwitch::everyFrame);

NearbySwitch *const switches[] = {
    &frozen, &passable, &invisible, &seeThrough, &floating, &spinning, &pulled, &carried, &orbiting,
};

/* --- The page -------------------------------------------------------------------------------- */

using nearbyPick::action;
using nearbyPick::needed;

constexpr const OffsetId *moveNeeds =
    needs<nearbyActs::moveNeeds, menu::natives::entityHold, menu::natives::entityWake>;

constexpr Item items[] = {
    nearbyPick::amountItem,
    nearbyPick::placeItem<pick>,
    nearbyPick::radiusItem,
    nearbyPick::who<pick>,
    Section("Mover"),
    NearbySwitch::item<carried>("Levar na minha frente", moveNeeds).about("Vai com você até você desligar"),
    action<pick, bring>("Teleportar até mim", needs<needed, natives::entitySetPosition>),
    Action("Me teleportar até ele", goThere).needs(needs<needed, Player::teleportNeeds>),
    action<pick, kick>("Chutar", moveNeeds).about("Ele voa para longe de você"),
    action<pick, jump>("Pular", moveNeeds),
    action<pick, launch>("Lançar para o céu", moveNeeds),
    action<pick, putOnGround>("Pôr no chão", needs<needed, natives::entitySetPosition, natives::surfaceHeight>),
    NearbySwitch::item<orbiting>("Voar ao meu redor", moveNeeds).about("Ele gira ao seu redor, a 4 m"),
    NearbySwitch::item<pulled>("Puxar até mim", moveNeeds).about("Ele voa até você e para a 5 m"),
    NearbySwitch::item<floating>("Sem gravidade", moveNeeds).about("Ele flutua onde está"),
    NearbySwitch::item<spinning>("Girar", moveNeeds),
    Section("Liga e desliga"),
    NearbySwitch::item<frozen>("Congelar", needs<needed, menu::natives::entityHold>),
    NearbySwitch::item<passable>("Atravessar", needs<needed, menu::natives::entityCollision>),
    NearbySwitch::item<invisible>("Invisível", needs<needed, natives::entityVisible>),
    NearbySwitch::item<seeThrough>("Transparente", needs<nearbyActs::seeThroughNeeds>),
    Section("Destruir"),
    action<pick, nearbyActs::explode>("Explodir", needs<needed, natives::pedExplosion>),
    action<pick, nearbyActs::setOnFire>("Pôr fogo", needs<nearbyActs::burnNeeds>),
    action<pick, nearbyActs::putOut>("Apagar o fogo", needs<nearbyActs::burnNeeds>),
    Section("Outros"),
    Action("Fazer uma cópia", copy).needs(needs<needed, propNeeds>),
    action<pick, nearbyActs::remove>("Apagar", needs<needed, Entity::removeNeeds>),
};

void frame() {
    pick.update(items);
    NearbySwitch::updateAll(switches);
}

void init() {
    pick.forget();
    NearbySwitch::forgetAll(switches);
}

} // namespace

const Feature nearbyObjectsFeature = {.init = init, .frame = frame};

const Page nearbyObjectsPage = {
    .title = "Objetos próximos",
    .items = items,
    .opened = [](const Page & /*page*/) { pick.open(); },
};
