#ifndef DRYFT_DOSSIER_LOCATION_H
#define DRYFT_DOSSIER_LOCATION_H

#include <cstdint>
#include <string>
#include <optional>

#include "Vehicule.h"

struct ReservationPersistante
{
    std::int64_t id;
    std::int64_t clientId;
    std::int64_t vehiculeId;

    std::string dateDebut;
    std::string dateFin;
    std::string statut;

    int agenceDepartId;
    int agenceRetourId;

    TarifCategorie tarif;
};

struct LocationPersistante
{
    std::int64_t id;
    std::string numeroContrat;

    std::int64_t reservationId;
    std::int64_t vehiculeId;

    std::string statut;

    std::optional<std::string> dateDepart;
    std::optional<std::string> dateRetour;

    std::optional<int> kmDepart;
    std::optional<int> kmRetour;

    TarifCategorie tarif;

    std::string tauxRemise;
    std::string tauxTaxe;

    std::optional<std::string> carburantDepart;
    std::optional<std::string> carburantRetour;

    std::optional<std::string> etatDepart;
    std::optional<std::string> etatRetour;

    std::optional<std::string> observationsDepart;
    std::optional<std::string> observationsRetour;
};

#endif