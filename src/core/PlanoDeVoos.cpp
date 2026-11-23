#include "PlanoDeVoos.h"
#include "Aeronave.h"

namespace flight_planner {

PlanoDeVoos::PlanoDeVoos(std::span<Aeronave> ocupacao) : 
    ocupacao_(ocupacao) {
    if (ocupacao_.size() != NUM_AERONAVES)
        throw std::invalid_argument("o cromossomo deve conter 400 aeronaves");
}

// usado:
// - durante a mutacao (precisamos modificar o cromossomo - modificar os genes, ie. as aeronaves)
std::span<Aeronave> PlanoDeVoos::getOcupacao() noexcept { return ocupacao_; }

// sobrecarga baseada na qualificacao (const)
// usado:
// - durante a avaliacao de fitness (queremos consultar o cromossomo - consultar os genes, ie. as aeronaves - sem modifica-lo)
std::span<const Aeronave> PlanoDeVoos::getOcupacao() const noexcept { return ocupacao_; }

bool PlanoDeVoos::isDisponivelParaVoo(std::size_t aeronave, 
    Aeroporto::CIDADE origem, Aeroporto::CIDADE destino, unsigned int idxPartida) const {
    if (aeronave >= ocupacao_.size())
        throw std::out_of_range("aeronave invalida");
    return ocupacao_[aeronave].isDisponivelParaVoo(origem, destino, idxPartida);
}

bool PlanoDeVoos::isDisponivelParaVoo(std::size_t aeronave, std::size_t posicao,
    Aeroporto::CIDADE origem, Aeroporto::CIDADE destino, unsigned int idxPartida) const {
    if (aeronave >= ocupacao_.size())
        throw std::out_of_range("aeronave invalida");
    return ocupacao_[aeronave].isDisponivelParaVoo(posicao, origem, destino, idxPartida);
}

bool PlanoDeVoos::alocarNovoVoo(std::size_t aeronave, Aeroporto::CIDADE origem,
    Aeroporto::CIDADE destino, unsigned int idxPartida) {
    if (aeronave >= ocupacao_.size())
        throw std::out_of_range("aeronave invalida");
    return ocupacao_[aeronave].alocarNovoVoo(origem, destino, idxPartida);
}

bool PlanoDeVoos::alocarNovoVoo(std::size_t aeronave, std::size_t posicao,
    Aeroporto::CIDADE origem, Aeroporto::CIDADE destino, unsigned int idxPartida) {
    if (aeronave >= ocupacao_.size())
        throw std::out_of_range("aeronave invalida");
    return ocupacao_[aeronave].alocarNovoVoo(posicao, origem, destino, idxPartida);
}

bool PlanoDeVoos::removerVoo(std::size_t aeronave) {
    if (aeronave >= ocupacao_.size())
        throw std::out_of_range("aeronave invalida");
    return ocupacao_[aeronave].removerVoo();
}

bool PlanoDeVoos::removerVoo(std::size_t aeronave, std::size_t posicao) {
    if (aeronave >= ocupacao_.size())
        throw std::out_of_range("aeronave invalida");
    return ocupacao_[aeronave].removerVoo(posicao);
}

void PlanoDeVoos::limpar() noexcept {
    for (Aeronave& aeronave : ocupacao_)
        aeronave.limpar();
}

} // namespace flight_planner
