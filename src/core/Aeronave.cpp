#include "Aeronave.h"
#include "Aeroporto.h"

#include <algorithm>

namespace flight_planner {

Aeronave::Aeronave(Aeroporto::CIDADE origemInicial) : 
    origemInicial_(origemInicial) {
    if (origemInicial < Aeroporto::CIDADE::MA || origemInicial >= Aeroporto::CIDADE::TOTAL_CIDADES)
        throw std::invalid_argument("origem inicial invalida para a aeronave");
}

Aeroporto::CIDADE Aeronave::getOrigemInicial() const noexcept { return origemInicial_; }

Aeroporto::CIDADE Aeronave::getLocalAtual() const noexcept {
    Aeroporto::CIDADE localAtual = trajeto_.empty() ? origemInicial_ : // primeiro voo
                                                      trajeto_.back().destino; // caso contrario
    return localAtual;
}

const std::vector<TRECHO>& Aeronave::getTrajeto() const noexcept { return trajeto_; }

const MASCARA_OCUPACAO& Aeronave::getMascaraOcupacao() const noexcept { return mascaraOcupacao_; }

std::optional<unsigned int> Aeronave::getUltimaChegada() const noexcept {
    if (trajeto_.empty())
        return std::nullopt; // constante de tipo std::nullopt_t. Usado para indicar que um
                             // std::optional<T> (no caso, o tipo de retorno do metodo)
                             // nao tem valor

    const std::size_t ultimoIdx = trajeto_.size() - 1;
    const TRECHO& ultimo = trajeto_[ultimoIdx];
    const auto origem = (ultimoIdx == 0) ? origemInicial_ : 
                                           trajeto_[ultimoIdx - 1].destino;
   
    unsigned int org =  static_cast<unsigned int>(origem);
    unsigned int dest = static_cast<unsigned int>(ultimo.destino);
    unsigned int duracaoTrechoDiscretizada = TAB_TV[org][dest];
    
    return ultimo.idxPartida + duracaoTrechoDiscretizada;
}

// reconstroi a mascara e verifica a viabilidade da sequencia inteira.
// retorna false para itinerarios inviaveis, sem alterar o objeto
bool Aeronave::recalcularMascara(const std::vector<TRECHO>& trajeto,
    MASCARA_OCUPACAO& mascara) const {
    MASCARA_OCUPACAO novaMascara{};
    auto origem = origemInicial_;
    unsigned int ultimaChegada = 0;

    for (const TRECHO& trecho : trajeto) {
        const auto org = static_cast<unsigned int>(origem);
        const auto dest = static_cast<unsigned int>(trecho.destino);
        if (org >= NUM_AEROPORTOS || dest >= NUM_AEROPORTOS || org == dest ||
                !HORARIO_DE_VOOS::partidaValida(trecho.idxPartida))
            return false;

        if (trecho.idxPartida < ultimaChegada)
            return false;

        const auto mascaraTrecho = mascaraOcupacaoVoo(origem, trecho.destino, trecho.idxPartida);
        if ((novaMascara & mascaraTrecho).any())
            return false;

        novaMascara |= mascaraTrecho;
        ultimaChegada = trecho.idxPartida + TAB_TV[org][dest];
        origem = trecho.destino;
    }

    mascara = novaMascara;
    return true;
}

// valida a insercao, preservando a copia original se nao for viavel
bool Aeronave::prepararInsercao(std::size_t posicao, Aeroporto::CIDADE origem,
    Aeroporto::CIDADE destino, unsigned int idxPartida, std::vector<TRECHO>& trajetoProposto,
    MASCARA_OCUPACAO& mascaraProposta) const {
    if (posicao > trajeto_.size())
        throw std::out_of_range("posicao de insercao invalida");

    // mantem o contrato anterior: parametros invalidos de voo geram excecao.
    (void)mascaraOcupacaoVoo(origem, destino, idxPartida);

    const auto origemEsperada = (posicao == 0) ? origemInicial_ : 
                                                 trajeto_[posicao - 1].destino;
    if (origem != origemEsperada)
        return false;

    trajetoProposto = trajeto_;
    trajetoProposto.insert(trajetoProposto.begin() + static_cast<std::ptrdiff_t>(posicao),
        TRECHO{destino, idxPartida});

    return recalcularMascara(trajetoProposto, mascaraProposta);
}

bool Aeronave::isDisponivelParaVoo(Aeroporto::CIDADE origem,
        Aeroporto::CIDADE destino, unsigned int idxPartida) const {
    return isDisponivelParaVoo(trajeto_.size(), origem, destino, idxPartida); // chama o metodo sobrecarregado na ultima posicao
}

bool Aeronave::isDisponivelParaVoo(std::size_t posicao, Aeroporto::CIDADE origem, 
        Aeroporto::CIDADE destino, unsigned int idxPartida) const {
    std::vector<TRECHO> proposta;
    MASCARA_OCUPACAO mascaraProposta;
    return prepararInsercao(posicao, origem, destino, idxPartida, proposta, mascaraProposta);
}

bool Aeronave::alocarNovoVoo(Aeroporto::CIDADE origem,
        Aeroporto::CIDADE destino, unsigned int idxPartida) {
    return alocarNovoVoo(trajeto_.size(), origem, destino, idxPartida); // chama o metodo sobrecarregado na ultima posicao
}

bool Aeronave::alocarNovoVoo(std::size_t posicao, Aeroporto::CIDADE origem,
    Aeroporto::CIDADE destino, unsigned int idxPartida) {
    std::vector<TRECHO> proposta;
    MASCARA_OCUPACAO mascaraProposta;
    if (!prepararInsercao(posicao, origem, destino, idxPartida, proposta, mascaraProposta))
        return false;

    // garantia forte de seguranca contra excecoes (so modifica estado se alocacao/validacao for bem sucedida)
    trajeto_.swap(proposta); // trajeto com o novo itinerario validado, proposta passa a ter itinerario antigo
    mascaraOcupacao_ = mascaraProposta; // atualiza mascara para corresponder ao novo itinerario
    return true;
}

bool Aeronave::removerVoo() {
    return !trajeto_.empty() && removerVoo(trajeto_.size() - 1); //chama o metodo sobrecarregado na ultima posicao
}

bool Aeronave::removerVoo(std::size_t posicao) {
    if (posicao >= trajeto_.size())
        return false;

    auto proposta = trajeto_;
    proposta.erase(proposta.begin() + static_cast<std::ptrdiff_t>(posicao));
    MASCARA_OCUPACAO mascaraProposta;
    if (!recalcularMascara(proposta, mascaraProposta))
        return false;

    trajeto_.swap(proposta);
    mascaraOcupacao_ = mascaraProposta;
    return true;
}

void Aeronave::limpar() noexcept {
    trajeto_.clear();
    mascaraOcupacao_.reset();
}

bool Aeronave::operator==(const Aeronave& outra) const noexcept {
    // considera iguais (por operador ==) duas aeronaves com mesma origemInicial e mesmo trajeto 
    // (este ultimo, considerando seu proprio operador (de TRECHO) == -> default, 
    // comparacao dos atributos, um a um)
    return origemInicial_ == outra.origemInicial_ && trajeto_ == outra.trajeto_;
}

bool Aeronave::operator<(const Aeronave& outra) const noexcept {
// Comparacao lexicografica: para comparar dois vetores, 
// o mecanismo examina seus elementos na ordem em que aparecem.
// Todos os elementos sao comparados 1 a 1 ate que se encontrem 2
// diferentes. Nesse momento, a comparacao do vetor eh determinada
// pela comparacao dos dois elementos
    if (origemInicial_ != outra.origemInicial_)
        return origemInicial_ < outra.origemInicial_;

    return std::lexicographical_compare(
        trajeto_.begin(),
        trajeto_.end(),
        outra.trajeto_.begin(),
        outra.trajeto_.end(),
        [](const TRECHO& a, const TRECHO& b) noexcept {
            if (a.destino != b.destino)
                return a.destino < b.destino;

            return a.idxPartida < b.idxPartida;
        }
    );
}

} // namespace flight_planner

namespace std {

std::size_t hash<flight_planner::Aeronave>::operator()(
    const flight_planner::Aeronave& a
) const noexcept
{
    std::size_t seed = std::hash<unsigned int>{}(
        static_cast<unsigned int>(a.getOrigemInicial())
    );

    const auto combine = [&seed](std::size_t value) noexcept {
        seed ^= value
                + static_cast<std::size_t>(0x9e3779b97f4a7c15ULL)
                + (seed << 6)
                + (seed >> 2);
    };

    for (const auto& trecho : a.getTrajeto()) {
        combine(std::hash<unsigned int>{}(
            static_cast<unsigned int>(trecho.destino)
        ));

        combine(std::hash<unsigned int>{}(trecho.idxPartida));
    }

    return seed;
}

} // namespace std
