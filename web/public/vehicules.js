let flotte = [];

const liste = document.getElementById("vehicules");
const message = document.getElementById("message");

const statuts = {
    DISPONIBLE: "Disponible",
    RESERVE: "Réservé",
    EN_LOCATION: "En location",
    MAINTENANCE: "Maintenance",
    HORS_SERVICE: "Hors service"
};

const categories = {
    ECONOMIQUE: "Économique",
    SUV: "SUV",
    PREMIUM: "Premium"
};

function cellule(texte, classe = "") {
    const td = document.createElement("td");
    td.textContent = texte;

    if (classe) {
        td.className = classe;
    }

    return td;
}

function afficherVehicules() {
    const recherche =
        document.getElementById("recherche")
            .value.toLowerCase().trim();

    const categorie =
        document.getElementById("categorie").value;

    const statut =
        document.getElementById("statut").value;

    const resultats = flotte.filter(v => {
        const texte =
            `${v.marque} ${v.modele} ${v.immatriculation}`
                .toLowerCase();

        return texte.includes(recherche)
            && (!categorie || v.categorie === categorie)
            && (!statut || v.statut === statut);
    });

    liste.replaceChildren();

    document.getElementById("nombreResultats")
        .textContent = `${resultats.length} véhicule(s)`;

    message.textContent = resultats.length === 0
        ? "Aucun véhicule correspondant."
        : "";

    resultats.forEach(v => {
        const tr = document.createElement("tr");

        const nom = document.createElement("td");

        const modele = document.createElement("span");

        modele.className = "vehicle-name";
        modele.textContent = `${v.marque} ${v.modele}`;

        const annee = document.createElement("span");

        annee.className = "vehicle-year";
        annee.textContent = v.annee;

        nom.append(modele, annee);

        tr.append(
            nom,
            cellule(v.immatriculation),
            cellule(categories[v.categorie] || v.categorie),
            cellule(v.kilometrage.toLocaleString("fr-FR") + " km"),
            cellule(v.agence),
            cellule((v.tarif / 100).toFixed(2) + " DH", "price"),
            cellule(v.forfaitKm + " km")
        );

        const statusCell = document.createElement("td");

        const badge = document.createElement("span");

        badge.classList.add("status-badge", v.statut);

        badge.textContent = statuts[v.statut] || v.statut;

        statusCell.appendChild(badge);
        tr.appendChild(statusCell);

        if (typeof creerActionsVehicule === "function") {
    const actions = creerActionsVehicule(v);

    if (actions) {
        tr.appendChild(actions);
    }
}

        liste.appendChild(tr);
    });
window.dispatchEvent(new CustomEvent("dryft:vehicules", { detail: resultats }));
}

async function chargerVehicules() {
    message.textContent = "Chargement...";

    try {
        const response = await fetch("/api/vehicules", {
            cache: "no-store"
        });

        if (response.status === 401) {
            window.location.replace("/login.html");
            return;
        }

        if (!response.ok) {
            throw new Error("Accès aux véhicules impossible.");
        }

        flotte = await response.json();

        document.getElementById("total").textContent =
            flotte.length;

        document.getElementById("disponibles").textContent =
            flotte.filter(v => v.statut === "DISPONIBLE").length;

        document.getElementById("locations").textContent =
            flotte.filter(v => v.statut === "EN_LOCATION").length;

        document.getElementById("maintenance").textContent =
            flotte.filter(v => v.statut === "MAINTENANCE").length;

        afficherVehicules();

    } catch (error) {
        message.textContent = error.message;
    }
}

document.getElementById("recherche")
    .addEventListener("input", afficherVehicules);

document.getElementById("categorie")
    .addEventListener("change", afficherVehicules);

document.getElementById("statut")
    .addEventListener("change", afficherVehicules);

document.getElementById("refresh")
    .addEventListener("click", chargerVehicules);

document.getElementById("logout")
    .addEventListener("click", async () => {
        try {
            const response = await fetch(
                "/api/auth/deconnexion",
                { method: "POST" }
            );

            if (!response.ok) {
                throw new Error();
            }

            window.location.replace("/login.html");

        } catch (error) {
            message.textContent = "Erreur de déconnexion.";
        }
    });

chargerVehicules();

