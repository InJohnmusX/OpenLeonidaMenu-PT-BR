#include "about/about.hpp"

#include "ol_build.hpp"

using namespace ol;

namespace {

constexpr Item items[] = {
    Info(version::menuName, [](TextWriter &out) { out.append(version::menu); }),
    Info("ID da versão", [](TextWriter &out) { out.append(version::build); }),
    Info("Base", [](TextWriter &out) { out.append(version::base); }),
    Info("Jogo", [](TextWriter &out) { out.append(gameVersion()); }),
    Info("Licença", [](TextWriter &out) { out.append("MIT"); }),
};

} // namespace

const Page aboutPage = {
    .title = "Sobre",
    .items = items,
    .note = [](TextWriter &out) { out.append("v", version::menu); },
};
