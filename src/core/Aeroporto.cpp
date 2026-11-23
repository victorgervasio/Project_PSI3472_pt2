#include "Aeroporto.h"

#include <stdexcept>

namespace fligh_planner {

Aeroporto::Aeroporto(CIDADE cidade) : 
    cidade(cidade) {
    if (cidade < CIDADE::MA || cidade >= CIDADE::TOTAL_CIDADES)
        throw std::invalid_argument("cidade invalida para o aeroporto");
}

}
