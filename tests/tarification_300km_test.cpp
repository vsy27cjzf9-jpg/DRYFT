#include <iostream>
#include <string>
#include <cstdint>

#include "../src/business/models/Vehicule.h"

int main()
{
    int total = 0;
    int reussis = 0;

    // Creation des trois categories de vehicules
    VehiculeEconomique economique(
        1, "TEST-001", "Toyota", "Yaris",
        2024, 10000, 1,
        StatutVehicule::DISPONIBLE,
        {25000, 300, 150}
    );

    VehiculeSUV suv(
        2, "TEST-002", "Hyundai", "Tucson",
        2024, 15000, 1,
        StatutVehicule::DISPONIBLE,
        {45000, 300, 250}
    );

    VehiculePremium premium(
        3, "TEST-003", "BMW", "Serie 3",
        2024, 20000, 1,
        StatutVehicule::DISPONIBLE,
        {80000, 300, 400}
    );

    // Polymorphisme
    const Vehicule* vehicules[] = {
        &economique,
        &suv,
        &premium
    };

    auto verifier = [&](const std::string& nom, bool condition)
    {
        ++total;

        if (condition)
        {
            ++reussis;
            std::cout << "[PASS] " << nom << '\n';
        }
        else
        {
            std::cout << "[FAIL] " << nom << '\n';
        }
    };

    std::cout << "DRYFT - NOUVELLE TARIFICATION\n";
    std::cout << "==============================\n\n";

    for (const Vehicule* vehicule : vehicules)
    {
        const auto tarif = vehicule->getTarif();
        const std::string categorie = vehicule->getCategorie();

        // Test 1 : aucun supplement
        auto devis1 = vehicule->calculerTarif(3, 750);

        verifier(
            categorie + " - Aucun supplement",
            devis1.kilometresInclus == 900 &&
            devis1.kilometresSupplementaires == 0 &&
            devis1.supplementKm == 0 &&
            devis1.totalHT == tarif.tarifJournalier * 3
        );

        // Test 2 : limite exacte du forfait
        auto devis2 = vehicule->calculerTarif(3, 900);

        verifier(
            categorie + " - Limite du forfait",
            devis2.kilometresInclus == 900 &&
            devis2.kilometresSupplementaires == 0 &&
            devis2.supplementKm == 0 &&
            devis2.totalHT == tarif.tarifJournalier * 3
        );

        // Test 3 : depassement de 200 km
        auto devis3 = vehicule->calculerTarif(3, 1100);

        std::int64_t supplementAttendu =
            200 * tarif.prixKmSupplementaire;

        verifier(
            categorie + " - Supplement kilometrique",
            devis3.kilometresInclus == 900 &&
            devis3.kilometresSupplementaires == 200 &&
            devis3.supplementKm == supplementAttendu &&
            devis3.totalHT ==
                tarif.tarifJournalier * 3 + supplementAttendu
        );

        std::cout << '\n';
    }

    std::cout << "==============================\n";
    std::cout << "RESULTAT : "
              << reussis << "/" << total
              << " TESTS PASSED\n";

    return reussis == total ? 0 : 1;
}