#include "self/body_shape.hpp"

#include "common/parts.hpp"
#include "common/shapes.hpp"
#include "self/body_sliders.hpp"

using namespace ol;

namespace {

/* The parts of a body, by group. */
enum class BodyPart : uint8_t {
    Build,
    BodyFat,
    Muscle,
    MuscleLook,
    ChestFat,
    ChestMuscle,
    BreastSize,
    BreastVolume,
    BreastLift,
    BreastSpacing,
    ChestHeight,
    BellyFat,
    BellyMuscle,
    BellyRoundness,
    BellyShape,
    LoveHandlesFat,
    LoveHandlesMuscle,
    HipFat,
    HipMuscle,
    HipHeight,
    ButtFat,
    ButtMuscle,
    ButtVolume,
    ThighFat,
    ThighMuscle,
    ThighWidth,
    CalfFat,
    CalfMuscle,
    ShoulderFat,
    ShoulderMuscle,
    UpperArmFat,
    UpperArmMuscle,
    ArmMuscle,
    ForearmFat,
    ForearmMuscle,
    BackFat,
    BackMuscle,
    NeckFat,
    NeckMuscle,
};
constexpr int32_t bodyParts = static_cast<int32_t>(BodyPart::NeckMuscle) + 1;

/* The game's id for each group. */
struct GroupId {
    BodyPart part;
    uint32_t id;
};

// NOLINTBEGIN(modernize-use-designated-initializers): a table in the order of GroupId
constexpr GroupId groupIds[] = {
    {BodyPart::Build, 0x1e047664},
    {BodyPart::BodyFat, 0x2f4a4518},
    {BodyPart::Muscle, 0x0fb7213c},
    {BodyPart::MuscleLook, 0x17602c9c},
    {BodyPart::ChestFat, 0xa0247e2d},
    {BodyPart::ChestMuscle, 0xf40f8855},
    {BodyPart::BreastSize, 0xe52a2d00},
    {BodyPart::BreastVolume, 0x1f4b44fb},
    {BodyPart::BreastLift, 0x7bea1930},
    {BodyPart::BreastSpacing, 0xe6ddd8d7},
    {BodyPart::ChestHeight, 0xe740422f},
    {BodyPart::BellyFat, 0x79e3b7fc},
    {BodyPart::BellyMuscle, 0x8b6ed8a8},
    {BodyPart::BellyRoundness, 0x7adb761f},
    {BodyPart::BellyShape, 0x3cb669d0},
    {BodyPart::LoveHandlesFat, 0xaf401fa6},
    {BodyPart::LoveHandlesMuscle, 0xfec9c3cd},
    {BodyPart::HipFat, 0x6dd0c267},
    {BodyPart::HipMuscle, 0x19e080d1},
    {BodyPart::HipHeight, 0xfc5db08d},
    {BodyPart::ButtFat, 0x767601ee},
    {BodyPart::ButtMuscle, 0x127bfc6a},
    {BodyPart::ButtVolume, 0xc3f0ff7d},
    {BodyPart::ThighFat, 0x5cd3731a},
    {BodyPart::ThighMuscle, 0x90dcc65a},
    {BodyPart::ThighWidth, 0x1bf7abf8},
    {BodyPart::CalfFat, 0xb9cb66e9},
    {BodyPart::CalfMuscle, 0x3d021a99},
    {BodyPart::ShoulderFat, 0xbd8b3095},
    {BodyPart::ShoulderMuscle, 0x4267dd15},
    {BodyPart::UpperArmFat, 0x6a110f78},
    {BodyPart::UpperArmMuscle, 0x89082bae},
    {BodyPart::ArmMuscle, 0x1a1d2a69},
    {BodyPart::ForearmFat, 0x06ace83b},
    {BodyPart::ForearmMuscle, 0x209f6d73},
    {BodyPart::BackFat, 0x472d14af},
    {BodyPart::BackMuscle, 0xfabd7980},
    {BodyPart::NeckFat, 0x455c2057},
    {BodyPart::NeckMuscle, 0x0d1e1e17},
};
// NOLINTEND(modernize-use-designated-initializers)

constexpr bool isInOrder() {
    for (int32_t i = 0; i < count(groupIds); i++) {
        if (static_cast<int32_t>(groupIds[i].part) != i) {
            return false;
        }
    }
    return count(groupIds) == bodyParts;
}
static_assert(isInOrder(), "one id for each part");

/* --- The parts to choose from ---------------------------------------------------------------- */

constexpr int32_t build = static_cast<int32_t>(BodyPart::Build);

PartGroup groups[bodyParts] = {};
int32_t values[bodyParts];
IntRange ranges[bodyParts] = {};

/* Groups of this size go both ways from the part in the middle: the game lists what adds first, then what takes away,
 * then that one. In the other groups the part that changes nothing is the last. */
constexpr int32_t bothWays = 21;
constexpr int32_t middle = 10;

uint32_t partAt(int32_t group, int32_t value) {
    const PartGroup &parts = groups[group];
    int32_t place = value - 1;
    if (parts.size() == bothWays && value < middle) {
        place = bothWays - 2 - value;
    } else if (parts.size() == bothWays) {
        place = value == middle ? bothWays - 1 : value - middle - 1;
    } else if (value == 0) {
        place = parts.size() - 1;
    }
    return place >= 0 && place < parts.size() ? parts[place] : 0;
}

int32_t normalValue(int32_t group) {
    if (group == build) {
        return 1;
    }
    return groups[group].size() == bothWays ? middle : 0;
}

/* Keeps the builds for the same body as the one that is worn. */
void filterBuilds(const PartList::Parts &worn) {
    constexpr uint32_t bodyProperty = 0xfa177698; /* which bodies a build is for */
    PartGroup &builds = groups[build];
    uint32_t wanted = 0;
    for (const uint32_t part : builds) {
        if (worn.has(part)) {
            wanted = partProperty(part, bodyProperty);
        }
    }
    for (int32_t i = builds.size() - 1; i >= 0; i--) {
        if (wanted == 0 || partProperty(builds[i], bodyProperty) != wanted) {
            builds.remove(i);
        }
    }
}

PartList::Parts wornParts() {
    if (!isPlayerCharacter()) {
        return {};
    }
    const PartList list = PartList::open();
    if (!list) {
        return {};
    }
    list.copyWorn(Player::current());
    const PartList::Parts worn = list.parts();
    list.close();
    return worn;
}

void readBody() {
    uint32_t ids[bodyParts];
    for (int32_t i = 0; i < bodyParts; i++) {
        ids[i] = groupIds[i].id;
    }
    const PartList::Parts worn = wornParts();
    readPartGroups(ids, groups);
    filterBuilds(worn);
    for (int32_t i = 0; i < bodyParts; i++) {
        if (worn.isEmpty()) {
            groups[i].clear();
        }
        const int32_t parts = groups[i].size();
        if (parts == 0) {
            values[i] = 0;
            ranges[i] = {};
            continue;
        }
        values[i] = normalValue(i);
        ranges[i] = {.min = i == build ? 1 : 0, .max = i == build ? parts : parts - 1};
        for (int32_t value = ranges[i].min; value <= ranges[i].max; value++) {
            if (worn.has(partAt(i, value))) {
                values[i] = value;
            }
        }
    }
}

/* --- Changing the body ----------------------------------------------------------------------- */

/* Puts the changed parts on together, and saves the body a moment after the last change. */
class BodyChanger {
  public:
    void change(int32_t group) { changed_ |= bitOf(group); }

    [[nodiscard]] bool isBusy() const { return isLoading_ || changed_ != 0; }

    void update() {
        if (isLoading_) {
            finish();
        } else if (changed_ != 0) {
            start();
        } else if (isUnsaved_ && frameNumber() - wornSince_ >= saveFrames) {
            save();
        }
    }

  private:
    static constexpr uint32_t loadFrames = 300;
    static constexpr uint32_t saveFrames = 45;

    static uint64_t bitOf(int32_t group) { return 1ULL << static_cast<uint32_t>(group); }

    void start() {
        const uint64_t changed = changed_;
        changed_ = 0;
        player_ = Player::current();
        list_ = isPlayerCharacter() ? PartList::open() : PartList();
        if (!list_) {
            showHelp("O jogo não pode mudar o corpo agora.");
            return;
        }
        list_.copyWorn(player_);
        for (int32_t i = 0; i < bodyParts; i++) {
            if ((changed & bitOf(i)) != 0) {
                replaceParts(i);
            }
        }
        body_ = list_.startLoading();
        loadStart_ = frameNumber();
        isLoading_ = static_cast<bool>(body_);
        if (!isLoading_) {
            list_.close();
            showHelp("O jogo não tem este corpo.");
        }
    }

    void replaceParts(int32_t group) const {
        for (const uint32_t part : groups[group]) {
            list_.remove(part);
        }
        if (const uint32_t part = partAt(group, values[group])) {
            list_.add(part);
        }
    }

    void finish() {
        if (Player::current() == player_) {
            if (body_.isLoaded()) {
                player_.wear(body_);
                wornSince_ = frameNumber();
                isUnsaved_ = true;
            } else if (frameNumber() - loadStart_ < loadFrames) {
                return;
            } else {
                showHelp("O corpo não carregou. Tente de novo.");
            }
        }
        list_.close();
        isLoading_ = false;
    }

    void save() {
        isUnsaved_ = false;
        const PartList list = Player::current() == player_ ? PartList::open() : PartList();
        if (!list) {
            return;
        }
        if (list.copyBody(player_)) {
            list.saveAsBody();
        }
        list.close();
    }

    uint64_t changed_ = 0; /* one bit for each group */
    Player player_;
    PartList list_;
    Outfit body_;
    uint32_t loadStart_ = 0;
    uint32_t wornSince_ = 0;
    bool isLoading_ = false;
    bool isUnsaved_ = false;
};

BodyChanger changer;

void changePart(const Item &item) {
    changer.change(static_cast<int32_t>(item.number().value - values));
}

void resetBody() {
    bodyNow = {};
    for (int32_t i = 0; i < bodyParts; i++) {
        if (!groups[i].isEmpty() && values[i] != normalValue(i)) {
            values[i] = normalValue(i);
            changer.change(i);
        }
    }
}

/* --- The page -------------------------------------------------------------------------------- */

constexpr IntRange fatRange = {.min = -100, .max = 150, .step = 5, .initial = 0}; /* also what goes either way */
constexpr IntRange muscleRange = {.min = -50, .max = 150, .step = 5, .initial = 0};
constexpr IntRange allFatRange = {.min = -100, .max = 120, .step = 5, .initial = 0};
constexpr IntRange allMuscleRange = {.min = -40, .max = 120, .step = 5, .initial = 0};
constexpr IntRange sizeRange = {.min = 100, .max = 200, .step = 5, .initial = 100};

/* The icon tells whether the game keeps a change in its save. */
constexpr Item saved(const Item &item) {
    return item.icon(icons::check, colors::green);
}

constexpr Item lost(const Item &item) {
    return item.icon(icons::cross, colors::red);
}

constexpr const OffsetId *partNeeds = needs<outfitNeeds, partListNeeds>;

constexpr Item part(const char *label, BodyPart which) {
    const auto group = static_cast<int32_t>(which);
    const Item item = Number(label, values[group], ranges[group]).onChange(changePart).needs(partNeeds);
    /* The game saves the build too, but does not use it when it loads. */
    return which == BodyPart::Build ? lost(item) : saved(item);
}

constexpr Item slider(const char *label, int32_t &value, const IntRange &range) {
    return lost(Number(label, value, range).needs(needs<shapeNeeds>));
}

void showControls();

constexpr const char *controlNames[] = {"Clássico", "Ajuste fino", nullptr};
int32_t controls;

constexpr Item controlsItem =
    Choice("Controles", controls, controlNames)
        .icon(icons::dumbbell)
        .onChange(showControls)
        .about("As linhas de Clássico podem ficar no save; Ajuste fino dura até reiniciar");
constexpr Item resetItem = Action("Restaurar corpo", resetBody).icon(icons::hanger).needs(partNeeds);
constexpr Item savedItem = saved(Info("Fica no seu save", nullptr).about("Linhas com esta marca ficam no seu save"));
constexpr Item lostItem =
    lost(Info("Até reiniciar o jogo", nullptr).about("Linhas com esta marca voltam ao normal ao reiniciar o jogo"));

constexpr Item partItems[] = {
    controlsItem,
    resetItem,
    savedItem,
    lostItem,
    Section("Corpo todo"),
    part("Porte", BodyPart::Build),
    slider("Tamanho do corpo (%)", bodyNow.size, sizeRange),
    part("Gordura do corpo", BodyPart::BodyFat),
    part("Músculo", BodyPart::Muscle),
    part("Aparência dos músculos", BodyPart::MuscleLook),
    Section("Peito"),
    part("Gordura do peito", BodyPart::ChestFat),
    part("Músculo do peito", BodyPart::ChestMuscle),
    part("Tamanho dos seios", BodyPart::BreastSize),
    part("Volume estético dos seios", BodyPart::BreastVolume),
    part("Elevação dos seios", BodyPart::BreastLift),
    part("Espaço dos seios", BodyPart::BreastSpacing),
    part("Altura do peito", BodyPart::ChestHeight),
    slider("Decote", bodyNow[BodySlider::Cleavage], fatRange),
    Section("Barriga e cintura"),
    part("Gordura da barriga", BodyPart::BellyFat),
    part("Músculo da barriga", BodyPart::BellyMuscle),
    part("Forma da barriga", BodyPart::BellyRoundness),
    part("Forma da barriga (extra)", BodyPart::BellyShape),
    part("Gordura dos pneuzinhos", BodyPart::LoveHandlesFat),
    part("Músculo dos pneuzinhos", BodyPart::LoveHandlesMuscle),
    Section("Quadril e bumbum"),
    part("Gordura do quadril", BodyPart::HipFat),
    part("Músculo do quadril", BodyPart::HipMuscle),
    part("Altura do quadril", BodyPart::HipHeight),
    part("Gordura do bumbum", BodyPart::ButtFat),
    part("Músculo do bumbum", BodyPart::ButtMuscle),
    part("Volume do bumbum", BodyPart::ButtVolume),
    Section("Pernas"),
    part("Gordura da coxa", BodyPart::ThighFat),
    part("Músculo da coxa", BodyPart::ThighMuscle),
    part("Largura da coxa", BodyPart::ThighWidth),
    part("Gordura da panturrilha", BodyPart::CalfFat),
    part("Músculo da panturrilha", BodyPart::CalfMuscle),
    Section("Braços e ombros"),
    part("Gordura do ombro", BodyPart::ShoulderFat),
    part("Músculo do ombro", BodyPart::ShoulderMuscle),
    part("Gordura do braço", BodyPart::UpperArmFat),
    part("Músculo do braço", BodyPart::UpperArmMuscle),
    slider("Bíceps", bodyNow[BodySlider::Biceps], muscleRange),
    slider("Tríceps", bodyNow[BodySlider::Triceps], muscleRange),
    part("Músculo do braço (extra)", BodyPart::ArmMuscle),
    part("Gordura do antebraço", BodyPart::ForearmFat),
    part("Músculo do antebraço", BodyPart::ForearmMuscle),
    Section("Costas e pescoço"),
    part("Gordura das costas", BodyPart::BackFat),
    part("Músculo das costas", BodyPart::BackMuscle),
    part("Gordura do pescoço", BodyPart::NeckFat),
    part("Músculo do pescoço", BodyPart::NeckMuscle),
};

constexpr Item sliderItems[] = {
    controlsItem,
    resetItem,
    lostItem,
    Section("Corpo todo"),
    slider("Gordura do corpo (%)", bodyNow.fat, allFatRange),
    slider("Músculo do corpo (%)", bodyNow.muscle, allMuscleRange),
    slider("Tamanho do corpo (%)", bodyNow.size, sizeRange),
    Section("Peito"),
    slider("Gordura do peito (%)", bodyNow[BodySlider::ChestFat], fatRange),
    slider("Músculo do peito (%)", bodyNow[BodySlider::ChestMuscle], muscleRange),
    slider("Tamanho dos seios (%)", bodyNow[BodySlider::BreastSize], fatRange),
    slider("Altura dos seios (%)", bodyNow[BodySlider::BreastHeight], fatRange),
    slider("Espaço dos seios (%)", bodyNow[BodySlider::BreastSpacing], fatRange),
    slider("Forma dos seios (%)", bodyNow[BodySlider::BreastRoundness], fatRange),
    slider("Decote (%)", bodyNow[BodySlider::Cleavage], fatRange),
    slider("Altura do peito (%)", bodyNow[BodySlider::ChestHeight], fatRange),
    Section("Barriga e cintura"),
    slider("Gordura da barriga (%)", bodyNow[BodySlider::BellyFat], fatRange),
    slider("Músculo da barriga (%)", bodyNow[BodySlider::BellyMuscle], muscleRange),
    slider("Forma da barriga (%)", bodyNow[BodySlider::BellyRoundness], muscleRange),
    slider("Pneuzinhos (%)", bodyNow[BodySlider::LoveHandles], fatRange),
    slider("Músculo dos pneuzinhos (%)", bodyNow[BodySlider::LoveHandlesMuscle], muscleRange),
    Section("Quadril e bumbum"),
    slider("Gordura do quadril (%)", bodyNow[BodySlider::HipFat], fatRange),
    slider("Músculo do quadril (%)", bodyNow[BodySlider::HipMuscle], muscleRange),
    slider("Largura do quadril (%)", bodyNow[BodySlider::HipWidth], muscleRange),
    slider("Altura do quadril (%)", bodyNow[BodySlider::HipHeight], fatRange),
    slider("Gordura do bumbum (%)", bodyNow[BodySlider::ButtFat], fatRange),
    slider("Músculo do bumbum (%)", bodyNow[BodySlider::ButtMuscle], muscleRange),
    slider("Tamanho do bumbum (%)", bodyNow[BodySlider::ButtSize], muscleRange),
    Section("Pernas"),
    slider("Gordura da coxa (%)", bodyNow[BodySlider::ThighFat], fatRange),
    slider("Músculo da coxa (%)", bodyNow[BodySlider::ThighMuscle], muscleRange),
    slider("Gordura da panturrilha (%)", bodyNow[BodySlider::CalfFat], fatRange),
    slider("Músculo da panturrilha (%)", bodyNow[BodySlider::CalfMuscle], muscleRange),
    Section("Braços e ombros"),
    slider("Gordura do ombro (%)", bodyNow[BodySlider::ShoulderFat], fatRange),
    slider("Músculo do ombro (%)", bodyNow[BodySlider::ShoulderMuscle], muscleRange),
    slider("Gordura do braço (%)", bodyNow[BodySlider::UpperArmFat], fatRange),
    slider("Músculo do braço (%)", bodyNow[BodySlider::UpperArmMuscle], muscleRange),
    slider("Bíceps (%)", bodyNow[BodySlider::Biceps], muscleRange),
    slider("Tríceps (%)", bodyNow[BodySlider::Triceps], muscleRange),
    slider("Gordura do antebraço (%)", bodyNow[BodySlider::ForearmFat], fatRange),
    slider("Músculo do antebraço (%)", bodyNow[BodySlider::ForearmMuscle], muscleRange),
    Section("Costas e pescoço"),
    slider("Gordura das costas (%)", bodyNow[BodySlider::BackFat], fatRange),
    slider("Músculo das costas (%)", bodyNow[BodySlider::BackMuscle], muscleRange),
    slider("Gordura do pescoço (%)", bodyNow[BodySlider::NeckFat], fatRange),
    slider("Músculo do pescoço (%)", bodyNow[BodySlider::NeckMuscle], muscleRange),
};

void showControls() {
    if (controls == 0) {
        bodyShapePage.items = partItems;
    } else {
        bodyShapePage.items = sliderItems;
    }
}

void openPage(const Page & /*page*/) {
    if (!changer.isBusy()) {
        readBody();
    }
}

void reset() {
    changer = {};
    for (IntRange &range : ranges) {
        range = {};
    }
}

} // namespace

const Feature bodyShapeFeature = {.init = reset, .frame = [] { changer.update(); }};

Page bodyShapePage = {.title = "Forma do corpo", .items = partItems, .opened = openPage};
