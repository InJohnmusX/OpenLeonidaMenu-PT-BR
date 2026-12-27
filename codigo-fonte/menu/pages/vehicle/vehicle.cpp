#include "vehicle/vehicle.hpp"

#include "vehicle/customize.hpp"
#include "vehicle/disguise.hpp"
#include "vehicle/engine_sound.hpp"
#include "vehicle/garage.hpp"
#include "vehicle/handling.hpp"
#include "vehicle/personal.hpp"
#include "vehicle/plate.hpp"
#include "vehicle/stance.hpp"
#include "vehicle/tuning.hpp"
#include "vehicle/ufo.hpp"

using namespace ol;

namespace {

int32_t dirt; /* percent */

/* The player's vehicle, or the last one. Says so when there is none. */
Vehicle vehicleToFix() {
    const Vehicle vehicle = Player::current().lastVehicle();
    if (!vehicle) {
        showHelp("Entre em um veículo primeiro.");
    }
    return vehicle;
}

void repair() {
    if (const Vehicle vehicle = vehicleToFix()) {
        repairVehicle(vehicle);
    }
}

void wash() {
    dirt = 0;
    vehicleToFix().wash();
}

void setDirt() {
    menu::natives::vehicleSetDirt.call(Player::current().lastVehicle(), static_cast<float>(dirt) / 100.0F);
}

constexpr IntRange dirtRange = {.min = 0, .max = 100, .step = 10, .initial = 0};

constexpr Item items[] = {
    Submenu("Criar veículo", spawnPage).icon(icons::carSport),
    Submenu("Veículos prontos do jogo", looksPage)
        .icon(icons::carSport)
        .about("Veículos com as cores e peças que o jogo dá a eles"),
    Submenu("Menu de opções ao criar", spawnOptionsPage).icon(icons::toolbox),
    Submenu("Menu da garagem", garagePage).icon(icons::carSide),
    Submenu("Personalizar", customizePage).icon(icons::wrench),
    Submenu("Pintura", paintPage).icon(icons::toolbox),
    Submenu("Postura e rodas", stancePage),
    Submenu("Dirigibilidade", handlingPage),
    Submenu("Controles do veículo", controlsPage),
    Submenu("Direção", drivingPage),
    Submenu("Proteção", protectionPage).icon(icons::truck),
    Submenu("Extras", extrasPage),
    Submenu("Reboque", towingPage),
    Section("Consertos rápidos"),
    Action("Consertar veículo", repair).needs(needs<Vehicle::repairNeeds>),
    Action("Consertar motor", [] { vehicleToFix().repairEngine(); })
        .needs(needs<Vehicle::engineNeeds>)
        .about("Só o motor: os amassados ficam"),
    Action("Encher combustível e bateria", [] { vehicleToFix().setFuel(1.0F); }).needs(needs<natives::vehicleSetFuel>),
    Action("Desvirar", [] { putUpright(vehicleToFix()); })
        .needs(needs<uprightNeeds>)
        .about("Põe seu veículo de volta nas rodas"),
    Action("Lavar", wash).needs(needs<natives::vehicleWash>),
    Number("Sujeira (%)", dirt, dirtRange).onChange(setDirt).needs(needs<menu::natives::vehicleSetDirt>),
    Section("Veículo pessoal"),
    Action("Tornar este meu veículo pessoal", personal::choose)
        .needs(needs<personalNeeds>)
        .about("Marca seu veículo no mapa, para você poder trazê-lo"),
    Action("Trazer meu veículo pessoal", personal::bring)
        .needs(needs<personalNeeds, natives::entityMove, natives::vehicleOnGround>)
        .about("Coloca a 5 m na sua frente"),
    Action("Esquecer meu veículo pessoal", personal::forget)
        .needs(needs<personalNeeds>)
        .about("Tira a marca; o veículo fica onde está"),
    Section("Placa"),
    Choice("Texto da placa", plate::choice, plate::texts)
        .onConfirm(plate::useChoice)
        .needs(needs<plateNeeds>)
        .about("X coloca nas placas do seu veículo"),
    Action("Placa aleatória", plate::useRandom).needs(needs<menu::natives::vehicleRandomPlate>),
    Section("Ajustes e visual"),
    Toggle("Desempenho máximo", maxPerformance)
        .needs(needs<Vehicle::partNeeds>)
        .about("Os melhores freios, câmbio e turbo enquanto dirige; depois volta ao normal"),
    Submenu("Som do motor", engineSoundPage).about("Seu veículo soa como outro"),
    Action("Melhorar carros próximos (cromado)", maxOutNearby)
        .needs(needs<Vehicle::partNeeds, nearbyNeeds>)
        .about("As melhores peças e cromado para todos os outros veículos em 40 m"),
    Section("Outra coisa para voar"),
    Toggle("Pilotar um OVNI", ufoOn)
        .onChange(switchUfo)
        .needs(needs<ufoNeeds>)
        .about("Um helicóptero que parece um OVNI; Desligado tira se você não estiver nele"),
    Section("Outra coisa para dirigir"),
    Choice("Disfarçar meu veículo", disguise::choice, disguise::names)
        .needs(needs<disguise::needs>)
        .about("Parece este objeto, mas dirige como sempre"),
    Number("Altura do disfarce (cm)", disguise::height, disguise::heightRange)
        .needs(needs<disguise::needs>)
        .about("Move o objeto para cima ou para baixo até ficar bom"),
};

} // namespace

const Page vehiclePage = {.title = "Menu de veículos", .items = items};
