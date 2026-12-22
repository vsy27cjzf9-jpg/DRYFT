#ifndef DRYFT_VEHICULE_H
#define DRYFT_VEHICULE_H

#include <string>
#include <cstdint>

enum class StatutVehicule {
    DISPONIBLE,
    RESERVE,
    EN_LOCATION,
    MAINTENANCE,
    HORS_SERVICE
};

struct TarifCategorie {
    std::int64_t tarifJournalier;
    std::int32_t forfaitKm;
    std::int64_t prixKmSupplementaire;
};

struct DevisLocation {
    std::int64_t montantBase;
    std::int64_t kilometresInclus;
    std::int64_t kilometresSupplementaires;
    std::int64_t supplementKm;
    std::int64_t totalHT;
};

class Vehicule {

private:

    std::int64_t id;
    std::string immatriculation;
    std::string marque;
    std::string modele;

    int annee;
    int kilometrage;
    int agenceId;

    StatutVehicule statut;
    TarifCategorie tarif;

protected:

    DevisLocation calculerMontant(
        int jours,
        int kmParcourus
    ) const;

public:

    Vehicule(
        std::int64_t id,
        const std::string& immatriculation,
        const std::string& marque,
        const std::string& modele,
        int annee,
        int kilometrage,
        int agenceId,
        StatutVehicule statut,
        TarifCategorie tarif
    );

    virtual ~Vehicule() = default;

    std::int64_t getId() const;
    const std::string& getImmatriculation() const;
    const std::string& getMarque() const;
    const std::string& getModele() const;

    int getAnnee() const;
    int getKilometrage() const;
    int getAgenceId() const;

    StatutVehicule getStatut() const;
    TarifCategorie getTarif() const;

    void actualiserKilometrage(int nouveauKm);

    virtual const char* getCategorie() const = 0;

    virtual DevisLocation calculerTarif(
        int jours,
        int kmParcourus
    ) const = 0;
};


class VehiculeEconomique final : public Vehicule {

public:

    using Vehicule::Vehicule;

    const char* getCategorie() const override;

    DevisLocation calculerTarif(
        int jours,
        int kmParcourus
    ) const override;
};


class VehiculeSUV final : public Vehicule {

public:

    using Vehicule::Vehicule;

    const char* getCategorie() const override;

    DevisLocation calculerTarif(
        int jours,
        int kmParcourus
    ) const override;
};


class VehiculePremium final : public Vehicule {

public:

    using Vehicule::Vehicule;

    const char* getCategorie() const override;

    DevisLocation calculerTarif(
        int jours,
        int kmParcourus
    ) const override;
};

#endif