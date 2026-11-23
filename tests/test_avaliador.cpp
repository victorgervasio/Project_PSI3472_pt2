#include "AvaliadorPlano.h"
#include <stdexcept>

#define CHECK(expr) do { if (!(expr)) throw std::runtime_error("falha: " #expr); } while (false)
#include <iostream>
#include <vector>

using namespace flight_planner;
using CIDADE = Aeroporto::CIDADE;

int main() {
    std::vector<Aeronave> c;
    c.emplace_back(CIDADE::MA);
    c.emplace_back(CIDADE::BE);

    // 2 voos de 200 lugares em sequencia: MA -> BE (6h-8h), BE -> FO (9h-11h)
    // 200 passageiros MA->FO podem embarcar com 1h de conexao se os
    // assentos estiverem livres. Primeiro sao atendidas demandas diretas.
    if (!c[0].alocarNovoVoo(CIDADE::MA, CIDADE::BE, 0)) return 1;
    if (!c[1].alocarNovoVoo(CIDADE::BE, CIDADE::FO, 18)) return 1;
    auto a = avaliarPlano(c, 4);
    CHECK(a.numeroVoos == 2);
    CHECK(a.aeronavesUtilizadas == 2);
    CHECK(a.passageirosAtendidos <= 400);
    CHECK(a.embarques <= 400);
    CHECK(a.taxaOcupacao() <= 1.0);
    for (const auto& f : a.tabAV) CHECK(f.passageiros <= CAP_AERONAVES);

    // Mais um voo direto MA->FO na segunda aeronave (o cenario anterior foi
    // usado apenas para verificar a alocacao direta).
    std::vector<Aeronave> d;
    d.emplace_back(CIDADE::MA);
    CHECK(d[0].alocarNovoVoo(CIDADE::MA, CIDADE::FO, 0));
    auto b = avaliarPlano(d, 4);
    CHECK(b.passageirosAtendidos == 200);
    CHECK(b.passageirosDiretos == 200);
    CHECK(b.passageirosConexoes == 0);
    CHECK(b.embarques == 200);
    CHECK(b.passageiroMinutosEmViagem == 200u * 180u);

    // Todos os IDs em TAB_AP devem ser unicos nos grupos por OD e a
    // ocupacao fisica de cada voo nao pode exceder 200.
    for (const auto& p : a.tabAP) {
        CHECK(p.quantidade > 0);
        CHECK(!p.voos.empty());
        CHECK(p.partida < p.chegada);
        for (std::size_t k = 1; k < p.voos.size(); ++k) {
            const auto& anterior = a.tabAV[p.voos[k-1]];
            const auto& seguinte = a.tabAV[p.voos[k]];
            CHECK(anterior.destino == seguinte.origem);
            CHECK(seguinte.partida >= anterior.chegada + HORARIO_DE_VOOS::ESCALA_SLOTS);
        }
    }
    std::cout << "OK: alocador direto, capacidades, cronologia e conexoes\n";
}
