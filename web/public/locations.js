let locations = [];
let peutGerer = false;
let operation = "";

const form = document.getElementById("inspectionForm");
const dialog = document.getElementById("inspectionDialog");
const message = document.getElementById("message");

const statuts = {
    PREPAREE: "Préparé",
    ACTIVE: "Actif",
    CLOTUREE: "Clôturé",
    ANNULEE: "Annulé"
};

const etats = {
    BON_ETAT: "Bon état",
    DOMMAGES_MINEURS: "Dommages mineurs",
    DOMMAGES_MAJEURS: "Dommages majeurs"
};

function cellule(texte) {
    const td = document.createElement("td");
    td.textContent = texte ?? "—";
    return td;
}

function dateFr(valeur) {
    if (!valeur) return "—";

    const date = new Date(valeur);

    return Number.isNaN(date.getTime())
        ? valeur
        : date.toLocaleString("fr-FR");
}

function boutonAction(texte, classe, action) {
    const bouton = document.createElement("button");

    bouton.textContent = texte;
    bouton.className = classe;

    bouton.addEventListener("click", action);

    return bouton;
}

function afficherLocations() {
    const recherche = document.getElementById("recherche")
        .value.toLowerCase().trim();

    const filtre = document.getElementById("filtre").value;

    const resultats = locations.filter(l => {
        const texte =
            `${l.numeroContrat} ${l.vehicule}`.toLowerCase();

        return texte.includes(recherche)
            && (!filtre || l.statut === filtre);
    });

    const tbody = document.getElementById("locations");

    tbody.replaceChildren();

    resultats.forEach(l => {
        const tr = document.createElement("tr");

        const distance =
            l.kmDepart !== null && l.kmRetour !== null
                ? (l.kmRetour - l.kmDepart) + " km"
                : "—";

        tr.append(
            cellule(l.numeroContrat),
            cellule(l.vehicule),
            cellule(dateFr(l.dateDepart)),
            cellule(dateFr(l.dateRetour)),
            cellule(distance)
        );

        const tdStatut = document.createElement("td");

        const badge = document.createElement("span");

        badge.className = "status-badge " + l.statut;
        badge.textContent = statuts[l.statut] || l.statut;

        tdStatut.appendChild(badge);

        tr.appendChild(tdStatut);

        const actions = document.createElement("td");
        actions.className = "vehicle-actions";

        actions.appendChild(
            boutonAction(
                "Détails",
                "edit-button",
                () => afficherDetails(l)
            )
        );

        if (peutGerer && l.statut === "PREPAREE") {
            actions.appendChild(
                boutonAction(
                    "Démarrer",
                    "edit-button",
                    () => ouvrirInspection(l, "demarrer")
                )
            );
        }

        if (peutGerer && l.statut === "ACTIVE") {
            actions.appendChild(
                boutonAction(
                    "Clôturer",
                    "edit-button",
                    () => ouvrirInspection(l, "cloturer")
                )
            );
        }

        tr.appendChild(actions);
        tbody.appendChild(tr);
    });

    document.getElementById("nombre").textContent =
        `${resultats.length} contrat(s)`;

    message.textContent = resultats.length === 0
        ? "Aucun contrat trouvé."
        : "";
}

async function chargerLocations() {
    try {
        const response = await fetch("/api/locations", {
            cache: "no-store"
        });

        if (response.status === 401) {
            window.location.replace("/login.html");
            return;
        }

        if (!response.ok) {
            throw new Error("Accès aux contrats impossible.");
        }

        const data = await response.json();

        locations = data.locations;
        peutGerer = data.peutGerer;

        document.getElementById("total").textContent =
            locations.length;

        document.getElementById("prepares").textContent =
            locations.filter(l => l.statut === "PREPAREE").length;

        document.getElementById("actives").textContent =
            locations.filter(l => l.statut === "ACTIVE").length;

        document.getElementById("clotures").textContent =
            locations.filter(l => l.statut === "CLOTUREE").length;

        afficherLocations();

    } catch (error) {
        message.textContent = error.message;
    }
}

function ouvrirInspection(location, action) {
    operation = action;

    form.reset();

    form.elements.namedItem("id").value = location.id;

    const km = form.elements.namedItem("kilometrage");

    km.min = action === "cloturer"
        ? location.kmDepart ?? 0
        : 0;

    km.placeholder = action === "cloturer"
        ? `Minimum : ${location.kmDepart ?? 0} km`
        : "Kilométrage relevé";

    document.getElementById("inspectionTitle").textContent =
        action === "demarrer"
            ? "Inspection de départ"
            : "Inspection de retour";

    document.getElementById("inspectionVehicule").textContent =
        location.vehicule + " — " + location.numeroContrat;

    document.getElementById("confirmer").textContent =
        action === "demarrer"
            ? "Démarrer la location"
            : "Clôturer la location";

    document.getElementById("formMessage").textContent = "";

    dialog.showModal();
}

function afficherDetails(l) {
    const container = document.getElementById("details");

    container.replaceChildren();

    const donnees = [
        ["Contrat", l.numeroContrat],
        ["Véhicule", l.vehicule],
        ["Statut", statuts[l.statut]],
        ["Tarif journalier", (l.tarif / 100).toFixed(2) + " DH"],
        ["Forfait quotidien", l.forfaitKm + " km"],
        ["Date de départ", dateFr(l.dateDepart)],
        ["Date de retour", dateFr(l.dateRetour)],
        ["Kilométrage départ", l.kmDepart],
        ["Kilométrage retour", l.kmRetour],
        ["Carburant départ", l.carburantDepart !== null
            ? l.carburantDepart + "%" : null],
        ["Carburant retour", l.carburantRetour !== null
            ? l.carburantRetour + "%" : null],
        ["État départ", etats[l.etatDepart]],
        ["État retour", etats[l.etatRetour]],
        ["Observations départ", l.observationsDepart],
        ["Observations retour", l.observationsRetour]
    ];

    donnees.forEach(([label, valeur]) => {
        const item = document.createElement("div");
        item.className = "detail-item";

        const titre = document.createElement("span");
        titre.textContent = label;

        const contenu = document.createElement("strong");
        contenu.textContent = valeur ?? "—";

        item.append(titre, contenu);

        container.appendChild(item);
    });

    document.getElementById("detailsDialog").showModal();
}

form.addEventListener("submit", async event => {
    event.preventDefault();

    const bouton = document.getElementById("confirmer");
    const info = document.getElementById("formMessage");

    bouton.disabled = true;

    try {
        const response = await fetch(
            "/api/locations/" + operation,
            {
                method: "POST",
                body: new URLSearchParams(new FormData(form))
            }
        );

        const data = await response.json();

        if (!response.ok) {
            throw new Error(data.message);
        }

        dialog.close();

        await chargerLocations();

        message.textContent = data.message;

    } catch (error) {
        info.textContent = error.message;
    } finally {
        bouton.disabled = false;
    }
});

document.getElementById("annuler")
    .addEventListener("click", () => dialog.close());

document.getElementById("fermerDetails")
    .addEventListener("click", () => {
        document.getElementById("detailsDialog").close();
    });

document.getElementById("recherche")
    .addEventListener("input", afficherLocations);

document.getElementById("filtre")
    .addEventListener("change", afficherLocations);

document.getElementById("logout")
    .addEventListener("click", async () => {
        try {
            const response = await fetch(
                "/api/auth/deconnexion",
                { method: "POST" }
            );

            if (!response.ok) throw new Error();

            window.location.replace("/login.html");

        } catch (error) {
            message.textContent = "Erreur de déconnexion.";
        }
    });

chargerLocations();