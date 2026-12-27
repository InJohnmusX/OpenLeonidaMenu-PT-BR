#pragma once

#include "ol/ol.hpp"

/* Colours what the tyres of the player's vehicle throw up: smoke, but dust and spray too. */
namespace tyreSmoke {

extern int32_t color;

inline constexpr const char *colorNames[] = {
    "Natural", "Vermelho", "Laranja", "Amarelo", "Verde", "Ciano", "Azul", "Roxo", "Rosa", "Preto", "Arco-íris", nullptr,
};

inline constexpr auto needed = ol::listOf<menu::addresses::effects, menu::addresses::effectsByOwner,
                                          menu::values::effectColor, ol::natives::lastVehicle>;

} // namespace tyreSmoke

extern const ol::Feature tyreSmokeFeature;
