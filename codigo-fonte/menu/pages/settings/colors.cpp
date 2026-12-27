#include "settings/settings.hpp"

using namespace ol;

namespace {

constexpr IntRange channelRange = {.min = 0, .max = 255, .step = 5, .initial = 0};

int32_t part; /* index into coloredPartNames */
int32_t red;
int32_t green;
int32_t blue;

/* The sliders follow the color that the part has now. */
void readColor() {
    const uint32_t color = colorOf(config.theme, static_cast<ColoredPart>(part));
    red = static_cast<int32_t>((color >> 16U) & 0xFFU);
    green = static_cast<int32_t>((color >> 8U) & 0xFFU);
    blue = static_cast<int32_t>(color & 0xFFU);
}

void writeColor(const Item & /*item*/) {
    config.theme.colors[part] =
        (static_cast<uint32_t>(red) << 16U) | (static_cast<uint32_t>(green) << 8U) | static_cast<uint32_t>(blue);
}

constexpr Item colorItems[] = {
    Choice("Parte", part, coloredPartNames).onChange([](const Item & /*item*/) { readColor(); }),
    Number("Vermelho", red, channelRange).onChange(writeColor),
    Number("Verde", green, channelRange).onChange(writeColor),
    Number("Azul", blue, channelRange).onChange(writeColor),
    Info("Cor",
         [](TextWriter &out) {
             const uint32_t own = config.theme.colors[part];
             if (own == noColor) {
                 out.append("do tema");
             } else {
                 out.append(HexColor{own});
             }
         }),
    Action("Usar a cor do tema",
           [] {
               config.theme.colors[part] = noColor;
               readColor();
           }),
};

constexpr Page ownColorsPage = {
    .title = "Cores próprias do menu",
    .items = colorItems,
    .opened = [](const Page & /*page*/) { readColor(); },
};

constexpr Item items[] = {
    Submenu("Cores próprias", ownColorsPage).about("Uma cor sua para cada parte do menu"),
    Number("Opacidade da barra", config.theme.barOpacity, layout::barOpacity, "%")
        .about("Em 100 % você não vê o jogo por trás"),
    Number("Opacidade do fundo", config.theme.backgroundOpacity, layout::backgroundOpacity, "%")
        .about("Em 100 % você não vê o jogo por trás"),
    Choice("Fonte do título", config.theme.titleFont, fontNames),
    Choice("Fonte das opções", config.theme.rowFont, fontNames),
    Action("Restaurar cores e fontes", resetColorsAndFonts),
};

} // namespace

const Page colorsPage = {.title = "Cores e fontes", .items = items};
