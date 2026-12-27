#include "teleport/teleport.hpp"

#include "common/game_marks.hpp"
#include "teleport/locations.hpp"

using namespace ol;

namespace {

bool automatic;
bool saved;
Vec3 savedPosition;
Vec3 lastWaypoint; /* the one the automatic teleport went to */

void toWaypoint() {
    Vec3 waypoint;
    if (findWaypoint(waypoint)) {
        Player::teleport(waypoint, Arrival::Ground);
    } else {
        showHelp("Marque um ponto no mapa primeiro.");
    }
}

void followWaypoint() {
    if (!automatic || Player::isTeleporting()) {
        return;
    }
    Vec3 waypoint;
    findWaypoint(waypoint);
    const bool isNew = waypoint.distanceSquared(lastWaypoint) > 0.0F;
    lastWaypoint = waypoint;
    if (isNew && waypoint.lengthSquared() > 0.0F) {
        Player::teleport(waypoint, Arrival::Ground);
    }
}

/* The nearest objective, unless the game leads the player to one of the others. Without any, it is the mark that the
 * game leads to, such as that of the next mission. */
GameMark findObjective() {
    const GameMarks marks;
    const GameMark followed = marks.followed();
    if (followed.style == markStyles::objective) {
        return followed;
    }
    const Vec3 center = Player::current().position();
    GameMark nearest;
    for (const GameMark &mark : marks) {
        if (mark.style == markStyles::objective &&
            (!nearest || center.distanceSquared(mark.position) < center.distanceSquared(nearest.position))) {
            nearest = mark;
        }
    }
    if (nearest) {
        return nearest;
    }
    return followed.style != markStyles::waypoint ? followed : GameMark{};
}

void toObjective() {
    if (const GameMark objective = findObjective()) {
        teleportToMark(objective.position);
    } else {
        showHelp("Não há objetivo no mapa.");
    }
}

void savePosition() {
    savedPosition = Player::current().position();
    saved = true;
    showHelp("Posição salva.");
}

void toSavedPosition() {
    if (saved) {
        Player::teleport(savedPosition);
    } else {
        showHelp("Salve uma posição primeiro.");
    }
}

constexpr Setting settings[] = {
    {"auto_teleport", automatic, false},
};

constexpr const OffsetId *waypointNeeds = needs<Player::teleportNeeds, menu::addresses::waypoint>;

constexpr Item items[] = {
    Action("Teleportar para o ponto marcado", toWaypoint)
        .needs(waypointNeeds)
        .about("Marque um ponto no mapa antes; seu veículo vai com você"),
    Toggle("Teleporte automático ao ponto marcado", automatic).needs(waypointNeeds).about("Leva você assim que marcar um"),
    Action("Teleportar para o objetivo", toObjective)
        .needs(needs<Player::teleportNeeds, menu::addresses::mapMarks, menu::addresses::mapMarkFollowed>)
        .about("Para onde a missão quer você, ou o início da próxima"),
    Submenu("Teleportar para veículos", toVehiclesPage),
    Submenu("Movimento e altura", heightPage),
    Section("Locais"),
    Submenu("Lugares", locationsPage),
    Submenu("Clubes de strip", stripClubsPage),
    Submenu("Boates", nightclubsPage),
    Submenu("Dentro de prédios", buildingsPage)
        .about("Bases, escritórios, clubes e cavernas, até com portas trancadas"),
    Submenu("Locais do mapa", mapLocationsPage).about("Tudo o que o jogo mostra no seu mapa, com o mais próximo primeiro"),
    Submenu("Segredos", secretsPage).about("Coisas escondidas, cartas, destroços, estátuas e vistas"),
    Submenu("Mapas escondidos", hiddenMapsPage).about("Lugares que o jogo só mostra em algumas missões"),
    Section("Posição salva"),
    Action("Salvar posição atual", savePosition).about("Só até o jogo fechar; Locais salvos ficam"),
    Action("Teleportar para a posição salva", toSavedPosition).needs(needs<Player::teleportNeeds>),
    Submenu("Locais salvos", placesPage),
};

} // namespace

bool findWaypoint(Vec3 &out) {
    out = {};
    const uintptr_t waypoint = memory::readPointer(menu::addresses::waypoint.get());
    if (!waypoint || memory::read<uint8_t>(waypoint + menu::values::waypointHidden.get()) != 0) {
        return false;
    }
    const uintptr_t position = waypoint + menu::values::waypointPosition.get();
    out.x = memory::read<float>(position);
    out.y = memory::read<float>(position + sizeof(float));
    return out.x != 0.0F || out.y != 0.0F;
}

bool teleportToMark(const Vec3 &position) {
    constexpr float middle = 1.0F; /* of the player, above the ground */
    if (position.z <= 0.0F) {
        return Player::teleport(position, Arrival::Ground);
    }
    return Player::teleport(position + Vec3{.z = middle});
}

const Feature teleportFeature = {.settings = settings, .frame = followWaypoint};

const Page teleportPage = {.title = "Teleporte", .items = items};
