#include "../src/partida.hpp"

#include <algorithm>
#include <cmath>
#include <iostream>
#include <stdexcept>
#include <string>

using namespace falta;
namespace {
int verificacoes = 0;
void verificar(bool condicao, const std::string& mensagem) {
    ++verificacoes;
    if (!condicao) throw std::runtime_error(mensagem);
}
bool proximoDe(double a, double b) { return std::abs(a - b) < 1e-8; }
bool iguais(Vetor3 a, Vetor3 b) { return proximoDe(a.x,b.x) && proximoDe(a.y,b.y) && proximoDe(a.z,b.z); }
void finalizar(Partida& partida) {
    int quadros = 0;
    while (partida.estado() == EstadoPartida::BolaEmVoo && quadros++ < 600) partida.avancar(1.0 / 60);
    verificar(partida.estado() != EstadoPartida::BolaEmVoo, "tentativa encerra");
}
}

int main() {
    try {
        auto fases = criarCampanhaInicial();
        for (std::size_t i : {0u,1u}) {
            const auto& politica = fases[i].previa;
            verificar(opacidadePrevia(politica, 1.1) == 1 && trechoPreviaVisivel(politica, 1.1),
                  "duas introdutorias preservam previa completa e continua");
        }
        verificar(fases[2].previa.fim > fases[3].previa.fim && fases[3].previa.fim > fases[4].previa.fim &&
              fases[2].previa.fim < 1, "previa encurta gradualmente e nao chega ao gol desde a terceira");
        for (std::size_t i : {2u,3u,4u}) {
            const auto& politica = fases[i].previa;
            verificar(opacidadePrevia(politica, 0) == 1 && opacidadePrevia(politica, politica.inicioDesvanecimento) == 1 &&
                  opacidadePrevia(politica, politica.fim) == 0 && opacidadePrevia(politica, 1) == 0,
                  "inicio forte, fim invisivel e gol oculto");
            bool monotona = true, tracejada = false;
            double anterior = 1;
            for (int amostra = 0; amostra <= 100; ++amostra) {
                double u = politica.fim * amostra / 100;
                double opacidade = opacidadePrevia(politica, u);
                monotona &= opacidade >= 0 && opacidade <= anterior + 1e-10;
                tracejada |= opacidade > 0 && !trechoPreviaVisivel(politica, u);
                anterior = opacidade;
            }
            verificar(monotona && tracejada, "desaparecimento progressivo com intervalos tracejados");
            Cenario livre = fases[i].cenario; livre.adversarios.clear(); livre.adversariosMoveis.clear();
            ParametrosCobranca p;
            Evento fim;
            auto pontos = gerarPrevia(p, livre, fim, politica.fim);
            verificar(fim.tipoResultado == ResultadoCobranca::Nenhum && proximoDe(1 - pontos.back().z / livre.mundo.distancia, politica.fim),
                  "dados da previa tambem param no limite, sem marcador futuro");
            p.parametroLateral = -5; p.frequencia = 2.5; p.miraGraus = 20;
            pontos = gerarPrevia(p, livre, fim, politica.fim);
            verificar(proximoDe(1 - pontos.back().z / livre.mundo.distancia, politica.fim),
                  "limite visivel nao depende da qualidade da jogada");
        }

        DefinicaoFase teste;
        teste.cenario.adversarios.clear(); teste.cenario.goleiro.habilitado = false;
        teste.previa = {.1,.3};
        ParametrosCobranca chute; chute.curva = TipoCurva::Quadratica; chute.parametroLateral = 2; chute.miraGraus = -1;
        Vetor3 obstrucao = calcularPosicao(chute, teste.cenario.mundo, .65);
        teste.cenario.adversarios.push_back({obstrucao.x, obstrucao.z});
        Evento fim;
        auto pontos = gerarPrevia(chute, teste.cenario, fim, teste.previa.fim);
        verificar(fim.tipoResultado == ResultadoCobranca::Nenhum && proximoDe(pontos.back().z, 16.8), "colisao oculta nao cria marcador ou extensao de previa");
        Partida partida({teste, fases[0]});
        partida.avancar(.75);
        verificar(partida.iniciarCobranca(chute) && !partida.ultimaCobranca() && partida.cobranca().percurso().empty(),
              "disparo inicia registro sem gerar percurso futuro");
        partida.avancar(1.0 / 120);
        verificar(partida.cobranca().percurso().size() >= 2 && partida.cobranca().percurso().back().z > 23.9 && !partida.ultimaCobranca(),
              "primeiro passo registra somente o trecho percorrido");
        chute.parametroLateral = 8;
        finalizar(partida);
        verificar(partida.ultimaCobranca().has_value(), "resultado cria registro da cobranca");
        const auto registro = *partida.ultimaCobranca();
        verificar(registro.resultado.tipoResultado == ResultadoCobranca::Adversario && registro.tentativa == 1 && proximoDe(registro.instanteLancamento,.75) &&
              registro.parametros.parametroLateral == 2 && registro.parametros.miraGraus == -1, "registro guarda parametros congelados, tentativa e instante");
        verificar(iguais(registro.pontos.front(), calcularPosicao(registro.parametros, teste.cenario.mundo, 0)) &&
              iguais(registro.pontos.back(), registro.resultado.posicao), "rastro vai da origem ate contato real");
        bool somentePercorrido = true;
        double progressoAnterior = -1;
        for (auto ponto : registro.pontos) {
            double u = 1 - ponto.z / teste.cenario.mundo.distancia;
            somentePercorrido &= u >= progressoAnterior && u <= registro.resultado.progresso + 1e-10 &&
                          iguais(ponto, calcularPosicao(registro.parametros, teste.cenario.mundo, u));
            progressoAnterior = u;
        }
        verificar(somentePercorrido && registro.resultado.progresso > teste.previa.fim,
              "rastro pode superar previa, mas nunca supera o evento observado");
        partida.avancar(4);
        verificar(partida.ultimaCobranca()->pontos.size() == registro.pontos.size(), "esperar apos resultado nao prolonga rastro");
        verificar(partida.proximaTentativa() && partida.cobranca().percurso().empty() && partida.ultimaCobranca()->tentativa == 1,
              "preparacao seguinte preserva ultima cobranca separada do novo voo");
        auto invalido = chute; invalido.alturaA = 0;
        verificar(!partida.iniciarCobranca(invalido) && partida.ultimaCobranca()->tentativa == 1 && partida.tentativasUsadas() == 1,
              "entrada invalida nao apaga historico nem consome tentativa");
        verificar(partida.iniciarCobranca(chute) && !partida.ultimaCobranca(), "novo disparo valido substitui o registro antigo");
        finalizar(partida);
        verificar(partida.ultimaCobranca()->tentativa == 2 && partida.ultimaCobranca()->parametros.parametroLateral == 8 &&
              partida.ultimaCobranca()->resultado.tipoResultado == ResultadoCobranca::Fora, "nova cobranca cria registro proprio");
        verificar(registro.tentativa == 1 && registro.parametros.parametroLateral == 2, "registro anterior copiado permanece imutavel");
        verificar(partida.proximaTentativa(), "preparar ultima tentativa");
        ParametrosCobranca gol; gol.curva = TipoCurva::Reta; gol.miraGraus = -6;
        verificar(partida.iniciarCobranca(gol), "cobrar para gol sem renovar tentativas"); finalizar(partida);
        verificar(partida.estado() == EstadoPartida::FaseConcluida && partida.ultimaCobranca()->tentativa == 3,
              "gol na ultima tentativa guarda registro e avanca");
        verificar(partida.proximaFase() && !partida.ultimaCobranca() && partida.cobranca().percurso().empty(), "nova fase limpa registro");
        verificar(partida.iniciarCobranca(fases[0].parametrosIniciais), "cobranca na ultima fase do catalogo de teste"); finalizar(partida);
        partida.avancar(4);
        verificar(partida.reiniciarCampanha() && !partida.ultimaCobranca() && partida.cobranca().percurso().empty(), "reinicio limpa registro");

        std::size_t quantidade = 0;
        double progressoContato = 0;
        for (int taxaQuadros : {30,60,144}) {
            Cobranca cobranca; Cenario cenario; cenario.adversarios = {{0,12}}; cenario.goleiro.habilitado = false;
            ParametrosCobranca p; p.curva = TipoCurva::Reta;
            verificar(cobranca.iniciarCobranca(p), "iniciar registro em diferentes taxas");
            for (int quadro=0; cobranca.emVoo() && quadro < taxaQuadros*8; ++quadro) cobranca.avancar(1.0/taxaQuadros,cenario);
            verificar(cobranca.resultado().tipoResultado == ResultadoCobranca::Adversario && iguais(cobranca.percurso().back(),cobranca.resultado().posicao),
                  "fim do rastro coincide com colisao em todas as taxas");
            if (!quantidade) { quantidade=cobranca.percurso().size(); progressoContato=cobranca.progresso(); }
            verificar(cobranca.percurso().size()==quantidade && proximoDe(cobranca.progresso(),progressoContato), "registro independente da renderizacao");
            cobranca.avancar(4,cenario);
            verificar(cobranca.percurso().size()==quantidade, "nenhuma posicao futura durante recuperacao");
        }

        verificar(fases[3].cenario.adversarios.size() == 50 && fases[4].cenario.adversarios.size() == 24,
              "quarta preservada e quinta redesenhada com jogadores dispersos");
        bool irregular = true, reproduzivel = true, semSobreposicao = true;
        auto novamente = criarCampanhaInicial();
        const auto& defensores = fases[4].cenario.adversarios;
        for (std::size_t i=0;i<defensores.size();++i) {
            reproduzivel &= defensores[i].x==novamente[4].cenario.adversarios[i].x && defensores[i].z==novamente[4].cenario.adversarios[i].z;
            for (std::size_t j=i+1;j<defensores.size();++j) irregular &= defensores[i].z!=defensores[j].z;
            auto fixo = caixaAdversario(defensores[i]);
            for (const auto& movelAdversario : fases[4].cenario.adversariosMoveis) {
                auto varrido = caixaAdversario(movelAdversario.centro);
                varrido.minimo.x -= std::abs(movelAdversario.amplitude); varrido.maximo.x += std::abs(movelAdversario.amplitude);
                semSobreposicao &= !(fixo.minimo.x < varrido.maximo.x && fixo.maximo.x > varrido.minimo.x &&
                                    fixo.minimo.z < varrido.maximo.z && fixo.maximo.z > varrido.minimo.z);
            }
        }
        verificar(irregular && reproduzivel && semSobreposicao,
              "quinta fixa, sem fileiras, sorteio ou patrulhas atravessando jogadores fixos");
        Partida partidaAlternativa({fases[4]}); partidaAlternativa.avancar(1);
        ParametrosCobranca alternativa; alternativa.parametroLateral=3.5; alternativa.frequencia=2.25; alternativa.miraGraus=-4;
        verificar(partidaAlternativa.iniciarCobranca(alternativa), "rota alternativa na quinta"); finalizar(partidaAlternativa);
        verificar(partidaAlternativa.cobranca().resultado().tipoResultado==ResultadoCobranca::Gol, "quinta aceita parametros alternativos validados");
        auto invalidoTeste=fases; invalidoTeste[2].previa.inicioDesvanecimento=invalidoTeste[2].previa.fim+1;
        bool rejeitado=false;
        try { Partida politicaInvalida(invalidoTeste); } catch(const std::invalid_argument&) { rejeitado=true; }
        verificar(rejeitado,"politica de previa invalida rejeitada");
        std::cout << "PASS: " << verificacoes << " verificacoes de previa gradual, rastro real e quinta irregular.\n";
        return 0;
    } catch(const std::exception& erro) {
        std::cerr << "FAIL: " << erro.what() << '\n';
        return 1;
    }
}
