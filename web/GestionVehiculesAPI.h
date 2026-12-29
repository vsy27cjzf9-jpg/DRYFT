#ifndef DRYFT_GESTION_VEHICULES_API_H
#define DRYFT_GESTION_VEHICULES_API_H

#include "VehiculesAPI.h"

#include "../src/data/repositories/GestionVehiculesRepository.h"

inline void reponseGestion(
    httplib::Response& res,
    int statut,
    const std::string& message
)
{
    res.status = statut;

    res.set_header("Cache-Control", "no-store");

    res.set_content(
        "{\"message\":" + jsonTexte(message) + "}",
        "application/json"
    );
}

inline bool origineGestionValide(
    const httplib::Request& req
)
{
    const auto host = req.get_header_value("Host");
    const auto origine = req.get_header_value("Origin");

    return
        (host == "localhost:8080" &&
         origine == "http://localhost:8080")
        ||
        (host == "127.0.0.1:8080" &&
         origine == "http://127.0.0.1:8080");
}

inline std::string erreurGestion(
    const std::exception& erreur
)
{
    std::string texte = erreur.what();

    const char* erreursConnues[] = {
        "Le kilometrage ne peut pas diminuer",
        "Vehicule engage",
        "Vehicule non modifiable",
        "Vehicule introuvable",
        "Annee invalide",
        "Kilometrage invalide",
        "Categorie introuvable",
        "Agence introuvable",
        "Informations vehicule invalides"
    };

    if (texte.find("vehicules_immatriculation_key")
        != std::string::npos)
    {
        return "Cette immatriculation existe deja.";
    }

    for (const char* message : erreursConnues)
    {
        if (texte.find(message) != std::string::npos)
            return message;
    }

    return "Operation refusee. Verifiez les informations.";
}

inline void enregistrerRoutesGestionVehicules(
    httplib::Server& serveur,
    const std::string& motDePasseBD
)
{
    // Options du formulaire et verification des droits

    serveur.Get("/api/vehicules/options",
        [motDePasseBD](
            const httplib::Request& req,
            httplib::Response& res
        )
        {
            const auto jeton = lireJeton(req);

            if (jeton.empty())
            {
                reponseGestion(res, 401, "Session requise");
                return;
            }

            try
            {
                ConnexionBD bd(ParametresBD{}, motDePasseBD);

                GestionVehiculesRepository repo(bd);

                repo.verifierPermission(jeton);

                auto agences = repo.listerAgences();
                auto categories = repo.listerCategories();

                std::ostringstream json;

                json << "{\"agences\":[";

                for (int i = 0; i < PQntuples(agences.get()); ++i)
                {
                    if (i > 0)
                        json << ",";

                    json << "{\"id\":"
                         << jsonTexte(PQgetvalue(agences.get(), i, 0))
                         << ",\"nom\":"
                         << jsonTexte(PQgetvalue(agences.get(), i, 1))
                         << ",\"ville\":"
                         << jsonTexte(PQgetvalue(agences.get(), i, 2))
                         << "}";
                }

                json << "],\"categories\":[";

                for (int i = 0; i < PQntuples(categories.get()); ++i)
                {
                    if (i > 0)
                        json << ",";

                    json << "{\"code\":"
                         << jsonTexte(PQgetvalue(categories.get(), i, 0))
                         << ",\"libelle\":"
                         << jsonTexte(PQgetvalue(categories.get(), i, 1))
                         << "}";
                }

                json << "]}";

                res.set_header("Cache-Control", "no-store");
                res.set_content(json.str(), "application/json");
            }
            catch (const std::exception&)
            {
                reponseGestion(res, 403, "Acces refuse");
            }
        }
    );


    // Creation ou modification

    serveur.Post("/api/vehicules/enregistrer",
        [motDePasseBD](
            const httplib::Request& req,
            httplib::Response& res
        )
        {
            if (!origineGestionValide(req))
            {
                reponseGestion(res, 403, "Origine refusee");
                return;
            }

            const auto jeton = lireJeton(req);

            if (jeton.empty())
            {
                reponseGestion(res, 401, "Session requise");
                return;
            }

            try
            {
                ConnexionBD bd(ParametresBD{}, motDePasseBD);

                GestionVehiculesRepository repo(bd);

                try
                {
                    repo.verifierPermission(jeton);
                }
                catch (const std::exception&)
                {
                    reponseGestion(res, 403, "Acces refuse");
                    return;
                }

                std::string id = req.get_param_value("id");

                std::optional<std::string> idSQL;

                if (!id.empty())
                    idSQL = id;

                // Refus des caracteres NUL dans les parametres.

                for (const auto& parametre : req.params)
                {
                    if (parametre.second.find('\0')
                        != std::string::npos)
                    {
                        reponseGestion(
                            res, 400, "Parametre invalide"
                        );
                        return;
                    }
                }

                repo.enregistrer(
                    jeton,
                    idSQL,
                    req.get_param_value("immatriculation"),
                    req.get_param_value("marque"),
                    req.get_param_value("modele"),
                    req.get_param_value("annee"),
                    req.get_param_value("kilometrage"),
                    req.get_param_value("agence"),
                    req.get_param_value("categorie")
                );

                reponseGestion(
                    res,
                    200,
                    "Vehicule enregistre avec succes."
                );
            }
            catch (const std::exception& erreur)
            {
                reponseGestion(res, 409, erreurGestion(erreur));
            }
        }
    );


    // Mise hors service

    serveur.Post("/api/vehicules/hors-service",
        [motDePasseBD](
            const httplib::Request& req,
            httplib::Response& res
        )
        {
            if (!origineGestionValide(req))
            {
                reponseGestion(res, 403, "Origine refusee");
                return;
            }

            const auto jeton = lireJeton(req);

            if (jeton.empty())
            {
                reponseGestion(res, 401, "Session requise");
                return;
            }

            try
            {
                const auto id = req.get_param_value("id");

                if (id.empty() ||
                    id.find('\0') != std::string::npos)
                {
                    reponseGestion(res, 400, "ID invalide");
                    return;
                }

                ConnexionBD bd(ParametresBD{}, motDePasseBD);

                GestionVehiculesRepository repo(bd);

                try
                {
                    repo.verifierPermission(jeton);
                }
                catch (const std::exception&)
                {
                    reponseGestion(res, 403, "Acces refuse");
                    return;
                }

                repo.mettreHorsService(jeton, id);

                reponseGestion(
                    res,
                    200,
                    "Vehicule mis hors service."
                );
            }
            catch (const std::exception& erreur)
            {
                reponseGestion(res, 409, erreurGestion(erreur));
            }
        }
    );
}

#endif