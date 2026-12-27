#include "misc/misc.hpp"

#include "common/slow_motion.hpp"

using namespace ol;

namespace {

bool alwaysHud;
int32_t slowMenu;
constexpr const char *slowMenuNames[] = {"Desligado", "Médio", "Lento", "Muito lento", nullptr};
constexpr float slowMenuScales[] = {1.0F, 0.5F, 0.25F, 0.1F};

/* The game's list of who wants to show or hide the HUD, and why. */
struct HudList {
    struct Reason {
        uint32_t name;
        int32_t owners;
    };

    struct Owner {
        uint32_t name;
        uint32_t unknown;
        uint16_t reason; /* its place in the other list */
        uint16_t padding;
    };

    static constexpr uint32_t most = 0x1000;

    uint8_t unknown1[8];
    Reason *reasons;
    uint16_t reasonCount;
    uint8_t unknown2[0x1a];
    uint32_t ownerCount;
    Owner *owners;
    uint8_t unknown3[8];
    uint8_t lock[8];

    /* The place of an owner, or -1. */
    [[nodiscard]] int32_t find(uint32_t name) const {
        for (uint32_t i = 0; i < ownerCount; i++) {
            if (owners[i].name == name) {
                return static_cast<int32_t>(i);
            }
        }
        return -1;
    }

    void remove(int32_t owner) {
        reasons[owners[owner].reason].owners--;
        ownerCount--;
        for (auto i = static_cast<uint32_t>(owner); i < ownerCount; i++) {
            owners[i] = owners[i + 1];
        }
    }
};

static_assert(offsetof(HudList, ownerCount) == 0x2c, "the list must match the game");
static_assert(offsetof(HudList, owners) == 0x30, "the list must match the game");
static_assert(offsetof(HudList, lock) == 0x40, "the list must match the game");

/* Returns false when the game is not ready for it. */
bool showHud(bool on) {
    constexpr uint32_t ourName = 0x4f4c4d55; /* anything that nobody else uses */
    constexpr uint32_t showReason = 0x1e98871d;
    using Lock = void(void *lock);
    using AddReason = void(HudList * list, uint32_t owner, uint32_t reason, int32_t unused);
    auto *const list = reinterpret_cast<HudList *>(memory::readPointer(menu::addresses::hudReasons.get()));
    auto *const enter = addresses::lockEnter.function<Lock>();
    auto *const leave = addresses::lockLeave.function<Lock>();
    auto *const add = menu::addresses::hudAddReason.function<AddReason>();
    if (!list || !enter || !leave || !add || list->ownerCount > HudList::most) {
        return false;
    }
    enter(list->lock);
    const int32_t own = list->find(ourName);
    if (own >= 0 && !on) {
        list->remove(own);
    }
    leave(list->lock);
    if (own < 0 && on) {
        add(list, ourName, showReason, 0);
    }
    return true;
}

/* The game clears its list now and then. */
void updateHud() {
    constexpr uint32_t checkFrames = 60;
    static bool applied;
    const bool isTime = alwaysHud && frameNumber() % checkFrames == 0;
    if ((alwaysHud != applied || isTime) && showHud(alwaysHud)) {
        applied = alwaysHud;
    }
}

void frame() {
    updateHud();
    if (isMenuOpen() || isQuickWheelOpen()) {
        slowMotion::useNow(slowMenuScales[slowMenu]);
    }
}

constexpr Setting settings[] = {
    {"always_show_hud", alwaysHud, false},
    {"slow_menu", slowMenu, slowMenuNames, 0},
};

constexpr Item items[] = {
    Choice("Câmera lenta com o menu aberto", slowMenu, slowMenuNames)
        .needs(needs<menu::natives::timeScale>)
        .about("O jogo fica mais lento enquanto o menu aparece"),
    Toggle("Ajuda nos botões das cenas", quickEventAssist)
        .needs(needs<quickEventNeeds>)
        .about("Aperta os botões por você quando uma cena pede"),
    Submenu("Menu de rádio", radioPage),
    Submenu("Missões", missionsPage).icon(icons::trophy),
    Section("HUD e mapa"),
    Toggle("Sempre mostrar o HUD", alwaysHud)
        .needs(needs<menu::addresses::hudReasons, menu::addresses::hudAddReason, addresses::lockEnter,
                     addresses::lockLeave>)
        .about("O mapa e o resto ficam na tela mesmo quando o jogo esconderia"),
    Submenu("Menu de informações na tela", overlayPage)
        .icon(icons::screen)
        .about("FPS, temperaturas e situação da polícia na tela"),
    Submenu("Menu do mapa", mapPage).icon(icons::pin),
    Submenu("Menu ESP", espPage).icon(icons::people).about("Marca pessoas e veículos ao seu redor, até atrás de paredes"),
    Submenu("Menu inspetor", inspectorPage)
        .about("Diz o que é cada coisa e deixa mudar o que está ao seu redor"),
    Section("Câmera e efeitos"),
    Submenu("Visão e câmera", viewPage),
    Submenu("Menu de efeitos", picturePage).about("Cores, luz e nitidez da imagem"),
    Submenu("Imagem limpa", cleanPicturePage).about("Tira o que o jogo põe por cima da imagem"),
    Submenu("Efeitos de tela", effectsPage).icon(icons::screen),
};

} // namespace

const Feature miscFeature = {.settings = settings, .frame = frame};

const Page miscPage = {.title = "Menu de diversos", .items = items};
