#ifndef DRYFT_VEHICULES_API_H
#define DRYFT_VEHICULES_API_H

#include "DashboardAPI.h"

inline std::string jsonTexte(const std::string& texte)
{
    std::string resultat = "\"";

    const char* hex = "0123456789abcdef";

    for (unsigned char c : texte)
    {
        if (c == '"' || c == '\\')
        {
            resultat += '\\';
            resultat += static_cast<char>(c);
        }
        else if (c < 32)
        {
            resultat += "\\u00";
            resultat += hex[c >> 4];
            resultat += hex[c & 15];
        }
        else
        {
            resultat += static_cast<char>(c);
        }
    }

    return resultat + "\"";
}


inline std::string statutTexte(StatutVehicule statut)
{
    switch (statut)
    {
        case StatutVehicule::DISPONIBLE:
            return "DISPONIBLE";

        case StatutVehicule::RESERVE:
            return "RESERVE";

        case StatutVehicule::EN_LOCATION:
            return "EN_LOCATION";

        case StatutVehicule::MAINTENANCE:
            return "MAINTENANCE";

        case StatutVehicule::HORS_SERVICE:
            return "HORS_SERVICE";
    }

    return "INCONNU";
}


inline void enregistrerRoutesVehicules(
    httplib::Server& serveur,
    const std::string& motDePasseBD
)
{
    serveur.Get("/vehicules",
        [motDePasseBD](
            const httplib::Request& req,
            httplib::Response& res
        )
        {
            res.set_header("Cache-Control", "no-store");

            std::string jeton = lireJeton(req);

            if (jeton.empty())
            {
                res.set_redirect("/login.html");
                return;
            }

            try
            {
                ConnexionBD bd(
                    ParametresBD{},
                    motDePasseBD
                );

                VehiculeRepository repository(bd, jeton);

                repository.listerTous();

                std::ifstream fichier(
                    "web/private/vehicules.html",
                    std::ios::binary
                );

                if (!fichier)
                {
                    res.status = 500;
                    res.set_content(
                        "Page introuvable",
                        "text/plain"
                    );
                    return;
                }

                std::ostringstream contenu;
                contenu << fichier.rdbuf();

                res.set_content(
                    contenu.str(),
                    "text/html; charset=UTF-8"
                );
            }
            catch (const std::exception&)
            {
                res.status = 403;

                res.set_content(
                    "Acces refuse",
                    "text/plain"
                );
            }
        }
    );


    serveur.Get("/api/vehicules",
        [motDePasseBD](
            const httplib::Request& req,
            httplib::Response& res
        )
        {
            res.set_header("Cache-Control", "no-store");

            std::string jeton = lireJeton(req);

            if (jeton.empty())
            {
                res.status = 401;
                res.set_content(
                    R"({"message":"Session requise"})",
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

                VehiculeRepository repository(bd, jeton);

                auto flotte = repository.listerTous();

                std::ostringstream json;
                json << "[";

                bool premier = true;

                for (const auto& v : flotte)
                {
                    if (!premier)
                        json << ",";

                    premier = false;

                    TarifCategorie tarif = v->getTarif();

                    json << "{"
                         << "\"id\":"
                         << jsonTexte(
                             std::to_string(v->getId())
                         )
                         << ",\"immatriculation\":"
                         << jsonTexte(v->getImmatriculation())
                         << ",\"marque\":"
                         << jsonTexte(v->getMarque())
                         << ",\"modele\":"
                         << jsonTexte(v->getModele())
                         << ",\"categorie\":"
                         << jsonTexte(v->getCategorie())
                         << ",\"annee\":"
                         << v->getAnnee()
                         << ",\"kilometrage\":"
                         << v->getKilometrage()
                         << ",\"agence\":"
                         << v->getAgenceId()
                         << ",\"statut\":"
                         << jsonTexte(
                             statutTexte(v->getStatut())
                         )
                         << ",\"tarif\":"
                         << tarif.tarifJournalier
                         << ",\"forfaitKm\":"
                         << tarif.forfaitKm
                         << "}";
                }

                json << "]";

                res.set_content(
                    json.str(),
                    "application/json"
                );
            }
            catch (const std::exception&)
            {
                res.status = 403;

                res.set_content(
                    R"({"message":"Acces aux vehicules impossible"})",
                    "application/json"
                );
            }
        }
    );
}

#endif