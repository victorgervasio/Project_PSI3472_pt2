#include "param.h"
#include "Aeroporto.h"
#include "Aeronave.h"
#include "PlanoDeVoos.h"
#include <cassert>
#include <iostream>
#include <type_traits>
#include <utility>
#include <vector>
#include <stdexcept>

using namespace flight_planner;
using CIDADE = Aeroporto::CIDADE;

//assertions em tempo de compilacao
static_assert(NUM_AERONAVES == 400); // enunciado
static_assert(HORARIO_DE_VOOS::MAX_SLOTS == 127); // enunciado (implicitamente, ver param.h)
static_assert(MAX_SLOTS_OCUPACAO == 126); // enunciado (implicitamente, ver param.h)
static_assert(MAX_TV_SLOTS == 36); // enunciado (implicitamente, ver param.h)
static_assert(TOTAL_PASSAGEIROS == 242000); // enunciado (implicitamente, ver param.h)
static_assert(std::is_copy_constructible_v<Aeronave>); // gapp
static_assert(std::is_copy_assignable_v<Aeronave>); // gapp
static_assert(std::is_move_constructible_v<Aeronave>); // gapp
static_assert(std::is_default_constructible_v<Aeronave>); // construcao padrao disponivel para inicializacao de genes
static_assert(std::is_move_assignable_v<Aeronave>); // gapp

int main() {
    Aeronave a{CIDADE::MA};

    // assertions em tempo de execucao
    assert(a.getOrigemInicial() == CIDADE::MA); // origem inicial fornecida no construtor
    assert(a.getLocalAtual() == CIDADE::MA); // sem voos, a aeronave permanece na origem inicial
    assert(!a.getUltimaChegada().has_value()); // padrao: std::nullopt
    assert(a.getTrajeto().empty()); // padrao
    assert(a.getMascaraOcupacao().none()); // padrao: 00..0

    assert(a.alocarNovoVoo(CIDADE::MA, CIDADE::BE, 0)); // MA(0) -> BE(1), 06:00; gene = origem MA, trajeto {(BE,0)}
    assert(a.getUltimaChegada() == 12); // duracao trecho (ver TAB_TV) eh 120 min. duracao discretizada 12. instante de chegada discretizado 0 + 12 = 12.
    assert(!a.isDisponivelParaVoo(CIDADE::FO, CIDADE::NA, 12)); // origem incorreta (ultimo destino foi CIDADE::BE)
    assert(!a.alocarNovoVoo(CIDADE::BE, CIDADE::FO, 6)); // antes da chegada (duracao voo anterior discretizada eh 12. instante de partida do novo voo n pode ser 6).
    assert(a.alocarNovoVoo(CIDADE::BE, CIDADE::FO, 12)); // partida imediatamente na chegada anterior: permitida para a aeronave
                                                         // os 60 min de espera aplicam-se a passageiros em conexao, nao obrigatoriamente a aeronaves
    assert(a.getUltimaChegada() == 24);
    assert(a.getMascaraOcupacao().count() == 24);
    assert(a.getLocalAtual() == CIDADE::FO);
    assert(a.getTrajeto().size() == 2);
    bool invalidRoute = false;
    try { (void)a.alocarNovoVoo(CIDADE::FO, CIDADE::FO, 24); } // invalido, origem == destino
    catch (const std::out_of_range&) { invalidRoute = true; }
    assert(invalidRoute);

    Aeronave b = a;
    assert(b == a); // verifica Aeronave::operator== sobrecarregado
    assert(b.removerVoo());
    assert(b.getMascaraOcupacao().count() == 12); // std::bitset<N>::count() -> conta numero de bits 1
    assert(a.getMascaraOcupacao().count() == 24); // copia independente
    assert(!(b == a));
    assert(b.getLocalAtual() == CIDADE::BE);
    assert(b.removerVoo());
    assert(!b.removerVoo());
    assert(b.getMascaraOcupacao().none());
    assert(b.getLocalAtual() == CIDADE::MA);

    // Insercao e remocao em posicao arbitraria do gene (revalidacao do itinerario inteiro).
    Aeronave d{CIDADE::MA};
    assert(d.alocarNovoVoo(CIDADE::MA, CIDADE::BE, 0)); // MA -> BE, chegada no indice 12
    assert(d.alocarNovoVoo(CIDADE::BE, CIDADE::FO, 36)); // BE -> FO, partida 12:00
    assert(d.alocarNovoVoo(CIDADE::FO, CIDADE::NA, 60)); // FO -> NA, partida 16:00
    assert(d.isDisponivelParaVoo(1, CIDADE::BE, CIDADE::MA, 12)); // insere na posicao 1
    assert(d.alocarNovoVoo(1, CIDADE::BE, CIDADE::MA, 12)); // rota posterior passa a ser MA -> FO
    assert(d.getTrajeto().size() == 4);
    assert((d.getTrajeto()[1] == TRECHO{CIDADE::MA, 12}));
    assert(d.getUltimaChegada() == 66);
    assert(d.removerVoo(1)); // remove voo intermediario e reconstroi a mascara
    assert(d.getTrajeto().size() == 3);
    assert((d.getTrajeto()[1] == TRECHO{CIDADE::FO, 36}));
    assert(d.getUltimaChegada() == 66);

    // Remocao que deixa os voos seguintes inviaveis deve ser rejeitada, sem alterar o gene.
    Aeronave e{CIDADE::MA};
    assert(e.alocarNovoVoo(CIDADE::MA, CIDADE::BE, 0));
    assert(e.alocarNovoVoo(CIDADE::BE, CIDADE::FO, 12));
    assert(e.alocarNovoVoo(CIDADE::FO, CIDADE::NA, 24));
    const Aeronave original = e;
    assert(!e.removerVoo(0)); // MA -> FO a partir de 08:00 chegaria depois da partida seguinte
    assert(e == original); // falha preserva trajetos e mascara
    assert(e.getMascaraOcupacao() == original.getMascaraOcupacao());

    std::vector<Aeronave> cromossomo;
    cromossomo.reserve(NUM_AERONAVES);
    for (std::size_t i=0; i<NUM_AERONAVES; ++i)
        cromossomo.emplace_back(CIDADE::MA); // equivalente a: cromossomo.push_back(Aeronave{CIDADE::MA});
    PlanoDeVoos plano{cromossomo};
    assert(plano.getOcupacao().size() == NUM_AERONAVES);
    assert(plano.alocarNovoVoo(399, CIDADE::MA, CIDADE::BE, 90));
    assert(cromossomo[399].getUltimaChegada() == 102);
    assert(plano.isDisponivelParaVoo(398, CIDADE::MA, CIDADE::BE, 90));
    assert(plano.getOcupacao()[399].getMascaraOcupacao().count() == 12);
    // Sobrecargas de PlanoDeVoos: insercao e remocao em posicao arbitraria do gene.
    assert(plano.isDisponivelParaVoo(399, 0, CIDADE::MA, CIDADE::FO, 0));
    assert(plano.alocarNovoVoo(399, 0, CIDADE::MA, CIDADE::FO, 0));
    assert(cromossomo[399].getTrajeto().size() == 2);
    assert(cromossomo[399].getMascaraOcupacao().count() == 30);
    assert(plano.removerVoo(399, 0));
    assert(cromossomo[399].getTrajeto().size() == 1);
    assert(cromossomo[399].getMascaraOcupacao().count() == 12);
    const PlanoDeVoos& constPlano = plano;
    assert(constPlano.getOcupacao()[399].getUltimaChegada() == 102);
    plano.limpar();
    assert(cromossomo[399].getMascaraOcupacao().none());

    // Voo extremo 21 -> 03 do dia seguinte, contagem de 36 intervalos.
    Aeronave c{CIDADE::MA};
    assert(c.alocarNovoVoo(CIDADE::MA, CIDADE::FL, 90));
    assert(c.getUltimaChegada() == 126);
    assert(c.getMascaraOcupacao().count() == 36);
    assert(c.getMascaraOcupacao().test(125));
    assert(!c.getMascaraOcupacao().test(89));

    unsigned int h, m, dia;
    HORARIO_DE_VOOS::toHorario(126, h, m, dia);
    assert(h == 3 && m == 0 && dia == 1);
    std::cout << "OK: 400 genes, itinerarios, insercoes, remocoes, mascaras, copias, horarios e visao de plano\n";
}

