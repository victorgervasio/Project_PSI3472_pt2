#include "GAPlanejamento.h"
#include "PlanoDeVoos.h"

#include <algorithm>
#include <cstdint>
#include <random>
#include <stdexcept>
#include <utility>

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

double calcularFitness(const AvaliacaoPlano& a) noexcept {
    if (a.passageirosAtendidos == 0) return 0.0;
    constexpr double horizonteMinutos =
        static_cast<double>(MAX_SLOTS_OCUPACAO * HORARIO_DE_VOOS::INTERVALO_MIN);
    const double tempoNormalizado = a.tempoMedioViagemMinutos() / horizonteMinutos;
    return static_cast<double>(a.passageirosAtendidos)/static_cast<double>(TOTAL_PASSAGEIROS) 
           - 0.4*tempoNormalizado 
           - 0.1*(static_cast<double>(a.numeroVoos) / 2912.0);
}

gapp::FitnessVector FitnessPlano::invoke(const gapp::Candidate<Aeronave>& solucao) const {
    const auto avaliacao = avaliarPlano(
        std::span<const Aeronave>{solucao.chromosome}, 11);
    return {calcularFitness(avaliacao)};
}

} // namespace flight_planner

namespace gapp {
Chromosome<flight_planner::Aeronave>
GaTraits<flight_planner::Aeronave>::randomChromosome(std::size_t chrom_len) {
    std::mt19937_64 rng(static_cast<std::uint64_t>(gapp::rng::prng()));
    return flight_planner::gerarPlanoAleatorio(rng,chrom_len);
}
} // namespace gapp
