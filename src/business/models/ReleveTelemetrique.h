#ifndef DRYFT_RELEVE_TELEMETRIQUE_H
#define DRYFT_RELEVE_TELEMETRIQUE_H

#include <cstdint>
#include <optional>
#include <string>
#include <vector>

struct PositionGPS {
    double latitude;
    double longitude;
};

struct ReleveTelemetrique {

    std::int64_t vehiculeId;
    std::int64_t timestamp;

    std::int32_t kilometrage;

    double vitesse;
    std::uint16_t regimeMoteur;
    double carburant;
    double temperature;

    std::optional<PositionGPS> positionGps;
    std::optional<std::string> codeDefaut;

    std::vector<std::uint8_t> trameBrute;
};

#endif