#ifndef DRYFT_SERVICE_TELEMETRIE_H
#define DRYFT_SERVICE_TELEMETRIE_H

#include "../models/ReleveTelemetrique.h"

class ServiceTelemetrie {

public:

    ReleveTelemetrique decoder(
        const std::vector<std::uint8_t>& trame
    ) const;

    ReleveTelemetrique simuler(
        std::uint64_t vehiculeId,
        std::uint64_t timestampInitial,
        std::uint32_t kilometrageInitial,
        std::uint32_t numero
    ) const;

};

#endif