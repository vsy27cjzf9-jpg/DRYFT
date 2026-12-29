#ifndef DRYFT_CLIENTS_API_H
#define DRYFT_CLIENTS_API_H

#include "GestionVehiculesAPI.h"
#include "../src/data/repositories/ClientRepository.h"

inline std::string jsonChampClient(
    const std::optional<std::string>& valeur
)
{
    return valeur ? jsonTexte(*valeur) : "null";
}

inline std::string jsonChampClient(
    const std::string& valeur
)
{
    return jsonTexte(valeur);
}

inline std::optional<std::string> optionClient(
    const std::string& valeur
)
{
    if (valeur.empty())
        return std::nullopt;

    return valeur;
}

inline std::int64_t lireIdClient(
    const std::string& valeur
)
{
    std::size_t position = 0;

    auto id = std::stoll(valeur, &position);

    if (id <= 0 || position != valeur.size())
        throw std::invalid_argument("ID client invalide");

    return id;
}

inline void enregistrerRoutesClients(
    httplib::Server& serveur,
    const std::string& motDePasseBD
)
{
    // Page clients protegee

    serveur.Get("/clients",
        [motDePasseBD](
            const httplib::Request& req,
            httplib::Response& res
        )
        {
            auto jeton = lireJeton(req);

            if (jeton.empty())
            {
                res.set_redirect("/login.html");
                return;
            }

            try
            {
                ConnexionBD bd(ParametresBD{}, motDePasseBD);

                bd.executer(
                    "SELECT dryft.exiger_permission("
                    "$1, 'CLIENTS_LECTURE')",
                    {jeton}
                );

                std::ifstream fichier(
                    "web/private/clients.html",
                    std::ios::binary
                );

                if (!fichier)
                {
                    res.status = 500;
                    return;
                }

                std::ostringstream contenu;
                contenu << fichier.rdbuf();

                res.set_header("Cache-Control", "no-store");

                res.set_content(
                    contenu.str(),
                    "text/html; charset=UTF-8"
                );
            }
            catch (const std::exception&)
            {
                reponseGestion(res, 403, "Acces refuse");
            }
        }
    );


    // Liste des clients

    serveur.Get("/api/clients",
        [motDePasseBD](
            const httplib::Request& req,
            httplib::Response& res
        )
        {
            auto jeton = lireJeton(req);

            if (jeton.empty())
            {
                reponseGestion(res, 401, "Session requise");
                return;
            }

            try
            {
                ConnexionBD bd(ParametresBD{}, motDePasseBD);

                ClientRepository repo(bd);

                auto clients = repo.listerTous(jeton);

                bool peutGerer = false;

                try
                {
                    bd.executer(
                        "SELECT dryft.exiger_permission("
                        "$1, 'CLIENTS_GESTION')",
                        {jeton}
                    );

                    peutGerer = true;
                }
                catch (const std::exception&)
                {
                }

                std::ostringstream json;

                json << "{\"peutGerer\":"
                     << (peutGerer ? "true" : "false")
                     << ",\"clients\":[";

                bool premier = true;

                for (const auto& c : clients)
                {
                    if (!premier)
                        json << ",";

                    premier = false;

                    json << "{\"id\":"
                         << jsonTexte(std::to_string(c.id))
                         << ",\"nom\":"
                         << jsonTexte(c.nom)
                         << ",\"prenom\":"
                         << jsonTexte(c.prenom)
                         << ",\"cin\":"
                         << jsonTexte(c.cin)
                         << ",\"dateNaissance\":"
                         << jsonChampClient(c.dateNaissance)
                         << ",\"numeroPermis\":"
                         << jsonTexte(c.numeroPermis)
                         << ",\"dateExpirationPermis\":"
                         << jsonTexte(c.dateExpirationPermis)
                         << ",\"telephone\":"
                         << jsonTexte(c.telephone)
                         << ",\"email\":"
                         << jsonChampClient(c.email)
                         << ",\"adresse\":"
                         << jsonChampClient(c.adresse)
                         << ",\"actif\":"
                         << (c.actif ? "true" : "false")
                         << "}";
                }

                json << "]}";

                res.set_header("Cache-Control", "no-store");

                res.set_content(
                    json.str(),
                    "application/json"
                );
            }
            catch (const std::exception&)
            {
                reponseGestion(res, 403, "Acces refuse");
            }
        }
    );


    // Creation et modification

    serveur.Post("/api/clients/enregistrer",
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

            auto jeton = lireJeton(req);

            if (jeton.empty())
            {
                reponseGestion(res, 401, "Session requise");
                return;
            }

            try
            {
                ConnexionBD bd(ParametresBD{}, motDePasseBD);

                ClientRepository repo(bd);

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

                Client client{};

                client.nom = req.get_param_value("nom");
                client.prenom = req.get_param_value("prenom");
                client.cin = req.get_param_value("cin");

                client.dateNaissance =
                    req.get_param_value("dateNaissance");

                client.numeroPermis =
                    req.get_param_value("numeroPermis");

                client.dateExpirationPermis =
                    req.get_param_value("dateExpirationPermis");

                client.telephone =
                    req.get_param_value("telephone");

                client.email = optionClient(
                    req.get_param_value("email")
                );

                client.adresse = optionClient(
                    req.get_param_value("adresse")
                );

                auto id = req.get_param_value("id");

                if (id.empty())
                {
                    repo.ajouter(jeton, client);
                }
                else
                {
                    client.id = lireIdClient(id);
                    repo.modifier(jeton, client);
                }

                reponseGestion(
                    res, 200, "Client enregistre avec succes."
                );
            }
            catch (const std::exception& erreur)
            {
                std::string texte = erreur.what();

                if (texte.find("clients_cin_key")
                    != std::string::npos)
                {
                    reponseGestion(
                        res, 409, "Cette CIN existe deja."
                    );
                }
                else if (texte.find("clients_numero_permis_key")
                    != std::string::npos)
                {
                    reponseGestion(
                        res, 409, "Ce permis existe deja."
                    );
                }
                else
                {
                    reponseGestion(
                        res, 409,
                        "Operation refusee. Verifiez les donnees et vos droits."
                    );
                }
            }
        }
    );


    // Desactivation

    serveur.Post("/api/clients/desactiver",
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

            auto jeton = lireJeton(req);

            if (jeton.empty())
            {
                reponseGestion(res, 401, "Session requise");
                return;
            }

            try
            {
                ConnexionBD bd(ParametresBD{}, motDePasseBD);

                ClientRepository repo(bd);

                repo.desactiver(
                    jeton,
                    lireIdClient(req.get_param_value("id"))
                );

                reponseGestion(res, 200, "Client desactive.");
            }
            catch (const std::exception&)
            {
                reponseGestion(
                    res, 409, "Desactivation impossible."
                );
            }
        }
    );
}

#endif