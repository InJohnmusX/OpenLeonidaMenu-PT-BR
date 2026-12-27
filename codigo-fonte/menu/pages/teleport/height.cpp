#include "teleport/teleport.hpp"

using namespace ol;

namespace {

int32_t distance;
int32_t altitude;

void goForward() {
    const Player player = Player::current();
    const Vehicle vehicle = player.vehicle();
    const Entity moved = vehicle ? Entity(vehicle) : Entity(player);
    Vec3 step = moved.forward() * static_cast<float>(distance);
    step.z = 0.0F;
    Player::teleport(moved.position() + step);
}

void goUpTo(float height) {
    Vec3 position = Player::current().position();
    if (position.z < height) {
        position.z = height;
    }
    Player::teleport(position);
}

constexpr IntRange distanceRange = {.min = 5, .max = 500, .step = 5, .initial = 10};
constexpr IntRange altitudeRange = {.min = 200, .max = 3000, .step = 100, .initial = 500};

constexpr Setting settings[] = {
    {"teleport_distance", distance, distanceRange},
    {"teleport_altitude", altitude, altitudeRange},
};

constexpr Item items[] = {
    Action("Teleportar para frente", goForward)
        .needs(needs<Player::teleportNeeds>)
        .about("Também através de paredes, na altura em que você está"),
    Number("Distância para frente (m)", distance, distanceRange),
    Action("Teleportar para cima", [] { goUpTo(static_cast<float>(altitude)); })
        .needs(needs<Player::teleportNeeds>)
        .about("Você cai depois, então tenha um paraquedas ou uma aeronave"),
    Number("Altura do teleporte (m)", altitude, altitudeRange),
    Action("Teleportar para o espaço (4 km)", [] { goUpTo(4000.0F); })
        .needs(needs<Player::teleportNeeds>)
        .about("Você cai depois, então tenha um paraquedas ou uma aeronave"),
};

} // namespace

const Feature heightFeature = {.settings = settings};

const Page heightPage = {.title = "Movimento e altura", .items = items};
