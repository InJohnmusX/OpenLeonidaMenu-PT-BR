#include "vehicle/devices.hpp"
#include "vehicle/rainbow_neon.hpp"
#include "vehicle/vehicle.hpp"

using namespace ol;

namespace {

bool doorsOpen;
int32_t door; /* 0 for all, or its number */
int32_t doorAction;
bool locked;
int32_t windowAction;
int32_t lights; /* as the game wants it */
int32_t indicators;
bool engineOn;
bool alarm;
bool siren;
bool sirenMuted;

/* --- Doors and windows ----------------------------------------------------------------------- */

constexpr const char *doorActions[] = {"Abrir", "Fechar", "Arrancar", nullptr};
constexpr const char *windowActions[] = {"Abaixar vidro", "Subir vidro", "Quebrar", "Tirar vidro", nullptr};

void changeDoors() {
    const Vehicle vehicle = Player::current().lastVehicle();
    if (doorsOpen) {
        devices::openDoors(vehicle);
    } else {
        devices::shutDoors(vehicle);
    }
}

void useDoor() {
    constexpr NativeId natives[] = {
        menu::natives::vehicleOpenDoor,
        menu::natives::vehicleShutDoor,
        menu::natives::vehicleBreakDoor,
    };
    const Vehicle vehicle = Player::current().lastVehicle();
    for (int32_t i = 0; i < devices::doors; i++) {
        if (door == 0 || door == i + 1) {
            natives[doorAction].call(vehicle, i, 0, 0);
        }
    }
}

void useWindows() {
    constexpr void (*actions[])(const Vehicle &vehicle) = {
        devices::lowerWindows,
        devices::raiseWindows,
        devices::smashWindows,
        devices::removeWindows,
    };
    actions[windowAction](Player::current().lastVehicle());
}

/* --- Lights ---------------------------------------------------------------------------------- */

constexpr const char *lightNames[] = {"Auto", "Desligado", "Ligado", nullptr};

namespace indicator {

constexpr int32_t hazards = 1;
constexpr int32_t left = 2;
constexpr const char *names[] = {"Desligado", "Alerta", "Esquerda", "Direita", nullptr};

} // namespace indicator

bool isOtherSide;

/* Only one side can be on, so the hazard lights take turns. */
void applyIndicators(const Entity &vehicle, bool on) {
    constexpr int32_t rightSide = 0;
    constexpr int32_t leftSide = 1;
    const bool isLeft = indicators == indicator::left || (indicators == indicator::hazards && isOtherSide);
    menu::natives::vehicleIndicator.call(vehicle, isLeft ? rightSide : leftSide, false, 0);
    menu::natives::vehicleIndicator.call(vehicle, isLeft ? leftSide : rightSide, on, 0);
}

/* --- Neon ------------------------------------------------------------------------------------ */

int32_t neon; /* in neonNames */

void showNeon(const Page & /*page*/) {
    neon = devices::neonOf(Player::current().lastVehicle());
}

/* --- What stays on --------------------------------------------------------------------------- */

void applyEngine(const Entity &entity, bool on) {
    const Vehicle vehicle = entity.asVehicle();
    if (on) {
        vehicle.startEngine();
    } else {
        vehicle.letEngineStop();
    }
}

bool areLightsSet;
bool areIndicatorsSet;

void applyLights(const Entity &vehicle, bool on) {
    menu::natives::vehicleSetLights.call(vehicle, on ? lights : 0);
}

EntitySwitch switches[] = {
    {locked, [](const Entity &vehicle, bool on) { devices::lock(vehicle.asVehicle(), on); }},
    {engineOn, applyEngine},
    {alarm, [](const Entity &vehicle, bool on) { devices::setAlarm(vehicle.asVehicle(), on); }},
    {siren, [](const Entity &vehicle, bool on) { menu::natives::vehicleSiren.call(vehicle, on); }},
    {sirenMuted, [](const Entity &vehicle, bool on) { menu::natives::vehicleMuteSiren.call(vehicle, on); }},
    {areLightsSet, applyLights},
    {areIndicatorsSet, applyIndicators},
};

void frame() {
    constexpr uint32_t hazardFrames = 20;
    const Vehicle vehicle = Player::current().lastVehicle();
    areLightsSet = lights != 0;
    areIndicatorsSet = indicators != 0;
    for (EntitySwitch &each : switches) {
        each.update(vehicle);
    }
    if (indicators == indicator::hazards && frameNumber() % hazardFrames == 0 && vehicle) {
        isOtherSide = !isOtherSide;
        applyIndicators(vehicle, true);
    }
    rainbowNeon::update(vehicle);
}

constexpr IntRange doorRange = {.min = 0, .max = devices::doors, .step = 1, .initial = 0};

constexpr const OffsetId *doorNeeds =
    needs<menu::natives::vehicleOpenDoor, menu::natives::vehicleShutDoor, menu::natives::vehicleBreakDoor>;

constexpr Item items[] = {
    Section("Portas"),
    Toggle("Abrir portas", doorsOpen)
        .onChange(changeDoors)
        .needs(doorNeeds)
        .about("Abre todas as portas; desligar fecha"),
    Number("Porta (0 = todas)", door, doorRange).needs(doorNeeds).about("Em qual porta a linha abaixo funciona"),
    Choice("Porta", doorAction, doorActions)
        .onConfirm(useDoor)
        .needs(doorNeeds)
        .about("X faz isto com a porta escolhida acima"),
    Toggle("Trancar portas", locked).needs(needs<menu::natives::vehicleLock>),
    Section("Janelas"),
    Choice("Todas as janelas", windowAction, windowActions)
        .onConfirm(useWindows)
        .needs(needs<menu::natives::vehicleLowerWindows, menu::natives::vehicleRaiseWindow>)
        .about("X faz isto com todas as janelas"),
    Section("Luzes"),
    Choice("Luzes", lights, lightNames).needs(needs<menu::natives::vehicleSetLights>),
    Choice("Setas", indicators, indicator::names).needs(needs<menu::natives::vehicleIndicator>),
    Choice("Neon embaixo", neon, devices::neonNames)
        .onChange([] { devices::setNeon(Player::current().lastVehicle(), neon); })
        .needs(needs<Vehicle::partNeeds>)
        .about("Uma parte do carro: fica até você escolher Desligado"),
    Choice("Neon arco-íris", rainbowNeon::speed, rainbowNeon::speedNames)
        .needs(needs<menu::natives::light>)
        .about("Luzes embaixo do carro que mudam de cor; não precisa de neon"),
    Section("Motor, alarme, sirene"),
    Toggle("Manter motor ligado", engineOn)
        .needs(needs<natives::vehicleKeepEngine>)
        .about("O motor continua quando você sai"),
    Toggle("Alarme", alarm).needs(needs<menu::natives::vehicleStartAlarm, menu::natives::vehicleSetAlarm>),
    Toggle("Sirene", siren).needs(needs<menu::natives::vehicleSiren>),
    Toggle("Silenciar sirene", sirenMuted)
        .needs(needs<menu::natives::vehicleMuteSiren>)
        .about("As luzes ficam ligadas sem o som"),
};

} // namespace

const Feature controlsFeature = {.frame = frame};

const Page controlsPage = {.title = "Controles do veículo", .items = items, .opened = showNeon, .hasFixedRows = true};
