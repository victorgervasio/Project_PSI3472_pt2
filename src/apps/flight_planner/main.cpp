#include "GAPlanejamento.h"

#include <algorithm>
#include <chrono>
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
        const int geracoes = argc > 2 ? std::stoi(argv[2]) : 200;
        const std::uint64_t semente = argc > 3 ? std::stoull(argv[3]) : 42;
        const char* pastaVariavelAmbiente = std::getenv("FLIGHT_PLANNER_RESULTS_DIR");
        const fs::path resultados = argc > 4 ? fs::path(argv[4]) :
            (pastaVariavelAmbiente ? fs::path(pastaVariavelAmbiente) : fs::path("results"));
        if (populacao < 2 || geracoes < 1)
            throw std::invalid_argument("populacao >=2 e geracoes >=1");

        // Called six times by scripts/run_all_fitness.py (each in its own process).
        // No separate executable or CMake target is needed for each criterion.
        fp::CriterioFitness criterio =
            fp::CriterioFitness::PASSAGEIROS__TEMPO_PASSAGEIRO;
        bool criterioDefinido = false;
        bool exportacaoIndividual = false;
        for (int i = 5; i < argc; ++i) {
            const std::string arg{argv[i]};
            if (arg == "individual") {
                exportacaoIndividual = true;
                continue;
            }
            std::string texto;
            if (arg.rfind("--fitness=", 0) == 0) {
                texto = arg.substr(std::string("--fitness=").size());
            } else if (arg == "--fitness" && i + 1 < argc) {
                texto = argv[++i];
            } else {
                throw std::invalid_argument("argumento desconhecido: " + arg);
            }
            if (criterioDefinido || !fp::interpretarCriterioFitness(texto, criterio))
                throw std::invalid_argument("criterio de fitness invalido ou repetido: " + texto);
            criterioDefinido = true;
        }
        std::cout << "criterio_id," << static_cast<unsigned>(criterio) << '\n'
                  << "criterio_nome," << fp::nomeCriterioFitness(criterio) << '\n';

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
        //ga.stop_condition(gapp::stopping::FitnessBestStall{50});
        ga.track(gapp::metrics::FitnessMax{}, gapp::metrics::FitnessMean{});

        constexpr int LARGURA = 40;
        const auto inicio = std::chrono::steady_clock::now();
        ga.on_generation_end([&](const gapp::GaInfo& info) {
            const std::size_t total = info.max_gen();
            const std::size_t gen = std::min<std::size_t>(info.generation_cntr() + 1, total);
            const double frac = total ? static_cast<double>(gen) / total : 1.0;
            const int cheios = static_cast<int>(frac * LARGURA);

            const auto& matriz = info.fitness_matrix();
            double melhor = matriz.front()[0];
            for (const auto& f : matriz) melhor = std::max(melhor, f[0]);

            const double seg = std::chrono::duration<double>(
                std::chrono::steady_clock::now() - inicio).count();
            const double eta = gen > 0
                ? seg * (static_cast<double>(total) - gen) / static_cast<double>(gen)
                : 0.0;

            std::cout << '\r' << '[';
            for (int i = 0; i < LARGURA; ++i)
                std::cout << (i < cheios ? '#' : '.');
            std::cout << "] " << std::setw(3) << static_cast<int>(frac * 100) << '%'
                      << "  gen " << std::setw(4) << gen << '/' << total
                      << "  fitness " << std::setprecision(9) << melhor
                      << "  " << std::setprecision(1) << seg << 's'
                      << "  ETA " << std::setprecision(1) << eta << 's'
                      << std::flush;
        });

        const auto solucoes = ga.solve(fp::FitnessPlano{criterio});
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
        if (exportacaoIndividual) {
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
        std::cout << std::defaultfloat << std::setprecision(6) << '\n';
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
