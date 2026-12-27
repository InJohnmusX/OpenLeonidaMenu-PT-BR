#include "spooner/objects.hpp"

using namespace ol;

namespace {

constexpr CatalogEntry object(const char *name, const char *model) {
    return {.name = name, .id = hashOf(model)};
}

/* Name and model of objects to place. */

constexpr CatalogEntry ramps[] = {
    object("Rampa de bicicleta", "prop_am_bike_ramp_01a"),
    object("Rampa de boliche", "prop_am_bowling_ramp_01a"),
    object("Contêiner", "prop_am_container_01a"),
};

constexpr CatalogEntry explosives[] = {
    object("Barril explosivo", "prop_am_barrel_exp_01a"),
    object("Galão explosivo", "prop_am_jerrycan_exp_01a"),
    {.name = "Abóbora explosiva", .id = 0xe76284a5dea5c857},
    object("Melancia explosiva", "prop_am_watermelon_exp_01a"),
    {.name = "Barril tóxico", .id = 0xa547d832edf2e103},
};

constexpr CatalogEntry fun[] = {
    object("Flamingo de jardim", "prop_am_garden_ornament_flamingo_01a"),
    object("Flamingo inflável", "prop_am_inflatable_flamingo_01a"),
    object("Jacaré inflável", "prop_am_inflatable_alligator_01a"),
    {.name = "Jacaré empalhado", .id = 0xa771f05517cd6fe8},
    object("Cubo de gelo inflável", "prop_am_excon_inflatable_icecube_01a"),
    object("Bote", "prop_am_inflatable_dinghy_01a"),
    object("Bola de praia", "prop_am_beachball_01a"),
    object("Bola de boliche", "prop_am_bowling_ball_01a"),
    object("Bala de canhão", "prop_am_cannon_ball_01a"),
    object("Prancha de surfe", "prop_am_surfboard_01a"),
    object("Rosquinha", "prop_am_donut_01a"),
    object("Caveira", "prop_am_halloween_skull_01a"),
    object("Caveira gigante", "prop_am_excon_halloween_skull_xl_01a"),
    object("Mandíbula de tubarão", "prop_am_shark_jaw_01a"),
    object("Pneu gigante", "prop_am_excon_oversizedtire_01a"),
    object("Caixão", "prop_am_excon_coffin_01a"),
    object("Gnomo de jardim", "prop_am_gnome_01a"),
    object("Estátua tiki", "prop_am_tikiman_01a"),
};

constexpr CatalogEntry street[] = {
    object("Cone de trânsito", "prop_am_roadcone_01a"),    object("Banheiro químico", "prop_am_toilet_portable_01a"),
    object("Caçamba de lixo", "prop_am_dumpster_01a"),        object("Carrinho de compras", "prop_am_cart_shopping_01a"),
    object("Fardo de feno", "prop_am_haybale_01a"),         object("Máquina de refrigerante", "prop_am_vending_soda_01a"),
    object("ATM", "prop_am_atm_fleeca_01a"),           object("Hidrante", "prop_am_firehydrant_01a"),
    object("Caixa de correio", "prop_am_mailbox_01a"),          object("Banco", "prop_am_bench_01a"),
    object("Poste de luz", "prop_am_streetlight_01a"),
};

constexpr CatalogEntry home[] = {
    object("Privada", "prop_am_toilet_01c"), object("Jukebox", "prop_am_jukebox_01a"),
    object("Piano", "prop_am_piano_01a"),   object("Bateria", "prop_am_drum_kit_01a"),
    object("Sofá", "prop_am_sofa_01a_3s"),  object("TV", "prop_am_tv_01a"),
    object("Churrasqueira", "prop_am_bbq_01a"), object("Cadeira de rodas", "prop_am_wheelchair_folded_01a"),
};

constexpr CatalogEntry valuables[] = {
    object("Barra de ouro", "prop_am_excon_gold_bar_01a"),
    object("Carrinho de dinheiro", "prop_am_com_cash_trolley_01a"),
    {.name = "Saco de dinheiro", .id = 0xd0eb066852f87a30},
    {.name = "Bolsa de viagem", .id = 0xcc8b2ec5037e818d},
};

constexpr CatalogEntry towing[] = {
    {.name = "Gancho de reboque", .id = 0xc1d577a256c0db87},
    {.name = "Gancho de reboque (grande)", .id = 0xb6410b08dd393fe1},
    {.name = "Gancho de reboque (pequeno)", .id = 0x874ee829afa7ec25},
    {.name = "Gancho de reboque (mini)", .id = 0xb28d094657de7e73},
    {.name = "Barra de reboque 1", .id = 0x0d814d61636381d2},
    {.name = "Barra de reboque 2", .id = 0xcbd60d5438751751},
};

constexpr CatalogGroup all[] = {
    {.name = "Rampas", .entries = ramps},   {.name = "Explosivos", .entries = explosives},
    {.name = "Diversão", .entries = fun},       {.name = "Rua", .entries = street},
    {.name = "Casa", .entries = home},     {.name = "Valiosos", .entries = valuables},
    {.name = "Reboque", .entries = towing},
};

} // namespace

const List<const CatalogGroup> objectGroups = all;
