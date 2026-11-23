#pragma once

#include "Aeronave.h"
#include <cstddef>
#include <random>
#include <vector>

namespace flight_planner {

// Rotinas de dominio independentes da biblioteca gapp.
[[nodiscard]] std::vector<Aeronave> gerarPlanoAleatorio(
    std::mt19937_64& gerador, std::size_t numeroAeronaves = NUM_AERONAVES);

// Uma mutacao local; preserva a viabilidade intrinseca do itinerario.
// true significa que o gene foi alterado.
bool mutarAeronave(Aeronave& aeronave, std::mt19937_64& gerador);

} // namespace flight_planner
