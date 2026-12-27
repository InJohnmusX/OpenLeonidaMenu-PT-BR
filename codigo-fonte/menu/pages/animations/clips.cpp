#include "animations/clips.hpp"

using namespace ol;

namespace {

/* The clip that most files are about. */
constexpr uint32_t base = textKeyOf("base");

/* The file with something that people do of themselves. */
constexpr uint32_t scenario(const char *what, const char *phase = "base") {
    char file[96] = {};
    uint32_t length = 0;
    const char *const parts[] = {"ambient@scenarios@", what, "@average@", phase};
    for (const char *part : parts) {
        while (*part != '\0') {
            file[length++] = *part++;
        }
    }
    return textKeyOf(file);
}

constexpr uint64_t clip(uint32_t file, uint32_t name = base) {
    return (static_cast<uint64_t>(file) << 32U) | name;
}

constexpr CatalogEntry club[] = {
    {.name = "Grade: techno (homem)", .id = clip(scenario("lean@railing@front@dance@techno@med@male_a"))},
    {.name = "Bar: rock (homem)", .id = clip(0x4820dc7e)},
    {.name = "Bar: rock (mulher)", .id = clip(scenario("lean@bar@front@dance@rock@med@female_a"))},
    {.name = "Bar, de costas, com bebida (homem)", .id = clip(0x89d5a127)},
    {.name = "Bar, de costas, com bebida (mulher)", .id = clip(0x2a153939)},
    {.name = "Grade: hip hop (homem)", .id = clip(scenario("lean@railing@front@dance@hiphop@med@male_a"))},
    {.name = "Grade: hip hop (mulher)", .id = clip(scenario("lean@railing@front@dance@hiphop@med@female_a"))},
    {.name = "Grade: techno (mulher)", .id = clip(scenario("lean@railing@front@dance@techno@med@female_a"))},
    {.name = "Grade, de costas (homem)", .id = clip(0xfbeec356)},
    {.name = "Grade, de costas (mulher)", .id = clip(0x4b480354)},
    {.name = "Grade, de lado", .id = clip(0x925bdff0)},
    {.name = "Reação ao DJ (homem)", .id = clip(scenario("stand@dance@hiphop@med@male_a", "trans"), 0xe5009113)},
    {.name = "Reação ao DJ (mulher)", .id = clip(scenario("stand@dance@hiphop@med@female_a", "trans"), 0xe5009113)},
    {.name = "Reação à música (homem)", .id = clip(scenario("stand@dance@hiphop@med@male_a", "trans"), 0x67d4419c)},
    {.name = "Reação à música (mulher)", .id = clip(scenario("stand@dance@hiphop@med@female_a", "trans"), 0x67d4419c)},
    {.name = "Dançarinos conversando", .id = clip(0xe22f888e, 0x56179f64)},
    {.name = "Parado na boate (Jason)", .id = clip(0xd76cb9f0, textKeyOf("idle_var_04"))},
};

constexpr CatalogEntry dances[] = {
    {.name = "Techno (homem)", .id = clip(scenario("stand@dance@techno@high@male_a"))},
    {.name = "Hip hop (homem)", .id = clip(scenario("stand@dance@hiphop@high@male_a"))},
    {.name = "Techno (mulher)", .id = clip(scenario("stand@dance@techno@high@female_a"))},
    {.name = "Techno máximo (homem)", .id = clip(scenario("stand@dance@techno@max@male_a"))},
    {.name = "Techno máximo (mulher)", .id = clip(scenario("stand@dance@techno@max@female_a"))},
    {.name = "Hip hop (mulher)", .id = clip(scenario("stand@dance@hiphop@high@female_a"))},
    {.name = "Hip hop tranquilo (homem)", .id = clip(scenario("stand@dance@hiphop@med@male_a"))},
    {.name = "Hip hop esquisito", .id = clip(scenario("stand@dance@hiphop@cringe@med@male_a"))},
    {.name = "Latino (mulher)", .id = clip(scenario("stand@dance@latin@high@female_a"))},
    {.name = "Latino (homem)", .id = clip(scenario("stand@dance@latin@med@male_a"))},
    {.name = "Rock (homem)", .id = clip(scenario("stand@dance@rock@high@male_a"))},
    {.name = "Rock (mulher)", .id = clip(scenario("stand@dance@rock@high@female_a"))},
    {.name = "Rock máximo (homem)", .id = clip(scenario("stand@dance@rock@max@male_a"))},
    {.name = "Rock máximo, com bebida (homem)", .id = clip(scenario("stand@dance@rock@drink@max@male_a"))},
    {.name = "Bêbada (mulher)", .id = clip(scenario("stand@dance@drunk@med@female_a"))},
    {.name = "Techno tranquilo (homem)", .id = clip(scenario("stand@dance@techno@med@male_a"))},
    {.name = "Techno tranquilo (mulher)", .id = clip(scenario("stand@dance@techno@med@female_a"))},
    {.name = "Techno lento (homem)", .id = clip(scenario("stand@dance@techno@low@male_a"))},
    {.name = "Techno lento (mulher)", .id = clip(scenario("stand@dance@techno@low@female_a"))},
    {.name = "Mãos para cima (homem)", .id = clip(0xa50afacd)},
    {.name = "Mãos para cima (mulher)", .id = clip(0x4e5a3be4)},
    {.name = "Mãos para cima, máximo (homem)", .id = clip(0xa724ca12)},
    {.name = "Mãos para cima, máximo (mulher)", .id = clip(0xcabdcd60)},
    {.name = "Techno esquisito", .id = clip(scenario("stand@dance@techno@cringe@high@male_a"))},
    {.name = "Techno esquisito máximo", .id = clip(scenario("stand@dance@techno@cringe@max@male_a"))},
    {.name = "Hip hop tranquilo (mulher)", .id = clip(scenario("stand@dance@hiphop@med@female_a"))},
    {.name = "Hip hop lento (homem)", .id = clip(scenario("stand@dance@hiphop@low@male_a"))},
    {.name = "Hip hop lento (mulher)", .id = clip(scenario("stand@dance@hiphop@low@female_a"))},
    {.name = "Latino tranquilo (mulher)", .id = clip(scenario("stand@dance@latin@med@female_a"))},
    {.name = "Latino lento (homem)", .id = clip(scenario("stand@dance@latin@low@male_a"))},
    {.name = "Rock máximo (mulher)", .id = clip(scenario("stand@dance@rock@max@female_a"))},
    {.name = "Rock tranquilo (homem)", .id = clip(scenario("stand@dance@rock@med@male_a"))},
    {.name = "Rock tranquilo (mulher)", .id = clip(scenario("stand@dance@rock@med@female_a"))},
    {.name = "EDM (Jason)", .id = clip(0x6aae4f1e, 0xf7752724)},
    {.name = "EDM, passos (Jason)", .id = clip(0x46ab3d0e, 0x662f3ea8)},
    {.name = "EDM (Lucia)", .id = clip(0x5ac3d145, 0xf7752724)},
    {.name = "EDM, passos (Lucia)", .id = clip(0x584fd1be, 0x662f3ea8)},
    {.name = "Hip hop (Jason)", .id = clip(0x1f3d178f, 0xf7752724)},
    {.name = "Hip hop, passos (Jason)", .id = clip(0xd45e2d24, 0x662f3ea8)},
    {.name = "Hip hop (Lucia)", .id = clip(0xc4d6be75, 0xf7752724)},
    {.name = "Hip hop, passos (Lucia)", .id = clip(0x5f3d505d, 0x662f3ea8)},
    {.name = "Balançar a cabeça: EDM (Jason)", .id = clip(0x34229811, 0x571eb65e)},
    {.name = "Balançar a cabeça: rock (Jason)", .id = clip(0x9fe334cc, 0x571eb65e)},
    {.name = "Balançar a cabeça: rock (Lucia)", .id = clip(0x47ec4e48, 0x48e873ac)},
};

constexpr CatalogEntry fun[] = {
    {.name = "Flexões", .id = clip(scenario("kneel@pushups@ground@male_a"))},
    {.name = "Abdominais", .id = clip(scenario("lying@ground@situps@male_a"))},
    {.name = "Ioga", .id = clip(scenario("sit@ground@yoga@female_a"))},
    {.name = "Meditar", .id = clip(scenario("sit@ground@meditate@male_a"))},
    {.name = "Selfie", .id = clip(0xc8c1f464)},
    {.name = "Bêbado (vomitar)", .id = clip(scenario("kneel@vomit@drunk@male_a"))},
    {.name = "Fumar (grade)", .id = clip(scenario("lean@railing@front@smoke@male_a"))},
    {.name = "Bêbado fumando (grade)", .id = clip(scenario("lean@railing@front@drunk@smoke@male_a"))},
    {.name = "Tomar sol", .id = clip(0xfd645e54)},
    {.name = "Se encolher", .id = clip(0x23c2361)},
    {.name = "Música animada", .id = clip(0xecf929b6, 0x6535d91d)},
    {.name = "Dormir (Jason)", .id = clip(0x2a603263)},
    {.name = "Dormir (Lucia)", .id = clip(0x80300076)},
    {.name = "Selfie (ajoelhado)", .id = clip(0x957015ee)},
};

constexpr CatalogEntry gestures[] = {
    {.name = "Comemorar", .id = clip(scenario("stand@cheer@drink@male_a"))},
    {.name = "Conversar (homem)", .id = clip(0xf7a1380e, 0x5480ca5c)},
    {.name = "Conversar (mulher)", .id = clip(0xe29025e8, 0x11e811b7)},
    {.name = "Com raiva (homem)", .id = clip(0x68a40019, textKeyOf("aggro_con_punct_frontmid_lr_003"))},
    {.name = "Com raiva (mulher)", .id = clip(0x68a04ae2, 0x4e4fd0a)},
    {.name = "Irritado", .id = clip(0x3af55c24, 0x2eaee3e2)},
    {.name = "Chocado", .id = clip(0x1b8737c5, 0xcc6ab7ae)},
    {.name = "Karen gritando", .id = clip(0xab906998, 0x7b5430cf)},
    {.name = "Comemorar (mulher)", .id = clip(scenario("stand@cheer@drink@female_a"))},
};

constexpr CatalogEntry party[] = {
    {.name = "Rock, com bebida (homem)", .id = clip(scenario("stand@dance@rock@drink@high@male_a"))},
    {.name = "Rock, com bebida (mulher)", .id = clip(scenario("stand@dance@rock@drink@high@female_a"))},
    {.name = "Rock máximo, com bebida (mulher)", .id = clip(scenario("stand@dance@rock@drink@max@female_a"))},
    {.name = "Latino, com bebida (mulher)", .id = clip(scenario("stand@dance@latin@drink@med@female_a"))},
    {.name = "Hip hop, com bebida (homem)", .id = clip(scenario("stand@dance@hiphop@withproprhand@med@male_a"))},
    {.name = "Hip hop, com bebida (mulher)", .id = clip(scenario("stand@dance@hiphop@withproprhand@med@female_a"))},
    {.name = "Hip hop, fumando (homem)", .id = clip(scenario("stand@dance@hiphop@smoke@male_a"))},
    {.name = "Hip hop, fumando (mulher)", .id = clip(scenario("stand@dance@hiphop@smoke@female_a"))},
    {.name = "Latino, no celular (mulher)", .id = clip(scenario("stand@dance@latin@cellphone@low@female_a"))},
    {.name = "Comemorar, sem bebida (homem)", .id = clip(scenario("stand@cheer@male_a"))},
    {.name = "Comemorar, sem bebida (mulher)", .id = clip(scenario("stand@cheer@female_a"))},
    {.name = "Grande comemoração", .id = clip(0xbea52810, textKeyOf("idle_e"))},
    {.name = "Comemorar, fumando", .id = clip(scenario("stand@cheer@smoke@male_a"))},
    {.name = "Brinde (copinho)", .id = clip(0xb79f2ded, textKeyOf("cheers"))},
    {.name = "Virar a cerveja", .id = clip(0x4bb8a96a, textKeyOf("action_ped_00"))},
};

constexpr CatalogGroup all[] = {
    {.name = "Boate", .entries = club},         {.name = "Danças", .entries = dances}, {.name = "Diversão", .entries = fun},
    {.name = "Gestos", .entries = gestures}, {.name = "Festa", .entries = party},
};

} // namespace

const List<const CatalogGroup> clipGroups = all;
