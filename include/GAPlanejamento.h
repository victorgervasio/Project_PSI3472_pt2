#pragma once

#include "AvaliadorPlano.h"
#include "GeradorPlano.h"

#include <gapp/gapp.hpp>
#include <string_view>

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

// cada instancia de FitnessPlano representa um dos seis criterios do fitness
// O GA continua de objetivo unico. Os seis criterios sao execucoes separadas
class FitnessPlano : public gapp::FitnessFunction<Aeronave, NUM_AERONAVES> {
public:
    enum class CRITERIO_FITNESS : unsigned {
        PASSAGEIROS__TEMPO_PASSAGEIRO = 1, // ordem de prioridade: num passageiros atendidos / tempo medio voo passageiro
        TEMPO_PASSAGEIRO__PASSAGEIROS = 2, // ordem de prioridade: tempo medio voo passageiro (binarizado) / num passageiros atentidos
        PASSAGEIROS__TEMPO_AERONAVE = 3, // ordem de prioridade: num passageiros atendidos / tempo medio voo aeronave
        TEMPO_AERONAVE__PASSAGEIROS = 4, // ordem de prioridade: tempo medio voo aeronave (binarizado) / num passageiros atendidos
        TEMPO_AERONAVE__TEMPO_PASSAGEIRO = 5, // ordem de prioridade: tempo medio voo aeronave (binarizado) / tempo medio voo passageiro
        TEMPO_PASSAGEIRO__TEMPO_AERONAVE = 6 // ordem de prioridade: tempo medio voo passageiro (binarizado) / tempo medo voo aeronave
    };

    explicit FitnessPlano(CRITERIO_FITNESS criterio =
        CRITERIO_FITNESS::PASSAGEIROS__TEMPO_PASSAGEIRO) noexcept
        : criterio_(criterio) {}

    [[nodiscard]] CRITERIO_FITNESS criterio() const noexcept { return criterio_; }

private:
    gapp::FitnessVector invoke(const gapp::Candidate<Aeronave>& solucao) const override;
    CRITERIO_FITNESS criterio_;
};

// Fitness avalia o cromossomo priorizando uma gama diversificada de aspectos
// do problema:
//
// 1- PASSAGEIROS ATENDIDOS
// | -> Desempate:
// |     i. Tempo medio de viagem (por passageiro)
// | 
// | Explicacao:
// |     Fitness = passageiros_atendidos - tempo_medio_viagem/tempo_maximo_viagem.
// |     A segunda parcela pertence a [0, 1[; logo, 1 passageiro adicional
// |     SEMPRE supera qualquer ganho do termo secundario, sem perder a busca
// |     por menor tempo quando a quantidade de passageiros atendidos empata.
// |     
// |     Fitness normalizado [0, 1]:  Fitness/TOTAL_PASSAGEIROS
//
// 2- TEMPO MEDIO DE VIAGEM (POR PASSAGEIRO)
// | -> Desempate (binarizando tempos em intervalos de 10 min):
// |     i. Passageiros atendidos
// | 
// | Explicacao:
// |     Fitness = tempo_medio_viagem_binarizado + passageiros_atendidos/TOTAL_PASSAGEIROS.
// |     A segunda parcela pertence a [0, 1[; logo, 1 intervalo de tempo medio de viagem adicional
// |     (10 minutos) SEMPRE supera qualquer ganho do termo secundario, sem perder a busca
// |     por maior numero de passageiros atendidos quando o tempo medio de viagem binarizado empata.
// | 
// |     Fitness normalizado [0, 1]: Fitness/tempo_maximo_viagem.
//
// 3- PASSAGEIROS ATENDIDOS
// | -> Desempate:
// |     i. Tempo medio de viagem (por aeronave)
// | 
// | Explicacao:
// |     Fitness = passageiros_atendidos - tempo_medio_viagem_aeronave/tempo_maximo_viagem_aeronave.
// |     A segunda parcela pertence a [0, 1[; logo, 1 passageiro adicional
// |     SEMPRE supera qualquer ganho do termo secundario, sem perder a busca
// |     por menor tempo quando a quantidade de passageiros atendidos empata.
// |     
// |     Fitness normalizado [0, 1]:  Fitness/TOTAL_PASSAGEIROS
//
// 4- TEMPO MEDIO DE VIAGEM (POR AERONAVE)
// | -> Desempate (binarizando tempos em intervalos de 10 min):
// |     i. Passageiros atendidos
// | 
// | Explicacao:
// |     Fitness = tempo_medio_viagem_por_aeronave_binarizado + passageiros_atendidos/TOTAL_PASSAGEIROS.
// |     A segunda parcela pertence a [0, 1[; logo, 1 intervalo de tempo medio de viagem por aeronave adicional
// |     (10 minutos) SEMPRE supera qualquer ganho do termo secundario, sem perder a busca
// |     por maior numero de passageiros atendidos quando o tempo medio de viagem por aeronave binarizado empata.
// | 
// |     Fitness normalizado [0, 1]: Fitness/tempo_maximo_viagem_por_aeronave.
//
// 5- TEMPO MEDIO DE VIAGEM (POR AERONAVE)
// | -> Desempate (binarizando tempos em intervalos de 10 min):
// |     i. Tempo medio de viagem (por passageiro)
// | 
// | Explicacao:
// |     Fitness = tempo_medio_viagem_por_aeronave_binarizado + tempo_medio_viagem/tempo_maximo_viagem.
// |     A segunda parcela pertence a [0, 1[; logo, 1 intervalo de tempo medio de viagem por aeronave adicional
// |     (10 minutos) SEMPRE supera qualquer ganho do termo secundario, sem perder a busca
// |     por menor tepmo medio de viagem quando o tempo medio de viagem por aeronave binarizado empata.
// | 
// |     Fitness normalizado [0, 1]: Fitness/tempo_maximo_viagem_por_aeronave.
//
// 6- TEMPO MEDIO DE VIAGEM (POR PASSAGEIRO)
// | -> Desempate (binarizando tempos em intervalos de 10 min):
// |     i. Tempo medio de viagem (por aeronave)
// | 
// | Explicacao:
// |     Fitness = tempo_medio_viagem_por_passageiro_binarizado + tempo_medio_viagem_por_aeronave/tempo_maximo_viagem_aeronave.
// |     A segunda parcela pertence a [0, 1[; logo, 1 intervalo de tempo medio de viagem adicional
// |     (10 minutos) SEMPRE supera qualquer ganho do termo secundario, sem perder a busca
// |     por menor tempo medio de viagem por aeronave quando o tempo medio de viagem binarizado empata.
// | 
// |     Fitness normalizado [0, 1]: Fitness/tempo_maximo_viagem_por_aeronave.

using CriterioFitness = FitnessPlano::CRITERIO_FITNESS;

[[nodiscard]] std::string_view nomeCriterioFitness(CriterioFitness criterio) noexcept;

[[nodiscard]] bool interpretarCriterioFitness(std::string_view texto, CriterioFitness& resultado) noexcept;

[[nodiscard]] double calcularFitness(const AvaliacaoPlano& avaliacao,
    CriterioFitness criterio = CriterioFitness::PASSAGEIROS__TEMPO_PASSAGEIRO,
    double epslon=1e-5) noexcept;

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
