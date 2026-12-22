#include "ServiceTelemetrie.h"

#include "telemetry.h"
#include "simulateur.h"

#include <stdexcept>
#include <string>

ReleveTelemetrique ServiceTelemetrie::decoder(
    const std::vector<std::uint8_t>& trame
) const {

    DonneesTelemetrie donnees{};

    ResultatDecodage resultat = dryft_decoder(
        trame.data(),
        trame.size(),
        &donnees
    );

    if (resultat != DRYFT_OK) {
        throw std::runtime_error(
            "Erreur de decodage : " +
            std::to_string(
                static_cast<int>(resultat)
            )
        );
    }

    ReleveTelemetrique releve{};

    releve.vehiculeId =
        static_cast<std::int64_t>(
            donnees.vehicule_id
        );

    releve.timestamp =
        static_cast<std::int64_t>(
            donnees.timestamp
        );

    releve.kilometrage =
        static_cast<std::int32_t>(
            donnees.kilometrage
        );

    releve.vitesse = donnees.vitesse;
    releve.regimeMoteur = donnees.regime_moteur;
    releve.carburant = donnees.carburant;
    releve.temperature = donnees.temperature;

    if (donnees.gps_valide) {

        releve.positionGps = PositionGPS{
            donnees.latitude,
            donnees.longitude
        };
    }

    if (donnees.code_defaut[0] != '\0') {
        releve.codeDefaut =
            std::string(donnees.code_defaut);
    }

    releve.trameBrute = trame;

    return releve;
}

ReleveTelemetrique ServiceTelemetrie::simuler(
    std::uint64_t vehiculeId,
    std::uint64_t timestampInitial,
    std::uint32_t kilometrageInitial,
    std::uint32_t numero
) const {

    std::vector<std::uint8_t> trame(
        DRYFT_TAILLE_TRAME
    );

    ResultatDecodage resultat = dryft_simuler(
        vehiculeId,
        timestampInitial,
        kilometrageInitial,
        numero,
        trame.data()
    );

    if (resultat != DRYFT_OK) {
        throw std::runtime_error(
            "Erreur de simulation : " +
            std::to_string(
                static_cast<int>(resultat)
            )
        );
    }

    return decoder(trame);
}