#pragma once

#include "param.h"

#include <vector>
#include <optional>
#include <functional>

namespace flight_planner {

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
                                                                       // confere origem = ultimo destino e partida >= ultima chegada (sem espera obrigatoria de aeronave)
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

    // ordenacao lexicografica da identidade genetica (requerida por gapp).
    //
    // gapp utiliza ordenação lexicografica dos cromossomos para identificar 
    // e eliminar soluções duplicadas.
    // 
    // Como o cromossomo eh um std::vector<Aeronave>, a biblioteca precisa conseguir 
    // comparar duas aeronaves para, consequentemente, comparar dois cromossomos.
    // 
    // Essa operação nao esta relacionada a qualidade da solucao (fitness). 
    // Ela serve para estabelecer uma ordenacao consistente das 
    // representacoes geneticas.
    //
    // Em gapp/src/core/ga_base.impl.hpp, na implementacao do metodo
    // gapp::GA<T>::updateOptimalSolutions(), as solucoes sao ordenadas usando
    // um struct CandidateLessThanExact.
    //
    // Em src/core/candidate.hpp, aparece na definicao de CandidateLessThanExact
    // a operacao lhs.chromosome < rhs.chromosome, onde gapp compara diretamente os
    // cromossomos das duas solucoes candidatas. Como os cromossomos sao definidos
    // no projeto como std::vector<Aeronave>, a comparacao equivale a aeronave1 < aeronave2.
    // Em c++20, essa comparacao exige que os elementos do std::vector sejam comparaveis
    // por uma relacao de ordenacao. Como Aeronave eh definida no projeto, eh necessario
    // fornecer esta operacao.
    bool operator<(const Aeronave& outra) const noexcept;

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

} // namespace flight_planner

//gapp utiliza funcoes de hash para identificacao de cromossomos
//e armazemanento de resultados de avaliacoes anteriores em um cache.
//
//como Aeronave foi definida como um tipo de gene personalizado no projeto,
//eh preciso fornecer uma maneira de calcular o valor inteiro de hash de cada aeronave,
//pelos motivos expostos acima. A especializacao std::hash<Aeronave>
//fornece justamente esta operacao.
//
//em gapp/src/utility/hash.hpp, ocorre uma chamada de detail::hash(*first), onde first
//eh um iterador de std::vector<Aeronave>, de modo que *first desreferenciado retorna
//uma referencia a Aeronave. Sendo assim, detail::hash(*first) corresponde a
//detail::hash(aeronave). No mesmo arquivo, gapp::detail::hash utiliza
//std::hash<T>{}(value) (mecanismo de hash da STL). Assim, quando T=flight_planner::Aeronave,
//eh preciso executar std::hash<flight_planner::Aeronave>{}(aeronave), mas a STL nao
//fornece automaticamente uma implementacao de std::hash para qualquer classe criada
//pelo programador.
namespace std {

template <>
struct hash<flight_planner::Aeronave> {
    // o compilador utiliza esta implementacao quando std::hash<flight_planner::Aeronave>
    // eh instanciada
    std::size_t operator()(
        const flight_planner::Aeronave& a
    ) const noexcept;
};

} // namespace std
