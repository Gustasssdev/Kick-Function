#pragma once

#include "desenho_interface.hpp"

#include <string>
#include <utility>
#include <vector>

namespace falta::tela {

// Linhas da janela "Como jogar": tecla ou gesto e o efeito correspondente.
const std::vector<std::pair<std::string, std::string>>& linhasComoJogar();

// Desenha a tela inicial sobre a cena 3D ja renderizada (vista aberta, camera 0).
// Com carregando = true, JOGAR fica desabilitado e mostra "Carregando...".
void desenharTelaInicial(const DisposicaoTelaInicial& disposicao, bool comoJogarAberto, bool carregando = false,
                         bool somDisponivel = false, bool somMudo = false);

} // namespace falta::tela
