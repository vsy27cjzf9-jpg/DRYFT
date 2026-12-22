#include <iostream>
#include <iomanip>
#include <memory>
#include <vector>
#include <stdexcept>
#include <limits>

#include "../src/business/models/Vehicule.h"

static int total = 0;
static int reussis = 0;

void verifier(const char* nom, bool condition) {

    total++;

    if (condition) {
        reussis++;
        std::cout << "[PASS] " << nom << '\n';
    } else {
        std::cout << "[FAIL] " << nom << '\n';
    }
}

int main() {

    std::vector<std::unique_ptr<Vehicule>> flotte;

    flotte.push_back(
        std::make_unique<VehiculeEconomique>(
            1, "12345-A-6", "Toyota", "Yaris",
            2025, 10000, 1,
            StatutVehicule::DISPONIBLE,
            TarifCategorie{25000, 200, 150}
        )
    );

    flotte.push_back(
        std::make_unique<VehiculeSUV>(
            2, "23456-A-6", "Hyundai", "Tucson",
            2025, 15000, 1,
            StatutVehicule::DISPONIBLE,
            TarifCategorie{45000, 200, 250}
        )
    );

    flotte.push_back(
        std::make_unique<VehiculePremium>(
            3, "34567-A-6", "BMW", "Serie 3",
            2025, 20000, 1,
            StatutVehicule::DISPONIBLE,
            TarifCategorie{80000, 200, 400}
        )
    );

    const std::int64_t montantsAttendus[] = {
        97500, 172500, 300000
    };

    std::cout << "DRYFT - TARIFICATION\n";
    std::cout << "============================\n";

    for (std::size_t i = 0; i < flotte.size(); i++) {

        const auto& vehicule = flotte[i];

        DevisLocation devis =
            vehicule->calculerTarif(3, 750);

        std::cout << "\n"
                  << vehicule->getMarque() << " "
                  << vehicule->getModele() << '\n';

        std::cout << "Categorie : "
                  << vehicule->getCategorie() << '\n';

        std::cout << "Total HT : "
                  << std::fixed
                  << std::setprecision(2)
                  << devis.totalHT / 100.0
                  << " DH\n";

        verifier(
            "Tarification polymorphique",
            devis.totalHT == montantsAttendus[i]
        );
    }


    // Test 4: Included mileage

    auto devis = flotte[0]->calculerTarif(2, 350);

    verifier(
        "Kilometrage inclus",
        devis.totalHT == 50000 &&
        devis.supplementKm == 0
    );


    // Test 5: Invalid duration

    bool erreur = false;

    try {
        flotte[0]->calculerTarif(0, 100);
    }
    catch (const std::invalid_argument&) {
        erreur = true;
    }

    verifier("Duree invalide rejetee", erreur);


    // Test 6: Invalid mileage

    erreur = false;

    try {
        flotte[0]->calculerTarif(3, -100);
    }
    catch (const std::invalid_argument&) {
        erreur = true;
    }

    verifier("Distance invalide rejetee", erreur);


    // Test 7: Odometer protection

    flotte[0]->actualiserKilometrage(10500);

    erreur = false;

    try {
        flotte[0]->actualiserKilometrage(9000);
    }
    catch (const std::invalid_argument&) {
        erreur = true;
    }

    verifier(
        "Protection du kilometrage",
        erreur && flotte[0]->getKilometrage() == 10500
    );


    // Test 8: Configurable rates

    VehiculeEconomique personnalise(
        4, "45678-A-6", "Renault", "Clio",
        2025, 1000, 1,
        StatutVehicule::DISPONIBLE,
        TarifCategorie{30000, 100, 200}
    );

    verifier(
        "Tarification configurable",
        personnalise.calculerTarif(2, 300).totalHT
            == 80000
    );


    // Test 9: Integer overflow protection

    VehiculePremium vehiculeTest(
        5, "56789-A-6", "BMW", "X5",
        2025, 1000, 1,
        StatutVehicule::DISPONIBLE,
        TarifCategorie{
            std::numeric_limits<std::int64_t>::max(),
            200,
            400
        }
    );

    erreur = false;

    try {
        vehiculeTest.calculerTarif(2, 100);
    }
    catch (const std::overflow_error&) {
        erreur = true;
    }

    verifier("Protection contre overflow", erreur);

    std::cout << "\nRESULTAT : "
              << reussis << "/" << total
              << " TESTS PASSED\n";

    return reussis == total ? 0 : 1;
}