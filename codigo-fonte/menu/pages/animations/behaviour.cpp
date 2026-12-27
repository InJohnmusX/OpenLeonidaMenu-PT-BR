#include "animations/behaviour.hpp"

#include "animations/people.hpp"
#include "bodyguard/bodyguard.hpp"

using namespace ol;

namespace {

/* --- Things to do ---------------------------------------------------------------------------- */

constexpr CatalogEntry thing(const char *name, const char *gameName) {
    return {.name = name, .id = textKeyOf(gameName)};
}

constexpr CatalogEntry standing[] = {
    thing("Esperar", "stand_wait"),
    thing("Fumar", "stand_smoke"),
    thing("Fumar cachimbo", "stand_smoke_pipe"),
    thing("Beber", "stand_drink"),
    thing("Beber, bêbado", "stand_drink_drunk"),
    thing("Comemorar", "stand_cheer"),
    thing("Comemorar com bebida", "stand_cheer_drink"),
    thing("Ler uma revista", "stand_read_magazine"),
    thing("Usar um tablet", "stand_tablet"),
    thing("Escrever no caderno", "stand_write_notebook"),
    thing("Olhar no binóculo", "stand_binoculars"),
    thing("Tirar selfie", "stand_mirror_selfie"),
    thing("Olhar uma vitrine", "stand_browse_window"),
    thing("Pescar", "stand_fishing"),
};

constexpr CatalogEntry leaning[] = {
    thing("Na parede", "lean_wall_back"),
    thing("Na parede, fumando", "lean_wall_back_smoke"),
    thing("Na parede, bebendo", "lean_wall_back_drink"),
    thing("Na grade", "lean_railing"),
    thing("Sobre a grade", "lean_railing_front"),
    thing("Sobre a grade, fumando", "lean_railing_front_smoke"),
    thing("Sobre a grade, bebendo", "lean_railing_front_drink"),
    thing("No balcão", "lean_counter"),
    thing("No balcão, no celular", "lean_counter_texting"),
};

constexpr CatalogEntry sitting[] = {
    thing("Sentar no chão", "sit_ground"),
    thing("Sentar e fumar", "sit_ground_smoke"),
    thing("Sentar e beber", "sit_ground_drink"),
    thing("Sentar e ler um livro", "sit_ground_read_book"),
    thing("Sentar, entediado", "sit_ground_bored"),
    thing("Sentar no meio-fio", "sit_curb"),
    thing("Sentar nos degraus", "sit_steps"),
    thing("Sentar na beirada", "sit_ledge"),
    thing("Pescar na beirada", "sit_ledge_fishing"),
    thing("Ficar de cócoras", "squat_ground"),
    thing("Dormir no chão", "lying_ground_homeless"),
};

constexpr CatalogEntry exercise[] = {
    thing("Alongar", "stand_stretch"),       thing("Alongar os braços", "stand_stretch_arms"),
    thing("Agachamentos", "stand_squats"),         thing("Flexões", "kneel_pushups_ground"),
    thing("Abdominais", "lying_ground_situps"), thing("Prancha", "lying_plank"),
    thing("Ioga", "sit_ground_yoga"),
};

constexpr CatalogEntry work[] = {
    thing("Ficar de guarda", "stand_police_guard"),
    thing("Ficar de guarda com rifle", "stand_guard_rifle"),
    thing("Martelar a parede", "stand_hammer_wall"),
    thing("Martelar o chão", "kneel_hammer_ground"),
    thing("Furar a parede", "stand_drill_wall"),
    thing("Soldar", "kneel_weld_ground"),
    thing("Tirar fotos", "kneel_photograph"),
    thing("Olhar algo no chão", "kneel_inspect_ground"),
    thing("Limpar uma janela", "stand_clean_window"),
    thing("Passar pano no chão", "stand_mop_floor"),
    thing("Usar o rastelo", "stand_rake"),
    thing("Soprar folhas", "stand_leafblower"),
    thing("Regar o gramado", "stand_hose_lawn"),
    thing("Arrancar mato", "kneel_weed"),
};

constexpr CatalogGroup thingsToDo[] = {
    {.name = "Em pé", .entries = standing},
    {.name = "Encostado", .entries = leaning},
    {.name = "Sentado e deitado", .entries = sitting},
    {.name = "Exercício", .entries = exercise},
    {.name = "Trabalho", .entries = work},
};

void doThing(const CatalogEntry &entry) {
    constexpr int32_t untilStopped = -1;
    constexpr float anyTime = -1.0F;
    const List<const Person> people = animated::choosePeople();
    for (const Person &person : people) {
        menu::natives::pedDo.call(person, static_cast<uint32_t>(entry.id), untilStopped, 1, 0, anyTime, 0);
    }
    if (people.size() == 0) {
        showHelp("Não há ninguém a pé para fazer isso.");
    }
}

void openThings(const Page & /*page*/) {
    static Catalog catalog;
    static constexpr Item stop = Action("Parar", animated::stopPeople).needs(needs<natives::pedStopTasks>);
    catalog = {
        .groups = thingsToDo,
        .choose = doThing,
        .needs = needs<menu::natives::pedDo, natives::pedStopTasks, nearbyNeeds>,
        .above = &stop,
    };
    catalog.open(thingsToDoPage);
}

/* --- Face and walk --------------------------------------------------------------------------- */

constexpr const char *faceNames[] = {
    "Normal",  "Com raiva",    "Furioso", "Agitado", "Ansioso", "Corajoso", "Curioso",   "Animado",
    "Nervoso", "Em pânico", "Triste",     "Assustado",   "Chocado", "Cansado", "Exausto", nullptr,
};
constexpr uint32_t faces[] = {
    textKeyOf("default_angry"),   textKeyOf("default_furious"),   textKeyOf("default_agitated"),
    textKeyOf("default_anxious"), textKeyOf("default_brave"),     textKeyOf("default_curious"),
    textKeyOf("default_excited"), textKeyOf("default_nervous"),   textKeyOf("default_panic"),
    textKeyOf("default_sad"),     textKeyOf("default_scared"),    textKeyOf("default_shocked"),
    textKeyOf("default_tired"),   textKeyOf("default_exhausted"),
};
static_assert(count(faceNames) == count(faces) + 2, "one name for each face");

constexpr const char *walkNames[] = {"Normal", "Zumbi lento", "Zumbi rápido", nullptr};
constexpr uint32_t walks[] = {0, 0xb4de951e, 0x49ffcfdb};
static_assert(count(walkNames) == count(walks) + 1, "one name for each walk");

int32_t face;
int32_t walk;
bool guardsToo;
bool isReadyToFight;

void setFace(const Person &person, int32_t chosen) {
    constexpr int32_t untilCleared = -1;
    constexpr int32_t strongest = 4;
    if (chosen == 0) {
        menu::natives::pedClearMood.call(person);
    } else {
        menu::natives::pedMood.call(person, faces[chosen - 1], Handle{}, untilCleared, strongest);
    }
}

void setWalk(const Person &person, int32_t chosen) {
    menu::natives::pedWalkStyle.call(person, walks[chosen]);
}

/* A choice for the player and maybe the guards. The game forgets it now and then, so it is repeated. */
class Look {
  public:
    using Set = void (*)(const Person &person, int32_t chosen);

    constexpr Look(const int32_t &chosen, Set set) : chosen_(chosen), set_(set) {}

    void update(const Player &player) {
        constexpr uint32_t repeatFrames = 120;
        if (player_ && player_ != player) {
            set_(player_, 0);
        }
        const bool onGuards = guardsToo && chosen_ != 0;
        const bool isNew = applied_ != chosen_ || onGuards_ != onGuards || player_ != player;
        if (!isNew && (chosen_ == 0 || frameNumber() % repeatFrames != 0)) {
            return;
        }
        if (applied_ != 0 || chosen_ != 0) {
            put(player, chosen_);
        }
        if (onGuards_ || onGuards) {
            onEachGuard(onGuards ? chosen_ : 0);
        }
        player_ = player;
        applied_ = chosen_;
        onGuards_ = onGuards;
    }

  private:
    void put(const Person &person, int32_t chosen) const {
        if (person.isAlive() && !person.isAnimal()) {
            set_(person, chosen);
        }
    }

    void onEachGuard(int32_t chosen) const {
        static const Look *look;
        static int32_t wanted;
        look = this;
        wanted = chosen;
        eachGuard([](const Person &guard) { look->put(guard, wanted); });
    }

    const int32_t &chosen_;
    Set set_;
    int32_t applied_ = 0;
    bool onGuards_ = false;
    Player player_;
};

Look faceLook(face, setFace);
Look walkLook(walk, setWalk);

EntitySwitch fightStance(isReadyToFight, [](const Entity &player, bool on) {
    constexpr int32_t whileItLasts = -1;
    menu::natives::pedFightStance.call(player, on ? 1 : 0, whileItLasts);
});

void frame() {
    const Player player = Player::current();
    if (!player) {
        return;
    }
    faceLook.update(player);
    walkLook.update(player);
    fightStance.update(player);
}

constexpr Setting settings[] = {
    {"face", face, faceNames, 0},
    {"walk", walk, walkNames, 0},
    {"face_guards", guardsToo, false},
    {"fight_stance", isReadyToFight, false},
};

constexpr Item items[] = {
    Choice("Rosto", face, faceNames).needs(needs<menu::natives::pedMood, menu::natives::pedClearMood>),
    Choice("Andar", walk, walkNames).needs(needs<menu::natives::pedWalkStyle>),
    Toggle("Meus guarda-costas também", guardsToo).about("Eles ficam com o mesmo rosto e jeito de andar"),
    Toggle("Pronto para brigar", isReadyToFight)
        .needs(needs<menu::natives::pedFightStance>)
        .about("Você fica com os punhos erguidos"),
};

} // namespace

Page thingsToDoPage = {.title = "Coisas para fazer", .opened = openThings};
const Page facePage = {.title = "Rosto e andar", .items = items};
const Feature behaviourFeature = {.settings = settings, .frame = frame};
