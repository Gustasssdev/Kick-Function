#include "mecanica.hpp"

#include <algorithm>
#include <array>
#include <charconv>
#include <cmath>
#include <limits>

namespace falta {

std::optional<double> interpretarNumero(const std::string& entrada) {
    if (entrada.empty()) return {};
    std::string normalizada = entrada;
    std::replace(normalizada.begin(), normalizada.end(), ',', '.');
    std::size_t i = (normalizada[0] == '-' || normalizada[0] == '+') ? 1 : 0;
    bool temDigito = false, temSeparadorDecimal = false;
    for (; i < normalizada.size(); ++i) {
        char c = normalizada[i];
        if (c >= '0' && c <= '9') temDigito = true;
        else if (c == '.' && !temSeparadorDecimal) temSeparadorDecimal = true;
        else return {};
    }
    if (!temDigito || normalizada.back() == '.') return {};
    if (normalizada[0] == '+') normalizada.erase(0, 1);
    double valor = 0.0;
    auto convertido = std::from_chars(normalizada.data(),
                                     normalizada.data() + normalizada.size(), valor);
    if (convertido.ec != std::errc{} ||
        convertido.ptr != normalizada.data() + normalizada.size() || !std::isfinite(valor))
        return {};
    return valor;
}

bool parametrosValidos(const ParametrosCobranca& p) {
    if (!std::isfinite(p.alturaA) || p.alturaA < -12.0 || p.alturaA > -1.0 ||
        !std::isfinite(p.alturaB) || p.alturaB < 1.0 || p.alturaB > 12.0) return false;
    if (!std::isfinite(p.miraGraus) || std::abs(p.miraGraus) > 20.0) return false;
    if (p.curva == TipoCurva::Reta) return true;
    if (!std::isfinite(p.parametroLateral)) return false;
    if (p.curva == TipoCurva::Quadratica) return std::abs(p.parametroLateral) <= 8.0;
    if (p.curva != TipoCurva::Seno) return false;
    return std::abs(p.parametroLateral) <= 5.0 && std::isfinite(p.frequencia) &&
           p.frequencia >= 0.25 && p.frequencia <= 2.5;
}

ArcoAltura obterArcoAltura(const ParametrosCobranca& p, const Mundo& w) {
    return w.alturaAjustavel ? ArcoAltura{p.alturaA, p.alturaB} :
                                ArcoAltura{-w.escalaArco, w.escalaArco * w.progressoPouso};
}

double progressoPouso(const ParametrosCobranca& p, const Mundo& w) {
    if (!w.alturaAjustavel) return w.progressoPouso;
    return -p.alturaB / p.alturaA;
}

// Trajetoria parametrica: u e o progresso em Z; p guarda os parametros e w o mundo.
// X combina mira e desvio lateral; Y usa o arco quadratico; Z avanca uniformemente.
Vetor3 calcularPosicao(const ParametrosCobranca& p, const Mundo& w, double u) {
    double lateral = 0.0;
    if (p.curva == TipoCurva::Quadratica) lateral = p.parametroLateral * u * u;
    if (p.curva == TipoCurva::Seno) lateral = p.parametroLateral * std::sin(2.0 * pi * p.frequencia * u);
    const auto altura = obterArcoAltura(p, w);
    return {w.xInicial + w.distancia * u * std::tan(p.miraGraus * pi / 180.0) + lateral,
            w.raio + altura.a * u * u + altura.b * u,
            w.distancia * (1.0 - u)};
}

double passoSeguroProgresso(const ParametrosCobranca& p, const Mundo& w) {
    double segundaDerivadaLateral = 0.0;
    if (p.curva == TipoCurva::Quadratica) segundaDerivadaLateral = 2.0 * std::abs(p.parametroLateral);
    if (p.curva == TipoCurva::Seno)
        segundaDerivadaLateral = std::abs(p.parametroLateral) * std::pow(2.0 * pi * p.frequencia, 2);
    const double limiteCurvatura = std::hypot(segundaDerivadaLateral, 2.0 * obterArcoAltura(p, w).a);
    // Erro entre curva e corda <= maximo|P''| * du^2 / 8.
    return std::min(0.01, std::sqrt(8.0 * w.toleranciaColisao / limiteCurvatura));
}

CaixaAlinhada caixaAdversario(const Adversario& o) {
    return {{o.x - 0.48, 0.0, o.z - 0.28}, {o.x + 0.48, 1.88, o.z + 0.28}};
}

Adversario posicaoAdversarioMovel(const AdversarioMovel& adversario, double tempoCenario) {
    return {adversario.centro.x + adversario.amplitude *
            std::sin(2.0 * pi * tempoCenario / adversario.periodo + adversario.fase), adversario.centro.z};
}

Evento primeiroEventoAdversarioMovel(const ParametrosCobranca& p, const Cenario& cenario,
                               double de, double ate, double tempoCenarioInicial) {
    const auto& w = cenario.mundo;
    Evento primeiroContato;
    const double duracao = w.distancia / w.velocidadeAvanco;
    double segundaDerivadaBola = p.curva == TipoCurva::Quadratica ? 2.0 * std::abs(p.parametroLateral) :
        p.curva == TipoCurva::Seno ? std::abs(p.parametroLateral) * std::pow(2.0 * pi * p.frequencia, 2) : 0.0;
    for (std::size_t i = 0; i < cenario.adversariosMoveis.size(); ++i) {
        const auto& adversario = cenario.adversariosMoveis[i];
        // Limite da curvatura relativa inclui bola E patrulha, mesmo se um
        // ciclo inteiro ocorrer entre duas observacoes. Nao amostrar so as pontas.
        double segundaDerivadaRelativa = std::hypot(segundaDerivadaBola + std::abs(adversario.amplitude) *
                                std::pow(2.0 * pi * duracao / adversario.periodo, 2), 2.0 * obterArcoAltura(p, w).a);
        double passo = std::min(0.01, std::sqrt(8.0 * w.toleranciaColisao / segundaDerivadaRelativa));
        const auto estacionaria = caixaAdversario({0.0, adversario.centro.z});
        for (double a = de; a < ate - 1e-12;) {
            double b = std::min(ate, a + passo);
            Vetor3 inicio = calcularPosicao(p, w, a), fimTrecho = calcularPosicao(p, w, b);
            inicio.x -= posicaoAdversarioMovel(adversario, tempoCenarioInicial + (a - de) * duracao).x;
            fimTrecho.x -= posicaoAdversarioMovel(adversario, tempoCenarioInicial + (b - de) * duracao).x;
            if (auto contatoDetectado = contatoEsferaCaixa(inicio, fimTrecho, w.raio + w.toleranciaColisao, estacionaria)) {
                double u = a + *contatoDetectado * (b - a);
                if (primeiroContato.tipoResultado == ResultadoCobranca::Nenhum || u < primeiroContato.progresso - 1e-10)
                    primeiroContato = {ResultadoCobranca::Adversario, u, calcularPosicao(p, w, u),
                            static_cast<int>(cenario.adversarios.size() + i)};
                break;
            }
            a = b;
        }
    }
    return primeiroContato;
}

std::vector<CaixaAlinhada> travesDoGol(const Mundo& w) {
    const double metade = w.larguraGol / 2.0, t = w.espessuraTrave;
    return {{{-metade - t, 0.0, -t}, {-metade, w.alturaGol + t, t}},
            {{metade, 0.0, -t}, {metade + t, w.alturaGol + t, t}},
            {{-metade, w.alturaGol, -t}, {metade, w.alturaGol + t, t}}};
}

double distanciaQuadradaAteCaixa(Vetor3 p, const CaixaAlinhada& b) {
    const auto quadrado = [](double v, double limiteInferior, double limiteSuperior) {
        double d = v - std::clamp(v, limiteInferior, limiteSuperior);
        return d * d;
    };
    return quadrado(p.x, b.minimo.x, b.maximo.x) + quadrado(p.y, b.minimo.y, b.maximo.y) +
           quadrado(p.z, b.minimo.z, b.maximo.z);
}

// Localiza o primeiro contato no segmento inteiro, evitando atravessar volumes entre quadros.
std::optional<double> contatoEsferaCaixa(Vetor3 de, Vetor3 ate, double raio,
                                     const CaixaAlinhada& caixa) {
    const Vetor3 delta = ate - de;
    const std::array<double, 3> origem{de.x, de.y, de.z};
    const std::array<double, 3> velocidade{delta.x, delta.y, delta.z};
    const std::array<double, 3> inferior{caixa.minimo.x, caixa.minimo.y, caixa.minimo.z};
    const std::array<double, 3> superior{caixa.maximo.x, caixa.maximo.y, caixa.maximo.z};
    std::vector<double> divisoes{0.0, 1.0};
    for (int eixo = 0; eixo < 3; ++eixo) {
        if (std::abs(velocidade[eixo]) < 1e-14) continue;
        for (double limiteFace : {inferior[eixo], superior[eixo]}) {
            double t = (limiteFace - origem[eixo]) / velocidade[eixo];
            if (t > 0.0 && t < 1.0) divisoes.push_back(t);
        }
    }
    std::sort(divisoes.begin(), divisoes.end());
    // A distancia quadrada a uma caixa e quadratica por trecho entre faces.
    for (std::size_t k = 0; k + 1 < divisoes.size(); ++k) {
        double esquerda = divisoes[k], direita = divisoes[k + 1];
        if (distanciaQuadradaAteCaixa(de + delta * esquerda, caixa) <= raio * raio + 1e-12)
            return esquerda;
        double a = 0.0, b = 0.0, c = -raio * raio;
        for (int eixo = 0; eixo < 3; ++eixo) {
            double meio = origem[eixo] + velocidade[eixo] * (esquerda + direita) / 2.0;
            if (meio >= inferior[eixo] && meio <= superior[eixo]) continue;
            double deslocamento = origem[eixo] - (meio < inferior[eixo] ? inferior[eixo] : superior[eixo]);
            a += velocidade[eixo] * velocidade[eixo];
            b += 2.0 * velocidade[eixo] * deslocamento;
            c += deslocamento * deslocamento;
        }
        if (a < 1e-20) continue;
        double discriminante = b * b - 4.0 * a * c;
        if (discriminante < -1e-12) continue;
        double contato = (-b - std::sqrt(std::max(0.0, discriminante))) / (2.0 * a);
        if (contato >= esquerda - 1e-10 && contato <= direita + 1e-10)
            return std::clamp(contato, esquerda, direita);
    }
    return {};
}

Evento primeiroEvento(const ParametrosCobranca& p, const Cenario& cenario,
                 double de, double ate, bool contabilizarGols) {
    const Mundo& w = cenario.mundo;
    Evento primeiroContato;
    primeiroContato.progresso = std::numeric_limits<double>::infinity();
    auto considerar = [&](ResultadoCobranca tipo, double u, int adversario = -1) {
        // Contatos ganham de gol em empate numerico; sao consultados primeiro.
        if (u >= de - 1e-10 && u <= ate + 1e-10 && u < primeiroContato.progresso - 1e-10)
            primeiroContato = {tipo, u, calcularPosicao(p, w, u), adversario};
    };
    const double passo = passoSeguroProgresso(p, w);
    const auto quadros = travesDoGol(w);
    for (double a = de; a < ate - 1e-12;) {
        double b = std::min(ate, a + passo);
        Vetor3 inicio = calcularPosicao(p, w, a), fimTrecho = calcularPosicao(p, w, b);
        const double raioConservador = w.raio + w.toleranciaColisao;
        for (std::size_t i = 0; i < cenario.adversarios.size(); ++i)
            if (auto contatoDetectado = contatoEsferaCaixa(inicio, fimTrecho, raioConservador,
                                          caixaAdversario(cenario.adversarios[i])))
                considerar(ResultadoCobranca::Adversario, a + *contatoDetectado * (b - a), static_cast<int>(i));
        for (const auto& quadro : quadros)
            if (auto contatoDetectado = contatoEsferaCaixa(inicio, fimTrecho, raioConservador, quadro))
                considerar(ResultadoCobranca::Trave, a + *contatoDetectado * (b - a));
        a = b;
        if (primeiroContato.tipoResultado != ResultadoCobranca::Nenhum) break;
    }
    considerar(ResultadoCobranca::Chao, progressoPouso(p, w));
    if (contabilizarGols) {
        const double cruzamento = 1.0 + w.raio / w.distancia;
        Vetor3 noPlanoGol = calcularPosicao(p, w, cruzamento);
        bool dentro = std::abs(noPlanoGol.x) + w.raio < w.larguraGol / 2.0 &&
                      noPlanoGol.y - w.raio > 0.0 && noPlanoGol.y + w.raio < w.alturaGol;
        considerar(dentro ? ResultadoCobranca::Gol : ResultadoCobranca::Fora, cruzamento);
    }
    if (primeiroContato.tipoResultado == ResultadoCobranca::Nenhum) return {};
    return primeiroContato;
}

std::vector<Vetor3> gerarPrevia(const ParametrosCobranca& p, const Cenario& cenario, Evento& fim, double progressoMaximo) {
    std::vector<Vetor3> pontos;
    // Arcos ajustaveis podem pousar muito depois do gol. Limitar a previa
    // ao trecho jogavel, sem inventar contato com o chao no fim do desenho.
    const double horizonte = std::min(progressoMaximo, cenario.mundo.alturaAjustavel ?
                                   std::min(progressoPouso(p, cenario.mundo), 1.2) : cenario.mundo.progressoPouso);
    fim = primeiroEvento(p, cenario, 0.0, horizonte, false);
    double limite = fim.tipoResultado == ResultadoCobranca::Nenhum ? horizonte : fim.progresso;
    double passo = passoSeguroProgresso(p, cenario.mundo);
    for (double u = 0.0; u < limite; u += passo) pontos.push_back(calcularPosicao(p, cenario.mundo, u));
    pontos.push_back(calcularPosicao(p, cenario.mundo, limite));
    return pontos;
}

const char* textoResultado(ResultadoCobranca tipoResultado) {
    switch (tipoResultado) {
    case ResultadoCobranca::Gol: return "GOL!";
    case ResultadoCobranca::Adversario: return "Bola bloqueada por adversario";
    case ResultadoCobranca::Trave: return "Na trave!";
    case ResultadoCobranca::Chao: return "A bola tocou o chao";
    case ResultadoCobranca::Fora: return "Para fora!";
    case ResultadoCobranca::Defesa: return "Defesa do goleiro!";
    default: return "Prepare sua trajetoria";
    }
}

bool Cobranca::iniciarCobranca(const ParametrosCobranca& parametros) {
    if (ativa_ || !parametrosValidos(parametros) || !goleiro_.pronto()) return false;
    reiniciar();
    parametros_ = parametros;
    instanteLancamento_ = tempoCenario_;
    ativa_ = true;
    goleiro_.iniciarCobranca();
    return true;
}

void Cobranca::reiniciar() {
    if (ativa_) goleiro_.encerrarCobranca();
    ativa_ = false;
    progresso_ = 0.0;
    temObservacaoAnterior_ = false;
    resultado_ = {};
    percurso_.clear();
}

void Cobranca::avancar(double segundos, const Cenario& cenario) {
    if (segundos <= 0.0 || !std::isfinite(segundos)) return;
    acumulador_ += segundos;
    // O passo de simulacao e independente da frequencia de desenho da janela.
    constexpr double passoTempo = 1.0 / 120.0;
    while (acumulador_ + 1e-12 >= passoTempo) {
        acumulador_ -= passoTempo;
        const double tempoInicial = tempoCenario_;
        tempoCenario_ += passoTempo;
        if (!ativa_) {
            goleiro_.avancar(passoTempo, std::nullopt, cenario.goleiro, cenario.mundo);
            continue;
        }
        const Vetor3 observada = calcularPosicao(parametros_, cenario.mundo, progresso_);
        if (percurso_.empty()) percurso_.push_back(observada);
        const Vetor3 velocidade = temObservacaoAnterior_ ? (observada - observacaoAnterior_) * (1.0 / passoTempo)
                                                       : Vetor3{};
        observacaoAnterior_ = observada;
        temObservacaoAnterior_ = true;
        const double xAnteriorGoleiro = goleiro_.x();
        const double elevacaoAnteriorGoleiro = goleiro_.elevacao();
        goleiro_.avancar(passoTempo, ObservacaoBola{observada, velocidade}, cenario.goleiro, cenario.mundo);
        double proximo = progresso_ + passoTempo * cenario.mundo.velocidadeAvanco / cenario.mundo.distancia;
        Evento contatoDetectado = primeiroEvento(parametros_, cenario, progresso_, proximo);
        Evento movel = primeiroEventoAdversarioMovel(parametros_, cenario, progresso_, proximo, tempoInicial);
        if (movel.tipoResultado != ResultadoCobranca::Nenhum &&
            (contatoDetectado.tipoResultado == ResultadoCobranca::Nenhum || movel.progresso <= contatoDetectado.progresso + 1e-10)) contatoDetectado = movel;
        Evento defesa = primeiroEventoGoleiro(parametros_, cenario, progresso_, proximo,
                                          xAnteriorGoleiro, goleiro_.x(), elevacaoAnteriorGoleiro, goleiro_.elevacao());
        if (defesa.tipoResultado != ResultadoCobranca::Nenhum &&
            (contatoDetectado.tipoResultado == ResultadoCobranca::Nenhum || defesa.progresso <= contatoDetectado.progresso + 1e-10)) contatoDetectado = defesa;
        const double progressoAnterior = progresso_;
        if (contatoDetectado.tipoResultado != ResultadoCobranca::Nenhum) {
            goleiro_.limitarMovimentoAoContato(xAnteriorGoleiro, elevacaoAnteriorGoleiro,
                                        (contatoDetectado.progresso - progresso_) / (proximo - progresso_));
            resultado_ = contatoDetectado;
            progresso_ = contatoDetectado.progresso;
            ativa_ = false;
            if (cenario.goleiro.habilitado) goleiro_.encerrarCobranca();
        } else progresso_ = proximo;
        // Registrar apenas o intervalo realmente avancado, inclusive o ponto
        // exato de parada. Subdivisao conserva a precisao visual da curva.
        const double passo = passoSeguroProgresso(parametros_, cenario.mundo);
        for (double u = progressoAnterior + passo; u < progresso_ - 1e-12; u += passo)
            percurso_.push_back(calcularPosicao(parametros_, cenario.mundo, u));
        percurso_.push_back(calcularPosicao(parametros_, cenario.mundo, progresso_));
    }
}

} // namespace falta
