#include "settings/settings.hpp"

using namespace ol;

namespace {

constexpr Item items[] = {
    Choice("Estilo do menu", config.theme.style, menuStyleNames)
        .about("Categorias mostra as páginas principais à esquerda e as linhas ao lado"),
    Section("Tamanho"),
    Number("Escala do menu", config.theme.scale, layout::scale, "%"),
    Number("Largura do menu", config.theme.width, layout::width),
    Number("Máximo de opções visíveis", config.theme.rows, layout::rows).about("Páginas maiores rolam"),
    Number("Altura do cabeçalho", config.theme.header, layout::header),
    Number("Altura da linha", config.theme.row, layout::row),
    Number("Raio dos cantos", config.theme.radius, layout::radius).about("0 para cantos retos"),
    Section("Posição"),
    Choice("Âncora", config.theme.anchor, anchorNames).about("O lado da tela onde o menu fica"),
    Number("Ajuste horizontal", config.theme.offsetX, layout::offsetX),
    Number("Ajuste vertical", config.theme.offsetY, layout::offsetY),
    Section("Mostrar"),
    Choice("Dicas dos botões", config.theme.hints, hintPlaceNames).about("Mostra o que os botões fazem"),
    Toggle("Imagem do cabeçalho", config.theme.showsHeader),
    Toggle("Rodapé", config.theme.showsFooter),
    Toggle("Barra de rolagem", config.theme.showsScrollbar),
    Toggle("Ícones nas linhas", config.theme.showsIcons),
    Toggle("Imagens ao lado do menu", config.theme.showsPictures),
    Toggle("Explicar as linhas", config.theme.showsExplanations).about("Mostra textos como este"),
    Action("Restaurar layout", resetLayout),
};

} // namespace

const Page layoutPage = {.title = "Layout", .items = items};
