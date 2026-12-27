#include "vehicle/crowd.hpp"
#include "vehicle/theft.hpp"
#include "vehicle/vehicle.hpp"

using namespace ol;

namespace {

bool godMode;
bool noDents;
bool bulletproofTyres;
bool infiniteFuel;

void applyNoDents(const Entity &vehicle, bool on) {
    menu::natives::vehicleDents.call(vehicle, !on);
    menu::natives::vehicleSolid.call(vehicle, on);
    menu::natives::vehicleBreakable.call(vehicle, !on);
    menu::natives::vehicleSolidParts.call(vehicle, on);
    menu::natives::vehicleSoft.call(vehicle, !on);
}

void applyFuel(const Entity &vehicle, bool on) {
    if (on) {
        vehicle.asVehicle().setFuel(1.0F);
    }
}

EntitySwitch switches[] = {
    {godMode, [](const Entity &vehicle, bool on) { vehicle.setInvincible(on); }},
    {noDents, applyNoDents},
    {bulletproofTyres, [](const Entity &vehicle, bool on) { menu::natives::vehicleTyresBurst.call(vehicle, !on); }},
    {infiniteFuel, applyFuel},
};

void frame() {
    const Vehicle vehicle = Player::current().vehicle();
    for (EntitySwitch &each : switches) {
        each.update(vehicle);
    }
}

const Setting settings[] = {
    {"vehicle_god_mode", godMode, false},         {"no_visual_damage", noDents, false},
    {"car_forcefield", crowd::forcefield, false}, {"bulletproof_tyres", bulletproofTyres, false},
    {"infinite_fuel", infiniteFuel, false},
};

constexpr Item items[] = {
    Toggle("Invencível", godMode)
        .needs(needs<natives::entityInvincible>)
        .about("O veículo em que você está não pode ser danificado"),
    Toggle("Sem dano visual", noDents)
        .needs(needs<menu::natives::vehicleDents, menu::natives::vehicleSolid, menu::natives::vehicleBreakable,
                     menu::natives::vehicleSolidParts, menu::natives::vehicleSoft>)
        .about("Sem amassados e sem peças caindo"),
    Toggle("Campo de força do carro (mantém velocidade)", crowd::forcefield)
        .needs(needs<crowdNeeds>)
        .about("Veículos na sua frente voam do caminho enquanto você dirige"),
    Toggle("Pneus à prova de balas", bulletproofTyres).needs(needs<menu::natives::vehicleTyresBurst>),
    Toggle("Combustível infinito", infiniteFuel).needs(needs<natives::vehicleSetFuel>),
    Toggle("Desvirar sozinho", autoFlip)
        .needs(needs<uprightNeeds>)
        .about("Põe seu veículo nas rodas quando está de lado ou de cabeça para baixo"),
    Section("Roubo"),
    Toggle("Tirar rastreador (sem polícia)", noTracker)
        .needs(needs<Vehicle::partNeeds>)
        .about("A polícia não acha um carro roubado pelo rastreador"),
    Action("Tirar rastreadores dos carros próximos", removeNearbyTrackers)
        .needs(needs<Vehicle::partNeeds, nearbyNeeds>)
        .about("Todos os veículos em até 150 m, e o que você está usando"),
    Toggle("Roubar carros trancados", opensLocked)
        .needs(needs<openNeeds>)
        .about("Veículos trancados em 12 m abrem para você; Desligado tranca de novo"),
};

} // namespace

/* The game does not repair a vehicle that cannot be damaged, so a repair ends that. */
void repairVehicle(const Vehicle &vehicle) {
    vehicle.repair();
    if (godMode) {
        vehicle.setInvincible(true);
    }
}

const Feature protectionFeature = {.settings = settings, .frame = frame};

const Page protectionPage = {.title = "Proteção", .items = items};
