#pragma once

#include "Aeroporto.h"

#include <bitset>
#include <array>
#include <stdexcept>
#include <cstdint>
#include <cstddef>

namespace flight_planner {
    inline constexpr unsigned int NUM_AEROPORTOS = static_cast<unsigned int>(Aeroporto::CIDADE::TOTAL_CIDADES);
    inline constexpr unsigned int NUM_AERONAVES = 400;
    inline constexpr unsigned int CAP_AERONAVES = 200;

    // duracoes em slots de 10 minutos (tempo original em minutos/10)
    inline constexpr std::array<std::array<std::uint8_t, NUM_AEROPORTOS>, NUM_AEROPORTOS>
        TAB_TV = {{
        {  0, 12, 18, 18, 18, 18, 18, 24, 18, 30, 30, 30, 36, 36 },
        { 12,  0, 12, 12, 12, 18, 18, 24, 18, 24, 24, 30, 30, 36 },
        { 18, 12,  0,  6,  6, 12, 18, 18, 24, 24, 24, 30, 30, 36 },
        { 18, 12,  6,  0,  6, 12, 18, 18, 24, 24, 24, 30, 30, 36 },
        { 18, 12,  6,  6,  0, 12, 18, 18, 24, 18, 18, 24, 24, 30 },
        { 18, 18, 12, 12, 12,  0, 12, 12, 18, 12, 12, 18, 18, 24 },
        { 18, 18, 18, 18, 18, 12,  0,  6,  6, 12, 12, 18, 18, 24 },
        { 24, 24, 18, 18, 18, 12,  6,  0, 12,  6,  6, 12, 12, 18 },
        { 18, 18, 24, 24, 24, 18,  6, 12,  0, 18, 18, 18, 18, 24 },
        { 30, 24, 24, 24, 18, 12, 12,  6, 18,  0,  6, 12, 12, 18 },
        { 30, 24, 24, 24, 18, 12, 12,  6, 18,  6,  0,  6,  6, 12 },
        { 30, 30, 30, 30, 24, 18, 18, 12, 18, 12,  6,  0,  6,  6 },
        { 36, 30, 30, 30, 24, 18, 18, 12, 18, 12,  6,  6,  0,  6 },
        { 36, 36, 36, 36, 30, 24, 24, 18, 24, 18, 12,  6,  6,  0 }
    }};

    // demanda em centenas de passageiros (valor original/100).
    // recuperacao do numero de passageiros: 100 * tab_od[origem][destino].
    inline constexpr std::array<std::array<std::uint8_t, NUM_AEROPORTOS>, NUM_AEROPORTOS>
        TAB_OD = {{
        {  0,  8,  9,  6,  9,  9, 16,  8,  5, 17, 22,  8,  4,  6 },
        {  9,  0, 11,  8,  7, 11, 14,  9,  3, 18, 18,  8,  4,  5 },
        {  6,  9,  0, 12, 12, 12, 17, 10,  4, 23, 16,  9,  6,  8 },
        {  4,  7, 10,  0,  9, 12, 14,  6,  6, 14, 16,  9,  6,  7 },
        {  6,  8, 15, 11,  0, 14, 19,  7,  9, 26, 24, 11,  9,  9 },
        {  4,  5, 16, 15, 14,  0, 21, 11, 11, 24, 25, 11, 11, 11 },
        {  9, 11, 18, 14, 17, 21,  0, 15, 17, 36, 78, 13, 12, 14 },
        {  4,  9, 11,  6, 12,  8, 22,  0,  8, 14, 18,  7,  5,  6 },
        {  5,  5,  9,  8,  9,  6, 10,  7,  0, 10, 14,  5,  4,  5 },
        { 12,  9, 20, 15, 21, 24, 37, 19, 18,  0, 81, 17, 15, 17 },
        { 15, 16, 30, 18, 31, 26, 59,  6, 17, 70,  0, 30, 21, 22 },
        {  3,  8, 10,  7,  8, 12, 14,  9,  6, 16, 16,  0,  7, 11 },
        {  3,  7,  9, 14,  9, 13, 16, 11,  6, 20, 18, 10,  0,  7 },
        {  3,  6,  8, 11,  5, 11, 15,  9,  4, 19, 15,  7,  6,  0 }
    }};

    inline constexpr unsigned int MAX_TV_SLOTS = [] {
        unsigned int maior = 0;

        for (const auto& linha : TAB_TV)
            for (std::uint8_t valor : linha)
                if (valor > maior)
                    maior = valor;

        return maior;
    }();

    struct HORARIO_DE_VOOS {
        static constexpr unsigned int HORA_INICIAL = 6; // enunciado
        static constexpr unsigned int HORA_FINAL = 22; // enunciado

        static constexpr unsigned int INTERVALO_MIN = 10; // inspecao da tabela TAB_TV (enunciado)
        static constexpr unsigned int TOTAL_MIN_INICIAL = 60 * HORA_INICIAL; // 360

        static constexpr unsigned int HORA_FINAL_PARTIDA = 21; // enunciado
        static constexpr unsigned int DURACAO_MAXIMA_VOO_MIN = MAX_TV_SLOTS*INTERVALO_MIN;

        // chegada mais tardia possivel: 21:00 + 6h = 03:00 (dia seguinte)
        static constexpr unsigned int TOTAL_MIN = (HORA_FINAL_PARTIDA - HORA_INICIAL)*60; // 900
        static constexpr unsigned int MAX_SLOTS = (TOTAL_MIN + DURACAO_MAXIMA_VOO_MIN)/INTERVALO_MIN + 1; // 127

        static constexpr unsigned int SLOTS_POR_HORA = 60/INTERVALO_MIN; // 6
        static constexpr unsigned int ESCALA_MIN = 60; // enunciado
        static constexpr unsigned int ESCALA_SLOTS = ESCALA_MIN / INTERVALO_MIN; // 6
        // os 60 min de ESCALA_MIN/ESCALA_SLOTS referem-se aos passageiros em conexao, nao
        // ao tempo minimo de parada obrigatorio para a aeronave. (enunciado)
        
        // converte (hora, minuto, dia) -> slot index [0..126]
        static constexpr unsigned int toIdx(int hora, int minuto, int dia = 0) {
            if (minuto < 0 || minuto >= 60)
                throw std::out_of_range("minuto invalido");
            if (hora < 0 || hora >= 24)
                throw std::out_of_range("hora invalida");
            if (dia < 0 || dia > 1)
                throw std::out_of_range("dia invalido");

            int totalMin = static_cast<int>(dia)*24*60 + hora*60 + minuto;
            int offset = totalMin - static_cast<int>(TOTAL_MIN_INICIAL);

            constexpr int MAX_OFFSET = static_cast<int>((MAX_SLOTS - 1)*INTERVALO_MIN);

            bool horarioAntesDoInicial = offset < 0;
            bool horarioDepoisDoFinal = offset > MAX_OFFSET;
            bool horarioQuebrado = offset % static_cast<int>(INTERVALO_MIN) != 0;

            if (horarioAntesDoInicial || horarioDepoisDoFinal || horarioQuebrado)
                throw std::out_of_range("horario invalido");

            return static_cast<unsigned int>(offset)/INTERVALO_MIN;
        }

        // converte índice -> (hora, minuto, dia).
        static constexpr void toHorario(int idx, unsigned int& hora, unsigned int& minuto, unsigned int& dia) {
            if (idx < 0 || idx >= static_cast<int>(MAX_SLOTS))
                throw std::out_of_range("indice fora dos limites");

            unsigned int totalMin = TOTAL_MIN_INICIAL + static_cast<unsigned int>(idx)*INTERVALO_MIN;

            dia = totalMin/(24*60);
            hora = (totalMin/60) % 24;
            minuto = totalMin % 60;
        }

        // somente partidas entre 06:00 e 21:00, em horas cheias (enunciado)
        static constexpr bool partidaValida(unsigned int idx) {
            constexpr unsigned int ULTIMA_PARTIDA_IDX = (HORA_FINAL_PARTIDA - HORA_INICIAL)*60/INTERVALO_MIN;
            
            bool partidaDepoisDoHorarioFinal = idx > ULTIMA_PARTIDA_IDX;
            bool partidaNaoHoraCheia = idx % (60/INTERVALO_MIN) != 0;

            return !partidaDepoisDoHorarioFinal && !partidaNaoHoraCheia;
        }
        // 0   - 06:00
        // 1   - 06:10
        // 2   - 06:20
        // ...
        // 90  - 21:00 (ultima partida permitida)
        // 96  - 22:00
        // 102 - 23:00
        // 108 - 00:00 (dia seguinte)
        // 114 - 01:00 (dia seguinte)
        // 120 - 02:00 (dia seguinte)
        // 126 - 03:00 (dia seguinte)
        // MAX_SLOTS = 127
    };

    inline constexpr unsigned int UNIDADE_TAB_OD = 100;

    inline constexpr unsigned int passageirosPrevistos(Aeroporto::CIDADE origem, Aeroporto::CIDADE destino) {
        std::size_t org = static_cast<std::size_t>(origem);
        std::size_t dest = static_cast<std::size_t>(destino);
        return static_cast<unsigned int>(TAB_OD.at(org).at(dest)) * UNIDADE_TAB_OD;
    }

    inline constexpr unsigned int TOTAL_PASSAGEIROS = []{
        unsigned int total = 0;
        for (const auto& linha : TAB_OD)
            for (std::uint8_t valor : linha)
                total += static_cast<unsigned int>(valor)*UNIDADE_TAB_OD;
        return total;
    }();

    // maior fim de ocupacao: ultima partida (21:00) + maior voo (6h).
    //
    // MAX_SLOTS_OCUPACAO se refere a quantidade de intervalos [partida, chegada)
    // total, que equivale a quantidade de instantes discretos total (MAX_SLOTS) menos 1.
    inline constexpr unsigned int MAX_SLOTS_OCUPACAO = HORARIO_DE_VOOS::MAX_SLOTS - 1;

    // mascara auxiliar: indices de intervalos de 10 min (slots) nos quais a aeronave voa.
    // a sequencia de objetos do tipo TRECHO (destino, hora de partida), iniciada por uma origem, constitui o gene; 
    // a mascara eh derivada dessa sequencia.
    using MASCARA_OCUPACAO = std::bitset<MAX_SLOTS_OCUPACAO>;

    inline MASCARA_OCUPACAO mascaraOcupacaoVoo(Aeroporto::CIDADE origem, Aeroporto::CIDADE destino, 
            unsigned int idxPartida) {
        const unsigned int org = static_cast<unsigned int>(origem);
        const unsigned int dest = static_cast<unsigned int>(destino);
        if (org >= NUM_AEROPORTOS || dest >= NUM_AEROPORTOS || org == dest)
            throw std::out_of_range("rota invalida");
        if (!HORARIO_DE_VOOS::partidaValida(idxPartida))
            throw std::out_of_range("partida invalida: escolha hora cheia entre 06:00 e 21:00");

        const unsigned int idxFim = idxPartida + TAB_TV[org][dest]; // tempo de chegada discretizado e deslocado
                                                                    // obs.: idxFim > idxPartida
        if (idxFim > MAX_SLOTS_OCUPACAO)
            throw std::out_of_range("chegada invalida " 
                                    "(depois do horario correspondente a soma da ultima partida "
                                    "com o maior tempo de voo)");

        MASCARA_OCUPACAO nulaAPartirDaPartida;
        nulaAPartirDaPartida.set(); // nulaAPartirDaPartida = 11..1
        nulaAPartirDaPartida <<= idxPartida;
        // nulaAPartirDaPartida[0]                                 = 1
        // nulaAPartirDaPartida[1]                                 = 1
        // ...
        // nulaAPartirDaPartida[MAX_SLOTS_OCUPACAO-idxPartida]     = 0
        // nulaAPartirDaPartida[MAX_SLOTS_OCUPACAO-(idxPartida-1)] = 0
        // ...
        // nulaAPartirDaPartida[MAX_SLOTS_OCUPACAO-2]              = 0
        // nulaAPartirDaPartida[MAX_SLOTS_OCUPACAO-1]              = 0
        // --> coloca 0 nas ultimas idxPartida posicoes de nulaAPartirDaPartida
        MASCARA_OCUPACAO nulaAPartirDaChegada;
        nulaAPartirDaChegada.set(); // nulaAPartirDaChegada = 11..1
        nulaAPartirDaChegada <<= idxFim; // --> coloca 0 nas ultimas idxFim posicoes de nulaAPartirDaChegada
        return nulaAPartirDaPartida & ~nulaAPartirDaChegada;
        // nulaAPartirDaPartida[0]            & ~nulaAPartirDaChegada[0]            = 1 & ~1 = 0
        // nulaAPartirDaPartida[1]            & ~nulaAPartirDaChegada[1]            = 1 & ~1 = 0
        // ...
        // nulaAPartirDaPartida[M_S_O-iF]     & ~nulaAPartirDaChegada[M_S_O-iF]     = 1 & ~0 = 1
        // nulaAPartirDaPartida[M_S_O-(iF-1)] & ~nulaAPartirDaChegada[M_S_O-(iF-1)] = 1 & ~0 = 1
        // ...
        // nulaAPartirDaPartida[M_S_O-iP]     & ~nulaAPartirDaChegada[M_S_O-iP]     = 0 & ~1 = 0
        // nulaAPartirDaPartida[M_S_O-(iP-1)] & ~nulaAPartirDaChegada[M_S_O-(iP-1)] = 0 & ~1 = 0
        // --> retorna mascara com 1 apenas nos indices correspondentes a ocupacao do voo
        //     (indice do horario de inicio ao indice do horario de fim)
    }

    // trecho armazenado no gene: a origem eh determinada (inferida) pelo destino anterior,
    // ou pela origem inicial, no caso do primeiro voo.
    struct TRECHO {
        Aeroporto::CIDADE destino{};
        unsigned int idxPartida{};

        bool operator==(const TRECHO&) const = default; // c++20
    };
    
} // namespace flight_planner 
