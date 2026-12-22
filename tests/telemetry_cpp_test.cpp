#include <iostream>
#include <stdexcept>

#include "../src/business/services/ServiceTelemetrie.h"

int main() {

    ServiceTelemetrie service;

    const std::uint64_t timestamp = 1797897600ULL;

    try {

        auto releve = service.simuler(
            1, timestamp, 42580, 0
        );

        if (releve.vehiculeId != 1 ||
            releve.kilometrage != 42580 ||
            !releve.positionGps.has_value() ||
            releve.trameBrute.size() != 47) {

            throw std::runtime_error(
                "TEST 1 FAILED"
            );
        }

        std::cout << "TEST 1 PASSED: Integration C/C++\n";


        auto decode = service.decoder(
            releve.trameBrute
        );

        if (decode.kilometrage != releve.kilometrage) {
            throw std::runtime_error(
                "TEST 2 FAILED"
            );
        }

        std::cout << "TEST 2 PASSED: Decodage C++\n";


        auto diagnostic = service.simuler(
            1, timestamp, 42580, 4
        );

        if (!diagnostic.codeDefaut ||
            diagnostic.codeDefaut.value() != "P0300" ||
            releve.codeDefaut.has_value()) {

            throw std::runtime_error(
                "TEST 3 FAILED"
            );
        }

        std::cout << "TEST 3 PASSED: Diagnostic moteur\n";


        auto trameCorrompue = releve.trameBrute;

        trameCorrompue[20] ^= 1;

        bool erreurDetectee = false;

        try {
            service.decoder(trameCorrompue);
        }
        catch (const std::runtime_error&) {
            erreurDetectee = true;
        }

        if (!erreurDetectee) {
            throw std::runtime_error(
                "TEST 4 FAILED"
            );
        }

        std::cout << "TEST 4 PASSED: Gestion des exceptions\n";

        std::cout << "\nSUCCESS: 4/4 TESTS PASSED\n";

        return 0;

    }
    catch (const std::exception& e) {

        std::cerr << "Erreur : " << e.what() << '\n';

        return 1;
    }
}