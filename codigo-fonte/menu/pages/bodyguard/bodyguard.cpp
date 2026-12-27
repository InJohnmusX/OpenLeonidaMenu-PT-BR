#include "bodyguard/bodyguard.hpp"

#include "animations/animations.hpp"
#include "bodyguard/formation.hpp"
#include "common/arming.hpp"
#include "common/fight.hpp"
#include "common/open_place.hpp"
#include "common/people.hpp"
#include "common/spawned.hpp"
#include "weapon/weapon.hpp"

using namespace ol;

namespace {

constexpr int32_t mostGuards = FormationOrders::most;

constexpr Weapon weapons[] = {
    Weapon::None,    Weapon::GirardiES9, Weapon::AdBPD90, Weapon::FortuneAndSonMoreland850,
    Weapon::Duke556, Weapon::KozlovKZ59, Weapon::AdBM350,
};
constexpr const char *weaponNames[] = {
    "Nenhum", "Girardi ES9", "AdB PD-90", "Fortune & Son Moreland 850", "Duke 556", "Kozlov KZ-59", "AdB M350", nullptr,
};
static_assert(count(weaponNames) == count(weapons) + 1, "one name for each weapon");

/* Whom they attack without being told. */
enum class Targets : int32_t { Enemies, PoliceToo, Everybody, Nobody };
constexpr const char *targetNames[] = {"Meus inimigos", "A polícia também", "Todos por perto", "Ninguém", nullptr};

int32_t amount;
int32_t weapon;
int32_t targets;
bool invincible;
bool following;
bool attackTarget;
bool holdFire;
int32_t chaseDistance;
int32_t formation;
int32_t spacing;
uint64_t model;
bool randomLook;
int32_t chosen; /* the guard to delete, from 1 */

Spawned<Person, mostGuards> guards;
int32_t wanted; /* still to come */
FormationOrders orders;
Arming arming;
float fightLeft; /* seconds, after the player shot */
bool isFighting;
Spawned<Person, mostGuards> attacking; /* those who were told to */

/* --- New guards ------------------------------------------------------------------------------ */

void appeared(const Person &guard) {
    if (guard) {
        addGuard(guard);
    } else {
        wanted = 0;
        showHelp("O guarda-costas não carregou. Tente de novo.");
    }
}

uint64_t nextModel() {
    constexpr int32_t armedGroups = 3; /* the police, emergency services and gangs */
    if (randomLook) {
        return randomModel(peopleGroups[peopleGroup::police + randomBelow(armedGroups)]);
    }
    return model != 0 ? model : randomModel(peopleGroups[0]);
}

void spawnNext() {
    constexpr float nearest = 2.0F; /* metres */
    constexpr float farthest = 5.0F;
    const Player player = Player::current();
    const PersonRequest request = {
        .model = nextModel(),
        .position = openPlaceAround(player, nearest, farthest),
        .forward = player.forward(),
    };
    if (requestPerson(request, appeared)) {
        wanted--;
    }
}

/* --- What they do ---------------------------------------------------------------------------- */

bool mayShoot() {
    return !holdFire || fightLeft > 0.0F;
}

Person aimedPerson() {
    constexpr float reach = 150.0F;
    RayEnd aim;
    if (!attackTarget || !padInput().isHeld(buttons::l2) || !cameraRay(reach, aim)) {
        return {};
    }
    const Person person = aim.entity.asPerson();
    return guards.has(person) ? Person() : person;
}

bool isTarget(const Person &person) {
    switch (static_cast<Targets>(targets)) {
    case Targets::Enemies:
        return isEnemy(person);
    case Targets::PoliceToo:
        return isEnemy(person) || (groupOf(person) == PersonGroup::Police && person.isAlive());
    case Targets::Everybody:
        return person.isOut() && person.isAlive() && !person.isAnimal() && !guards.has(person) && !isFriend(person);
    case Targets::Nobody:
        break;
    }
    return false;
}

/* The same one until the fight is over, or else the nearest. */
Person nearestTarget() {
    constexpr float radius = 40.0F;
    static Person nearest;
    static float best;
    if (nearest && nearest.distanceTo(Player::current()) < radius && isTarget(nearest)) {
        return nearest;
    }
    nearest = {};
    best = radius;
    eachNear(EntityKind::Person, radius, [](const Entity &entity) {
        const Person person = entity.asPerson();
        const float distance = person.distanceTo(Player::current());
        if (distance < best && isTarget(person)) {
            nearest = person;
            best = distance;
        }
    });
    return nearest;
}

/* An order starts an attack from the beginning, so everybody gets it only once. Nobody in the player's crew obeys it:
 * they stay with the player. */
void attackOnce(const Person &guard, const Person &target) {
    if (target && !attacking.has(guard)) {
        natives::pedLeaveCrew.call(guard);
        guard.attack(target);
        attacking.add(guard);
    }
}

void endFight() {
    for (const Person &guard : guards) {
        if (following && !isInConvoy(guard)) {
            guard.followPlayer();
        }
    }
}

void think() {
    static Person target;
    const Person found = findTarget();
    if (found != target) {
        target = found;
        attacking.forgetAll();
    }
    attacking.forgetGone();
    if (isFighting != static_cast<bool>(found)) {
        isFighting = !isFighting;
        orders.forget();
        if (!isFighting) {
            endFight();
        }
    }
    for (const Person &guard : guards) {
        if (isInConvoy(guard)) {
            if (!isDrivingInConvoy(guard)) {
                attackOnce(guard, target);
            }
        } else if (guard.distanceTo(Player::current()) > static_cast<float>(chaseDistance)) {
            guard.stop();
            orders.forget();
            if (following && attacking.has(guard)) {
                guard.followPlayer();
            }
            attacking.forget(guard);
        } else {
            attackOnce(guard, target);
        }
    }
}

bool isAnyInConvoy() {
    // NOLINTNEXTLINE(readability-use-anyofallof): there is no standard library here
    for (const Person &guard : guards) {
        if (isInConvoy(guard)) {
            return true;
        }
    }
    return false;
}

void walkAlong() {
    if (Player::current().vehicle() || isAnyInConvoy()) {
        orders.forget();
    } else {
        orders.update(guards, static_cast<Formation>(formation), static_cast<float>(spacing));
    }
}

void frame() {
    constexpr uint32_t placeFrames = 15;
    constexpr uint32_t thinkFrames = 30;
    constexpr float fightSeconds = 10.0F;
    if (wanted > 0) {
        spawnNext();
    }
    if (isPlayerShooting()) {
        fightLeft = fightSeconds;
    } else if (fightLeft > 0.0F) {
        fightLeft -= frameSeconds();
    }
    guards.forgetGone();
    if (guards.isEmpty()) {
        return;
    }
    if (following && !isFighting && frameNumber() % placeFrames == 0) {
        walkAlong();
    }
    if (frameNumber() % thinkFrames == 0) {
        think();
    }
    if (arming.isDone()) {
        eachGuard([](const Person &guard) { guard.inventory().equip(guardWeapon()); });
        attacking.forgetAll(); /* without a gun they gave up */
    }
}

/* --- The page -------------------------------------------------------------------------------- */

void changeInvincible() {
    eachGuard([](const Person &guard) { guard.setInvincible(invincible); });
}

void changeFollowing() {
    orders.forget();
    attacking.forgetAll();
    if (following) {
        eachGuard([](const Person &guard) { guard.followPlayer(); });
    } else {
        eachGuard([](const Person &guard) { guard.stopFollowing(); });
    }
}

void giveWeapon() {
    guards.forgetGone();
    if (guards.isEmpty() || guardWeapon() == Weapon::None) {
        showHelp("Escolha uma arma e crie um guarda-costas primeiro.");
    }
    eachGuard([](const Person &guard) { arming.give(guard, guardWeapon()); });
}

void reviveNear() {
    constexpr float radius = 5.0F;
    static bool any;
    any = false;
    eachNear(EntityKind::Person, radius, [](const Entity &entity) {
        const Person person = entity.asPerson();
        if (!person.isAlive()) {
            person.revive();
            any = true;
        }
    });
    if (!any) {
        showHelp("Não há ninguém morto ao seu lado.");
    }
}

void deleteOne() {
    guards.forgetGone();
    if (!guards.remove(chosen - 1)) {
        showHelp("Não há guarda-costas com esse número.");
    }
}

void deleteAll() {
    wanted = 0;
    if (!guards.removeAll()) {
        showHelp("Não há guarda-costas.");
    }
}

/* --- Others who follow the player ------------------------------------------------------------- */

/* The number of the crew that somebody belongs to, or -1. */
int32_t crewOf(const Person &person) {
    constexpr int32_t none = -1;
    auto *const find = menu::addresses::crewMember.function<uintptr_t(uint32_t number)>();
    const uintptr_t object = person.object();
    const uintptr_t member = find && object ? find(memory::read<uint32_t>(object + values::entityId.get())) : 0;
    if (!member || memory::read<int32_t>(member + menu::values::crewMemberCrews.get()) <= 0) {
        return none;
    }
    return memory::read<uint8_t>(member + menu::values::crewMemberCrew.get());
}

/* Everybody in the player's crew or away from it to fight, but not who belongs to a mission. */
FixedList<Person, 32> companions() {
    constexpr float radius = 200.0F;
    static FixedList<Person, 32> found;
    static int32_t crew;
    found.clear();
    crew = crewOf(Player::current());
    if (crew < 0) {
        return found;
    }
    eachNear(EntityKind::Person, radius, [](const Entity &entity) {
        const Person person = entity.asPerson();
        const bool isGuard = guards.has(person);
        if (attacking.has(person) || (crewOf(person) == crew && (isGuard || !person.isFromMission()))) {
            found.add(person);
        }
    });
    return found;
}

void sendAway() {
    const FixedList<Person, 32> people = companions();
    for (const Person &person : people) {
        person.stopFollowing();
        if (guards.has(person)) {
            person.setInvincible(false);
            guards.forget(person);
        }
        walkAround(person);
    }
    orders.forget();
    if (people.isEmpty()) {
        showHelp("Ninguém segue você.");
    }
}

void deleteCompanions() {
    const FixedList<Person, 32> people = companions();
    for (const Person &person : people) {
        person.remove();
    }
    if (people.isEmpty()) {
        showHelp("Ninguém segue você.");
    }
}

/* Fills the free seats of the player's vehicle. */
void takeAlong() {
    static Vehicle vehicle;
    vehicle = Player::current().vehicle();
    guards.forgetGone();
    if (!vehicle || guards.isEmpty()) {
        showHelp("Entre em um veículo e crie um guarda-costas primeiro.");
        return;
    }
    eachGuard([](const Person &guard) {
        const int32_t seatCount = vehicle.insideSeatCount() + seats::driver;
        for (int32_t seat = seats::passenger; seat < seatCount && guard.vehicle() != vehicle; seat++) {
            if (vehicle.isSeatFree(seat)) {
                guard.enter(vehicle, seat);
                return;
            }
        }
    });
}

void killAll() {
    eachGuard([](const Person &guard) { guard.kill(); });
    guards.forgetAll();
}

void reset() {
    guards.forgetAll();
    wanted = 0;
    chosen = 1;
    fightLeft = 0.0F;
    isFighting = false;
    attacking.forgetAll();
    arming.forget();
    orders.forget();
}

constexpr IntRange amountRange = {.min = 1, .max = mostGuards, .step = 1, .initial = 1};
constexpr IntRange chaseRange = {.min = 10, .max = 150, .step = 10, .initial = 60};
constexpr IntRange spacingRange = {.min = 1, .max = 8, .step = 1, .initial = 2};
constexpr IntRange chosenRange = {.min = 1, .max = mostGuards, .step = 1, .initial = 1};

const Setting settings[] = {
    {"guard_count", amount, amountRange},     {"guard_chase", chaseDistance, chaseRange},
    {"guard_weapon", weapon, weaponNames, 1}, {"guard_invincible", invincible, true},
    {"guard_attack", attackTarget, true},     {"guard_follow", following, true},
    {"guard_hold_fire", holdFire, false},     {"guard_formation", formation, formationNames, 0},
    {"guard_spacing", spacing, spacingRange}, {"guard_targets", targets, targetNames, 0},
};

void chooseModel(const CatalogEntry &entry) {
    model = entry.id;
    randomLook = false;
    showHelp(entry.name);
}

extern Page modelPage;

void openModels(const Page & /*page*/) {
    static Catalog models;
    models = {.groups = peopleGroups, .choose = chooseModel, .gameNameOf = guideNameOf};
    models.open(modelPage);
}

Page modelPage = {.title = "Escolher modelo", .opened = openModels};

constexpr const OffsetId *removeNeeds = needs<Entity::removeNeeds>;
constexpr auto companionNeeds = listOf<nearbyNeeds, menu::addresses::crewMember>;

constexpr Item items[] = {
    Action("Criar guarda-costas", [] { wanted = amount; })
        .needs(needs<personNeeds, fightNeeds, Person::followNeeds, natives::pedAccuracy>)
        .about("Tantos quanto diz Quantidade; até 16 ao mesmo tempo"),
    Number("Quantidade", amount, amountRange),
    Section("Modelo"),
    Submenu("Escolher modelo", modelPage).about("Desliga Visual aleatório para cada um"),
    Toggle("Visual aleatório para cada um", randomLook),
    Section("Comportamento"),
    Toggle("Invencíveis", invincible).onChange(changeInvincible).needs(needs<Entity::invincibleNeeds>),
    Toggle("Me seguir", following).onChange(changeFollowing).needs(needs<Person::followNeeds>),
    Choice("Eles atacam", targets, targetNames)
        .needs(needs<fightNeeds, friendNeeds, nearbyNeeds>)
        .about("Quem eles atacam em até 40 m, sem ordem"),
    Toggle("Atacar meu alvo", attackTarget)
        .needs(needs<fightNeeds, cameraRayNeeds>)
        .about("Mire em alguém com L2 e eles atacam também"),
    Toggle("Não atirar até eu atirar", holdFire)
        .needs(needs<menu::natives::pedShooting>)
        .about("Eles param 10 segundos após o seu último tiro"),
    Number("Distância máx. de perseguição (m)", chaseDistance, chaseRange)
        .about("Eles voltam quando estão mais longe de você do que isso"),
    Choice("Formação", formation, formationNames).needs(needs<formationNeeds>),
    Number("Espaço (m)", spacing, spacingRange).about("Para Formação: a distância entre eles"),
    Section("Equipamento"),
    Choice("Arma", weapon, weaponNames).about("Para novos guardas; a linha abaixo dá para os que você já tem"),
    Action("Dar arma aos guardas", giveWeapon).needs(needs<Inventory::weaponNeeds>),
    Submenu("Roupas e armas", guardLooksPage),
    Submenu("Animações dos guardas", animationsPage),
    Section("Veículos"),
    Submenu("Comboio", convoyPage),
    Submenu("Motorista", chauffeurPage),
    Action("Pôr guardas no meu carro", takeAlong)
        .needs(needs<Person::enterNeeds, Vehicle::seatNeeds>)
        .about("Eles ocupam os lugares livres na hora"),
    Section("Outras ações"),
    Submenu("Companheiros", companionsPage),
    Submenu("Outras pessoas", otherPedsPage),
    Submenu("Ações do jogador", playerActionsPage),
    Action("Reviver morto ao meu lado", reviveNear)
        .needs(needs<Person::reviveNeeds, nearbyNeeds>)
        .about("Todos os mortos em até 5 m"),
    Section("Gerenciar guardas"),
    Action("Apagar todos os guarda-costas", deleteAll).needs(removeNeeds),
    Number("Guarda para apagar", chosen, chosenRange).about("1 é o primeiro que você criou"),
    Action("Apagar este guarda", deleteOne).needs(removeNeeds),
    Action("Matar todos os guarda-costas", killAll).needs(needs<Person::healthNeeds>),
    Section("Todos que me seguem"),
    Action("Mandar embora", sendAway)
        .needs(needs<companionNeeds, Person::followNeeds, menu::natives::pedWander>)
        .about("Eles vão embora e voltam a ser pessoas comuns; não vale para os de missão"),
    Action("Apagar", deleteCompanions)
        .needs(needs<companionNeeds, Entity::removeNeeds>)
        .about("Todos que seguem você; não os de missão"),
};

} // namespace

Weapon guardWeapon() {
    return weapons[weapon];
}

void eachGuard(void (*visit)(const Person &guard)) {
    guards.forgetGone();
    for (const Person &guard : guards) {
        visit(guard);
    }
}

void addGuard(const Person &person) {
    constexpr int32_t accuracy = 60;
    guards.add(person);
    if (following) {
        person.followPlayer();
    }
    makeBrave(person);
    person.setAccuracy(accuracy);
    person.setInvincible(invincible);
    arming.give(person, guardWeapon());
}

void callGuard(const Person &guard) {
    orders.forget();
    attacking.forget(guard);
    if (following) {
        guard.followPlayer();
    }
}

Person findTarget() {
    if (!mayShoot()) {
        return {};
    }
    const Person aimed = aimedPerson();
    return aimed ? aimed : nearestTarget();
}

bool areGuardsFighting() {
    return isFighting;
}

const Feature bodyguardFeature = {.settings = settings, .init = reset, .frame = frame};

const Page bodyguardPage = {.title = "Menu de guarda-costas", .items = items};
