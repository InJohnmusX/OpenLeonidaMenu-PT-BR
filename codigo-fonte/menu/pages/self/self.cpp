#include "self/self.hpp"

#include "self/model.hpp"

using namespace ol;

namespace {

bool godMode;
bool isProtected;

EntitySwitch protection(isProtected, [](const Entity &player, bool on) { player.setInvincible(on); });

void frame() {
    isProtected = isPlayerProtected();
    protection.update(Player::current());
}

/* --- Armour ---------------------------------------------------------------------------------- */

Task filling;

/* Puts on the first one that the shops have for the player. */
bool putOnArmour(const Player &player) {
    static ClothesPiece room[1];
    const Clothes clothes = player.clothes();
    const List<ClothesPiece> found = clothesFor(ClothesSlot::BodyArmour, clothes.madeFor(), room);
    return found.size() > 0 && clothes.putOn(found[0]);
}

/* The armour is there some frames after the clothes changed. */
void fillWhenWorn() {
    constexpr int32_t mostTries = 30;
    static int32_t tries;
    tries = 0;
    filling.cancel();
    filling = Scheduler::every({.frames = 10}, [] {
        if (!Clothes::isChanging() && Player::current().refillArmour()) {
            filling.cancel();
        } else if (++tries == mostTries) {
            filling.cancel();
            showHelp("O jogo não encheu este colete.");
        }
    });
}

void refillArmour() {
    const Player player = Player::current();
    if (player.refillArmour()) {
        return;
    }
    if (putOnArmour(player)) {
        fillWhenWorn();
    } else {
        showHelp("Você não pode vestir colete agora.");
    }
}

constexpr Setting settings[] = {
    {"god_mode", godMode, false},
};

constexpr Item items[] = {
    Toggle("Invencível", godMode).needs(needs<Entity::invincibleNeeds>).about("Nada pode machucar você"),
    Action("Cura total", [] { Player::current().heal(); }).needs(needs<Person::healthNeeds>),
    Action("Encher colete", refillArmour)
        .needs(needs<Person::armourNeeds, Clothes::needs>)
        .about("Enche seu colete, e coloca um antes se você não usa nenhum"),
    Section("Menus"),
    Submenu("Vida e corpo", bodyPage).icon(icons::heartPlain),
    Submenu("Menu de consumíveis", consumablesPage),
    Submenu("Movimento", movementPage),
    Submenu("Habilidades", abilitiesPage),
    Submenu("Furtividade e invisibilidade", stealthPage),
    Submenu("Campo de força", forcefieldPage),
    Submenu("Possuir e clonar", possessPage).about("Vire alguém próximo ou faça cópias de você"),
    Submenu("Menu de modelo do jogador", modelPage).icon(icons::people),
};

} // namespace

bool isPlayerProtected() {
    return godMode || hulk;
}

const Feature selfFeature = {.settings = settings, .frame = frame};

const Page selfPage = {.title = "Menu do jogador", .items = items};
