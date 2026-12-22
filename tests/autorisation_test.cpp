#include <iostream>
#include <string>
#include <conio.h>

#include "../src/data/repositories/PermissionRepository.h"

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

int trouverRole(
    ConnexionBD& bd,
    const std::string& code
) {

    auto resultat = bd.executer(

        "SELECT id FROM dryft.roles WHERE code = $1",

        {code}
    );

    if (PQntuples(resultat.get()) != 1) {

        throw std::runtime_error(
            "Role introuvable"
        );
    }

    return std::stoi(
        PQgetvalue(resultat.get(), 0, 0)
    );
}

int main() {

    std::cout << "Mot de passe dryft_app : ";

    std::string motDePasse;
    int c;

    while ((c = _getch()) != '\r') {

        if (c == '\b') {

            if (!motDePasse.empty())
                motDePasse.pop_back();

        } else if (c == 0 || c == 224) {

            _getch();

        } else if (c >= 32) {

            motDePasse += static_cast<char>(c);
        }
    }

    std::cout << '\n';

    try {

        ParametresBD parametres;

        ConnexionBD bd(parametres, motDePasse);

        PermissionRepository repository(bd);

        ServiceAutorisation auth(repository);

        int admin = trouverRole(bd, "ADMIN");

        int agent = trouverRole(bd, "AGENT_LOCATION");

        int responsable = trouverRole(
            bd, "RESPONSABLE_FLOTTE"
        );

        int technicien = trouverRole(
            bd, "TECHNICIEN"
        );

        int client = trouverRole(bd, "CLIENT");


        verifier(
            "Admin - gestion utilisateurs",
            auth.autorise(admin, "UTILISATEURS_GESTION")
        );

        verifier(
            "Agent - gestion clients",
            auth.autorise(agent, "CLIENTS_GESTION")
        );

        verifier(
            "Agent - audit interdit",
            !auth.autorise(agent, "AUDIT_LECTURE")
        );

        verifier(
            "Responsable - gestion vehicules",
            auth.autorise(responsable, "VEHICULES_GESTION")
        );

        verifier(
            "Technicien - import telemetrie",
            auth.autorise(technicien, "TELEMETRIE_IMPORT")
        );

        verifier(
            "Technicien - paiements interdits",
            !auth.autorise(technicien, "PAIEMENTS_GESTION")
        );

        verifier(
            "Client - ses locations",
            auth.autorise(client, "MES_LOCATIONS")
        );

        verifier(
            "Client - flotte interdite",
            !auth.autorise(client, "VEHICULES_LECTURE")
        );

        verifier(
            "Permission inconnue refusee",
            !auth.autorise(admin, "PERMISSION_INEXISTANTE")
        );

        bool refuse = false;

        try {

            auth.exiger(client, "UTILISATEURS_GESTION");

        }
        catch (const std::logic_error&) {

            refuse = true;
        }

        verifier(
            "Exception acces refuse",
            refuse
        );

        std::cout << "\nRESULTAT : "
                  << reussis << "/" << total
                  << " TESTS PASSED\n";

        return reussis == total ? 0 : 1;

    }
    catch (const std::exception& e) {

        std::cerr << e.what() << '\n';

        return 1;
    }
}