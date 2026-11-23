#pragma once

#include "AvaliadorPlano.h"
#include "GeradorPlano.h"

#include <gapp/gapp.hpp>

namespace flight_planner {

// A GAPP controla a probabilidade de crossover; este metodo so cruza.
class CruzamentoAeronaves : public gapp::crossover::Crossover<Aeronave> {
public:
    using Crossover::Crossover;
private:
    gapp::CandidatePair<Aeronave> crossover(
        const gapp::GaInfo& ga,
        const gapp::Candidate<Aeronave>& pai,
        const gapp::Candidate<Aeronave>& mae) const override;
};

// Interpreta mutation_rate como probabilidade por aeronave (gene).
class MutacaoAeronaves : public gapp::mutation::Mutation<Aeronave> {
public:
    using Mutation::Mutation;
private:
    void mutate(const gapp::GaInfo& ga,
        const gapp::Candidate<Aeronave>& solucao,
        gapp::Chromosome<Aeronave>& cromossomo) const override;
};

class FitnessPlano : public gapp::FitnessFunction<Aeronave, NUM_AERONAVES> {
private:
    gapp::FitnessVector invoke(const gapp::Candidate<Aeronave>& solucao) const override;
};

// Fitness = passageiros_atendidos - 0.4*(tempo_medio_viagem / 1260).
// A segunda parcela pertence a [0,0.4]; logo, 1 passageiro adicional
// SEMPRE supera qualquer ganho do termo secundario, sem perder a busca
// por menor tempo quando a quantidade de passageiros atendidos empata.
[[nodiscard]] double calcularFitness(const AvaliacaoPlano& avaliacao) noexcept;

} // namespace flight_planner

namespace gapp {

template <>
struct GaTraits<flight_planner::Aeronave> {
    using DefaultCrossover = flight_planner::CruzamentoAeronaves;
    using DefaultMutation = flight_planner::MutacaoAeronaves;

    static Probability defaultMutationRate(std::size_t /*chrom_len*/) {
        return 0.025; // ~10 aeronaves potencialmente modificadas / cromossomo
    }

    static Chromosome<flight_planner::Aeronave> randomChromosome(std::size_t chrom_len);
};

} // namespace gapp

namespace flight_planner {
class PlanejamentoGA : public gapp::GA<Aeronave> {
public:
    using GA::GA;
};
} // namespace flight_planner
