#include "vendor/httplib.h"

#include "../src/data/ConnexionBD.h"
#include "../src/data/repositories/UtilisateurRepository.h"
#include "../src/business/services/ServiceAuth.h"
#include "DashboardAPI.h"
#include "VehiculesAPI.h"
#include "LocationsAPI.h"
#include "GestionVehiculesAPI.h"
#include "ReservationsAPI.h"
#include "ClientsAPI.h"
#include <iostream>
#include <cstdlib>
#include <string>
#include <exception>

int main()
{
    const char* secret = std::getenv("DRYFT_DB_PASSWORD");

    if (!secret || !*secret)
    {
        std::cerr << "Mot de passe PostgreSQL manquant.\n";
        return 1;
    }

    const std::string motDePasseBD(secret);

    httplib::Server serveur;
    enregistrerRoutesDashboard(serveur, motDePasseBD);
    enregistrerRoutesGestionVehicules(serveur, motDePasseBD);
    enregistrerRoutesVehicules(serveur, motDePasseBD);
    enregistrerRoutesClients(serveur, motDePasseBD);
    enregistrerRoutesReservations(serveur, motDePasseBD);
    enregistrerRoutesLocations(serveur, motDePasseBD);

    serveur.set_payload_max_length(8192);

    if (!serveur.set_mount_point("/", "./web/public"))
    {
        std::cerr << "Dossier public introuvable.\n";
        return 1;
    }

    serveur.Get("/api/health",
        [](const httplib::Request&,
           httplib::Response& res)
        {
            res.set_content(
                R"({"status":"ok","application":"DRYFT"})",
                "application/json"
            );
        }
    );

    serveur.Post("/api/auth/connexion",
        [&](const httplib::Request& req,
            httplib::Response& res)
        {
            res.set_header("Cache-Control", "no-store");

            const std::string origine =
                req.get_header_value("Origin");

            if (origine != "http://localhost:8080" &&
                origine != "http://127.0.0.1:8080")
            {
                res.status = 403;

                res.set_content(
                    R"({"message":"Origine non autorisee."})",
                    "application/json"
                );

                return;
            }

            std::string email =
                req.get_param_value("email");

            std::string password =
                req.get_param_value("password");

            if (email.empty() || password.empty() ||
                email.size() > 254 ||
                password.size() > 256 ||
                email.find('\0') != std::string::npos ||
                password.find('\0') != std::string::npos)
            {
                res.status = 400;

                res.set_content(
                    R"({"message":"Informations invalides."})",
                    "application/json"
                );

                return;
            }

            try
            {
                ConnexionBD bd(
                    ParametresBD{},
                    motDePasseBD
                );

                UtilisateurRepository utilisateurs(bd);

                ServiceAuth auth(utilisateurs);

                auto session = auth.connecter(
                    email,
                    password
                );

                if (!session)
                {
                    res.status = 401;

                    res.set_content(
                        R"({"message":"Email ou mot de passe incorrect."})",
                        "application/json"
                    );

                    return;
                }

                res.set_header(
                    "Set-Cookie",
                    "dryft_session=" +
                    session->jetonSession +
                    "; HttpOnly; SameSite=Strict; Path=/"
                );

                res.set_content(
                    R"({"message":"Connexion réussie. Bienvenue dans DRYFT !"})",
                    "application/json"
                );
            }
            catch (const std::exception&)
            {
                std::cerr << "[ERREUR] Authentification SQL\n";

                res.status = 500;

                res.set_content(
                    R"({"message":"Erreur interne du serveur."})",
                    "application/json"
                );
            }
        }
    );

    std::cout << "===============================\n";
    std::cout << "     DRYFT - APPLICATION WEB\n";
    std::cout << "===============================\n";
    std::cout << "http://localhost:8080" << std::endl;

    if (!serveur.listen("127.0.0.1", 8080))
    {
        std::cerr << "Erreur de demarrage.\n";
        return 1;
    }

    return 0;
}