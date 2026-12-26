#include <iostream>
#include <exception>
#include "../src/business/models/Vehicule.h"

int main()
{
    int reussis = 0;

    auto verifier = [&](bool condition, const char* nom) {
        std::cout << (condition ? "[PASS] " : "[FAIL] ")
                  << nom << '\n';

        if (condition)
            reussis++;
    };

    try
    {
        VehiculeEconomique eco(
            1, "12345-A-6", "Toyota", "Yaris",
            2023, 45000, 1,
            StatutVehicule::DISPONIBLE,
            TarifCategorie{25000, 300, 150}
        );

        VehiculeSUV suv(
            2, "12346-A-6", "Hyundai", "Tucson",
            2023, 45000, 1,
            StatutVehicule::DISPONIBLE,
            TarifCategorie{45000, 350, 250}
        );

        VehiculePremium premium(
            3, "12347-A-6", "BMW", "Serie 3",
            2023, 45000, 1,
            StatutVehicule::DISPONIBLE,
            TarifCategorie{85000, 400, 400}
        );

        // Economique : 3 jours, 850 km
        auto d1 = eco.calculerTarif(3, 850);

        verifier(
            d1.kilometresInclus == 900 &&
            d1.supplementKm == 0 &&
            d1.totalHT == 75000,
            "Economique - forfait 300 km/j"
        );

        // SUV : 2 jours, 750 km
        auto d2 = suv.calculerTarif(2, 750);

        verifier(
            d2.kilometresInclus == 700 &&
            d2.kilometresSupplementaires == 50 &&
            d2.supplementKm == 12500 &&
            d2.totalHT == 102500,
            "SUV - forfait 350 km/j"
        );

        // Premium : 2 jours, 900 km
        auto d3 = premium.calculerTarif(2, 900);

        verifier(
            d3.kilometresInclus == 800 &&
            d3.kilometresSupplementaires == 100 &&
            d3.supplementKm == 40000 &&
            d3.totalHT == 210000,
            "Premium - forfait 400 km/j"
        );

        // Limite exacte du forfait
        verifier(
            suv.calculerTarif(2, 700).supplementKm == 0,
            "SUV - limite exacte"
        );

        verifier(
            premium.calculerTarif(1, 400).totalHT == 85000,
            "Premium - nouveau tarif journalier"
        );
    }
    catch (const std::exception& e)
    {
        std::cerr << "ERREUR : " << e.what() << '\n';
        return 1;
    }

    std::cout << "\nRESULTAT : "
              << reussis << "/5 TESTS PASSED\n";

    return reussis == 5 ? 0 : 1;
}