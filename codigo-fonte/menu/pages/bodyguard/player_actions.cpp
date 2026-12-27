#include "bodyguard/bodyguard.hpp"

#include "common/people.hpp"
#include "teleport/teleport.hpp"

using namespace ol;

namespace {

namespace walk {

constexpr int32_t off = 0;
constexpr int32_t slow = 1;
constexpr int32_t wander = 3;
constexpr const char *names[] = {"Desligado", "Andar", "Correr", "Passear", nullptr};

} // namespace walk

int32_t choice;
bool isWalking;
Vec3 destination;

void stop() {
    if (isWalking) {
        Player::current().stop();
    }
    isWalking = false;
    choice = walk::off;
}

void wander() {
    walkAround(Player::current());
    isWalking = true;
}

void walkToWaypoint() {
    const Player player = Player::current();
    if (!findWaypoint(destination)) {
        stop();
        showHelp("Marque um ponto no mapa primeiro.");
        return;
    }
    destination.z = player.position().z;
    player.walkTo(destination, choice == walk::slow ? Pace::Walk : Pace::Run);
    isWalking = true;
}

void changeWalk() {
    if (choice == walk::off) {
        stop();
    } else if (Player::current().vehicle()) {
        stop();
        showHelp("Saia do veículo primeiro.");
    } else if (choice == walk::wander) {
        wander();
    } else {
        walkToWaypoint();
    }
}

void frame() {
    constexpr uint32_t checkFrames = 30;
    constexpr float arrived = 5.0F; /* metres */
    if (!isWalking || choice == walk::wander || frameNumber() % checkFrames != 0) {
        return;
    }
    if ((Player::current().position() - destination).horizontalLength() < arrived) {
        stop();
        showHelp("Você chegou.");
    }
}

void reset() {
    isWalking = false;
    choice = walk::off;
}

constexpr Item items[] = {
    Choice("Me levar andando até o ponto marcado", choice, walk::names)
        .onChange(changeWalk)
        .needs(needs<natives::pedWalkTo, menu::natives::pedWander, natives::pedStopTasks, menu::addresses::waypoint>)
        .about("Seu personagem vai sozinho; Passear só anda por aí"),
};

} // namespace

const Feature playerActionsFeature = {.init = reset, .frame = frame};

const Page playerActionsPage = {.title = "Ações do jogador", .items = items};
