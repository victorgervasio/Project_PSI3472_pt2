#include "GeradorPlano.h"
#include "AvaliadorPlano.h"
#include <cstdint>
#include <cstdlib>
#include <fstream>
#include <filesystem>
#include <iostream>
#include <random>
namespace fs = std::filesystem;
namespace fp = flight_planner;
int main(int argc, char** argv) {
    std::uint64_t semente = argc > 1 ? std::stoull(argv[1]) : 42;
    fs::path pasta = argc > 2 ? fs::path(argv[2]) : fs::path("results");
    std::mt19937_64 gerador{semente};
    auto cromossomo = fp::gerarPlanoAleatorio(gerador);
    auto resultado = fp::avaliarPlano(cromossomo);
    fs::create_directories(pasta);
    std::ofstream av(pasta/"TAB_AV.csv"); fp::exportarTabAV(resultado,av);
    std::ofstream ap(pasta/"TAB_AP.csv"); fp::exportarTabAP(resultado,ap);
    std::ofstream pv(pasta/"TAB_PV.csv"); fp::exportarTabPV(resultado,pv);
    std::ofstream mv(pasta/"TAB_MV.csv"); fp::exportarTabMV(resultado,mv);
    std::ofstream res(pasta/"resumo.csv"); fp::exportarResumo(resultado,res);
    std::cout << "semente," << semente << '\n';
    fp::exportarResumo(resultado,std::cout);
}
