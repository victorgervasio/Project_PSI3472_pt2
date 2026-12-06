#include "GAPlanejamento.h"
#include "PlanoDeVoos.h"
#include "AvaliadorPlano.h"

#include <algorithm>
#include <cstdint>
#include <random>
#include <stdexcept>
#include <utility>
#include <cmath>
#include <string_view>

namespace flight_planner {

gapp::CandidatePair<Aeronave> CruzamentoAeronaves::crossover(
    const gapp::GaInfo& /*ga*/,
    const gapp::Candidate<Aeronave>& pai,
    const gapp::Candidate<Aeronave>& mae) const
{
    auto filho1 = pai;
    auto filho2 = mae;
    auto& c1 = filho1.chromosome;
    auto& c2 = filho2.chromosome;
    if (c1.size() != NUM_AERONAVES || c2.size() != NUM_AERONAVES)
        throw std::invalid_argument("crossover exige cromossomos de 400 aeronaves");

    // Cruzamento em um ponto entre aeronaves inteiras: nao altera a sequencia
    // de voos INTERNA de nenhuma aeronave. Preserva as restricoes operacionais.
    const auto corte = static_cast<std::size_t>(gapp::rng::randomInt<int>(1,NUM_AERONAVES-1));
    for (std::size_t i=corte; i<NUM_AERONAVES; ++i)
        std::swap(c1[i],c2[i]);

    return gapp::CandidatePair<Aeronave>{std::move(filho1), std::move(filho2)};
}

void MutacaoAeronaves::mutate(
    const gapp::GaInfo& /*ga*/,
    const gapp::Candidate<Aeronave>& /*solucao*/,
    gapp::Chromosome<Aeronave>& cromossomo
) const
{
    // Semente por invocacao extraida do gerador da propria GAPP.
    // Com uma thread, a mesma seed principal produz a mesma sequencia.
    std::mt19937_64 rng(
        static_cast<std::uint64_t>(gapp::rng::prng())
    );

    PlanoDeVoos plano{cromossomo};

    for (Aeronave& a : plano.getOcupacao()) {
        if (gapp::rng::randomReal() < this->mutation_rate())
            mutarAeronave(a, rng);
    }
}

// O dominio de horarios de voos dura de 06:00 ate 03:00 do dia seguinte.
// Toda viagem e a ocupacao de qualquer aeronave duram no maximo este intervalo.
constexpr double HORIZONTE_MIN = static_cast<double>(MAX_SLOTS_OCUPACAO * HORARIO_DE_VOOS::INTERVALO_MIN);
constexpr double PASSO_MIN = static_cast<double>(HORARIO_DE_VOOS::INTERVALO_MIN);

// Rigorosamente menor que 1 mesmo se o tempo chegar ao horizonte.
double fracaoTempo(double minutos) noexcept {
    double limiteInferior = 0.0;
    double limiteSuperior =  HORIZONTE_MIN/(HORIZONTE_MIN + PASSO_MIN);
    double valor = minutos/(HORIZONTE_MIN + PASSO_MIN);
    return std::clamp(valor, limiteInferior, limiteSuperior);
}

double classeTempo(double minutos) noexcept {
    // binarizacao do tempo para fitness
    // floor: 0 .. 9,999  min -> classe 0; 
    //        10.. 19,999 min -> classe 1;
    //        [...]
    return std::floor(std::max(0.0, minutos)/PASSO_MIN);
}

std::string_view nomeCriterioFitness(CriterioFitness criterio) noexcept {
    switch (criterio) {
        case CriterioFitness::PASSAGEIROS__TEMPO_PASSAGEIRO: return "num_passageiro__tempo_passageiro";
        case CriterioFitness::TEMPO_PASSAGEIRO__PASSAGEIROS: return "tempo_passageiro__num_passageiro";
        case CriterioFitness::PASSAGEIROS__TEMPO_AERONAVE: return "num_passageiro__tempo_aeronave";
        case CriterioFitness::TEMPO_AERONAVE__PASSAGEIROS: return "tempo_aeronave__num_passageiro";
        case CriterioFitness::TEMPO_AERONAVE__TEMPO_PASSAGEIRO: return "tempo_aeronave__tempo_passageiro";
        case CriterioFitness::TEMPO_PASSAGEIRO__TEMPO_AERONAVE: return "tempo_passageiro__tempo_aeronave";
    }
    return "desconhecido";
}

bool interpretarCriterioFitness(std::string_view texto, CriterioFitness& resultado) noexcept {
    for (unsigned i = 1; i <= 6; ++i) {
        const auto criterio = static_cast<CriterioFitness>(i);
        if (texto == std::string_view{nomeCriterioFitness(criterio)} ||
            (texto.size() == 1 && texto[0] == static_cast<char>('0' + i))) {
            resultado = criterio;
            return true;
        }
    }
    return false;
}

double calcularFitness(const AvaliacaoPlano& a, CriterioFitness criterio, double epslon) noexcept {
    const double P = static_cast<double>(a.passageirosAtendidos);

    constexpr double P_MAX = static_cast<double>(TOTAL_PASSAGEIROS);
    constexpr double P_MIN = P_MAX*0.5; // solucoes abaixo desse valor de atendimento
                                        // de passageiros sao avaliadas apenas pela
                                        // quantidade de passageiros atendida, para
                                        // motivar o aumento da quantidade de passageiros
                                        // ate pelo menos 50%. Acima disso, os outros
                                        // criterios sao considerados.
    
    // REGIAO INFERIOR: atendimento < 50%
    // O fitness depende exclusivamente do numero de passageiros atendidos.
    // Cada passageiro adicional aumenta estritamente o fitness.
    // Nenhum dos seis criterios originais eh utilizado nesta regiao.
    //
    // 0 < F < 0.5
    if (P < P_MIN)
        return 0.5*(P + 1.0)/(P_MIN + 1.0);

    // REGIAO SUPERIOR: atendimento >= 50%
    // A partir daqui, aplicam-se os seis criterios originais.
    // Seus respectivos ranqueamentos sao preservados.
    //
    // 0.5 < F < 1.0
    
    const double M = a.tempoMedioViagemMinutos();
    const double A = a.tempoMedioViagemMinutosPorAeronave();

    // Numero maximo de classes de 10 minutos no horizonte.
    constexpr double K_MAX = static_cast<double>(MAX_SLOTS_OCUPACAO);

    // Contribuicao secundaria estritamente inferior a 1.
    // Pressupoe 0 < epslon < 1.
    const double fracP = (1.0 - epslon)*P/P_MAX;

    double F = 0.0;
    double F_normalizado = 0.0;

    switch (criterio) {
        case CriterioFitness::PASSAGEIROS__TEMPO_PASSAGEIRO:
            F = P - fracaoTempo(M);
            // soma 1.0 a no num para garantir num > 0.
            // soma 2.0 no den para garantir 0 < F_norm < 1.
            F_normalizado = (F + 1.0)/(P_MAX + 2.0);
            break;

        case CriterioFitness::TEMPO_PASSAGEIRO__PASSAGEIROS:
            F = -classeTempo(M) + fracP;
            // transformacao afim estritamente crescente do fitness original,
            // preservando o ranqueamento dos individuos.
            // os deslocamentos e o denominador garantem 0 < f_normalizado < 1.
            F_normalizado = (F + K_MAX + 1.0)/(K_MAX + 2.0);
            break;

        case CriterioFitness::PASSAGEIROS__TEMPO_AERONAVE:
            F = P - fracaoTempo(A);
            // soma 1.0 a no num para garantir num > 0.
            // soma 2.0 no den para garantir 0 < F_norm < 1.
            F_normalizado = (F + 1.0)/(P_MAX + 2.0);
            break;

        case CriterioFitness::TEMPO_AERONAVE__PASSAGEIROS:
            F = -classeTempo(A) + fracP;
            // transformacao afim estritamente crescente do fitness original,
            // preservando o ranqueamento dos individuos.
            // os deslocamentos e o denominador garantem 0 < f_normalizado < 1.
            F_normalizado = (F + K_MAX + 1.0)/(K_MAX + 2.0);
            break;

        case CriterioFitness::TEMPO_AERONAVE__TEMPO_PASSAGEIRO:
            F = -classeTempo(A) - fracaoTempo(M);
            // transformacao afim estritamente crescente do fitness original,
            // preservando o ranqueamento dos individuos.
            // os deslocamentos e o denominador garantem 0 < f_normalizado < 1.
            F_normalizado = (F + K_MAX + 1.0) / (K_MAX + 2.0);
            break;

        case CriterioFitness::TEMPO_PASSAGEIRO__TEMPO_AERONAVE:
            F = -classeTempo(M) - fracaoTempo(A);
            // transformacao afim estritamente crescente do fitness original,
            // preservando o ranqueamento dos individuos.
            // os deslocamentos e o denominador garantem 0 < f_normalizado < 1.
            F_normalizado = (F + K_MAX + 1.0) / (K_MAX + 2.0);
            break;

        default:
            return 0.75; // arbitrario.

    }

    // Mapeamento do fitness normalizado para (0.5, 1.0).
    // Preserva integralmente o ranqueamento do criterio selecionado.
    return 0.5 + 0.5 * F_normalizado;
}

gapp::FitnessVector FitnessPlano::invoke(const gapp::Candidate<Aeronave>& solucao) const {
    const auto avaliacao = avaliarPlano(
        std::span<const Aeronave>{solucao.chromosome}, 11);
    return {calcularFitness(avaliacao, criterio_)};
}

} // namespace flight_planner

namespace gapp {
Chromosome<flight_planner::Aeronave>
GaTraits<flight_planner::Aeronave>::randomChromosome(std::size_t chrom_len) {
    std::mt19937_64 rng(static_cast<std::uint64_t>(gapp::rng::prng()));
    return flight_planner::gerarPlanoAleatorio(rng,chrom_len);
}
} // namespace gapp
