#include "settings/settings.hpp"

using namespace ol;

namespace {

constexpr Item items[] = {
    Choice("Tema", config.theme.accent, accentNames).icon(icons::brush),
    Submenu("Cores e fontes", colorsPage).icon(icons::brush),
    Submenu("Layout", layoutPage).icon(icons::laptop),
    Submenu("Atalhos", hotkeysPage).about("Segure R3 e aperte outro botão, sem abrir o menu"),
    Submenu("Roda rápida", quickWheelPage)
        .about("Até oito linhas do menu à mão enquanto joga; Triângulo em uma linha coloca"),
    Toggle("Buscar com R3", config.search)
        .needs(needs<typingNeeds>)
        .about("Acha linhas pelo nome, nesta página e nas que estão abaixo"),
    Action("Desligar todos os mods", switchAllOff)
        .about("Desliga tudo o que muda o jogo; as configurações do menu ficam"),
    Section("Abrir menu"),
    Choice("Abrir menu: botão esquerdo", config.openLeft, openLeftNames),
    Choice("Abrir menu: botão direito", config.openRight, openRightNames),
};

} // namespace

const Page settingsPage = {.title = "Menu de configurações", .items = items};
