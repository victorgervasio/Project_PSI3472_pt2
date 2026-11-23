#include "GAPlanejamento.h"

#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <stdexcept>
#include <string>

namespace fs = std::filesystem;
namespace fp = flight_planner;

int main(int argc, char** argv) {
    try {
        const int populacao = argc > 1 ? std::stoi(argv[1]) : 64;
        const int geracoes = argc > 2 ? std::stoi(argv[2]) : 150;
        const std::uint64_t semente = argc > 3 ? std::stoull(argv[3]) : 42;
        const char* pastaVariavelAmbiente = std::getenv("FLIGHT_PLANNER_RESULTS_DIR");
        const fs::path resultados = argc > 4 ? fs::path(argv[4]) :
            (pastaVariavelAmbiente ? fs::path(pastaVariavelAmbiente) : fs::path("results"));
        if (populacao < 2 || geracoes < 1)
            throw std::invalid_argument("populacao >=2 e geracoes >=1");

        // semente depois da configuracao das threads, conforme docs da gapp
        gapp::execution_threads(1);
        gapp::rng::prng.seed(semente);

        fp::PlanejamentoGA ga{static_cast<std::size_t>(populacao)};
        ga.algorithm(gapp::algorithm::SingleObjective{
            gapp::selection::Tournament{}, gapp::replacement::Elitism{4}
        });
        ga.crossover_method(fp::CruzamentoAeronaves{0.85});
        ga.mutation_method(fp::MutacaoAeronaves{0.025});
        ga.max_gen(static_cast<std::size_t>(geracoes));
        ga.stop_condition(gapp::stopping::FitnessBestStall{30});
        ga.track(gapp::metrics::FitnessMax{}, gapp::metrics::FitnessMean{});

        const auto solucoes = ga.solve(fp::FitnessPlano{});
        if (solucoes.empty()) throw std::runtime_error("GAPP nao retornou solucoes");
        const auto& melhor = solucoes.front();
        const auto resumo = fp::avaliarPlano(
            std::span<const fp::Aeronave>{melhor.chromosome}, 11);

        fs::create_directories(resultados);
        {
            std::ofstream arquivo(resultados / "TAB_AV.csv");
            if (!arquivo) throw std::runtime_error("falha ao criar TAB_AV.csv");
            fp::exportarTabAV(resumo,arquivo);
        }
        {
            std::ofstream arquivo(resultados / "TAB_AP.csv");
            if (!arquivo) throw std::runtime_error("falha ao criar TAB_AP.csv");
            fp::exportarTabAP(resumo,arquivo);
        }
        {
            std::ofstream arquivo(resultados / "TAB_PV.csv");
            if (!arquivo) throw std::runtime_error("falha ao criar TAB_PV.csv");
            fp::exportarTabPV(resumo,arquivo);
        }
        {
            std::ofstream arquivo(resultados / "TAB_MV.csv");
            if (!arquivo) throw std::runtime_error("falha ao criar TAB_MV.csv");
            fp::exportarTabMV(resumo,arquivo);
        }
        if (argc > 5 && std::string(argv[5]) == "individual") {
            std::ofstream arquivo(resultados / "TAB_AP_individual.csv");
            if (!arquivo) throw std::runtime_error("falha ao criar TAB_AP_individual.csv");
            fp::exportarTabAPIndividual(resumo,arquivo);
        }
        {
            std::ofstream arquivo(resultados / "resumo.csv");
            if (!arquivo) throw std::runtime_error("falha ao criar resumo.csv");
            fp::exportarResumo(resumo,arquivo);
        }
        {
            std::ofstream arquivo(resultados / "evolucao.csv");
            if (!arquivo) throw std::runtime_error("falha ao criar evolucao.csv");
            arquivo << std::setprecision(15);
            arquivo << "geracao,fitness_max,fitness_medio\n";
            const auto& best = ga.get_metric<gapp::metrics::FitnessMax>();
            const auto& mean = ga.get_metric<gapp::metrics::FitnessMean>();
            for (std::size_t i = 0; i < best.size() && i < mean.size(); ++i)
                arquivo << (i+1) << ',' << best[i][0] << ',' << mean[i][0] << '\n';
        }
        fp::exportarResumo(resumo,std::cout);
        std::cout << "fitness," << std::setprecision(12) << melhor.fitness[0] << '\n'
                  << "geracoes_executadas," << ga.generation_cntr() << '\n'
                  << "pasta_resultados," << resultados << '\n';
        return EXIT_SUCCESS;
    } catch (const std::exception& e) {
        std::cerr << "Erro: " << e.what() << '\n';
        return EXIT_FAILURE;
    }
}
