#include "VehiculeRepository.h"

#include <stdexcept>
#include <string>

static const std::string REQUETE_BASE =

    "SELECT v.id, v.immatriculation, "
    "v.marque, v.modele, v.annee, "
    "v.kilometrage, v.agence_id, v.statut, "
    "c.code, c.tarif_journalier, "
    "c.forfait_km, c.prix_km_supplementaire "
    "FROM dryft.vehicules v "
    "JOIN dryft.categories_vehicules c "
    "ON c.id = v.categorie_id ";

VehiculeRepository::VehiculeRepository(
    ConnexionBD& bd
)
    : bd(bd)
{
}

static StatutVehicule convertirStatut(
    const std::string& statut
) {
    if (statut == "DISPONIBLE")
        return StatutVehicule::DISPONIBLE;

    if (statut == "RESERVE")
        return StatutVehicule::RESERVE;

    if (statut == "EN_LOCATION")
        return StatutVehicule::EN_LOCATION;

    if (statut == "MAINTENANCE")
        return StatutVehicule::MAINTENANCE;

    if (statut == "HORS_SERVICE")
        return StatutVehicule::HORS_SERVICE;

    throw std::runtime_error(
        "Statut vehicule inconnu"
    );
}

static std::string lireChamp(
    PGresult* resultat,
    int ligne,
    int colonne
) {
    if (PQgetisnull(resultat, ligne, colonne)) {

        throw std::runtime_error(
            "Donnee vehicule manquante"
        );
    }

    return PQgetvalue(resultat, ligne, colonne);
}

std::unique_ptr<Vehicule>
VehiculeRepository::construire(
    PGresult* r,
    int ligne
) {
    auto id = std::stoll(lireChamp(r, ligne, 0));

    auto immatriculation = lireChamp(r, ligne, 1);
    auto marque = lireChamp(r, ligne, 2);
    auto modele = lireChamp(r, ligne, 3);

    int annee = std::stoi(lireChamp(r, ligne, 4));
    int kilometrage = std::stoi(lireChamp(r, ligne, 5));
    int agenceId = std::stoi(lireChamp(r, ligne, 6));

    auto statut = convertirStatut(
        lireChamp(r, ligne, 7)
    );

    auto categorie = lireChamp(r, ligne, 8);

    TarifCategorie tarif{
        std::stoll(lireChamp(r, ligne, 9)),
        std::stoi(lireChamp(r, ligne, 10)),
        std::stoll(lireChamp(r, ligne, 11))
    };

    if (categorie == "ECONOMIQUE") {

        return std::make_unique<VehiculeEconomique>(
            id, immatriculation, marque, modele,
            annee, kilometrage, agenceId,
            statut, tarif
        );
    }

    if (categorie == "SUV") {

        return std::make_unique<VehiculeSUV>(
            id, immatriculation, marque, modele,
            annee, kilometrage, agenceId,
            statut, tarif
        );
    }

    if (categorie == "PREMIUM") {

        return std::make_unique<VehiculePremium>(
            id, immatriculation, marque, modele,
            annee, kilometrage, agenceId,
            statut, tarif
        );
    }

    throw std::runtime_error(
        "Categorie vehicule non supportee"
    );
}

std::vector<std::unique_ptr<Vehicule>>
VehiculeRepository::listerTous() const {

    auto resultat = bd.executer(
        REQUETE_BASE + "ORDER BY v.id"
    );

    std::vector<std::unique_ptr<Vehicule>> vehicules;

    for (int i = 0; i < PQntuples(resultat.get()); i++) {

        vehicules.push_back(
            construire(resultat.get(), i)
        );
    }

    return vehicules;
}

std::vector<std::unique_ptr<Vehicule>>
VehiculeRepository::listerDisponibles() const {

    auto resultat = bd.executer(
        REQUETE_BASE +
        "WHERE v.statut = $1 ORDER BY v.id",
        {std::string("DISPONIBLE")}
    );

    std::vector<std::unique_ptr<Vehicule>> vehicules;

    for (int i = 0; i < PQntuples(resultat.get()); i++) {

        vehicules.push_back(
            construire(resultat.get(), i)
        );
    }

    return vehicules;
}

std::unique_ptr<Vehicule>
VehiculeRepository::trouverParId(
    std::int64_t id
) const {

    if (id <= 0) {

        throw std::invalid_argument(
            "Identifiant invalide"
        );
    }

    auto resultat = bd.executer(
        REQUETE_BASE + "WHERE v.id = $1",
        {std::to_string(id)}
    );

    if (PQntuples(resultat.get()) == 0) {
        return nullptr;
    }

    return construire(resultat.get(), 0);
}