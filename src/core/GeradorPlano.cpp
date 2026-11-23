#include "GeradorPlano.h"

#include <algorithm>
#include <array>
#include <numeric>
#include <utility>

namespace flight_planner {
namespace {

using CIDADE = Aeroporto::CIDADE;
constexpr std::size_t N = NUM_AEROPORTOS;

int randInt(std::mt19937_64& g, int a, int b) {
    return std::uniform_int_distribution<int>(a,b)(g);
}

std::size_t sortearOrigem(std::mt19937_64& g) {
    std::array<double, N> pesos{};
    for (std::size_t o = 0; o < N; ++o) {
        for (std::size_t d = 0; d < N; ++d)
            pesos[o] += TAB_OD[o][d];
        pesos[o] += 20.0; // diversidade: aeroportos de demanda menor
    }
    std::discrete_distribution<std::size_t> distribuicao(pesos.begin(), pesos.end());
    return distribuicao(g);
}

std::size_t sortearDestino(std::mt19937_64& g, std::size_t origem,
                          const std::array<std::array<unsigned int,N>,N>* aindaDemandado = nullptr) {
    std::array<double, N> pesos{};
    for (std::size_t d = 0; d < N; ++d) {
        if (d == origem) continue;
        const unsigned int restante = aindaDemandado
            ? (*aindaDemandado)[origem][d]
            : passageirosPrevistos(static_cast<CIDADE>(origem), static_cast<CIDADE>(d));
        // Demanda direciona a criacao; +1 garante exploracao e conexoes.
        pesos[d] = 1.0 + static_cast<double>(restante) / 100.0;
    }
    std::discrete_distribution<std::size_t> distribuicao(pesos.begin(), pesos.end());
    return distribuicao(g);
}

unsigned int proximaHoraCheia(unsigned int chegada) {
    const unsigned int h = HORARIO_DE_VOOS::SLOTS_POR_HORA;
    return ((chegada + h - 1) / h) * h;
}

bool tentarAcrescentar(Aeronave& a, std::mt19937_64& g) {
    const unsigned int inicio = proximaHoraCheia(a.getUltimaChegada().value_or(0));
    if (inicio > 90) return false;
    const unsigned int horasLivres = (90 - inicio) / HORARIO_DE_VOOS::SLOTS_POR_HORA;
    const unsigned int maxEspera = std::min(2u, horasLivres);
    for (unsigned int tentativa = 0; tentativa < 8; ++tentativa) {
        const unsigned int partida = inicio + HORARIO_DE_VOOS::SLOTS_POR_HORA *
            static_cast<unsigned int>(randInt(g, 0, static_cast<int>(maxEspera)));
        const auto origem = a.getLocalAtual();
        const auto destino = static_cast<CIDADE>(sortearDestino(g, static_cast<std::size_t>(origem)));
        if (a.alocarNovoVoo(origem, destino, partida)) return true;
    }
    return false;
}

bool tentarInserir(Aeronave& a, std::mt19937_64& g) {
    const auto n = a.getTrajeto().size();
    const auto pos = static_cast<std::size_t>(randInt(g, 0, static_cast<int>(n)));
    const auto origem = pos == 0 ? a.getOrigemInicial() : a.getTrajeto()[pos - 1].destino;
    const unsigned int cedo = pos == 0 ? 0 :
        proximaHoraCheia(a.getTrajeto()[pos - 1].idxPartida +
            TAB_TV[static_cast<std::size_t>(pos == 1 ? a.getOrigemInicial()
                : a.getTrajeto()[pos - 2].destino)]
                  [static_cast<std::size_t>(origem)]);
    unsigned int tarde = 90;
    if (pos < n) tarde = std::min(tarde, a.getTrajeto()[pos].idxPartida);
    if (cedo > tarde) return false;
    const int h0 = static_cast<int>(cedo / HORARIO_DE_VOOS::SLOTS_POR_HORA);
    const int h1 = static_cast<int>(tarde / HORARIO_DE_VOOS::SLOTS_POR_HORA);
    for (unsigned int tentativa = 0; tentativa < 15; ++tentativa) {
        const auto partida = static_cast<unsigned int>(randInt(g,h0,h1)) *
                             HORARIO_DE_VOOS::SLOTS_POR_HORA;
        const auto destino = static_cast<CIDADE>(sortearDestino(g, static_cast<std::size_t>(origem)));
        if (a.alocarNovoVoo(pos, origem, destino, partida)) return true;
    }
    return false;
}

bool tentarAlterar(Aeronave& a, std::mt19937_64& g) {
    if (a.getTrajeto().empty()) return false;
    const std::size_t pos = static_cast<std::size_t>(randInt(g, 0,
                                     static_cast<int>(a.getTrajeto().size() - 1)));
    Aeronave proposta = a;
    if (!proposta.removerVoo(pos)) return false;
    if (!tentarInserir(proposta, g)) return false;
    if (proposta == a) return false;
    a = std::move(proposta);
    return true;
}

} // namespace

std::vector<Aeronave> gerarPlanoAleatorio(std::mt19937_64& gerador, std::size_t n) {
    std::array<std::array<unsigned int,N>,N> demandaResidual{};
    for (std::size_t o=0; o<N; ++o)
        for (std::size_t d=0; d<N; ++d)
            demandaResidual[o][d] = TAB_OD[o][d] * UNIDADE_TAB_OD;

    std::vector<Aeronave> cromossomo;
    cromossomo.reserve(n);
    for (std::size_t i=0; i<n; ++i) {
        const auto origem = static_cast<CIDADE>(sortearOrigem(gerador));
        cromossomo.emplace_back(origem);
        Aeronave& a = cromossomo.back();
        const int alvoVoos = randInt(gerador, 4, 7);
        for (int v=0; v<alvoVoos; ++v) {
            const unsigned int inicio = proximaHoraCheia(a.getUltimaChegada().value_or(0));
            if (inicio > 90) break;
            const unsigned int horasLivres = (90 - inicio) / HORARIO_DE_VOOS::SLOTS_POR_HORA;
            const unsigned int maxEspera = std::min(2u, horasLivres);
            const unsigned int partida = inicio +
                HORARIO_DE_VOOS::SLOTS_POR_HORA *
                static_cast<unsigned int>(randInt(gerador,0,static_cast<int>(maxEspera)));
            const auto o = static_cast<std::size_t>(a.getLocalAtual());
            bool sucesso = false;
            for (int t=0; t<12; ++t) {
                const auto d = sortearDestino(gerador,o,&demandaResidual);
                if (a.alocarNovoVoo(static_cast<CIDADE>(o),static_cast<CIDADE>(d),partida)) {
                    auto& resto = demandaResidual[o][d];
                    resto -= std::min(resto,CAP_AERONAVES);
                    sucesso = true;
                    break;
                }
            }
            if (!sucesso) break;
        }
    }
    return cromossomo;
}

bool mutarAeronave(Aeronave& a, std::mt19937_64& gerador) {
    // Operadores locais separados para manter a viabilidade intrinseca.
    for (int tentativa=0; tentativa<5; ++tentativa) {
        const int operacao = randInt(gerador,0,4);
        if (operacao == 0 && tentarAcrescentar(a,gerador)) return true;
        if (operacao == 1 && a.removerVoo()) return true;
        if (operacao == 2 && tentarInserir(a,gerador)) return true;
        if (operacao == 3 && !a.getTrajeto().empty()) {
            const auto pos = static_cast<std::size_t>(randInt(gerador,0,
                static_cast<int>(a.getTrajeto().size()-1)));
            if (a.removerVoo(pos)) return true;
        }
        if (operacao == 4 && tentarAlterar(a,gerador)) return true;
    }
    // Resorteio completo fornece diversificacao quando a aeronave esta saturada.
    auto novo = gerarPlanoAleatorio(gerador,1).front();
    if (novo == a) return false;
    a = std::move(novo);
    return true;
}

} // namespace flight_planner
