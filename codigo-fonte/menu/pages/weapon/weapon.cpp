#include "weapon/weapon.hpp"

#include "weapon/crosshair.hpp"

using namespace ol;

namespace {

bool infiniteAmmo;
bool noReload;

/* How many guns fit, small ones and large ones. */
void applyCarryAll(const Entity &entity, bool on) {
    constexpr uint32_t many = 64;
    static uint32_t normal[2];
    const InventoryData *all = entity.asPerson().inventory().data();
    if (!all) {
        return;
    }
    uintptr_t limit = reinterpret_cast<uintptr_t>(all) + menu::values::carryLimits.get();
    for (uint32_t &own : normal) {
        const auto now = memory::read<uint32_t>(limit);
        if (on && now != many) {
            own = now;
            memory::write<uint32_t>(limit, many);
        } else if (!on && own != 0) {
            memory::write<uint32_t>(limit, own);
        }
        limit += sizeof(uint32_t);
    }
}

EntitySwitch switches[] = {
    {infiniteAmmo, [](const Entity &player, bool on) { menu::natives::pedInfiniteAmmo.call(player, on); }},
    {noReload, [](const Entity &player, bool on) { menu::natives::pedInfiniteClip.call(player, on); }},
    {carryAllGuns, applyCarryAll},
};

void frame() {
    const Player player = Player::current();
    for (EntitySwitch &each : switches) {
        each.update(player);
    }
}

const Setting settings[] = {
    {"infinite_ammo", infiniteAmmo, false},
    {"no_reload", noReload, false},
    {"carry_every_gun", carryAllGuns, false},
};

constexpr Item items[] = {
    Submenu("Dar arma", givePage).icon(icons::gun),
    Submenu("Armas especiais", variantsPage)
        .icon(icons::gun)
        .about("Armas com visual próprio, como as dos personagens"),
    Submenu("Editor de armas (arma na mão)", editorPage)
        .icon(icons::gunSwap)
        .about("Acessórios, cores e acabamentos para a arma na sua mão"),
    Submenu("Inventário", inventoryPage),
    Submenu("Mira automática", aimbotPage),
    Submenu("Balas", bulletsPage),
    Submenu("Armas divertidas", funGunsPage),
    Submenu("Modos de arma e mira", gunModesPage),
    Section("Munição"),
    Toggle("Munição infinita", infiniteAmmo)
        .needs(needs<menu::natives::pedInfiniteAmmo>)
        .about("Sua munição nunca diminui, mas você ainda precisa recarregar"),
    Toggle("Sem recarregar", noReload).needs(needs<menu::natives::pedInfiniteClip>).about("O carregador nunca esvazia"),
    Action("Munição máxima", fillHeldGun)
        .needs(needs<ammoNeeds>)
        .about("Enche a munição e o carregador da arma na sua mão"),
    Action("Encher carregador", refillClip)
        .needs(needs<ammoNeeds>)
        .about("Carrega a arma na sua mão sem gastar munição"),
    Section("Retículo"),
    Choice("Estilo do retículo", crosshair, crosshairNames)
        .needs(needs<crosshairNeeds>)
        .about("Para a arma na sua mão; Jogo devolve o original"),
};

} // namespace

bool isPlayerShooting() {
    return (menu::natives::pedShooting.call<uint32_t>(Player::current()) & 1U) != 0;
}

Vec3 muzzle() {
    constexpr Vec3 shoulder = {.z = 0.5F}; /* above the middle of the player */
    return Player::current().position() + cameraForward().horizontal() + shoulder;
}

const Feature weaponFeature = {.settings = settings, .frame = frame};

const Page weaponPage = {.title = "Menu de armas", .items = items};
