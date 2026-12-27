#include "vehicle/vehicle.hpp"

#include "common/game_lists.hpp"
#include "common/spawned.hpp"
#include "vehicle/tuning.hpp"

using namespace ol;

namespace {

bool spawnInside;
bool deletePrevious;
bool spawnInAir;
bool randomStyle;
bool customised;

Vehicle lastSpawned;
List<const VehiclePart> spawnedParts; /* for the vehicle that is loading */
Spawned<Vehicle, 8> shots;
Vec3 shotVelocity;

bool isAircraft(VehicleModel model) {
    const VehicleInfo *info = infoOf(model);
    return info && (info->kind == VehicleKind::Helicopter || info->kind == VehicleKind::Plane);
}

bool startsInAir(VehicleModel model) {
    return spawnInAir && spawnInside && isAircraft(model);
}

/* Some metres ahead of the player, and a bit above the ground, which a slope would otherwise hide a part of. */
VehicleRequest requestAhead(VehicleModel model, float distance) {
    constexpr Vec3 above = {.z = 1.0F};
    const Player player = Player::current();
    const Vec3 forward = player.forward();
    return {
        .model = model,
        .position = alongGround(player.position(), forward.horizontal() * distance) + above,
        .forward = forward,
    };
}

void startFlying(const Vehicle &vehicle) {
    constexpr float speed = 50.0F; /* metres per second */
    vehicle.startEngine();
    vehicle.setVelocity(vehicle.forward() * speed);
}

/* Tells the player when there is no new vehicle. */
void showResult(const Vehicle & /*vehicle*/, VehicleResult result) {
    if (result == VehicleResult::NotLoaded) {
        showHelp("O veículo não carregou. Tente de novo.");
    } else if (result == VehicleResult::Refused) {
        showHelp("O jogo não aceitou este veículo.");
    }
}

void spawned(const Vehicle &vehicle, VehicleResult result) {
    showResult(vehicle, result);
    if (!vehicle) {
        return;
    }
    lastSpawned = vehicle;
    if (spawnInside) {
        Player::current().enter(vehicle);
    }
    if (spawnedParts.size() > 0) {
        vehicle.wear(spawnedParts);
    } else if (customised) {
        customise(vehicle);
    } else if (randomStyle) {
        paintRandomly(vehicle);
    }
    if (startsInAir(static_cast<VehicleModel>(vehicle.model()))) {
        startFlying(vehicle);
    }
}

void deleteLast() {
    if (!lastSpawned.remove()) {
        showHelp("Nada para apagar, ou você está nele.");
    }
}

constexpr Setting settings[] = {
    {"spawn_inside", spawnInside, true},     {"delete_previous", deletePrevious, true},
    {"spawn_in_air", spawnInAir, false},     {"spawn_random_style", randomStyle, false},
    {"spawn_customised", customised, false},
};

void openGroups(const Page & /*page*/) {
    static Catalog vehicles;
    vehicles = {
        .groups = vehicleGroups(),
        .choose = [](const CatalogEntry &entry) { spawnVehicle(vehicleOf(entry)); },
        .needs = needs<vehicleNeeds>,
    };
    vehicles.open(spawnPage);
}

constexpr Item optionItems[] = {
    Toggle("Criar comigo dentro", spawnInside).about("Você já senta em todo veículo que criar"),
    Toggle("Aeronaves aparecem no ar", spawnInAir)
        .needs(needs<natives::entitySetVelocity, natives::vehicleKeepEngine, natives::vehicleStartEngine>)
        .about("Começam a 100 m já voando; precisa de Criar comigo dentro"),
    Toggle("Apagar o anterior", deletePrevious)
        .about("O último veículo criado some quando você cria um novo"),
    Toggle("Estilo aleatório", randomStyle)
        .needs(needs<Vehicle::partNeeds>)
        .about("Todo veículo que você cria ganha uma cor aleatória"),
    Toggle("Criar personalizado", customised)
        .needs(needs<Vehicle::partNeeds>)
        .about("Com peças e cor aleatórias e o melhor desempenho"),
    Action("Apagar último criado", deleteLast).needs(needs<Entity::removeNeeds>).about("Não enquanto você estiver nele"),
};

} // namespace

void spawnVehicle(VehicleModel model, const VehicleVariant &look, List<const VehiclePart> parts) {
    constexpr float distance = 6.0F; /* metres */
    constexpr Vec3 sky = {.z = 100.0F};
    VehicleRequest request = requestAhead(model, distance);
    request.look = look;
    if (startsInAir(model)) {
        request.inTheAir = true;
        request.position += sky;
    }
    if (!requestVehicle(request, spawned)) {
        return;
    }
    spawnedParts = parts;
    if (deletePrevious) {
        lastSpawned.remove();
    }
}

void spawnTrailer(VehicleModel model) {
    constexpr float distance = 10.0F; /* metres */
    requestVehicle(requestAhead(model, distance), showResult);
}

void shootVehicle(VehicleModel model, const Vec3 &from, const Vec3 &velocity) {
    const VehicleRequest request = {.model = model, .position = from, .forward = velocity, .inTheAir = true};
    const bool isAccepted = requestVehicle(request, [](const Vehicle &vehicle, VehicleResult /*result*/) {
        if (vehicle) {
            vehicle.setVelocity(shotVelocity);
            shots.add(vehicle);
        }
    });
    if (isAccepted) {
        shotVelocity = velocity;
    }
}

const Feature spawnFeature = {.settings = settings, .init = [] { lastSpawned = {}; }};

Page spawnPage = {.title = "Criar veículo", .opened = openGroups};

const Page spawnOptionsPage = {.title = "Menu de opções ao criar", .items = optionItems};
