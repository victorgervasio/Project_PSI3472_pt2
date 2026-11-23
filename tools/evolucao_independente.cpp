// Protótipo evolutivo AUTONOMO para verificacao sem gapp instalada.
// O programa de producao com GAPP está em src/apps/flight_planner/main.cpp.
#include "GeradorPlano.h"
#include "AvaliadorPlano.h"
#include <algorithm>
#include <cstdint>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <iomanip>
#include <random>
#include <vector>
#include <utility>
#include <numeric>

namespace fs=std::filesystem;
namespace fp=flight_planner;
struct Individuo {std::vector<fp::Aeronave> genes; double f{};};

double fit(const fp::AvaliacaoPlano& a) {
  return a.passageirosAtendidos == 0 ? 0.0 :
     static_cast<double>(a.passageirosAtendidos) - 0.4*a.tempoMedioViagemMinutos()/1260.0;
}
Individuo novo(std::mt19937_64& rng) {
  Individuo x; x.genes = fp::gerarPlanoAleatorio(rng); x.f=fit(fp::avaliarPlano(x.genes)); return x;
}
int ri(std::mt19937_64& rng,int l,int h) {return std::uniform_int_distribution<int>(l,h)(rng);}
double rr(std::mt19937_64& rng) {return std::uniform_real_distribution<double>(0,1)(rng);}
int main(int argc,char**argv) {
  const int populacao = argc>1?std::stoi(argv[1]):64;
  const int geracoes = argc>2?std::stoi(argv[2]):50;
  const std::uint64_t semente=argc>3?std::stoull(argv[3]):42;
  const fs::path pasta=argc>4?fs::path(argv[4]):fs::path("results/offline");
  if (populacao<4||geracoes<1) return 1;
  std::mt19937_64 rng(semente);
  std::vector<Individuo> pop;
  for(int i=0;i<populacao;++i) pop.push_back(novo(rng));
  fs::create_directories(pasta);
  std::ofstream hist(pasta/"evolucao.csv"); hist<<std::setprecision(15)<<"geracao,fitness_max,fitness_medio\n";
  auto ordenar=[](auto&pop){std::sort(pop.begin(),pop.end(),[](const auto&a,const auto&b){return a.f>b.f;});};
  ordenar(pop);
  auto torneio=[&]() ->const Individuo& {
    int best=ri(rng,0,populacao-1);
    for(int i=0;i<2;++i) {const int j=ri(rng,0,populacao-1);if(pop[j].f>pop[best].f)best=j;}
    return pop[best];
  };
  for(int gen=0;gen<geracoes;++gen) {
    ordenar(pop);
    const double media=std::accumulate(pop.begin(),pop.end(),0.0,[](double x,const auto&c){return x+c.f;})/pop.size();
    hist<<(gen+1)<<','<<pop.front().f<<','<<media<<'\n';
    if (gen+1==geracoes) break;
    std::vector<Individuo> prox;
    for(int elite=0;elite<4;++elite)prox.push_back(pop[elite]);
    while(static_cast<int>(prox.size())<populacao) {
      auto x=torneio().genes; auto y=torneio().genes;
      if(rr(rng)<0.85) {
        const int corte=ri(rng,1,fp::NUM_AERONAVES-1);
        for(int i=corte;i<static_cast<int>(fp::NUM_AERONAVES);++i)
          std::swap(x[i],y[i]);
      }
      for(auto&g:x)if(rr(rng)<0.025) fp::mutarAeronave(g,rng);
      for(auto&g:y)if(rr(rng)<0.025) fp::mutarAeronave(g,rng);
      auto a=fp::avaliarPlano(x);
      prox.push_back({std::move(x),fit(a)});
      if(static_cast<int>(prox.size())<populacao) {
        auto b=fp::avaliarPlano(y);
        prox.push_back({std::move(y),fit(b)});
      }
    }
    pop=std::move(prox);
  }
  ordenar(pop);
  auto a=fp::avaliarPlano(pop.front().genes);
  std::ofstream av(pasta/"TAB_AV.csv"); fp::exportarTabAV(a,av);
  std::ofstream ap(pasta/"TAB_AP.csv"); fp::exportarTabAP(a,ap);
  std::ofstream pv(pasta/"TAB_PV.csv"); fp::exportarTabPV(a,pv);
  std::ofstream mv(pasta/"TAB_MV.csv"); fp::exportarTabMV(a,mv);
  std::ofstream res(pasta/"resumo.csv"); fp::exportarResumo(a,res);
  fp::exportarResumo(a,std::cout);
  std::cout<<std::setprecision(15)<<"melhor_fitness,"<<pop.front().f<<"\n";
}
