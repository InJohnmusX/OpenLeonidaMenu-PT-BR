#include "misc/nearby_pages.hpp"
#include "misc/nearby_pick.hpp"
#include "vehicle/devices.hpp"
#include "vehicle/stunts.hpp"
#include "vehicle/tuning.hpp"
#include "vehicle/vehicle.hpp"

using namespace ol;

namespace {

constinit NearbyPick pick(EntityKind::Vehicle);

/* Makes a function for vehicles work on entities. */
template <void (*act)(const Vehicle &vehicle)> void withVehicle(const Entity &entity) {
    act(entity.asVehicle());
}

template <void (*apply)(const Vehicle &vehicle, bool on)> void withVehicle(const Entity &entity, bool on) {
    apply(entity.asVehicle(), on);
}

/* --- Destroy and repair ---------------------------------------------------------------------- */

void explode(const Vehicle &vehicle) {
    vehicle.explode();
}

void killEngine(const Vehicle &vehicle) {
    natives::vehicleSetEngineHealth.call(vehicle, 0.0F);
}

void emptyFuel(const Vehicle &vehicle) {
    vehicle.setFuel(0.0F);
}

void refuel(const Vehicle &vehicle) {
    vehicle.setFuel(1.0F);
}

void wash(const Vehicle &vehicle) {
    vehicle.wash();
}

void makeDirty(const Vehicle &vehicle) {
    menu::natives::vehicleSetDirt.call(vehicle, 1.0F);
}

void setOnWheels(const Vehicle &vehicle) {
    vehicle.putOnGround();
}

/* --- Moving ---------------------------------------------------------------------------------- */

void launch(const Vehicle &vehicle) {
    constexpr Vec3 velocity = {.z = 40.0F};
    vehicle.setVelocity(velocity);
}

void speedUp(const Vehicle &vehicle) {
    constexpr float speed = 15.0F; /* metres per second */
    vehicle.push(vehicle.forward(), speed);
}

void crash(const Vehicle &vehicle) {
    constexpr float speed = 60.0F;
    vehicle.push(vehicle.forward(), speed);
}

void stopAtOnce(const Vehicle &vehicle) {
    vehicle.setVelocity({});
    vehicle.setSpin(0.0F, 0.0F, 0.0F);
}

int32_t trick;

void doTrick(const Vehicle &vehicle) {
    stunts::doTrick(vehicle, trick);
}

void bring(const Vehicle &vehicle) {
    constexpr float distance = 6.0F; /* metres */
    constexpr Vec3 above = {.z = 1.0F};
    const Player player = Player::current();
    vehicle.setPosition(alongGround(player.position(), player.forward().horizontal() * distance) + above);
    vehicle.putOnGround();
}

/* --- The people in them ---------------------------------------------------------------------- */

constexpr float driveSpeed = 20.0F;
constexpr int32_t driveStyle = 0x104083;

bool isDriver(const Person &person) {
    return menu::natives::pedSeat.call<int32_t>(person) == seats::driver;
}

/* Those in the traffic often go on as if nothing was said. Who still sits there after a while is put beside it. */
class GettingOut {
  public:
    void start(const Person &person, const Vehicle &vehicle) {
        constexpr int32_t atOnce = 16;
        vehicle.setVelocity({});
        menu::natives::pedLeaveVehicle.call(person, 0, atOnce);
        since_ = frameNumber();
        if (!people_.has(person)) {
            people_.add(person);
        }
    }

    /* Every frame. */
    void update() {
        constexpr uint32_t patience = 60;
        if (people_.isEmpty() || frameNumber() - since_ < patience) {
            return;
        }
        for (const Person &person : people_) {
            if (const Vehicle vehicle = person.vehicle()) {
                person.stop();
                person.setPosition(placeBeside(person, vehicle));
            }
        }
        forget();
    }

    void forget() { people_.clear(); }

  private:
    static Vec3 placeBeside(const Person &person, const Vehicle &vehicle) {
        constexpr float step = 1.8F; /* metres */
        const Vec3 position = person.position();
        const Vec3 right = vehicle.right();
        const bool isOnTheRight = (position - vehicle.position()).dot(right) > 0.0F;
        return position + (right * (isOnTheRight ? step : -step));
    }

    FixedList<Person, 32> people_;
    uint32_t since_ = 0;
};

GettingOut gettingOut;

void getOut(const Person &person, const Vehicle &vehicle) {
    gettingOut.start(person, vehicle);
}

void ejectDriver(const Person &person, const Vehicle &vehicle) {
    if (isDriver(person)) {
        getOut(person, vehicle);
    }
}

void driveToPlayer(const Person &person, const Vehicle &vehicle) {
    constexpr float stopDistance = 6.0F; /* metres */
    if (isDriver(person)) {
        menu::natives::pedDriveTo.call(person, vehicle, Player::current().position(), driveSpeed, driveStyle, 1,
                                       stopDistance, stopDistance, 0, 0);
    }
}

void driveAway(const Person &person, const Vehicle &vehicle) {
    if (isDriver(person)) {
        menu::natives::pedDriveAround.call(person, vehicle, driveSpeed, driveStyle, 0);
    }
}

/* The game does not tell who sits in a vehicle, so this asks the people around the player. */
template <void (*act)(const Person &person, const Vehicle &vehicle)> void withRiders() {
    static NearbyPick::Entities vehicles;
    static bool hasFound;
    constexpr float beyond = 10.0F; /* metres, as a vehicle and its driver are not at the same place */
    vehicles = pick.chosen();
    hasFound = false;
    eachNear(EntityKind::Person, static_cast<float>(nearbyPick::radiusRange.max) + beyond, [](const Entity &entity) {
        const Person person = entity.asPerson();
        const Vehicle vehicle = person.vehicle();
        if (vehicle && vehicles.has(vehicle)) {
            act(person, vehicle);
            hasFound = true;
        }
    });
    if (!hasFound) {
        showHelp("Não há ninguém nele.");
    }
}

/* --- What stays on --------------------------------------------------------------------------- */

void openDoors(const Vehicle &vehicle, bool on) {
    if (on) {
        devices::openDoors(vehicle);
    } else {
        devices::shutDoors(vehicle);
    }
}

void setLights(const Vehicle &vehicle, bool on) {
    constexpr int32_t asUsual = 0;
    constexpr int32_t alwaysOn = 2;
    menu::natives::vehicleSetLights.call(vehicle, on ? alwaysOn : asUsual);
}

constexpr uint32_t hazardFrames = 20;

/* Only one side can be on, so they take turns. */
void setHazards(const Vehicle &vehicle, bool on) {
    const auto side = static_cast<int32_t>(frameNumber() / hazardFrames % 2);
    menu::natives::vehicleIndicator.call(vehicle, 1 - side, false, 0);
    menu::natives::vehicleIndicator.call(vehicle, side, on, 0);
}

void honk(const Vehicle &vehicle, bool on) {
    constexpr int32_t untilStopped = -1;
    if (on) {
        menu::natives::vehicleHonk.call(vehicle, untilStopped);
    } else {
        menu::natives::vehicleStopHonking.call(vehicle);
    }
}

void setSiren(const Vehicle &vehicle, bool on) {
    menu::natives::vehicleSiren.call(vehicle, on);
}

constexpr uint32_t rainbowFrames = 20;

void showRainbow(const Vehicle &vehicle, bool on) {
    if (on) {
        paintRainbow(vehicle, frameNumber() / rainbowFrames);
    }
}

void protectTyres(const Vehicle &vehicle, bool on) {
    menu::natives::vehicleTyresBurst.call(vehicle, !on);
}

int32_t neon;

void useNeon(const Vehicle &vehicle) {
    devices::setNeon(vehicle, neon);
}

constexpr uint32_t pullFrames = 3;

constinit NearbySwitch frozen(pick, nearbyActs::hold);
constinit NearbySwitch invincible(pick, [](const Entity &entity, bool on) { entity.setInvincible(on); });
constinit NearbySwitch invisible(pick, nearbyActs::setInvisible);
constinit NearbySwitch seeThrough(pick, nearbyActs::setSeeThrough);
constinit NearbySwitch locked(pick, withVehicle<devices::lock>);
constinit NearbySwitch open(pick, withVehicle<openDoors>, NearbySwitch::onlyOnce);
constinit NearbySwitch solidTyres(pick, withVehicle<protectTyres>);
constinit NearbySwitch lit(pick, withVehicle<setLights>);
constinit NearbySwitch blinking(pick, withVehicle<setHazards>, hazardFrames);
constinit NearbySwitch honking(pick, withVehicle<honk>, NearbySwitch::onlyOnce);
constinit NearbySwitch alarm(pick, withVehicle<devices::setAlarm>);
constinit NearbySwitch siren(pick, withVehicle<setSiren>);
constinit NearbySwitch rainbow(pick, withVehicle<showRainbow>, rainbowFrames);
constinit NearbySwitch floating(pick, nearbyActs::floatInPlace, NearbySwitch::everyFrame);
constinit NearbySwitch spinning(pick, nearbyActs::spin, NearbySwitch::everyFrame);
constinit NearbySwitch pulled(pick, nearbyActs::pullToPlayer, pullFrames);

NearbySwitch *const switches[] = {
    &frozen,   &invincible, &invisible, &seeThrough, &locked,  &open,     &solidTyres, &lit,
    &blinking, &honking,    &alarm,     &siren,      &rainbow, &floating, &spinning,   &pulled,
};

/* --- The page -------------------------------------------------------------------------------- */

using nearbyPick::action;
using nearbyPick::needed;

/* An action that is made for vehicles. */
template <void (*use)(const Vehicle &vehicle)> constexpr Item act(const char *label, const OffsetId *needs) {
    return action<pick, withVehicle<use>>(label, needs);
}

constexpr const OffsetId *moveNeeds = needs<nearbyActs::moveNeeds>;
constexpr const OffsetId *partNeeds = needs<needed, Vehicle::partNeeds>;
constexpr auto riderNeeds = listOf<needed, menu::natives::pedSeat>;
constexpr auto getOutNeeds = listOf<riderNeeds, menu::natives::pedLeaveVehicle, natives::pedStopTasks,
                                    natives::entityMove, Entity::velocityNeeds>;
constexpr auto driverNeeds =
    listOf<needed, menu::natives::pedSeat, menu::natives::pedDriveTo, menu::natives::pedDriveAround>;

constexpr Item items[] = {
    nearbyPick::amountItem,
    nearbyPick::placeItem<pick>,
    nearbyPick::radiusItem,
    nearbyPick::who<pick>,
    Section("Direção"),
    Action("Dirigir até mim", withRiders<driveToPlayer>).needs(needs<driverNeeds>).about("Só para veículos com motorista"),
    Action("Ir embora", withRiders<driveAway>).needs(needs<driverNeeds>).about("Só para veículos com motorista"),
    Action("Motorista fora", withRiders<ejectDriver>).needs(needs<getOutNeeds>),
    Action("Todos fora", withRiders<getOut>).needs(needs<getOutNeeds>),
    act<speedUp>("Acelerar", moveNeeds),
    act<stopAtOnce>("Parar na hora", moveNeeds),
    Choice("Truque", trick, stunts::trickNames)
        .onConfirm([] { pick.each(withVehicle<doTrick>); })
        .needs(moveNeeds)
        .about("X faz o veículo executar"),
    act<bring>("Teleportar até mim", needs<needed, natives::entitySetPosition, natives::vehicleOnGround>),
    act<setOnWheels>("Pôr nas rodas", needs<needed, natives::vehicleOnGround>),
    Section("Destruir"),
    act<explode>("Explodir", needs<needed, natives::vehicleExplode>),
    action<pick, nearbyActs::setOnFire>("Pôr fogo", needs<nearbyActs::burnNeeds>),
    action<pick, nearbyActs::putOut>("Apagar o fogo", needs<nearbyActs::burnNeeds>),
    act<launch>("Lançar para o céu", moveNeeds),
    act<crash>("Bater", moveNeeds).about("Atira o veículo para frente muito rápido"),
    act<killEngine>("Desligar o motor", needs<needed, natives::vehicleSetEngineHealth>),
    act<devices::burstTyres>("Estourar os pneus", needs<needed, menu::natives::vehicleBreak>),
    act<devices::smashWindows>("Quebrar os vidros", needs<needed, menu::natives::vehicleSmashWindow>),
    act<devices::wreckBody>("Destruir a lataria", needs<needed, menu::natives::vehicleBreak>),
    act<emptyFuel>("Esvaziar o tanque", needs<needed, natives::vehicleSetFuel>),
    Section("Consertar"),
    act<repairVehicle>("Consertar", needs<needed, Vehicle::repairNeeds>),
    act<refuel>("Abastecer", needs<needed, natives::vehicleSetFuel>),
    act<wash>("Lavar", needs<needed, natives::vehicleWash>),
    Section("Visual"),
    act<paintRandomly>("Cor aleatória", partNeeds),
    act<customise>("Visual aleatório", partNeeds).about("Peças e cor aleatórias e o melhor desempenho"),
    act<maxOut>("Melhorar tudo (cromado)", partNeeds).about("As melhores peças e cromado"),
    Choice("Neon embaixo", neon, devices::neonNames)
        .onConfirm([] { pick.each(withVehicle<useNeon>); })
        .needs(partNeeds)
        .about("X coloca"),
    act<makeDirty>("Sujar", needs<needed, menu::natives::vehicleSetDirt>),
    act<devices::lowerWindows>("Abaixar os vidros", needs<needed, menu::natives::vehicleLowerWindows>),
    act<devices::raiseWindows>("Subir os vidros", needs<needed, menu::natives::vehicleRaiseWindow>),
    NearbySwitch::item<rainbow>("Pintura arco-íris", partNeeds),
    NearbySwitch::item<seeThrough>("Transparente", needs<nearbyActs::seeThroughNeeds>),
    NearbySwitch::item<invisible>("Invisível", needs<needed, natives::entityVisible>),
    Section("Liga e desliga"),
    NearbySwitch::item<frozen>("Congelar", needs<needed, menu::natives::entityHold>),
    NearbySwitch::item<invincible>("Invencíveis", needs<needed, Entity::invincibleNeeds>),
    NearbySwitch::item<solidTyres>("Pneus à prova de balas", needs<needed, menu::natives::vehicleTyresBurst>),
    NearbySwitch::item<locked>("Trancar as portas", needs<needed, menu::natives::vehicleLock>),
    NearbySwitch::item<open>("Abrir as portas",
                             needs<needed, menu::natives::vehicleOpenDoor, menu::natives::vehicleShutDoor>),
    NearbySwitch::item<lit>("Faróis ligados", needs<needed, menu::natives::vehicleSetLights>),
    NearbySwitch::item<blinking>("Pisca-alerta", needs<needed, menu::natives::vehicleIndicator>),
    NearbySwitch::item<honking>("Buzinar", needs<needed, menu::natives::vehicleHonk, menu::natives::vehicleStopHonking>),
    NearbySwitch::item<alarm>("Alarme", needs<needed, menu::natives::vehicleStartAlarm, menu::natives::vehicleSetAlarm>),
    NearbySwitch::item<siren>("Sirene", needs<needed, menu::natives::vehicleSiren>),
    NearbySwitch::item<floating>("Sem gravidade", moveNeeds).about("Ele flutua onde está"),
    NearbySwitch::item<spinning>("Girar", moveNeeds),
    NearbySwitch::item<pulled>("Puxar até mim", moveNeeds).about("Ele voa até você e para a 5 m"),
    Section("Outros"),
    action<pick, nearbyActs::remove>("Apagar", needs<needed, Entity::removeNeeds>),
};

void frame() {
    pick.update(items);
    gettingOut.update();
    NearbySwitch::updateAll(switches);
}

void init() {
    pick.forget();
    gettingOut.forget();
    NearbySwitch::forgetAll(switches);
}

} // namespace

const Feature nearbyVehiclesFeature = {.init = init, .frame = frame};

const Page nearbyVehiclesPage = {
    .title = "Veículos próximos",
    .items = items,
    .opened = [](const Page & /*page*/) { pick.open(); },
};
