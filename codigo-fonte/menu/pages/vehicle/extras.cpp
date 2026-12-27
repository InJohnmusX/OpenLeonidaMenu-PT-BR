#include "vehicle/car_weapons.hpp"
#include "vehicle/carry.hpp"
#include "vehicle/crowd.hpp"
#include "vehicle/devices.hpp"
#include "vehicle/gadgets.hpp"
#include "vehicle/handling.hpp"
#include "vehicle/stunts.hpp"
#include "vehicle/tyre_smoke.hpp"
#include "vehicle/vehicle.hpp"

using namespace ol;

namespace {

bool frozen;
bool burning;
int32_t transparency;

void applyFreeze(const Entity &vehicle, bool on) {
    vehicle.setFrozen(on);
}

/* Holds a vehicle where it is. With a driver in it, the game's own freeze does nothing. */
class Standstill {
  public:
    void update(const Entity &vehicle) {
        constexpr float drift = 0.02F; /* metres that nobody sees */
        constexpr float jump = 1.0F;   /* a teleport, and not the engine */
        if (!frozen || !vehicle) {
            vehicle_ = {};
            return;
        }
        const float moved = vehicle.distanceTo(place_);
        if (vehicle != vehicle_ || moved > jump) {
            vehicle_ = vehicle;
            place_ = vehicle.position();
        } else if (moved > drift) {
            vehicle.setPosition(place_);
        }
        vehicle.setVelocity({});
        vehicle.setSpin(0.0F, 0.0F, 0.0F);
    }

  private:
    Entity vehicle_;
    Vec3 place_;
};

Standstill standstill;

void applyFire(const Entity &vehicle, bool on) {
    if (!on) {
        menu::natives::entityStopBurning.call(vehicle, 0.0F, 0, 0);
    } else if (!menu::natives::entityBurning.call<bool>(vehicle)) {
        menu::natives::entityBurn.call(vehicle, 1.0F, 0, 0);
    }
}

/* The game moves a passenger to the wheel after a while. The player stays until they get out or take the wheel. */
class SeatHold {
  public:
    /* The player may still be held from when the menu was loaded before. */
    static void reset() { isOn_ = true; }

    static void set(const Player &player, int32_t seat) {
        isOn_ = seat != seats::driver;
        player.setStaysInSeat(isOn_);
    }

    /* Else they would also stay a passenger of the next car that they get in on that side. */
    static void update(const Player &player) {
        if (isOn_ && natives::pedSetFlag.isKnown() && !player.vehicle()) {
            isOn_ = false;
            player.setStaysInSeat(false);
        }
    }

  private:
    static inline bool isOn_ = false;
};

constexpr const char *transparencyNames[] = {"Desligado", "25 %", "50 %", "75 %", "Invisível", nullptr};

void applyTransparency(const Entity &vehicle, bool on) {
    constexpr int32_t opacities[] = {255, 90, 75, 40, 0}; /* vehicles stay solid above 100 */
    static_assert(count(transparencyNames) == count(opacities) + 1, "one name for each opacity");
    if (on) {
        menu::natives::entitySetAlpha.call(vehicle, opacities[transparency], 0);
    } else {
        menu::natives::entityResetAlpha.call(vehicle);
    }
}

bool isSeeThrough;

EntitySwitch switches[] = {
    {frozen, applyFreeze},
    {burning, applyFire},
    {isSeeThrough, applyTransparency},
};

void frame() {
    const Vehicle vehicle = Player::current().lastVehicle();
    SeatHold::update(Player::current());
    stunts::update();
    gadgets::update();
    carWeapons::update();
    carry::update();
    isSeeThrough = transparency != 0;
    standstill.update(vehicle);
    for (EntitySwitch &each : switches) {
        each.update(vehicle);
    }
}

void changeTransparency() {
    if (transparency != 0) {
        applyTransparency(Player::current().lastVehicle(), true);
    }
}

/* Counted from the driver, who has 0. The vehicle is empty when the player is in none. */
struct Seating {
    Player player = Player::current();
    Vehicle vehicle = player.vehicle();
    int32_t count = vehicle.seatCount();
    int32_t current = menu::natives::pedSeat.call<int32_t>(player) - seats::driver;

    [[nodiscard]] bool isFree(int32_t seat) const { return seat < count && vehicle.isSeatFree(seat + seats::driver); }

    void take(int32_t seat) const {
        SeatHold::set(player, seat + seats::driver);
        player.enter(vehicle, seat + seats::driver);
    }
};

/* Says so when the player is in no vehicle, or when it has no free seat to move to. */
template <bool (*move)(const Seating &seating)> void changeSeat() {
    const Seating seating;
    if (!seating.vehicle) {
        showHelp("Entre em um veículo primeiro.");
    } else if (!move(seating)) {
        showHelp("Não há lugar livre.");
    }
}

bool takeNextSeat(const Seating &seating) {
    for (int32_t i = 1; i < seating.count; i++) {
        const int32_t seat = (seating.current + i) % seating.count;
        if (seating.isFree(seat)) {
            seating.take(seat);
            return true;
        }
    }
    return false;
}

/* The seats lie in pairs, side by side. */
bool climbOver(const Seating &seating) {
    const int32_t beside = seating.current % 2 == 0 ? seating.current + 1 : seating.current - 1;
    if (!seating.isFree(beside)) {
        return false;
    }
    SeatHold::set(seating.player, beside + seats::driver);
    menu::natives::pedShiftSeat.call(seating.player, seating.vehicle, beside + seats::driver);
    return true;
}

bool sitInTheBack(const Seating &seating) {
    constexpr int32_t firstBehind = 2;
    if (seating.current >= firstBehind) {
        return true;
    }
    for (int32_t seat = firstBehind; seat < seating.count; seat++) {
        if (seating.isFree(seat)) {
            seating.take(seat);
            return true;
        }
    }
    return false;
}

void bringVehicle() {
    constexpr float distance = 5.0F; /* metres */
    constexpr Vec3 above = {.z = 1.0F};
    const Player player = Player::current();
    const Vehicle vehicle = player.lastVehicle();
    if (!vehicle || player.vehicle()) {
        showHelp("Saia de um veículo primeiro.");
        return;
    }
    vehicle.setPosition(alongGround(player.position(), player.forward().horizontal() * distance) + above);
    vehicle.putOnGround();
}

void clone() {
    if (const Vehicle vehicle = Player::current().lastVehicle()) {
        spawnVehicle(static_cast<VehicleModel>(vehicle.model()));
    } else {
        showHelp("Você ainda não usou um veículo.");
    }
}

void killEngine() {
    natives::vehicleSetEngineHealth.call(Player::current().lastVehicle(), 0.0F);
}

constexpr const OffsetId *moveNeeds = needs<stuntNeeds>;
constexpr auto seatNeeds = listOf<menu::natives::pedSeat, Vehicle::seatNeeds>;

constexpr Item items[] = {
    Section("Carro"),
    Toggle("Congelar veículo", frozen)
        .needs(needs<natives::entityFreeze, natives::entityMove, natives::entitySpin, Entity::velocityNeeds>)
        .about("Seu veículo não se move até você desligar isto"),
    Toggle("Carro em chamas", burning)
        .needs(needs<menu::natives::entityBurn, menu::natives::entityStopBurning>)
        .about("Desligar apaga o fogo"),
    Toggle("Modo drift (pneus escorregadios)", driftMode)
        .needs(needs<handlingNeeds, menu::addresses::handlingWheels>)
        .about("Seu carro desliza fácil nas curvas; substitui Aderência em Dirigibilidade"),
    Section("Direção"),
    Toggle("Parada instantânea (L2+X)", stunts::instantStop).needs(moveNeeds),
    Choice("Armas no carro (segure R3)", carWeapons::weapon, carWeapons::weaponNames)
        .needs(needs<carWeapons::needed>)
        .about("Atiram enquanto você dirige; bombas precisam de 20 m de altura"),
    Toggle("Suspensão hidráulica (L1 + analógico)", gadgets::hydraulics)
        .needs(moveNeeds)
        .about("Aperte L1 para saltar; o analógico esq. inclina o carro"),
    Toggle("Bomba de colisão", crowd::collisionBomb)
        .needs(needs<crowdNeeds, natives::pedExplosion>)
        .about("Uma batida forte faz uma explosão na frente do seu carro"),
    Choice("Truque (no carro, X executa)", stunts::trick, stunts::trickNames)
        .onConfirm(stunts::runTrick)
        .needs(moveNeeds)
        .about("Estilingue puxa o carro para trás e atira para frente"),
    Number("Limitador (km/h, 0 = não)", stunts::speedLimit, stunts::speedLimits).needs(moveNeeds),
    Toggle("Dirigir sozinho ao ponto marcado", gadgets::autoDrive)
        .onChange(gadgets::changeAutoDrive)
        .needs(
            needs<menu::natives::pedDriveTo, natives::pedStopTasks, menu::natives::pedSeat, menu::addresses::waypoint>)
        .about("O jogo dirige por você e para quando chega"),
    Choice("Manobra (segure R1)", stunts::balance, stunts::balanceNames)
        .needs(moveNeeds)
        .about("Mantém o carro em duas rodas enquanto você segura R1"),
    Toggle("Girar", stunts::spin).needs(moveNeeds).about("Seu carro gira o tempo todo"),
    Section("Visual"),
    Choice("Transparente", transparency, transparencyNames)
        .withoutPosition()
        .onChange(changeTransparency)
        .needs(needs<menu::natives::entitySetAlpha, menu::natives::entityResetAlpha>)
        .about("Só o visual: ainda bate nas coisas"),
    Choice("Cor da fumaça dos pneus", tyreSmoke::color, tyreSmoke::colorNames).needs(needs<tyreSmoke::needed>),
    Section("Bancos"),
    Action("Próximo banco", changeSeat<takeNextSeat>).needs(needs<seatNeeds, Person::enterNeeds>),
    Action("Passar para o banco ao lado", changeSeat<climbOver>)
        .needs(needs<seatNeeds, menu::natives::pedShiftSeat, natives::pedSetFlag>),
    Action("Sentar atrás", changeSeat<sitInTheBack>).needs(needs<seatNeeds, Person::enterNeeds>),
    Section("Último carro"),
    Choice("Levar carro mais próximo", carry::mode, carry::modeNames)
        .needs(needs<carry::needed>)
        .about("O veículo mais próximo em 25 m vai com você até escolher Desligado"),
    Action("Último carro: venha até mim", bringVehicle)
        .needs(needs<natives::entityMove, natives::vehicleOnGround, addresses::entityObject>)
        .about("Põe o último veículo que você usou na sua frente; só a pé"),
    Action("Clonar último carro (modelo)", clone)
        .needs(needs<vehicleNeeds>)
        .about("Um novo do mesmo modelo, sem a pintura e as peças"),
    Section("Destruição"),
    Action("Desligar motor de vez", killEngine).needs(needs<natives::vehicleSetEngineHealth>),
    Action("Esvaziar combustível", [] { Player::current().lastVehicle().setFuel(0.0F); }).needs(needs<natives::vehicleSetFuel>),
    Action("Estourar pneus", [] { devices::burstTyres(Player::current().lastVehicle()); })
        .needs(needs<menu::natives::vehicleBreak>),
    Action("Destruir lataria", [] { devices::wreckBody(Player::current().lastVehicle()); })
        .needs(needs<menu::natives::vehicleBreak>),
    Action("Explodir veículo", [] { Player::current().lastVehicle().explode(); }).needs(needs<natives::vehicleExplode>),
};

void init() {
    SeatHold::reset();
    carry::reset();
}

} // namespace

const Feature extrasFeature = {.init = init, .frame = frame};

const Page extrasPage = {.title = "Extras", .items = items};
