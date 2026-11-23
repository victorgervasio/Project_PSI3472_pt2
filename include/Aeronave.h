#pragma once

#include "param.h"

#include <vector>
#include <optional>

namespace fligh_planner {

// GENE: uma aeronave e sua sequencia cronologica de voos.
// tipo copiavel/movivel por valor, sem alocacoes com new/delete explicitos.
class Aeronave {
public:
    // Para permitir inicializacao padrao de conteineres; 
    // MA(0) eh apenas o aeroporto inicial padrao. 
    // A inicializacao real deve ser definida pelo GA.
    Aeronave() = default;
    explicit Aeronave(Aeroporto::CIDADE origemInicial);
    virtual ~Aeronave() = default;

    Aeroporto::CIDADE getOrigemInicial() const noexcept;
    Aeroporto::CIDADE getLocalAtual() const noexcept;
    const std::vector<TRECHO>& getTrajeto() const noexcept;
    const MASCARA_OCUPACAO& getMascaraOcupacao() const noexcept;
    // sem voos, nao existe uma ultima chegada (retorna std::nullopt, verificavel com std::optional.has_value())
    std::optional<unsigned int> getUltimaChegada() const noexcept;

    bool isDisponivelParaVoo(Aeroporto::CIDADE origem, 
            Aeroporto::CIDADE destino, unsigned int idxPartida) const; // verifica possibilidade de insercao no final do itinerario
                                                                       // confere origem = ultimo destino e idxPartida >= ultimo idxChegada + timeout da escala)
    bool isDisponivelParaVoo(std::size_t posicao, Aeroporto::CIDADE origem, // verifica possibilidade de insercao em posicao arbitraria do itinerario
            Aeroporto::CIDADE destino, unsigned int idxPartida) const;      // posicao=0 -> inicio, posicao=numero atual de voos -> final (equivalente ao metodo sobrecarregado acima)
                                                                            // confere com base em todo o itinerario de voo
    bool alocarNovoVoo(Aeroporto::CIDADE origem,  // tenta alocar no final do itinerario
            Aeroporto::CIDADE destino, unsigned int idxPartida);

    bool alocarNovoVoo(std::size_t posicao, Aeroporto::CIDADE origem, // tenta alocar em posicao arbitraria do itinerario 
            Aeroporto::CIDADE destino, unsigned int idxPartida);

    bool removerVoo(); // tenta remover do final do itinerario

    bool removerVoo(std::size_t posicao); // tenta remover de posicao arbitraria
    
    void limpar() noexcept;

    // a mascara nao participa da identidade: eh cache derivado do trajeto.
    bool operator==(const Aeronave& outra) const noexcept;

private:
    bool recalcularMascara(const std::vector<TRECHO>& trajeto, // auxiliar interno
            MASCARA_OCUPACAO& mascara) const;
    bool prepararInsercao(std::size_t posicao, Aeroporto::CIDADE origem, // auxiliar interno
            Aeroporto::CIDADE destino, unsigned int idxPartida, std::vector<TRECHO>& trajetoProposto,
            MASCARA_OCUPACAO& mascaraProposta) const;

    Aeroporto::CIDADE origemInicial_{Aeroporto::CIDADE::MA};
    std::vector<TRECHO> trajeto_{};
    MASCARA_OCUPACAO mascaraOcupacao_{};
}; 

}
