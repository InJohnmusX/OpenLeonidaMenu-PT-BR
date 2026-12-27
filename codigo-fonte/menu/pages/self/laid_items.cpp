#include "self/laid_items.hpp"

#include "common/fixed_list.hpp"

using namespace ol;

namespace laidItems {

namespace {

struct Laid {
    Entity object;
    ItemId item = ItemId::None;
    int32_t amount = 0;
    bool isRefused = false; /* until the player has walked away */
};

FixedList<Laid, 16> laid;
Laid next; /* the one that still loads */

void appeared(const Entity &object) {
    if (!object) {
        showHelp("Não carregou. Tente de novo.");
        return;
    }
    natives::entityKeep.call(object, true, 0);
    next.object = object;
    laid.add(next);
}

/* The place of a person is at the hips, and the item lies on the ground. */
bool isAtFeet(const Vec3 &way) {
    constexpr float reach = 1.2F; /* metres */
    constexpr float highest = 2.0F;
    return way.horizontalLength() < reach && way.z < highest && way.z > -highest;
}

/* Returns whether it is gone from the ground, maybe because the game took it away. */
bool isGone(Laid &one, const Vec3 &feet) {
    if (!one.object) {
        return true;
    }
    if (!isAtFeet(one.object.position() - feet)) {
        one.isRefused = false;
        return false;
    }
    if (one.isRefused) {
        return false;
    }
    const Inventory inventory = Player::current().inventory();
    if (!inventory.giveItem(one.item, one.amount)) {
        showHelp("Você não tem espaço para isto.");
        one.isRefused = true;
        return false;
    }
    one.object.remove();
    return true;
}

} // namespace

void put(ItemId item, int32_t amount) {
    constexpr float distance = 2.5F; /* metres */
    constexpr float below = 0.8F;
    const uint64_t model = modelOf(item);
    if (model == 0) {
        showHelp("O jogo não tem um objeto para este.");
        return;
    }
    if (laid.isFull()) {
        showHelp("Pegue alguns dos outros primeiro.");
        return;
    }
    const Player player = Player::current();
    const Vec3 forward = player.forward().horizontal();
    if (!player.canMoveBy(forward * distance)) {
        showHelp("Não há espaço na sua frente.");
        return;
    }
    const Vec3 step = {.x = forward.x * distance, .y = forward.y * distance, .z = -below};
    if (!requestProp({.model = model, .position = player.position() + step, .forward = forward}, appeared)) {
        showHelp("Espere o último objeto aparecer.");
        return;
    }
    next = {.item = item, .amount = amount};
}

void update() {
    constexpr uint32_t framesBetween = 6;
    if (laid.isEmpty() || frameNumber() % framesBetween != 0) {
        return;
    }
    const Player player = Player::current();
    if (!player.isAlive() || player.vehicle()) {
        return;
    }
    const Vec3 place = player.position();
    for (int32_t i = laid.size() - 1; i >= 0; i--) {
        if (isGone(laid[i], place)) {
            laid.remove(i);
        }
    }
}

void reset() {
    laid.clear();
}

} // namespace laidItems
