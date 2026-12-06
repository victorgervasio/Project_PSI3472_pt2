#include "AvaliadorPlano.h"

#include <algorithm>
#include <array>
#include <limits>
#include <numeric>
#include <ostream>
#include <stdexcept>
#include <utility>

namespace flight_planner {
namespace {

constexpr std::size_t N = NUM_AEROPORTOS;
constexpr std::size_t T = HORARIO_DE_VOOS::MAX_SLOTS;
constexpr std::size_t INVALIDO = std::numeric_limits<std::size_t>::max();
// no maximo 12 decolagens por aeroporto em cada hora (06:00 .. 21:00)
constexpr unsigned int MAX_PARTIDAS_POR_AEROPORTO_HORA = 12;
constexpr std::size_t HORAS_DE_PARTIDA =
    HORARIO_DE_VOOS::HORA_FINAL_PARTIDA - HORARIO_DE_VOOS::HORA_INICIAL + 1;

std::size_t indice(Aeroporto::CIDADE cidade) noexcept {
    return static_cast<std::size_t>(cidade);
}

struct Estado {
    int primeiraPartida = -1;
    int chegadaAnterior = -1;
    std::size_t voo = INVALIDO;
};
using Camada = std::array<std::array<Estado, T>, N>;
using Indices = std::array<std::array<int, T>, N>;

// Encontra caminho no grafo aciclico de voos disponiveis. A pesquisa e
// lexicografica: menor numero de trechos; entre esses, menor duracao total
// desde a primeira partida ate a chegada final (inclui tempo em conexoes).
std::vector<std::size_t> melhorCaminho(
    const std::vector<VooProgramado>& voos,
    const std::vector<unsigned int>& assentosLivres,
    std::size_t origem, std::size_t destino, unsigned int maxTrechos)
{
    std::vector<Camada> camadas(maxTrechos + 1);

    for (unsigned int k = 1; k <= maxTrechos; ++k) {
        auto& atual = camadas[k];
        Indices melhorAnterior{};

        if (k > 1) {
            // Prefixo temporal: melhor estado que ja chegou ao aeroporto
            // ate o instante limite, priorizando primeira partida mais tardia.
            const Camada& anterior = camadas[k - 1];
            for (std::size_t c = 0; c < N; ++c) {
                int melhor = -1;
                for (std::size_t t = 0; t < T; ++t) {
                    if (anterior[c][t].primeiraPartida >= 0 &&
                        (melhor < 0 || anterior[c][t].primeiraPartida >
                                            anterior[c][static_cast<std::size_t>(melhor)].primeiraPartida)) {
                        melhor = static_cast<int>(t);
                    }
                    melhorAnterior[c][t] = melhor;
                }
            }
        }

        for (std::size_t i = 0; i < voos.size(); ++i) {
            if (assentosLivres[i] == 0) continue;
            const auto& f = voos[i];
            const std::size_t org = indice(f.origem);
            const std::size_t dst = indice(f.destino);
            int inicio = -1;
            int chegadaAnterior = -1;

            if (k == 1) {
                if (org != origem) continue;
                inicio = static_cast<int>(f.partida);
            } else {
                const int limite = static_cast<int>(f.partida) -
                                   static_cast<int>(HORARIO_DE_VOOS::ESCALA_SLOTS);
                if (limite < 0) continue;
                chegadaAnterior = melhorAnterior[org][static_cast<std::size_t>(limite)];
                if (chegadaAnterior < 0) continue;
                inicio = camadas[k - 1][org][static_cast<std::size_t>(chegadaAnterior)].primeiraPartida;
            }

            Estado& candidato = atual[dst][f.chegada];
            if (inicio > candidato.primeiraPartida) {
                candidato = Estado{inicio, chegadaAnterior, i};
            }
        }

        int melhorChegada = -1;
        int menorTempo = std::numeric_limits<int>::max();
        for (std::size_t t = 0; t < T; ++t) {
            const Estado& e = atual[destino][t];
            if (e.primeiraPartida < 0) continue;
            int duracao = static_cast<int>(t) - e.primeiraPartida;
            if (duracao < menorTempo ||
                (duracao == menorTempo &&
                 (melhorChegada < 0 || static_cast<int>(t) < melhorChegada))) {
                menorTempo = duracao;
                melhorChegada = static_cast<int>(t);
            }
        }

        if (melhorChegada >= 0) {
            std::vector<std::size_t> rota(k);
            std::size_t cidade = destino;
            int chegada = melhorChegada;
            for (unsigned int etapa = k; etapa > 0; --etapa) {
                const Estado& e = camadas[etapa][cidade][static_cast<std::size_t>(chegada)];
                rota[etapa - 1] = e.voo;
                cidade = indice(voos[e.voo].origem);
                chegada = e.chegadaAnterior;
            }
            return rota;
        }
    }
    return {};
}

} // namespace

double AvaliacaoPlano::taxaAtendimento() const noexcept {
    return static_cast<double>(passageirosAtendidos)/TOTAL_PASSAGEIROS;
}

double AvaliacaoPlano::taxaOcupacao() const noexcept {
    return numeroVoos == 0 ? 0.0 :
        static_cast<double>(embarques)/(CAP_AERONAVES * numeroVoos);
}

double AvaliacaoPlano::tempoMedioViagemMinutos() const noexcept {
    // tempo medio de viagem em minutos (por passageiro)
    return passageirosAtendidos == 0 ? 0.0 :
        static_cast<double>(passageiroMinutosEmViagem)/passageirosAtendidos;
}

double AvaliacaoPlano::tempoMedioViagemMinutosPorAeronave() const noexcept {
    // tempo medio de viagem em minutos (por aeronave)
    return passageirosAtendidos == 0 ? 0.0 :
        static_cast<double>(aeronaveMinutosEmVoo)/aeronavesUtilizadas;
}

AvaliacaoPlano avaliarPlano(std::span<const Aeronave> aeronaves, unsigned int maxTrechos) {
    if (aeronaves.size() > NUM_AERONAVES)
        throw std::invalid_argument("numero de aeronaves excede 400");
    if (maxTrechos == 0 || maxTrechos > 11)
        throw std::invalid_argument("maxTrechos deve estar em [1,11]");

    AvaliacaoPlano resultado;
    MatrizDemanda restante{};
    MatrizDemanda atendidosPorOD{};
    std::array<std::array<std::uint32_t,N>,N> primeiroIdOD{};
    // partidas validas sao horas cheias: indice 0..15 (idxPartida / SLOTS_POR_HORA).
    std::array<std::array<unsigned int, HORAS_DE_PARTIDA>, N> partidasPorHora{};
    std::uint32_t proximoId = 1;
    for (std::size_t o = 0; o < N; ++o) {
        for (std::size_t d = 0; d < N; ++d) {
            restante[o][d] = passageirosPrevistos(
                static_cast<Aeroporto::CIDADE>(o), static_cast<Aeroporto::CIDADE>(d));
            primeiroIdOD[o][d] = proximoId;
            proximoId += restante[o][d];
        }
    }

    // TAB_AV: a sequencia dos genes define aeronave, rota e horarios;
    // a ocupacao so e preenchida depois pela TAB_AP.
    for (std::size_t i = 0; i < aeronaves.size(); ++i) {
        const Aeronave& a = aeronaves[i];
        auto local = a.getOrigemInicial();
        unsigned int ultimaChegada = 0;
        if (!a.getTrajeto().empty()) ++resultado.aeronavesUtilizadas;

        for (std::size_t j = 0; j < a.getTrajeto().size(); ++j) {
            const TRECHO& trecho = a.getTrajeto()[j];
            const auto o = indice(local);
            const auto d = indice(trecho.destino);
            if (o >= N || d >= N || o == d ||
                !HORARIO_DE_VOOS::partidaValida(trecho.idxPartida) ||
                trecho.idxPartida < ultimaChegada)
                throw std::invalid_argument("gene contem trecho invalido");
            const unsigned int chegada = trecho.idxPartida + TAB_TV[o][d];
            if (chegada >= T)
                throw std::invalid_argument("gene contem chegada fora do horizonte");

            // Limite de decolagens: no maximo 6 aeronaves saindo do mesmo
            // aeroporto na mesma hora. Voos excedentes nao entram na TAB_AV
            // (nao oferecem assentos), mas a aeronave ainda os sobrevoa.
            const std::size_t hora = trecho.idxPartida /
                                     HORARIO_DE_VOOS::SLOTS_POR_HORA;
            if (partidasPorHora[o][hora] < MAX_PARTIDAS_POR_AEROPORTO_HORA) {
                ++partidasPorHora[o][hora];
                resultado.tabAV.push_back(VooProgramado{
                    0, i, j, local, trecho.destino, trecho.idxPartida, chegada, 0
                });
                resultado.aeronaveMinutosEmVoo +=
                    static_cast<std::uint64_t>(chegada - trecho.idxPartida) *
                    HORARIO_DE_VOOS::INTERVALO_MIN;
            }

            // atualiza mesmo para o voo ignorado: a aeronave voou o trecho.
            ultimaChegada = chegada;
            local = trecho.destino;
        }
    }

    // A ordem por partida viabiliza uma politica reprodutivel de alocacao.
    std::stable_sort(resultado.tabAV.begin(), resultado.tabAV.end(),
        [](const auto& x, const auto& y) {
            if (x.partida != y.partida) return x.partida < y.partida;
            if (x.aeronave != y.aeronave) return x.aeronave < y.aeronave;
            return x.indiceTrecho < y.indiceTrecho;
        });
    for (std::size_t i = 0; i < resultado.tabAV.size(); ++i)
        resultado.tabAV[i].id = i;
    resultado.numeroVoos = static_cast<unsigned int>(resultado.tabAV.size());
    std::vector<unsigned int> livres(resultado.tabAV.size(), CAP_AERONAVES);

    auto registrar = [&](std::size_t o, std::size_t d,
                         const std::vector<std::size_t>& rota, unsigned int quantidade) {
        if (rota.empty() || quantidade == 0) return;
        const auto& primeiro = resultado.tabAV[rota.front()];
        const auto& ultimo = resultado.tabAV[rota.back()];
        const unsigned int duracao = ultimo.chegada - primeiro.partida;
        unsigned int tempoEmVoo = 0;
        for (std::size_t id : rota) {
            auto& voo = resultado.tabAV[id];
            if (quantidade > livres[id]) throw std::logic_error("overbooking");
            livres[id] -= quantidade;
            voo.passageiros += quantidade;
            tempoEmVoo += voo.chegada - voo.partida;
        }
        resultado.tabAP.push_back(PassageirosAlocados{
            primeiroIdOD[o][d] + atendidosPorOD[o][d], quantidade,
            static_cast<Aeroporto::CIDADE>(o), static_cast<Aeroporto::CIDADE>(d),
            rota, primeiro.partida, ultimo.chegada
        });
        restante[o][d] -= quantidade;
        atendidosPorOD[o][d] += quantidade;
        resultado.passageirosAtendidos += quantidade;
        resultado.embarques += quantidade * static_cast<unsigned int>(rota.size());
        if (rota.size() == 1) resultado.passageirosDiretos += quantidade;
        else resultado.passageirosConexoes += quantidade;
        resultado.passageiroMinutosEmViagem +=
            static_cast<std::uint64_t>(quantidade) * duracao * HORARIO_DE_VOOS::INTERVALO_MIN;
        resultado.passageiroMinutosEmVoo +=
            static_cast<std::uint64_t>(quantidade) * tempoEmVoo * HORARIO_DE_VOOS::INTERVALO_MIN;
    };

    // Regra do enunciado: priorizar voos diretos em toda a malha ANTES
    // de consumir capacidade para qualquer trajeto com conexao.
    for (std::size_t i = 0; i < resultado.tabAV.size(); ++i) {
        const auto& f = resultado.tabAV[i];
        auto o = indice(f.origem), d = indice(f.destino);
        unsigned int n = std::min(restante[o][d], livres[i]);
        if (n > 0) registrar(o, d, {i}, n);
    }

    // A etapa de conexoes so usa os assentos que restaram apos os diretos.
    // OD ordenado por demanda residual decrescente; a cada rodada um lote
    // por OD para reduzir monopolizacao dos assentos em transferencias.
    std::vector<std::pair<std::size_t, std::size_t>> pares;
    for (std::size_t o = 0; o < N; ++o)
        for (std::size_t d = 0; d < N; ++d)
            if (o != d && restante[o][d] != 0) pares.emplace_back(o, d);
    std::stable_sort(pares.begin(), pares.end(), [&](const auto& x, const auto& y) {
        return restante[x.first][x.second] > restante[y.first][y.second];
    });
    if (maxTrechos > 1) {
        bool mudou = true;
        while (mudou) {
            mudou = false;
            for (const auto& [o,d] : pares) {
                if (restante[o][d] == 0) continue;
                const auto rota = melhorCaminho(resultado.tabAV, livres, o, d, maxTrechos);
                if (rota.size() < 2) continue; // diretos ja foram esgotados
                unsigned int n = restante[o][d];
                for (std::size_t id : rota) n = std::min(n, livres[id]);
                if (n != 0) {
                    registrar(o, d, rota, n);
                    mudou = true;
                }
            }
        }
    }

    resultado.demandaNaoAtendida = restante;
    return resultado;
}

void exportarTabAV(const AvaliacaoPlano& r, std::ostream& out) {
    out << "voo_id,aeronave_id,indice_trecho,origem,destino,partida_slot,chegada_slot,passageiros,capacidade\n";
    for (const auto& f : r.tabAV)
        out << f.id << ',' << f.aeronave << ',' << f.indiceTrecho << ','
            << indice(f.origem) << ',' << indice(f.destino) << ','
            << f.partida << ',' << f.chegada << ',' << f.passageiros << ',' << CAP_AERONAVES << '\n';
}

void exportarTabAP(const AvaliacaoPlano& r, std::ostream& out) {
    out << "primeiro_passageiro_id,quantidade,origem,destino,partida_slot,chegada_slot,voos\n";
    for (const auto& p : r.tabAP) {
        out << p.primeiroId << ',' << p.quantidade << ',' << indice(p.origem) << ','
            << indice(p.destino) << ',' << p.partida << ',' << p.chegada << ',';
        for (std::size_t k = 0; k < p.voos.size(); ++k) {
            if (k) out << '|';
            out << p.voos[k];
        }
        out << '\n';
    }
}


void exportarTabAPIndividual(const AvaliacaoPlano& r, std::ostream& out) {
    out << "passageiro_id,origem,destino,partida_slot,chegada_slot,voos\n";
    for (const auto& p : r.tabAP) {
        for (unsigned int j=0; j<p.quantidade; ++j) {
            out << (p.primeiroId + j) << ',' << indice(p.origem) << ','
                << indice(p.destino) << ',' << p.partida << ',' << p.chegada << ',';
            for (std::size_t k=0; k<p.voos.size(); ++k) {
                if (k) out << '|';
                out << p.voos[k];
            }
            out << '\n';
        }
    }
}

void exportarTabPV(const AvaliacaoPlano& r, std::ostream& out) {
    out << "aeronave_id,indice_trecho,voo_id,origem,destino,partida_slot,chegada_slot\n";
    // TAB_AV esta ordenada por partida: reordenamos por aeronave e trecho.
    std::vector<std::size_t> ids(r.tabAV.size());
    std::iota(ids.begin(),ids.end(),0u);
    std::sort(ids.begin(),ids.end(),[&](std::size_t x,std::size_t y) {
        const auto& a=r.tabAV[x]; const auto& b=r.tabAV[y];
        if (a.aeronave!=b.aeronave) return a.aeronave < b.aeronave;
        return a.indiceTrecho < b.indiceTrecho;
    });
    for (auto id:ids) {
        const auto& f=r.tabAV[id];
        out << f.aeronave << ',' << f.indiceTrecho << ',' << f.id << ','
            << indice(f.origem) << ',' << indice(f.destino) << ','
            << f.partida << ',' << f.chegada << '\n';
    }
}

void exportarTabMV(const AvaliacaoPlano& r, std::ostream& out) {
    out << "origem,destino,partida_slot,voos_programados\n";
    // TAB_MV contem todos os 14*13*16 voos possiveis. A ultima coluna
    // aceita MULTIPLOS IDs de voo para rota/hora iguais (voos paralelos).
    for (std::size_t o=0;o<N;++o)
        for (std::size_t d=0;d<N;++d) {
            if (o==d) continue;
            for (unsigned int h=0;h<=90;h+=HORARIO_DE_VOOS::SLOTS_POR_HORA) {
                out << o << ',' << d << ',' << h << ',';
                bool primeiro=true;
                for (const auto& f:r.tabAV)
                    if (indice(f.origem)==o && indice(f.destino)==d && f.partida==h) {
                        if (!primeiro) out << '|';
                        out << f.id;
                        primeiro=false;
                    }
                out << '\n';
            }
        }
}

void exportarResumo(const AvaliacaoPlano& r, std::ostream& out) {
    out << "metrica,valor\n"
        << "demanda_total," << TOTAL_PASSAGEIROS << '\n'
        << "passageiros_atendidos," << r.passageirosAtendidos << '\n'
        << "passageiros_nao_atendidos," << r.naoAtendidos() << '\n'
        << "passageiros_diretos," << r.passageirosDiretos << '\n'
        << "passageiros_com_conexao," << r.passageirosConexoes << '\n'
        << "numero_de_voos," << r.numeroVoos << '\n'
        << "aeronaves_utilizadas," << r.aeronavesUtilizadas << '\n'
        << "embarques," << r.embarques << '\n'
        << "passageiro_minutos_em_viagem," << r.passageiroMinutosEmViagem << '\n'
        << "passageiro_minutos_em_voo," << r.passageiroMinutosEmVoo << '\n'
        << "aeronave_minutos_em_voo," << r.aeronaveMinutosEmVoo << '\n'
        << "taxa_de_atendimento," << r.taxaAtendimento() << '\n'
        << "taxa_de_ocupacao," << r.taxaOcupacao() << '\n'
        << "tempo_medio_viagem_minutos," << r.tempoMedioViagemMinutos() << '\n'
        << "tempo_medio_voo_minutos_por_aeronave,"
        << r.tempoMedioViagemMinutosPorAeronave() << '\n';
}

} // namespace flight_planner
