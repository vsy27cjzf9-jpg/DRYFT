#ifndef DRYFT_GESTION_VEHICULES_REPOSITORY_H
#define DRYFT_GESTION_VEHICULES_REPOSITORY_H

#include "../ConnexionBD.h"

#include <string>
#include <optional>
#include <cstdint>

class GestionVehiculesRepository
{
private:

    ConnexionBD& bd;

public:

    explicit GestionVehiculesRepository(
        ConnexionBD& connexion
    ) : bd(connexion)
    {
    }

    void verifierPermission(
        const std::string& jeton
    ) const
    {
        bd.executer(
            "SELECT dryft.exiger_permission("
            "$1, 'VEHICULES_GESTION')",
            {jeton}
        );
    }

    ResultatSQL listerAgences() const
    {
        return bd.executer(
            "SELECT id, nom, ville "
            "FROM dryft.agences "
            "WHERE actif = TRUE "
            "ORDER BY nom"
        );
    }

    ResultatSQL listerCategories() const
    {
        return bd.executer(
            "SELECT code, libelle "
            "FROM dryft.categories_vehicules "
            "ORDER BY tarif_journalier"
        );
    }

    std::int64_t enregistrer(
        const std::string& jeton,
        const std::optional<std::string>& id,
        const std::string& immatriculation,
        const std::string& marque,
        const std::string& modele,
        const std::string& annee,
        const std::string& kilometrage,
        const std::string& agence,
        const std::string& categorie
    ) const
    {
        auto resultat = bd.executer(

            "SELECT dryft.enregistrer_vehicule("
            "$1, $2::bigint, $3, $4, $5, "
            "$6::integer, $7::integer, "
            "$8::integer, $9)",

            {
                jeton,
                id,
                immatriculation,
                marque,
                modele,
                annee,
                kilometrage,
                agence,
                categorie
            }
        );

        return std::stoll(
            PQgetvalue(resultat.get(), 0, 0)
        );
    }

    void mettreHorsService(
        const std::string& jeton,
        const std::string& id
    ) const
    {
        bd.executer(
            "SELECT dryft.mettre_vehicule_hors_service("
            "$1, $2::bigint)",
            {jeton, id}
        );
    }
};

#endif