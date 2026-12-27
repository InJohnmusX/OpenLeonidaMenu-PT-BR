#include "weapon/weapon.hpp"

#include "weapon/carried.hpp"

using namespace ol;

namespace {

bool endlessParachutes;
bool isEmptying;
Loadout loadout;

bool putNextAway() {
    const CarriedWeapons carried = carriedWeapons();
    return !carried.isEmpty() && carried[0].putAway();
}

/* Brings the player's own guns to where they are kept, such as those that Carry every gun left on them. The one in the
 * hands stays. */
class Storing {
  public:
    void start() {
        kept_ = Player::current().inventory().currentWeapon();
        stored_ = 0;
        triesLeft_ = 0;
        for (const CarriedWeapon &carried : carriedWeapons()) {
            triesLeft_ += isWanted(carried) ? 1 : 0;
        }
        if (triesLeft_ == 0) {
            showHelp("Você não carrega outras armas suas.");
        }
    }

    void update() {
        constexpr uint32_t framesBetween = 5; /* the game needs some time for each weapon */
        if (triesLeft_ == 0 || frameNumber() % framesBetween != 0) {
            return;
        }
        triesLeft_--;
        const bool isStored = storeNext();
        stored_ += isStored ? 1 : 0;
        if (!isStored || triesLeft_ == 0) {
            triesLeft_ = 0;
            showHelp(stored_ > 0 ? "Suas outras armas estão no depósito." : "O jogo não aceitou.");
        }
    }

    void stop() { triesLeft_ = 0; }

  private:
    [[nodiscard]] bool isWanted(const CarriedWeapon &carried) const {
        return carried.isOwned && isGun(carried.weapon) && carried.weapon != kept_;
    }

    [[nodiscard]] bool storeNext() const {
        for (const CarriedWeapon &carried : carriedWeapons()) {
            if (isWanted(carried)) {
                return carried.putAway();
            }
        }
        return false;
    }

    Weapon kept_ = Weapon::None;
    int32_t triesLeft_ = 0;
    int32_t stored_ = 0;
};

Storing storing;

void equipNext() {
    const Inventory inventory = Player::current().inventory();
    const CarriedWeapons carried = carriedWeapons();
    const Weapon held = inventory.currentWeapon();
    if (carried.isEmpty()) {
        showHelp("Você não carrega arma.");
        return;
    }
    int32_t next = 0;
    for (int32_t i = 0; i < carried.size(); i++) {
        if (carried[i].weapon == held) {
            next = (i + 1) % carried.size();
        }
    }
    inventory.equip(carried[next].weapon);
}

void saveLoadout() {
    loadout = playerLoadout();
    showHelp(loadout.isEmpty() ? "Você não carrega arma." : "Conjunto salvo até o jogo fechar.");
}

void restoreLoadout() {
    if (loadout.isEmpty()) {
        showHelp("Salve um conjunto primeiro.");
    } else {
        giveMissingWeapons(loadout);
    }
}

void giveParachute() {
    if (!Player::current().inventory().giveItem(ItemId::Parachute)) {
        showHelp("Você não tem espaço para um paraquedas.");
    }
}

void frame() {
    constexpr uint32_t emptyFrames = 5; /* the game needs some time for each weapon */
    constexpr uint32_t checkFrames = 60;
    storing.update();
    if (isEmptying && frameNumber() % emptyFrames == 0) {
        isEmptying = putNextAway();
    }
    if (endlessParachutes && frameNumber() % checkFrames == 0) {
        const Inventory inventory = Player::current().inventory();
        if (inventory.amountOf(ItemId::Parachute) <= 0) {
            inventory.giveItem(ItemId::Parachute);
        }
    }
}

constexpr Setting settings[] = {
    {"endless_parachutes", endlessParachutes, false},
};

constexpr Item items[] = {
    Action("Tirar todas as armas", [] { isEmptying = true; })
        .needs(needs<carriedNeeds, menu::natives::inventoryPutAway, menu::natives::pedRemoveItem>)
        .about("As suas vão para o depósito, as outras somem"),
    Section("Armas com você"),
    Toggle("Carregar todas as armas", carryAllGuns)
        .needs(needs<addresses::inventoryOf, addresses::entityObject>)
        .about("Sem limite de quantas armas você carrega"),
    Action("Guardar minhas outras armas", [] { storing.start(); })
        .needs(needs<carriedNeeds, menu::natives::inventoryPutAway, natives::pedCurrentWeapon>)
        .about("Todas as suas armas, menos a que está na mão"),
    Action("Próxima arma carregada", equipNext).needs(needs<carriedNeeds, natives::pedEquipWeapon>),
    Section("Conjunto"),
    Action("Salvar conjunto", saveLoadout)
        .needs(needs<carriedNeeds, natives::pedCurrentWeapon>)
        .about("Lembra das armas que você carrega até o jogo fechar"),
    Action("Restaurar conjunto", restoreLoadout)
        .needs(needs<Inventory::weaponNeeds, carriedNeeds>)
        .about("Devolve as armas salvas que você não tem"),
    Section("Paraquedas"),
    Action("Dar paraquedas", giveParachute).needs(needs<Inventory::itemNeeds>),
    Toggle("Paraquedas infinitos", endlessParachutes)
        .needs(needs<Inventory::itemNeeds>)
        .about("Você ganha um novo quando não tem nenhum"),
};

} // namespace

bool carryAllGuns;

const Feature inventoryFeature = {.settings = settings, .init = [] { storing.stop(); }, .frame = frame};

const Page inventoryPage = {.title = "Inventário", .items = items};
