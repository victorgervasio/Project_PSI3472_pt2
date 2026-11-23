#pragma once

#include "Aeronave.h"

#include <span>

namespace flight_planner {

// Visao NAO proprietaria das 400 aeronaves (p. ex. o cromossomo do gapp).
// O std::vector<Aeronave> do Candidate eh o verdadeiro dono dos genes.
// nao retenha este objeto se o vetor puder ser movido, destruido ou realocado.
class PlanoDeVoos {
public:
    // impede conversao implicita de std::span<aeronave> para PlanoDeVoos.
    explicit PlanoDeVoos(std::span<Aeronave> ocupacao);

    std::span<Aeronave> getOcupacao() noexcept;
    std::span<const Aeronave> getOcupacao() const noexcept;

    bool isDisponivelParaVoo(std::size_t aeronave,  // verifica possibilidade de insercao na ultima posicao
        Aeroporto::CIDADE origem, Aeroporto::CIDADE destino, unsigned int idxPartida) const;
    bool isDisponivelParaVoo(std::size_t aeronave, std::size_t posicao, // verifica possibilidade de insercao em posicao arbitraria
        Aeroporto::CIDADE origem, Aeroporto::CIDADE destino, unsigned int idxPartida) const;

    bool alocarNovoVoo(std::size_t aeronave, Aeroporto::CIDADE origem, // tentar alocar na ultima posicao
        Aeroporto::CIDADE destino, unsigned int idxPartida);
    bool alocarNovoVoo(std::size_t aeronave, std::size_t posicao, // tenta alocar em posicao arbitraria
        Aeroporto::CIDADE origem, Aeroporto::CIDADE destino, unsigned int idxPartida);
    
    bool removerVoo(std::size_t aeronave); // tenta remover de ultima posicao
    bool removerVoo(std::size_t aeronave, std::size_t posicao); // tenta remover de posicao arbitraria

    void limpar() noexcept;

private:
    std::span<Aeronave> ocupacao_;
};

} // namespace flight_planner
