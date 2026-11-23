#include "AvaliadorPlano.h"
#include "GeradorPlano.h"
#include <array>
#include <iostream>
#include <random>
#include <stdexcept>
#include <vector>

#define CHECK(x) do { if (!(x)) throw std::runtime_error("falha: " #x); } while (false)
using namespace flight_planner;

int main() {
    for (std::uint64_t seed=1; seed<=30; ++seed) {
        std::mt19937_64 rng(seed);
        auto genes = gerarPlanoAleatorio(rng);
        CHECK(genes.size()==NUM_AERONAVES);
        const auto r=avaliarPlano(genes);
        CHECK(r.passageirosAtendidos<=TOTAL_PASSAGEIROS);
        CHECK(r.passageirosDiretos+r.passageirosConexoes==r.passageirosAtendidos);
        CHECK(r.embarques<=r.numeroVoos*CAP_AERONAVES);
        for(const auto& f:r.tabAV) {
            CHECK(f.passageiros<=CAP_AERONAVES);
            CHECK(f.partida<f.chegada);
            CHECK(HORARIO_DE_VOOS::partidaValida(f.partida));
        }
        std::array<std::array<unsigned int,NUM_AEROPORTOS>,NUM_AEROPORTOS> atendidos{};
        unsigned int total=0;
        for(const auto& p:r.tabAP) {
            CHECK(p.quantidade>0);
            CHECK(p.voos.size()>=1 && p.voos.size()<=11);
            auto o=static_cast<std::size_t>(p.origem);
            auto d=static_cast<std::size_t>(p.destino);
            atendidos[o][d]+=p.quantidade;
            total+=p.quantidade;
            for(std::size_t i=0;i<p.voos.size();++i) {
                CHECK(p.voos[i]<r.tabAV.size());
                if(i==0) CHECK(r.tabAV[p.voos[i]].origem==p.origem);
                if(i+1==p.voos.size()) CHECK(r.tabAV[p.voos[i]].destino==p.destino);
                if(i) {
                    const auto& anterior=r.tabAV[p.voos[i-1]];
                    const auto& prox=r.tabAV[p.voos[i]];
                    CHECK(anterior.destino==prox.origem);
                    CHECK(prox.partida>=anterior.chegada+HORARIO_DE_VOOS::ESCALA_SLOTS);
                }
            }
        }
        CHECK(total==r.passageirosAtendidos);
        for(std::size_t o=0;o<NUM_AEROPORTOS;++o)
            for(std::size_t d=0;d<NUM_AEROPORTOS;++d)
                CHECK(atendidos[o][d]+r.demandaNaoAtendida[o][d]==TAB_OD[o][d]*UNIDADE_TAB_OD);

        // Mutar algumas aeronaves; estado valido deve persistir.
        for(int j=0;j<100;++j)
            mutarAeronave(genes[static_cast<std::size_t>(j)%genes.size()],rng);
        const auto depois=avaliarPlano(genes);
        CHECK(depois.passageirosAtendidos<=TOTAL_PASSAGEIROS);
    }
    std::cout<<"OK: 30 sementes, integralidade por OD, 200 assentos, conexoes e mutacoes\n";
}
