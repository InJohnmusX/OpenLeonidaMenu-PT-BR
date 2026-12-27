#include "common/picture_change.hpp"
#include "misc/misc.hpp"

using namespace ol;

namespace {

bool noVignette;
bool noDarkEdges;
bool noLensFlare;
bool noBloom;
bool noMotionBlur;
bool noDepthOfField;

/* --- The vignette ---------------------------------------------------------------------------- */

/* None of the changes takes away only the vignette, so one that sets a single number to 0 gets the number of the
 * vignette meanwhile. */
constexpr uint32_t borrowedChange = 0x3a41c0b1;
constexpr int32_t borrowedPriority = 12000;

/* Many screen effects bring a vignette of their own, with up to 13100. The game shows nothing from 14000 on. */
constexpr int32_t overEffects = 13500;

void aimAtVignette(bool on) {
    const auto vignette = static_cast<uint32_t>(menu::values::pictureVignette.get());
    const auto normal = static_cast<uint32_t>(menu::values::pictureBorrowed.get());
    const PictureChange *const change = findPictureChange(borrowedChange);
    if (!change || change->count != 1) {
        return;
    }
    const auto id = reinterpret_cast<uintptr_t>(&change->numbers->id);
    const auto now = memory::read<uint32_t>(id);
    if (now == vignette || now == normal) {
        memory::write<uint32_t>(id, on ? vignette : normal);
        memory::write<int32_t>(reinterpret_cast<uintptr_t>(&change->priority), on ? overEffects : borrowedPriority);
    }
}

/* --- Motion blur ----------------------------------------------------------------------------- */

void setMotionBlur(bool on) {
    constexpr int32_t passes = 2;
    const uintptr_t switches = menu::addresses::motionBlurOn.get();
    for (int32_t i = 0; i < passes; i++) {
        memory::write<uint8_t>(switches + i, on ? 1 : 0);
    }
}

/* --- Depth of field -------------------------------------------------------------------------- */

void setDepthOfField(bool on) {
    constexpr uintptr_t normalLevel = 0xa4;
    constexpr uintptr_t levelInUse = 0x1b8;
    if (const uintptr_t settings = memory::readPointer(menu::addresses::depthOfField.get())) {
        memory::write<int32_t>(settings + levelInUse, on ? memory::read<int32_t>(settings + normalLevel) : 0);
    }
}

/* --- All of them ----------------------------------------------------------------------------- */

struct Switch {
    const bool &on;
    ShownChange change;
};

Switch switches[] = {
    {.on = noVignette, .change = ShownChange(borrowedChange)},
    {.on = noDarkEdges, .change = ShownChange(0xa24fd678)},
    {.on = noLensFlare, .change = ShownChange(0x17e9ad94)},
    {.on = noBloom, .change = ShownChange(0x45a1580f)},
};

void init() {
    for (Switch &each : switches) {
        each.change.reset();
    }
}

void frame() {
    if (areKnown(needs<shownChangeNeeds>)) {
        aimAtVignette(noVignette);
        for (Switch &each : switches) {
            each.change.update(each.on);
        }
    }
    setMotionBlur(!noMotionBlur);
    setDepthOfField(!noDepthOfField);
}

constexpr Setting settings[] = {
    {"no_vignette", noVignette, false},      {"no_dark_edges", noDarkEdges, false},
    {"no_lens_flare", noLensFlare, false},   {"no_bloom", noBloom, false},
    {"no_motion_blur", noMotionBlur, false}, {"no_depth_of_field", noDepthOfField, false},
};

constexpr Item items[] = {
    Toggle("Sem vinheta", noVignette)
        .needs(needs<shownChangeNeeds, menu::addresses::pictureChanges, menu::values::pictureVignette,
                     menu::values::pictureBorrowed>)
        .about("Os cantos da imagem não ficam escuros, nem nos efeitos de tela"),
    Toggle("Sem bordas escuras", noDarkEdges)
        .needs(needs<shownChangeNeeds>)
        .about("Tira outra borda escura que o jogo desenha"),
    Toggle("Sem reflexo de lente", noLensFlare)
        .needs(needs<shownChangeNeeds>)
        .about("Sem manchas de luz ao olhar para o sol ou uma lâmpada"),
    Toggle("Sem brilho", noBloom).needs(needs<shownChangeNeeds>).about("Coisas claras não brilham"),
    Toggle("Sem desfoque de profundidade", noDepthOfField)
        .needs(needs<menu::addresses::depthOfField>)
        .about("O que está longe ou muito perto não fica borrado"),
    Toggle("Sem desfoque de movimento", noMotionBlur)
        .needs(needs<menu::addresses::motionBlurOn>)
        .about("A imagem fica nítida quando você se move rápido"),
};

} // namespace

const Feature cleanPictureFeature = {.settings = settings, .init = init, .frame = frame};

const Page cleanPicturePage = {.title = "Imagem limpa", .items = items};
