#pragma once

namespace flight_planner {

class Aeroporto {
public:
    enum class CIDADE {
        MA, BE, FO, NA, RE, SA, BR, 
        BH, CI, RJ, SP, CR, FL, PA,
        TOTAL_CIDADES // 14
    };
    Aeroporto(CIDADE cidade);
    virtual ~Aeroporto() = default;

private:
    CIDADE cidade{};
};

} // namespace flight_planner
