#include "Vehicule.h"

#include <algorithm>
#include <limits>
#include <stdexcept>

Vehicule::Vehicule(
    std::int64_t id,
    const std::string& immatriculation,
    const std::string& marque,
    const std::string& modele,
    int annee,
    int kilometrage,
    int agenceId,
    StatutVehicule statut,
    TarifCategorie tarif
)
    : id(id),
      immatriculation(immatriculation),
      marque(marque),
      modele(modele),
      annee(annee),
      kilometrage(kilometrage),
      agenceId(agenceId),
      statut(statut),
      tarif(tarif)
{
    if (id <= 0 || agenceId <= 0) {
        throw std::invalid_argument(
            "Identifiant invalide"
        );
    }

    if (immatriculation.empty() ||
        marque.empty() ||
        modele.empty()) {

        throw std::invalid_argument(
            "Informations du vehicule incompletes"
        );
    }

    if (annee < 1886 || kilometrage < 0) {
        throw std::invalid_argument(
            "Annee ou kilometrage invalide"
        );
    }

    if (tarif.tarifJournalier <= 0 ||
        tarif.forfaitKm < 0 ||
        tarif.prixKmSupplementaire < 0) {

        throw std::invalid_argument(
            "Tarification invalide"
        );
    }
}


// Getters

std::int64_t Vehicule::getId() const {
    return id;
}

const std::string& Vehicule::getImmatriculation() const {
    return immatriculation;
}

const std::string& Vehicule::getMarque() const {
    return marque;
}

const std::string& Vehicule::getModele() const {
    return modele;
}

int Vehicule::getAnnee() const {
    return annee;
}

int Vehicule::getKilometrage() const {
    return kilometrage;
}

int Vehicule::getAgenceId() const {
    return agenceId;
}

StatutVehicule Vehicule::getStatut() const {
    return statut;
}

TarifCategorie Vehicule::getTarif() const {
    return tarif;
}


// Mileage validation

void Vehicule::actualiserKilometrage(int nouveauKm) {

    if (nouveauKm < kilometrage) {

        throw std::invalid_argument(
            "Le kilometrage ne peut pas diminuer"
        );
    }

    kilometrage = nouveauKm;
}


// Secure monetary multiplication

static std::int64_t multiplier(
    std::int64_t a,
    std::int64_t b
) {
    if (b != 0 &&
        a > std::numeric_limits<std::int64_t>::max() / b) {

        throw std::overflow_error(
            "Depassement de capacite monetaire"
        );
    }

    return a * b;
}


// Shared pricing formula

DevisLocation Vehicule::calculerMontant(
    int jours,
    int kmParcourus
) const {

    if (jours <= 0 || kmParcourus < 0) {

        throw std::invalid_argument(
            "Duree ou distance invalide"
        );
    }

    DevisLocation devis{};

    devis.montantBase = multiplier(
        tarif.tarifJournalier,
        jours
    );

    devis.kilometresInclus = multiplier(
        tarif.forfaitKm,
        jours
    );

    devis.kilometresSupplementaires =
        std::max<std::int64_t>(
            0,
            static_cast<std::int64_t>(kmParcourus)
                - devis.kilometresInclus
        );

    devis.supplementKm = multiplier(
        devis.kilometresSupplementaires,
        tarif.prixKmSupplementaire
    );

    if (devis.supplementKm >
        std::numeric_limits<std::int64_t>::max()
            - devis.montantBase) {

        throw std::overflow_error(
            "Montant total trop eleve"
        );
    }

    devis.totalHT =
        devis.montantBase + devis.supplementKm;

    return devis;
}


// Economique

const char* VehiculeEconomique::getCategorie() const {
    return "ECONOMIQUE";
}

DevisLocation VehiculeEconomique::calculerTarif(
    int jours,
    int kmParcourus
) const {
    return calculerMontant(jours, kmParcourus);
}


// SUV

const char* VehiculeSUV::getCategorie() const {
    return "SUV";
}

DevisLocation VehiculeSUV::calculerTarif(
    int jours,
    int kmParcourus
) const {
    return calculerMontant(jours, kmParcourus);
}


// Premium

const char* VehiculePremium::getCategorie() const {
    return "PREMIUM";
}

DevisLocation VehiculePremium::calculerTarif(
    int jours,
    int kmParcourus
) const {
    return calculerMontant(jours, kmParcourus);
}