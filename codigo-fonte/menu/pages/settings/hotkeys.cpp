#include "misc/misc.hpp"
#include "self/self.hpp"
#include "settings/settings.hpp"
#include "teleport/teleport.hpp"
#include "vehicle/vehicle.hpp"
#include "wanted/wanted.hpp"
#include "weapon/weapon.hpp"

using namespace ol;

namespace {

/* What a button can do: the same as one of the rows. */
struct Shortcut {
    const char *name;
    const Page &page;
    const char *row;
};

// NOLINTBEGIN(modernize-use-designated-initializers): a table in the order of Shortcut
const Shortcut shortcuts[] = {
    {"Invencível", selfPage, "Invencível"},
    {"Cura total", selfPage, "Cura total"},
    {"Atravessar tudo", movementPage, "Atravessar tudo (L1/R1 desce/sobe, L3 rápido)"},
    {"Supercorrida", movementPage, "Supercorrida"},
    {"Invisível", stealthPage, "Invisível"},
    {"Primeira pessoa", playerCameraPage, "Primeira pessoa a pé"},
    {"Câmera livre", cameraPage, "Câmera livre (Quadrado: descer ali)"},
    {"Ao ponto marcado", teleportPage, "Teleportar para o ponto marcado"},
    {"Ao objetivo", teleportPage, "Teleportar para o objetivo"},
    {"Consertar veículo", vehiclePage, "Consertar veículo"},
    {"Desvirar", vehiclePage, "Desvirar"},
    {"Impulso", drivingPage, "Impulso agora"},
    {"Nunca procurado", wantedPage, "Nunca procurado"},
    {"Limpar estrelas", wantedPage, "Limpar nível de procurado"},
    {"Munição infinita", weaponPage, "Munição infinita"},
    {"Desligar mods", settingsPage, "Desligar todos os mods"},
};
// NOLINTEND(modernize-use-designated-initializers)

/* The first one is for nothing, and the others are in the order of the shortcuts. */
constexpr const char *names[] = {
    "Nenhum",         "Invencível",     "Cura total",   "Atravessar tudo",       "Supercorrida",      "Invisível",
    "Primeira pessoa", "Câmera livre",     "Ao ponto marcado", "Ao objetivo",  "Consertar veículo", "Desvirar",
    "Impulso",        "Nunca procurado", "Limpar estrelas", "Munição infinita", "Desligar mods",   nullptr,
};
static_assert(count(names) == count(shortcuts) + 2, "one name for each shortcut");

struct Button {
    uint32_t button = 0;
    int32_t openLeft = -1; /* its place in openLeftNames */
};

constexpr Button hotkeyButtons[] = {
    {.button = buttons::padUp, .openLeft = 2},
    {.button = buttons::padDown, .openLeft = 3},
    {.button = buttons::padLeft, .openLeft = 1},
    {.button = buttons::padRight, .openLeft = 0},
    {.button = buttons::cross},
    {.button = buttons::circle},
    {.button = buttons::square},
    {.button = buttons::triangle},
};

/* Together with R3, the first of openRightNames. */
bool opensMenu(const Button &button) {
    return config.openRight == 0 && config.openLeft == button.openLeft;
}

int32_t choices[count(hotkeyButtons)];

const Item *findRow(const Shortcut &shortcut) {
    for (const Item &item : shortcut.page.items) {
        if (sameText(item.label(), shortcut.row)) {
            return &item;
        }
    }
    return nullptr;
}

void use(const Shortcut &shortcut) {
    const Item *row = findRow(shortcut);
    if (!row) {
        showHelp("O menu não tem mais esta linha.");
    } else if (!row->isAvailable()) {
        showHelp("Isto não funciona nesta versão do jogo.");
    } else if (row->kind() == ItemKind::Action) {
        row->action()(*row);
    } else if (row->kind() == ItemKind::Toggle) {
        row->toggle() = !row->toggle();
        row->changeFunction()(*row);
        char text[64];
        showHelp(TextWriter(text).append(shortcut.name, row->toggle() ? ": ligado" : ": desligado").text());
    }
}

/* The game has its own use for these buttons, such as the phone. */
void keepFromGame() {
    uint32_t used = 0;
    for (int32_t i = 0; i < count(hotkeyButtons); i++) {
        if (choices[i] != 0) {
            used |= hotkeyButtons[i].button;
        }
    }
    hideWhileHeld(buttons::r3, used);
}

void frame() {
    keepFromGame();
    const Input &input = padInput();
    if (isMenuOpen() || !input.isHeld(buttons::r3)) {
        return;
    }
    for (int32_t i = 0; i < count(hotkeyButtons); i++) {
        const Button &button = hotkeyButtons[i];
        if (choices[i] != 0 && input.isPressed(button.button) && !opensMenu(button)) {
            use(shortcuts[choices[i] - 1]);
        }
    }
}

constexpr Setting settings[] = {
    {"hotkey_up", choices[0], names, 0},     {"hotkey_down", choices[1], names, 0},
    {"hotkey_left", choices[2], names, 0},   {"hotkey_right", choices[3], names, 0},
    {"hotkey_cross", choices[4], names, 0},  {"hotkey_circle", choices[5], names, 0},
    {"hotkey_square", choices[6], names, 0}, {"hotkey_triangle", choices[7], names, 0},
};

constexpr Item items[] = {
    Section("Segure R3 e aperte (não o que abre o menu)"),
    Choice("Seta para cima", choices[0], names),
    Choice("Seta para baixo", choices[1], names),
    Choice("Seta esquerda", choices[2], names),
    Choice("Seta direita", choices[3], names),
    Choice("X", choices[4], names),
    Choice("Bolinha", choices[5], names),
    Choice("Quadrado", choices[6], names),
    Choice("Triângulo", choices[7], names),
};

} // namespace

const Feature hotkeysFeature = {.settings = settings, .frame = frame};

const Page hotkeysPage = {.title = "Atalhos", .items = items};
