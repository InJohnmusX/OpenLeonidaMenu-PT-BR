#include "vehicle/vehicle.hpp"

#include "common/game_lists.hpp"

using namespace ol;

namespace {

bool hasTrailer(const Vehicle &vehicle) {
    return vehicle && menu::natives::vehicleHasTrailer.call<bool>(vehicle);
}

Vehicle nearestTrailer() {
    constexpr float reach = 30.0F; /* metres */
    static Vehicle nearest;
    static float best;
    nearest = {};
    best = reach;
    eachNear(EntityKind::Vehicle, reach, [](const Entity &entity) {
        const Player player = Player::current();
        const Vehicle vehicle = entity.asVehicle();
        const float distance = vehicle.distanceTo(player);
        if (distance < best && vehicle != player.lastVehicle() && vehicle.seatCount() == 0) {
            nearest = vehicle;
            best = distance;
        }
    });
    return nearest;
}

void showResult() {
    showHelp(hasTrailer(Player::current().lastVehicle()) ? "O reboque está preso."
                                                         : "O reboque não serve neste veículo.");
}

void attach() {
    const Vehicle vehicle = Player::current().lastVehicle();
    if (!vehicle) {
        showHelp("Entre em um veículo primeiro.");
        return;
    }
    if (hasTrailer(vehicle)) {
        showHelp("Este veículo já tem um reboque.");
        return;
    }
    const Vehicle trailer = nearestTrailer();
    if (!trailer) {
        showHelp("Não há reboque perto de você.");
        return;
    }
    menu::natives::vehicleAttachTrailer.call(vehicle, trailer, 0);
    Scheduler::later({.frames = 30}, showResult);
}

void detach() {
    const Vehicle vehicle = Player::current().lastVehicle();
    if (hasTrailer(vehicle)) {
        menu::natives::vehicleDetachTrailer.call(vehicle);
    } else {
        showHelp("Não há reboque neste veículo.");
    }
}

extern Page trailersPage;

void openTrailers(const Page & /*page*/) {
    static Catalog trailers;
    trailers = {
        .groups = vehicleGroups(),
        .choose = [](const CatalogEntry &entry) { spawnTrailer(vehicleOf(entry)); },
        .needs = needs<vehicleNeeds>,
    };
    trailers.openGroup(trailersPage, static_cast<int32_t>(VehicleKind::Trailer));
}

Page trailersPage = {.title = "Criar um reboque", .opened = openTrailers};

constexpr Item items[] = {
    Action("Prender reboque mais próximo", attach)
        .needs(needs<menu::natives::vehicleAttachTrailer, menu::natives::vehicleHasTrailer, nearbyNeeds>)
        .about("Um reboque em até 30 m; nem todo veículo puxa todo reboque"),
    Action("Soltar reboque", detach)
        .needs(needs<menu::natives::vehicleDetachTrailer, menu::natives::vehicleHasTrailer>),
    Submenu("Criar um reboque", trailersPage).about("Coloca a 10 m na sua frente"),
};

} // namespace

const Page towingPage = {.title = "Reboque", .items = items};
