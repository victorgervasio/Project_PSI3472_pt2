#pragma once

#include "Aeronave.h"

#include <array>
#include <cstddef>
#include <cstdint>
#include <iosfwd>
#include <span>
#include <vector>

namespace flight_planner {

// TAB_AV: voo programado. O identificador eh um indice do vetor tabAV.
struct VooProgramado {
    std::size_t id{};
    std::size_t aeronave{};
    std::size_t indiceTrecho{};
    Aeroporto::CIDADE origem{};
    Aeroporto::CIDADE destino{};
    unsigned int partida{};
    unsigned int chegada{};
    unsigned int passageiros{}; // ocupacao realizada (inclui passageiros em conexao)
};

// TAB_AP compacta: todos os IDs no intervalo [primeiroId, primeiroId+quantidade)
// recebem o MESMO itinerario. Permite expandir em passageiros individuais.
struct PassageirosAlocados {
    std::uint32_t primeiroId{};
    unsigned int quantidade{};
    Aeroporto::CIDADE origem{};
    Aeroporto::CIDADE destino{};
    std::vector<std::size_t> voos; // IDs de TAB_AV, em ordem cronologica
    unsigned int partida{};
    unsigned int chegada{};
};

using MatrizDemanda = std::array<std::array<unsigned int, NUM_AEROPORTOS>, NUM_AEROPORTOS>;

struct AvaliacaoPlano {
    std::vector<VooProgramado> tabAV;
    std::vector<PassageirosAlocados> tabAP;
    MatrizDemanda demandaNaoAtendida{};

    unsigned int passageirosAtendidos{};
    unsigned int passageirosDiretos{};
    unsigned int passageirosConexoes{};
    unsigned int embarques{};
    unsigned int numeroVoos{};
    unsigned int aeronavesUtilizadas{};
    std::uint64_t passageiroMinutosEmViagem{}; // incluindo conexoes
    std::uint64_t passageiroMinutosEmVoo{};    // so em voo
    std::uint64_t aeronaveMinutosEmVoo{};     // soma dos tempos de todos os voos

    [[nodiscard]] unsigned int naoAtendidos() const noexcept {
        return TOTAL_PASSAGEIROS - passageirosAtendidos;
    }
    [[nodiscard]] double taxaAtendimento() const noexcept;
    [[nodiscard]] double taxaOcupacao() const noexcept;
    [[nodiscard]] double tempoMedioViagemMinutos() const noexcept;
    [[nodiscard]] double tempoMedioViagemMinutosPorAeronave() const noexcept;
};

// Avaliacao deterministica, sem alterar os genes e sem estado global modificavel.
// maxTrechos=1 permite testar o alocador direto isoladamente.
[[nodiscard]] AvaliacaoPlano avaliarPlano(
    std::span<const Aeronave> aeronaves, unsigned int maxTrechos = 4);

// Arquivos apropriados para gerar figuras e o relatorio.
void exportarTabAV(const AvaliacaoPlano& resultado, std::ostream& saida);
void exportarTabAP(const AvaliacaoPlano& resultado, std::ostream& saida);
void exportarTabAPIndividual(const AvaliacaoPlano& resultado, std::ostream& saida);
void exportarTabPV(const AvaliacaoPlano& resultado, std::ostream& saida);
void exportarTabMV(const AvaliacaoPlano& resultado, std::ostream& saida);
void exportarResumo(const AvaliacaoPlano& resultado, std::ostream& saida);

} // namespace flight_planner
