#include "AvaliadorPlano.h"
#include <stdexcept>

#define CHECK(expr) do { if (!(expr)) throw std::runtime_error("falha: " #expr); } while (false)
#include <iostream>
#include <vector>
using namespace flight_planner;
using CIDADE = Aeroporto::CIDADE;

int main() {
    std::vector<Aeronave> aeronaves;
    // MA->BE 800 passageiros: 5*200 assentos, sobram 200.
    for (int i=0;i<5;++i) {
        aeronaves.emplace_back(CIDADE::MA);
        if (!aeronaves.back().alocarNovoVoo(CIDADE::MA, CIDADE::BE, 0)) return 1;
    }
    // BE->FO 1100 passageiros: 6*200 assentos, sobram 100.
    // MA->BE chega 08h e BE->FO parte 09h: exatamente uma hora de espera.
    for (int i=0;i<6;++i) {
        aeronaves.emplace_back(CIDADE::BE);
        if (!aeronaves.back().alocarNovoVoo(CIDADE::BE, CIDADE::FO, 18)) return 1;
    }
    const auto resultado = avaliarPlano(aeronaves, 4);
    CHECK(resultado.numeroVoos == 11);
    CHECK(resultado.passageirosDiretos == 1900);
    CHECK(resultado.passageirosConexoes == 100);
    CHECK(resultado.passageirosAtendidos == 2000);
    CHECK(resultado.embarques == 2100);
    CHECK(resultado.taxaOcupacao() <= 1.0);
    bool encontrou = false;
    for (const auto& p : resultado.tabAP) {
        if (p.origem == CIDADE::MA && p.destino == CIDADE::FO) {
            CHECK(p.voos.size()==2);
            CHECK(p.partida == 0 && p.chegada == 30);
            CHECK(p.quantidade == 100);
            encontrou = true;
        }
    }
    CHECK(encontrou);
    std::cout << "OK: alocacao de 100 passageiros em conexao com 60 min exatos\n";
}
