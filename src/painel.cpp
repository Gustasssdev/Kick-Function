// Bibliotecas graficas conforme o sistema operacional.
// O jogo usa funcoes exclusivas do FreeGLUT (glutLeaveMainLoop, glutSetOption),
// entao o FreeGLUT e necessario nos tres sistemas.
#if defined(_WIN32)
    // Windows: MSYS2 UCRT64 (g++ ... -lfreeglut -lopengl32 -lglu32)
    #define NOMINMAX   // evita que min/max do windows.h quebrem std::min/std::max
    #include <GL/freeglut.h>
    #include <GL/glu.h>
#elif defined(__APPLE__)
    // macOS: freeglut via Homebrew + XQuartz
    #define GL_SILENCE_DEPRECATION   // a Apple marca o OpenGL como obsoleto
    #include <GL/freeglut.h>
    #include <OpenGL/glu.h>
#else
    // Linux: pacotes freeglut, glu e mesa (g++ ... -lglut -lGLU -lGL)
    #include <GL/freeglut.h>
    #include <GL/glu.h>
#endif

#include "desenho_interface.hpp"

#include <algorithm>
#include <cmath>
#include <iomanip>
#include <sstream>
#include <vector>

namespace falta::tela {
namespace {
std::string formatarNumero(double valor, int precisao = 2) {
    std::ostringstream saida; saida << std::fixed << std::setprecision(precisao) << valor;
    auto resultado = saida.str(); std::replace(resultado.begin(), resultado.end(), '.', ','); return resultado;
}
std::string nomeCurva(TipoCurva curva) {
    return curva == TipoCurva::Reta ? "Reta" : curva == TipoCurva::Quadratica ? "Quadrática" : "Seno";
}
std::string nomeResultado(ResultadoCobranca tipoResultado) {
    switch (tipoResultado) {
    case ResultadoCobranca::Gol: return "Gol";
    case ResultadoCobranca::Adversario: return "Na barreira";
    case ResultadoCobranca::Trave: return "Na trave";
    case ResultadoCobranca::Chao: return "No chão";
    case ResultadoCobranca::Fora: return "Para fora";
    case ResultadoCobranca::Defesa: return "Defesa do goleiro";
    default: return "Em voo";
    }
}
std::string nomeFase(const DefinicaoFase& fase) {
    if (fase.id == "frontal") return "Cobrança frontal";
    if (fase.id == "cobranca-angulo") return "Cobrança ao ângulo";
    return fase.titulo;
}
std::string rotuloProximaAcao(EstadoPartida estado) {
    if (estado == EstadoPartida::Derrota) return "Reiniciar campanha [R]";
    if (estado == EstadoPartida::Vitoria) return "Jogar novamente [R]";
    if (estado == EstadoPartida::FaseConcluida) return "Próxima fase [R]";
    return "Próxima tentativa [R]";
}
Retangulo cartaoResultado(const DisposicaoInterface& l) {
    auto a = l.areaCampo(); double w = std::min(540.0, a.largura - 48);
    return {(a.largura - w) / 2, a.y + a.altura / 2 - 108, w, 216};
}

void desenharFaixaGol(const DisposicaoInterface& l, const FaixaGol& faixaGol) {
    auto a = l.areaCampo();
    preencher(a, fundo, .28);
    double p = faixaGol.progresso(), entradaFaixa = std::clamp(p / .10, 0.0, 1.0);
    double saidaFaixa = std::clamp((p - .86) / .14, 0.0, 1.0);
    double deslocamento = -l.largura * std::pow(1 - entradaFaixa, 3) + l.largura * saidaFaixa * saidaFaixa * saidaFaixa;
    double w = std::min(920.0, l.largura - 48);
    Retangulo faixa{(l.largura - w) / 2 + deslocamento, a.y + a.altura / 2 - 76, w, 152};
    desenharSuperficie(faixa, fundo, 5);
    preencher({faixa.x, faixa.y, faixa.largura, 3}, verdeLima);
    preencher({faixa.x, faixa.y + faixa.altura - 3, faixa.largura, 3}, verdeLima);
    const std::string gol = "GOOOOOOOL!!!";
    // Letras vetoriais grandes: mantem nitidez no impacto e em redimensionamentos.
    double tamanho = 64 * (1 + .09 * std::sin(std::min(p / .16, 1.0) * pi));
    double extensaoTexto = glutStrokeLength(GLUT_STROKE_ROMAN, reinterpret_cast<const unsigned char*>(gol.c_str())) * tamanho / 100;
    definirCor(verdeLima); glLineWidth(static_cast<float>(5.0 * l.escala));
    glPushMatrix(); glTranslated(faixa.x + (faixa.largura - extensaoTexto) / 2, faixa.y + 96, 0);
    glScaled(tamanho / 100, -tamanho / 100, 1);
    for (unsigned char c : gol) glutStrokeCharacter(GLUT_STROKE_ROMAN, c);
    glPopMatrix();
    definirCor(texto); textoCentralizado({faixa.x, faixa.y + 112, faixa.largura, 26}, "BOA COBRANÇA!", 15, true);
}

void desenharHistorico(const DisposicaoInterface& l, const Partida& partida, const EstadoPainel& s) {
    const auto& f = partida.cobranca(); const auto& ultimo = partida.ultimaCobranca();
    const bool emAndamento = f.emVoo(), registrado = emAndamento || ultimo.has_value();
    desenharControle(l.historico(), s.historicoAberto ? "Fechar histórico [Esc]" : "Última tentativa", s.historicoAberto, registrado);
    if (!s.historicoAberto) return;
    auto r = l.cartaoHistorico(); desenharSuperficie(r, painel); desenharContorno(r, borda);
    definirCor(texto); escreverTexto(r.x + 16, r.y + 28, emAndamento ? "Cobrança em andamento" : "Última tentativa", 19, true);
    if (!registrado) { definirCor(textoSecundario); escreverTexto(r.x + 16, r.y + 63, "Nenhuma cobrança nesta fase.", 14); return; }
    const auto& p = emAndamento ? f.parametros() : ultimo->parametros;
    int tentativa = emAndamento ? partida.tentativasUsadas() : ultimo->tentativa;
    double tempo = emAndamento ? f.instanteLancamento() : ultimo->instanteLancamento;
    definirCor(azul); escreverTexto(r.x + 16, r.y + 53, "Tentativa " + std::to_string(tentativa) + " · " + nomeResultado(emAndamento ? ResultadoCobranca::Nenhum : ultimo->resultado.tipoResultado), 14);
    std::vector<std::pair<std::string, std::string>> celulas{{"Função", nomeCurva(p.curva)}, {"Mira", formatarNumero(p.miraGraus, 1) + " graus"}};
    if (p.curva != TipoCurva::Reta) celulas.push_back({p.curva == TipoCurva::Seno ? "Amplitude" : "Curvatura lateral", formatarNumero(p.parametroLateral)});
    if (p.curva == TipoCurva::Seno) celulas.push_back({"Frequência", formatarNumero(p.frequencia)});
    if (partida.fase().cenario.mundo.alturaAjustavel) {
        celulas.push_back({"Curva vertical · A", formatarNumero(p.alturaA)});
        celulas.push_back({"Subida inicial · B", formatarNumero(p.alturaB)});
    }
    if (!partida.fase().cenario.adversariosMoveis.empty()) celulas.push_back({"Instante no ciclo", formatarNumero(std::fmod(tempo, 4.0)) + " s"});
    for (std::size_t i = 0; i < celulas.size(); ++i) {
        double x = r.x + 16 + (i % 2) * 148, y = r.y + 79 + (i / 2) * 34;
        definirCor(textoSecundario); escreverTexto(x, y, celulas[i].first, 12);
        definirCor(texto); escreverTexto(x, y + 17, celulas[i].second, 15, true);
    }
    desenharControle(l.rastroHistorico(), s.mostrarRastro ? "Ocultar trajetória passada [H]" : "Mostrar trajetória passada [H]", false);
}

void desenharParametros(const DisposicaoInterface& l, const Partida& partida, const ParametrosCobranca& p, const EstadoPainel& s) {
    const bool altura = s.abaAltura && partida.fase().cenario.mundo.alturaAjustavel;
    std::vector<int> ordem = altura ? std::vector<int>{2, 3, 4} : p.curva == TipoCurva::Seno ?
        std::vector<int>{0, 1, 4} : p.curva == TipoCurva::Quadratica ? std::vector<int>{0, 4} : std::vector<int>{4};
    const std::array<std::string, 5> rotulos{
        p.curva == TipoCurva::Quadratica ? "Curvatura lateral · a" : "Amplitude",
        "Frequência · f", "Curva vertical · A", "Subida inicial · B", "Mira horizontal"};
    const std::array<std::string, 5> dicas{
        p.curva == TipoCurva::Quadratica ? "O sinal muda o lado da curva." : "Tamanho dos desvios para os lados.",
        "Quantidade de movimentos de ida e volta.", "Mais negativo acentua a curva para baixo.",
        "Maior valor aumenta a inclinação inicial.", "Negativo: esquerda. Positivo: direita."};
    const std::array<double, 5> valores{p.parametroLateral, p.frequencia, p.alturaA, p.alturaB, p.miraGraus};
    const double limite = p.curva == TipoCurva::Seno ? 5 : 8;
    const std::array<double, 5> inferior{-limite, .25, -12, 1, -20}, superior{limite, 2.5, -1, 12, 20};
    for (std::size_t posicaoCampo = 0; posicaoCampo < ordem.size(); ++posicaoCampo) {
        int i = ordem[posicaoCampo]; auto r = l.parametro(static_cast<int>(posicaoCampo), static_cast<int>(ordem.size()));
        auto valor = l.valor(static_cast<int>(posicaoCampo), static_cast<int>(ordem.size()));
        definirCor(texto); escreverTexto(r.x, r.y + 19, rotulos[i], 16, true);
        desenharSuperficie(valor, fundo, 5);
        desenharContorno(valor, s.foco == i ? verdeLima : !s.entradaValida && (s.campoInvalido == i || s.campoInvalido < 0) ? vermelho : borda);
        if (s.foco == i && s.selecionarTudo) preencher({valor.x + 4, valor.y + 4, valor.largura - 32, valor.altura - 8}, superficieElevada);
        definirCor(texto);
        double tamanho = std::min(19.0, (valor.largura - 34) / std::max(1.0, larguraTexto(s.entrada[i], 1)));
        escreverTexto(valor.x + 6, valor.y + 24, s.entrada[i], tamanho, true);
        if (s.foco == i && !s.selecionarTudo)
            preencher({valor.x + 7 + larguraTexto(s.entrada[i], tamanho), valor.y + 7, 1.2, 20}, verdeLima);
        desenharControle({valor.x + valor.largura - 24, valor.y, 24, valor.altura / 2}, "+", false);
        desenharControle({valor.x + valor.largura - 24, valor.y + valor.altura / 2, 24, valor.altura / 2}, "-", false);
        auto trilho = l.deslizante(static_cast<int>(posicaoCampo), static_cast<int>(ordem.size()));
        double proporcao = std::clamp((valores[i] - inferior[i]) / (superior[i] - inferior[i]), 0.0, 1.0);
        desenharSuperficie({trilho.x, trilho.y + 10, trilho.largura, 5}, borda, 2);
        if (proporcao > 0) desenharSuperficie({trilho.x, trilho.y + 10, trilho.largura * proporcao, 5}, verdeLima, 2);
        desenharSuperficie({trilho.x + trilho.largura * proporcao - 7, trilho.y + 5, 14, 14}, verdeLima, 7);
        definirCor(textoSecundario); escreverTexto(r.x, r.y + 83, dicas[i], 13);
    }
}
}

void desenharPainel(const DisposicaoInterface& l, const Partida& partida, const ParametrosCobranca& p, const EstadoPainel& s, const FaixaGol& comemoracao) {
    const auto& f = partida.cobranca(); const auto& fase = partida.fase();
    preencher({0, 0, l.largura, l.cabecalho}, fundo);
    preencher({0, l.cabecalho - 1, l.largura, 1}, borda);
    desenharSuperficie({24, 23, 34, 34}, verdeLima, 5); definirCor(textoSobreLima); textoCentralizado({24, 23, 34, 34}, "K", 25, true);
    definirCor(texto); escreverTexto(70, 47, "KICK", 26, true); definirCor(verdeLima); escreverTexto(138, 47, "FUNCTION", 26, true);
    std::string indice = partida.indiceFase() + 1 < 10 ? "0" : "";
    indice += std::to_string(partida.indiceFase() + 1);
    definirCor(texto); escreverTexto(330, 49, indice, 31, true);
    definirCor(textoSecundario); escreverTexto(378, 49, "/ " + std::to_string(partida.quantidadeFases()), 14);
    escreverTexto(422, 29, "CAMPANHA", 12, true);
    definirCor(texto); escreverTexto(422, 51, nomeFase(fase), 18, true);
    const std::string tentativas = std::to_string(partida.tentativasRestantes()) + " tentativas restantes";
    definirCor(texto); escreverTexto(l.largura - 24 - larguraTexto(tentativas, 15), 35, tentativas, 15);
    for (int i = 0; i < fase.tentativas; ++i)
        desenharSuperficie({l.largura - 24 - (fase.tentativas - i) * 29.0, 48, 23, 4}, i < partida.tentativasUsadas() ? borda : verdeLima, 2);

    desenharSuperficie({24, l.cabecalho + 18, 168, 34}, fundo);
    definirCor(amarelo); escreverTexto(34, l.cabecalho + 40, fase.previa.fim == fase.previa.inicioDesvanecimento ? "- Prévia completa" : "- Prévia parcial", 14);
    desenharControle(l.rastro(), s.mostrarRastro ? "Azul: rastro ativo [H]" : "Azul: rastro oculto [H]");
    definirCor(azul); preencher({l.rastro().x + 5, l.rastro().y + 7, 2, 20}, azul);
    const char* vista = s.camera == 0 ? "Vista 3D [V]" : s.camera == 1 ? "Vista de cima [V]" :
                        s.camera == 2 ? "Vista de lado [V]" : "Vista do cobrador [V]";
    desenharControle(l.camera(), vista);

    if (!fase.cenario.adversariosMoveis.empty()) {
        desenharSuperficie({24, l.topoPainel() - 44, 330, 30}, fundo);
        definirCor(amarelo); escreverTexto(35, l.topoPainel() - 24, "Patrulhas · ciclo " + formatarNumero(std::fmod(f.tempoCenario(), 4.0), 1) + " / 4 s", 14);
    }
    if (s.diagnostico) {
        desenharSuperficie({24, l.cabecalho + 66, 360, 84}, fundo);
        definirCor(azul); escreverTexto(36, l.cabecalho + 90, std::string("IA: ") + textoEstadoGoleiro(f.goleiro().estado()), 15);
        definirCor(textoSecundario); escreverTexto(36, l.cabecalho + 113, "X " + formatarNumero(f.goleiro().x()) + " · alvo " + formatarNumero(f.goleiro().alvo()), 14);
        escreverTexto(36, l.cabecalho + 136, "Salto " + formatarNumero(f.goleiro().elevacao()) + " m · D: ocultar", 14);
    }

    preencher({0, l.topoPainel(), l.largura, l.painelInferior}, painel);
    if (s.recolhido) {
        definirCor(textoSecundario); escreverTexto(24, l.topoPainel() + 30, nomeCurva(p.curva) + " · mira " + formatarNumero(p.miraGraus, 1) + " graus", 15);
        desenharControle(l.alternarPainel(), "Ajustar cobrança", false, partida.podeEditar());
    } else {
        preencher({0, l.topoPainel(), l.largura, 2}, verdeLima);
        for (int i = 0; i < 2; ++i) {
            auto aba = l.aba(i);
            bool ativa = (i == 1) == s.abaAltura;
            definirCor(ativa ? texto : textoSecundario);
            textoCentralizado(aba, i == 0 ? "Trajetória [T]" : fase.cenario.mundo.alturaAjustavel ? "Altura [T]" : "Altura automática", 16, ativa);
            if (ativa) preencher({aba.x, l.topoPainel() + 51, aba.largura, 3}, verdeLima);
        }
        desenharControle(l.alternarPainel(), "Recolher", false);
        preencher({24, l.topoPainel() + 53, l.largura - 48, 1}, borda);
        if (!s.abaAltura) {
            definirCor(textoSecundario); escreverTexto(24, l.topoPainel() + 84, "Função lateral", 14);
            for (int i = 0; i < 3; ++i) desenharControle(l.funcao(i), nomeCurva(static_cast<TipoCurva>(i)) + " [" + std::to_string(i + 1) + "]", p.curva == static_cast<TipoCurva>(i));
            if (!fase.cenario.mundo.alturaAjustavel) { definirCor(textoSecundario); escreverTexto(l.largura - 230, l.topoPainel() + 84, "Altura automática", 14); }
        } else { definirCor(textoSecundario); escreverTexto(24, l.topoPainel() + 85, "Ajuste a curva vertical e acompanhe a prévia.", 15); }
        desenharParametros(l, partida, p, s);
    }
    preencher({0, l.altura - l.rodape, l.largura, l.rodape}, fundo);
    preencher({0, l.altura - l.rodape, l.largura, 1}, borda);
    const bool pronto = s.entradaValida && partida.podeCobrar();
    std::string situacao = !s.entradaValida ? "Entrada incompleta ou fora da faixa. Última prévia mantida; chute bloqueado." :
        comemoracao.ativa() ? "Gol confirmado!" : f.emVoo() ? "Bola em movimento. Acompanhe a cobrança." :
        !partida.podeEditar() ? nomeResultado(f.resultado().tipoResultado) : !f.goleiro().pronto() ? "Aguarde o goleiro voltar à posição." :
        s.abaAltura ? "A e B trabalham juntos na altura da bola." : fase.dica;
    definirCor(!s.entradaValida ? vermelho : textoSecundario);
    escreverTexto(24, l.altura - 44, situacao, 15);
    definirCor(textoSecundario); escreverTexto(24, l.altura - 20, "Tab: valores  |  Enter: sair do campo  |  V: vista  |  H: rastro  |  Esc: sair", 12);
    std::string acao = f.emVoo() ? "EM VOO..." : partida.podeEditar() ? "COBRAR [Espaço]" : rotuloProximaAcao(partida.estado());
    desenharControle(l.acaoPrincipal(), acao, true, partida.podeEditar() ? pronto : comemoracao.podeContinuar(partida));

    desenharHistorico(l, partida, s);
    if (comemoracao.ativa()) { desenharFaixaGol(l, comemoracao); return; }
    if (partida.estado() == EstadoPartida::Vitoria || partida.estado() == EstadoPartida::Derrota || partida.estado() == EstadoPartida::FaseConcluida) {
        auto cartao = cartaoResultado(l); preencher(l.areaCampo(), fundo, .23); desenharSuperficie(cartao, fundo); desenharContorno(cartao, borda);
        bool perdeu = partida.estado() == EstadoPartida::Derrota;
        definirCor(perdeu ? vermelho : verdeLima);
        escreverTexto(cartao.x + 24, cartao.y + 41, perdeu ? "FIM DAS TENTATIVAS" : partida.estado() == EstadoPartida::Vitoria ? "CAMPANHA CONCLUÍDA!" : "FASE CONCLUÍDA!", 25, true);
        definirCor(texto); escreverTexto(cartao.x + 24, cartao.y + 78, perdeu ? "Você usou as três tentativas." : "Gol na tentativa " + std::to_string(partida.tentativasUsadas()) + " de " + std::to_string(fase.tentativas) + ".", 18);
        definirCor(textoSecundario); escreverTexto(cartao.x + 24, cartao.y + 108, partida.estado() == EstadoPartida::FaseConcluida ? "Seu próximo desafio está pronto." : "Jogar novamente começa pela primeira fase.", 15);
        escreverTexto(cartao.x + 24, cartao.y + 132, comemoracao.podeContinuar(partida) ? "Continue pelo botão ou pela tecla R." : "Aguarde o goleiro retornar à posição.", 14);
        desenharControle({cartao.x + 24, cartao.y + 153, cartao.largura - 48, 39}, rotuloProximaAcao(partida.estado()), true, comemoracao.podeContinuar(partida));
    }
}
} // namespace falta::tela
