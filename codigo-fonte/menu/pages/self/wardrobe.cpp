#include "self/wardrobe.hpp"

#include "misc/misc.hpp"
#include "self/dresser.hpp"
#include "self/face_editor.hpp"
#include "self/shelf.hpp"

using namespace ol;

namespace {

bool isInWardrobe(const ClothesPiece &piece);

/* Whose clothes can be taken off without others in their place. */
enum class Emptied : uint8_t { Always, ByMen, Never };

struct Slot {
    const char *label = "";
    ClothesSlot slot = ClothesSlot::None;
    Emptied emptied = Emptied::Always;
    MadeFor madeFor = MadeFor::Anyone;
};

/* The game has no names for what goes in these, so they are only numbers. */
struct NumberedSlot {
    const char *label = "";
    ClothesSlot slot = ClothesSlot::None;
    Emptied emptied = Emptied::Always;
};

// NOLINTBEGIN(modernize-use-designated-initializers): tables in the order of Slot
constexpr Slot hair[] = {
    {"Cortes de cabelo", ClothesSlot::Hair},
    {"Cor do cabelo", ClothesSlot::HairColour, Emptied::Never},
    {"Cor da barba", ClothesSlot::BeardColour, Emptied::Never},
    {"Cor do bigode", ClothesSlot::MoustacheColour, Emptied::Never},
    {"Cor do cavanhaque", ClothesSlot::ChinColour, Emptied::Never},
    {"Cor das costeletas", ClothesSlot::ChopsColour, Emptied::Never},
    {"Cor da barba rala", ClothesSlot::StubbleColour, Emptied::Never},
    {"Pelos do peito", ClothesSlot::ChestHair, Emptied::Never, MadeFor::Men},
};

constexpr Slot face[] = {
    {"Unhas das mãos", ClothesSlot::Fingernails},
    {"Unhas dos pés", ClothesSlot::Toenails},
};

constexpr Slot tops[] = {
    {"Camisetas", ClothesSlot::TShirts, Emptied::ByMen},
    {"Regatas", ClothesSlot::TankTops, Emptied::ByMen},
    {"Croppeds", ClothesSlot::CropTops, Emptied::Never, MadeFor::Women},
    {"Espartilhos", ClothesSlot::Corsets, Emptied::Never, MadeFor::Women},
    {"Segunda pele", ClothesSlot::BaseTops},
    {"Camisas", ClothesSlot::Shirts, Emptied::ByMen},
    {"Moletons", ClothesSlot::Sweatshirts, Emptied::ByMen},
    {"Moletons com capuz", ClothesSlot::Hoodies, Emptied::ByMen},
    {"Jaquetas", ClothesSlot::Jackets},
    {"Coletes acolchoados", ClothesSlot::Gilets, Emptied::Always, MadeFor::Men},
    {"Colete à prova de balas", ClothesSlot::BodyArmour},
};

constexpr Slot bottoms[] = {
    {"Calças", ClothesSlot::Trousers, Emptied::Never},
    {"Shorts", ClothesSlot::Shorts, Emptied::Never},
    {"Saias", ClothesSlot::Skirts, Emptied::Never, MadeFor::Women},
    {"Leggings", ClothesSlot::BaseBottoms, Emptied::Never},
    {"Vestidos", ClothesSlot::Dresses, Emptied::Never, MadeFor::Women},
    {"Macacões", ClothesSlot::Overalls, Emptied::Never},
    {"Roupas de banho", ClothesSlot::Swimsuits, Emptied::Never, MadeFor::Women},
    {"Fantasias", ClothesSlot::Costumes, Emptied::Never, MadeFor::Women},
};

constexpr Slot feet[] = {
    {"Sapatos", ClothesSlot::Shoes},
    {"Botas", ClothesSlot::Boots},
    {"Meias", ClothesSlot::Socks},
};

constexpr Slot headwear[] = {
    {"Chapéus", ClothesSlot::Hats},
    {"Capacetes", ClothesSlot::Helmets},
    {"Máscaras", ClothesSlot::Masks},
    {"Bandanas e balaclavas", ClothesSlot::FaceCloths},
    {"Faixas de cabeça", ClothesSlot::Headbands},
    {"Fones de ouvido", ClothesSlot::Headphones},
    {"Óculos de proteção", ClothesSlot::Goggles, Emptied::Always, MadeFor::Men},
    {"Óculos de sol", ClothesSlot::Sunglasses},
    {"Óculos", ClothesSlot::Glasses},
};

constexpr Slot accessories[] = {
    {"Relógios", ClothesSlot::Watches},
    {"Pulseiras", ClothesSlot::Bracelets},
    {"Pulseiras esquerdas", ClothesSlot::LeftBracelets},
    {"Anéis", ClothesSlot::Rings},
    {"Luvas", ClothesSlot::Gloves},
    {"Colares", ClothesSlot::Necklaces},
    {"Brincos", ClothesSlot::Earrings, Emptied::Always, MadeFor::Women},
    {"Piercings: lóbulos", ClothesSlot::LobePiercings},
    {"Piercings: orelha esquerda", ClothesSlot::LeftEarPiercings},
    {"Piercings: orelha direita", ClothesSlot::RightEarPiercings},
    {"Piercings: nariz", ClothesSlot::NosePiercings},
    {"Piercings: lábio", ClothesSlot::LipPiercings},
    {"Piercings: sobrancelha esquerda", ClothesSlot::LeftBrowPiercings},
    {"Piercings: sobrancelha direita", ClothesSlot::RightBrowPiercings},
    {"Grillz", ClothesSlot::Grillz},
};

constexpr NumberedSlot beards[] = {
    {"Barba", ClothesSlot::Beard},          {"Bigode", ClothesSlot::Moustache},
    {"Cavanhaque", ClothesSlot::ChinBeard}, {"Costeletas", ClothesSlot::Chops},
    {"Barba rala", ClothesSlot::Stubble},      {"Sobrancelhas", ClothesSlot::Brows, Emptied::Never},
};

constexpr NumberedSlot makeup[] = {
    {"Olhos", ClothesSlot::Eyes, Emptied::Never}, {"Cílios", ClothesSlot::Lashes, Emptied::Never},
    {"Maquiagem completa", ClothesSlot::FullMakeup},   {"Blush", ClothesSlot::Blush},
    {"Delineador", ClothesSlot::Eyeliner},         {"Sombra", ClothesSlot::Eyeshadow},
    {"Batom", ClothesSlot::Lipstick},         {"Maquiagem de sobrancelha", ClothesSlot::BrowMakeup},
};

struct Area {
    const char *label;
    TattooArea area;
};

constexpr Area areas[] = {
    {"Cabeça", TattooArea::Head},          {"Pescoço", TattooArea::Neck},          {"Peito", TattooArea::Chest},
    {"Abdômen", TattooArea::Stomach},    {"Voltar", TattooArea::Back},          {"Braço esquerdo", TattooArea::LeftArm},
    {"Braço direito", TattooArea::RightArm}, {"Mãos", TattooArea::Hands},        {"Perna esquerda", TattooArea::LeftLeg},
    {"Perna direita", TattooArea::RightLeg}, {"Outros lugares", TattooArea::Other},
};
// NOLINTEND(modernize-use-designated-initializers)

struct Group {
    const char *label = "";
    uint32_t icon = icons::none;
    List<const NumberedSlot> numbered;
    List<const Slot> slots;
};

constexpr Group groups[] = {
    {.label = "Cabelo e barba", .icon = icons::person, .numbered = beards, .slots = hair},
    {.label = "Rosto e unhas", .icon = icons::brush, .numbered = makeup, .slots = face},
    {.label = "Parte de cima", .icon = icons::hanger, .numbered = {}, .slots = tops},
    {.label = "Parte de baixo e vestidos", .icon = icons::hanger, .numbered = {}, .slots = bottoms},
    {.label = "Sapatos", .icon = icons::hanger, .numbered = {}, .slots = feet},
    {.label = "Chapéus, máscaras e óculos", .icon = icons::hanger, .numbered = {}, .slots = headwear},
    {.label = "Acessórios de roupa", .icon = icons::hanger, .numbered = {}, .slots = accessories},
};

/* --- Slots with names ------------------------------------------------------------------------ */

constexpr int32_t slotCount = [] {
    int32_t all = 0;
    for (const Group &group : groups) {
        all += group.slots.size();
    }
    return all;
}();

constexpr Item noClothes[] = {Info("Nada nas lojas para este personagem", nullptr)};

Page groupPages[count(groups)];
Page slotPages[slotCount]; /* of all groups, one after the other */
Item groupItems[24];

const Slot &slotOf(const Page &page) {
    auto index = static_cast<int32_t>(&page - slotPages);
    const Group *group = groups;
    while (index >= group->slots.size()) {
        index -= group->slots.size();
        group++;
    }
    return group->slots[index];
}

void openSlot(const Page &page) {
    const Slot &slot = slotOf(page);
    const MadeFor wearer = Dresser::clothes().madeFor();
    const bool canBeEmpty =
        slot.emptied == Emptied::Always || (slot.emptied == Emptied::ByMen && wearer == MadeFor::Men);
    shelf.fill(clothesFor(slot.slot, wearer, shelf.room()));
    const List<const Item> rows = shelf.rows(canBeEmpty ? slot.slot : ClothesSlot::None);
    slotPages[&page - slotPages].items = rows.size() > 0 ? rows : List<const Item>(noClothes);
}

/* --- Slots with numbers ---------------------------------------------------------------------- */

/* A slider for all that goes in a slot, where 0 is nothing. */
class NumberedPieces {
  public:
    void show(const NumberedSlot &slot) {
        slot_ = &slot;
        ids_.clear();
        const uint32_t worn = dresser.pieceIn(slot.slot).id;
        const int32_t first = slot.emptied == Emptied::Never ? 1 : 0;
        chosen_ = first;
        for (const ClothesPiece &piece : clothesFor(slot.slot, MadeFor::Anyone, shelf.room())) {
            if (ids_.add(piece.id) && piece.id == worn) {
                chosen_ = ids_.size();
            }
        }
        range_ = {.min = first, .max = ids_.size(), .step = 1, .initial = first};
    }

    [[nodiscard]] Item item() {
        return Number(slot_->label, chosen_, range_).with(this).onChange(change).needs(needs<Clothes::needs>);
    }

  private:
    static constexpr int32_t most = 160;

    static void change(const Item &item) { item.context<NumberedPieces>().putOnChosen(); }

    void putOnChosen() const {
        if (chosen_ > 0) {
            dresser.putOn({.id = ids_[chosen_ - 1], .slot = slot_->slot});
        } else {
            dresser.takeOff(slot_->slot);
        }
    }

    const NumberedSlot *slot_ = nullptr;
    FixedList<uint32_t, most> ids_;
    IntRange range_ = {};
    int32_t chosen_ = 0;
};

NumberedPieces numbered[count(makeup)]; /* the longest table */

void openGroup(const Page &page) {
    const auto index = static_cast<int32_t>(&page - groupPages);
    const Group &group = groups[index];
    const MadeFor wearer = Dresser::clothes().madeFor();
    int32_t used = 0;
    int32_t slotIndex = 0;
    for (int32_t i = 0; i < index; i++) {
        slotIndex += groups[i].slots.size();
    }
    for (const Slot &slot : group.slots) {
        Page &slotPage = slotPages[slotIndex++];
        slotPage = {.title = slot.label, .items = noClothes, .opened = openSlot};
        if (slot.madeFor == MadeFor::Anyone || slot.madeFor == wearer) {
            groupItems[used++] = Submenu(slot.label, slotPage);
        }
    }
    for (int32_t i = 0; i < group.numbered.size(); i++) {
        numbered[i].show(group.numbered[i]);
        groupItems[used++] = numbered[i].item();
    }
    groupPages[index].items = {groupItems, used};
}

/* --- Tattoos --------------------------------------------------------------------------------- */

Page areaPages[count(areas)];
Item tattooItems[count(areas) + 1];

void openArea(const Page &page) {
    const auto index = static_cast<int32_t>(&page - areaPages);
    shelf.fill(tattoosFor(areas[index].area, shelf.room()));
    areaPages[index].items = shelf.rows(ClothesSlot::None);
}

void removeTattoos() {
    for (const ClothesPiece &piece : Dresser::clothes().pieces(shelf.room())) {
        if (tattooAreaOf(piece) != TattooArea::None) {
            dresser.takeOff(piece.slot);
        }
    }
}

Page tattoosPage = {
    .title = "Tatuagens",
    .items = noClothes,
    .opened =
        [](const Page & /*page*/) {
            int32_t used = 0;
            for (int32_t i = 0; i < count(areas); i++) {
                areaPages[i] = {.title = areas[i].label, .items = noClothes, .opened = openArea};
                tattooItems[used++] = Submenu(areas[i].label, areaPages[i]);
            }
            tattooItems[used++] = Action("Tirar todas as tatuagens", removeTattoos).needs(needs<Clothes::needs>);
            tattoosPage.items = {tattooItems, used};
        },
};

/* --- What the player wears ------------------------------------------------------------------- */

/* The slot, when the wardrobe has it. */
const Slot *findSlot(ClothesSlot wanted) {
    for (const Group &group : groups) {
        for (const Slot &slot : group.slots) {
            if (slot.slot == wanted) {
                return &slot;
            }
        }
    }
    return nullptr;
}

bool hasNumbers(ClothesSlot wanted) {
    for (const Group &group : groups) {
        for (const NumberedSlot &slot : group.numbered) {
            if (slot.slot == wanted) {
                return true;
            }
        }
    }
    return false;
}

bool isInWardrobe(const ClothesPiece &piece) {
    return findSlot(piece.slot) || hasNumbers(piece.slot) || tattooAreaOf(piece) != TattooArea::None;
}

/* Everything worn that the wardrobe can change. The shelf has other pieces, for the page in view. */
template <typename Test> List<ClothesPiece> wornPieces(Test test) {
    static ClothesPiece room[mostClothesOnPerson];
    int32_t used = 0;
    for (const ClothesPiece &piece : Dresser::clothes().pieces(room)) {
        if (test(piece)) {
            room[used++] = piece;
        }
    }
    return {room, used};
}

Page wornPage = {
    .title = "Tirar",
    .items = noClothes,
    .opened =
        [](const Page & /*page*/) {
            const bool isMan = Dresser::clothes().madeFor() == MadeFor::Men;
            shelf.fill(wornPieces([isMan](const ClothesPiece &piece) {
                const Slot *slot = findSlot(piece.slot);
                return slot ? slot->emptied == Emptied::Always || (slot->emptied == Emptied::ByMen && isMan)
                            : tattooAreaOf(piece) != TattooArea::None;
            }));
            wornPage.items = shelf.rowsToTakeOff();
        },
};

/* --- Random outfit --------------------------------------------------------------------------- */

constexpr ClothesSlot randomTops[] = {
    ClothesSlot::TShirts, ClothesSlot::TankTops, ClothesSlot::Shirts, ClothesSlot::Sweatshirts, ClothesSlot::Hoodies,
};
constexpr ClothesSlot randomBottoms[] = {
    ClothesSlot::Trousers,
    ClothesSlot::Trousers,
    ClothesSlot::Shorts,
};
constexpr ClothesSlot randomShoes[] = {
    ClothesSlot::Shoes,
    ClothesSlot::Shoes,
    ClothesSlot::Boots,
};
constexpr ClothesSlot randomExtras[] = {
    ClothesSlot::Hats, ClothesSlot::Sunglasses, ClothesSlot::Watches, ClothesSlot::Necklaces, ClothesSlot::Jackets,
};

/* Puts on something from one of the slots, and takes off what is in the others. Without anything to put on, the old
 * clothes stay. */
void putOnRandom(List<const ClothesSlot> slots) {
    const ClothesSlot slot = slots[randomBelow(slots.size())];
    const List<ClothesPiece> pieces = clothesFor(slot, Dresser::clothes().madeFor(), shelf.room());
    if (pieces.size() == 0) {
        return;
    }
    for (const ClothesSlot other : slots) {
        dresser.takeOff(other);
    }
    dresser.putOn(pieces[randomBelow(pieces.size())]);
}

void wearRandomOutfit() {
    putOnRandom(randomTops);
    putOnRandom(randomBottoms);
    putOnRandom(randomShoes);
    for (const ClothesSlot &slot : randomExtras) {
        if (randomBelow(2) == 0) {
            putOnRandom({&slot, 1});
        } else {
            dresser.takeOff(slot);
        }
    }
}

/* --- Saved outfits --------------------------------------------------------------------------- */

/* An outfit as numbers for the settings: who it is for, and then the pieces. */
class SavedOutfit {
  public:
    constexpr List<uint32_t> numbers() { return numbers_; }

    [[nodiscard]] MadeFor madeFor() const { return static_cast<MadeFor>(numbers_[0]); }
    [[nodiscard]] bool isEmpty() const { return numbers_[1] == 0; }

    [[nodiscard]] int32_t size() const {
        int32_t used = 0;
        while (used < mostPieces && numbers_[used + 1] != 0) {
            used++;
        }
        return used;
    }

    void clear() {
        for (uint32_t &number : numbers_) {
            number = 0;
        }
    }

    void save() {
        clear();
        numbers_[0] = static_cast<uint32_t>(Dresser::clothes().madeFor());
        int32_t used = 0;
        for (const ClothesPiece &piece : wornPieces(isInWardrobe)) {
            if (used < mostPieces) {
                numbers_[++used] = piece.id;
            }
        }
    }

    void load() const {
        for (const ClothesPiece &piece : wornPieces(isInWardrobe)) {
            dresser.takeOff(piece.slot);
        }
        for (int32_t i = 0; i < size(); i++) {
            if (const ClothesPiece piece = pieceOf(numbers_[i + 1])) {
                dresser.putOn(piece);
            }
        }
    }

  private:
    static constexpr int32_t mostPieces = 63;

    uint32_t numbers_[mostPieces + 1] = {};
};

constexpr IntRange outfitRange = {.min = 1, .max = 20, .step = 1, .initial = 1};

int32_t outfitNumber;
SavedOutfit outfits[outfitRange.max];

SavedOutfit &chosenOutfit() {
    return outfits[outfitNumber - 1];
}

void writeOutfit(TextWriter &out) {
    const SavedOutfit &outfit = chosenOutfit();
    if (outfit.isEmpty()) {
        out.append("Vazio");
    } else {
        out.append(outfit.madeFor() == MadeFor::Women ? "Feminina, " : "Masculina, ", outfit.size(), " peças");
    }
}

SavedOutfit remembered;

void saveOutfit() {
    chosenOutfit().save();
    showHelp("Roupa salva.");
}

void loadOutfit() {
    const SavedOutfit &outfit = chosenOutfit();
    if (outfit.isEmpty()) {
        showHelp("Este espaço está vazio.");
    } else if (outfit.madeFor() != Dresser::clothes().madeFor()) {
        showHelp("Esta roupa não serve neste personagem.");
    } else {
        outfit.load();
    }
}

/* --- A new outfit every few seconds ---------------------------------------------------------- */

constexpr const char *surpriseNames[] = {"Desligado", "5 segundos", "10 segundos", "30 segundos", "60 segundos", nullptr};
constexpr float surpriseSeconds[] = {0.0F, 5.0F, 10.0F, 30.0F, 60.0F};
static_assert(count(surpriseNames) == count(surpriseSeconds) + 1, "one name for each time");

/* Dresses one character, who gets their own clothes back in the end. The other one is left alone. */
class Surprises {
  public:
    [[nodiscard]] constexpr int32_t &chosen() { return chosen_; }

    void forget() {
        chosen_ = 0;
        model_ = 0;
    }

    void frame() {
        if (chosen_ == 0 && model_ == 0) {
            return;
        }
        const Player player = Player::current();
        const uint64_t model = player.isAlive() ? player.model() : 0;
        if (model == 0 || (model_ != 0 && model != model_) || Clothes::isChanging()) {
            return;
        }
        if (chosen_ == 0) {
            before_.load();
            model_ = 0;
            return;
        }
        waited_ += frameSeconds();
        if (model_ == 0) {
            before_.save();
            model_ = model;
        } else if (waited_ < surpriseSeconds[chosen_]) {
            return;
        }
        waited_ = 0.0F;
        wearRandomOutfit();
    }

  private:
    int32_t chosen_ = 0;
    uint64_t model_ = 0; /* who wears them, or 0 */
    SavedOutfit before_;
    float waited_ = 0.0F;
};

Surprises surprises;

/* --- Keeping an outfit on -------------------------------------------------------------------- */

/* Puts the clothes back that the game changed, such as after a mission. */
class OutfitLock {
  public:
    [[nodiscard]] constexpr bool &isOn() { return isOn_; }

    /* Something else than the wardrobe may change the clothes, just this time. */
    void renew() { hasPieces_ = false; }

    void frame() {
        constexpr uint32_t framesBetween = 60;
        if (!isOn_) {
            hasPieces_ = false;
            return;
        }
        if (Clothes::isChanging() || frameNumber() % framesBetween != 0) {
            return;
        }
        const Player player = Player::current();
        if (!hasPieces_ || changes_ != dresser.changes() || model_ != player.model()) {
            remember(player);
        } else {
            restore();
        }
    }

  private:
    void remember(const Player &player) {
        pieces_.clear();
        for (const ClothesPiece &piece : wornPieces(isInWardrobe)) {
            pieces_.add(piece);
        }
        hasPieces_ = true;
        changes_ = dresser.changes();
        model_ = player.model();
    }

    void restore() const {
        for (const ClothesPiece &piece : wornPieces(isInWardrobe)) {
            if (!pieces_.has(piece)) {
                dresser.takeOff(piece.slot);
            }
        }
        for (const ClothesPiece &piece : pieces_) {
            if (Dresser::clothes().pieceIn(piece.slot) != piece) {
                dresser.putOn(piece);
            }
        }
    }

    bool isOn_ = false;
    FixedList<ClothesPiece, mostClothesOnPerson> pieces_;
    bool hasPieces_ = false;
    uint32_t changes_ = 0;
    uint64_t model_ = 0;
};

OutfitLock lock;

/* --- Settings -------------------------------------------------------------------------------- */

/* One for each saved outfit: outfit0 to outfit19. */
struct Keys {
    char text[count(outfits)][12] = {};

    constexpr Keys() {
        for (int32_t i = 0; i < count(outfits); i++) {
            char *out = text[i];
            for (const char *name = "outfit"; *name; name++) {
                *out++ = *name;
            }
            if (i >= 10) {
                *out++ = static_cast<char>('0' + (i / 10));
            }
            *out = static_cast<char>('0' + (i % 10));
        }
    }
};

constexpr Keys keys;

template <typename T, T... i> struct Settings {
    // NOLINTNEXTLINE(readability-identifier-naming): a constant, which the linter does not see in a template
    static constexpr Setting table[] = {
        {"outfit_slot", outfitNumber, outfitRange},
        {keys.text[i], outfits[i].numbers()}...,
    };
};

using AllSettings = __make_integer_seq<Settings, int32_t, count(outfits)>;

/* --- The page -------------------------------------------------------------------------------- */

constexpr const OffsetId *clothesNeeds = needs<Clothes::needs>;

template <int32_t index> constexpr Item groupItem() {
    return Submenu(groups[index].label, groupPages[index]).icon(groups[index].icon).needs(clothesNeeds);
}

constexpr Item items[] = {
    groupItem<0>(),
    groupItem<1>(),
    groupItem<2>(),
    groupItem<3>(),
    groupItem<4>(),
    groupItem<5>(),
    groupItem<6>(),
    Submenu("Tatuagens", tattoosPage).icon(icons::named("blip_store_tattoo")).needs(clothesNeeds),
    Submenu("Editor de rosto", faceEditorPage).icon(icons::person),
    Submenu("Tirar", wornPage).needs(clothesNeeds).about("Mostra o que você veste; X tira"),
    wardrobeCamItem,
    Action("Roupa aleatória", wearRandomOutfit).needs(clothesNeeds),
    Choice("Roupa aleatória a cada", surprises.chosen(), surpriseNames)
        .withoutPosition()
        .needs(clothesNeeds)
        .about("Troca suas roupas várias vezes; Desligado devolve as de antes"),
    Action("Desfazer última mudança", [] { dresser.undo(); })
        .needs(clothesNeeds)
        .about("Coloca o que você vestia antes da última mudança"),
    Toggle("Travar roupa", lock.isOn())
        .needs(clothesNeeds)
        .about("Devolve suas roupas quando o jogo troca, como depois de uma missão"),
    Section("Roupas salvas"),
    Number("Espaço", outfitNumber, outfitRange).about("20 lugares para roupas, guardados nas configurações do menu"),
    Info("Neste espaço", writeOutfit),
    Action("Salvar roupa atual aqui", saveOutfit).needs(clothesNeeds).about("Substitui o que está neste espaço"),
    Action("Usar roupa salva", loadOutfit)
        .needs(clothesNeeds)
        .about("Roupa feminina só serve em mulher, e masculina só em homem"),
    Action("Limpar este espaço", [] { chosenOutfit().clear(); }),
};

void init() {
    surprises.forget();
    for (int32_t i = 0; i < count(groups); i++) {
        groupPages[i] = {.title = groups[i].label, .items = noClothes, .opened = openGroup};
    }
}

} // namespace

void allowNewOutfit() {
    lock.renew();
}

void rememberClothes() {
    remembered.save();
}

void wearRememberedClothes() {
    if (!remembered.isEmpty() && remembered.madeFor() == Dresser::clothes().madeFor()) {
        remembered.load();
        allowNewOutfit();
    }
}

const Feature wardrobeFeature = {
    .settings = AllSettings::table,
    .init = init,
    .frame =
        [] {
            surprises.frame();
            dresser.frame();
            lock.frame();
        },
};

const Page wardrobePage = {.title = "Menu do guarda-roupa", .items = items};
