let reservations = [];

let options = {
    clients: [],
    vehicules: [],
    agences: []
};

let peutGerer = false;

const form = document.getElementById("reservationForm");
const dialog = document.getElementById("reservationDialog");
const message = document.getElementById("message");

function champ(nom) {
    return form.elements.namedItem(nom);
}

function cellule(texte) {
    const td = document.createElement("td");
    td.textContent = texte;
    return td;
}

function nomClient(id) {
    return options.clients.find(c => c.id === id)?.nom
        || `Client #${id}`;
}

function nomVehicule(id) {
    return options.vehicules.find(v => v.id === id)?.nom
        || `Véhicule #${id}`;
}

function dateFr(valeur) {
    const date = new Date(valeur);

    return Number.isNaN(date.getTime())
        ? valeur
        : date.toLocaleString("fr-FR");
}

function tarifDH(centimes) {
    return (centimes / 100).toFixed(2) + " DH";
}

function boutonAction(texte, classe, action) {
    const bouton = document.createElement("button");
    bouton.textContent = texte;
    bouton.className = classe;
    bouton.addEventListener("click", action);

    return bouton;
}

function afficherReservations() {
    const recherche = document.getElementById("recherche")
        .value.toLowerCase().trim();

    const filtre = document.getElementById("filtre").value;

    const resultats = reservations.filter(r => {
        const texte =
            `${r.id} ${nomClient(r.clientId)} ${nomVehicule(r.vehiculeId)}`
                .toLowerCase();

        return texte.includes(recherche)
            && (!filtre || r.statut === filtre);
    });

    const tbody = document.getElementById("reservations");
    tbody.replaceChildren();

    const libelles = {
        CONFIRMEE: "Confirmée",
        CONVERTIE: "Convertie",
        ANNULEE: "Annulée",
        EN_ATTENTE: "En attente",
        EXPIREE: "Expirée"
    };

    resultats.forEach(r => {
        const tr = document.createElement("tr");

        tr.append(
            cellule("#" + r.id),
            cellule(nomClient(r.clientId)),
            cellule(nomVehicule(r.vehiculeId)),
            cellule(dateFr(r.dateDebut)),
            cellule(dateFr(r.dateFin)),
            cellule(tarifDH(r.tarif))
        );

        const statut = document.createElement("td");

        const badge = document.createElement("span");
        badge.className = "status-badge " + r.statut;
        badge.textContent = libelles[r.statut] || r.statut;

        statut.appendChild(badge);
        tr.appendChild(statut);

        if (peutGerer) {
            const actions = document.createElement("td");
            actions.className = "vehicle-actions";

            if (r.statut === "CONFIRMEE") {
                actions.appendChild(
                    boutonAction(
                        "Préparer contrat",
                        "edit-button",
                        () => actionReservation(
                            r, "preparer",
                            "Convertir cette réservation en contrat ?"
                        )
                    )
                );
            }

            if (["CONFIRMEE", "EN_ATTENTE"].includes(r.statut)) {
                actions.appendChild(
                    boutonAction(
                        "Annuler",
                        "danger-button",
                        () => actionReservation(
                            r, "annuler",
                            "Annuler cette réservation ?"
                        )
                    )
                );
            }

            tr.appendChild(actions);
        }

        tbody.appendChild(tr);
    });

    document.getElementById("nombre").textContent =
        `${resultats.length} réservation(s)`;

    message.textContent = resultats.length === 0
        ? "Aucune réservation trouvée."
        : "";
}

async function chargerReservations() {
    try {
        const response = await fetch("/api/reservations", {
            cache: "no-store"
        });

        if (response.status === 401) {
            window.location.replace("/login.html");
            return;
        }

        if (!response.ok) {
            throw new Error("Accès aux réservations impossible.");
        }

        const data = await response.json();

        reservations = data.reservations;
        peutGerer = data.peutGerer;

        document.getElementById("actionsHeader").hidden =
            !peutGerer;

        document.getElementById("total").textContent =
            reservations.length;

        document.getElementById("confirmees").textContent =
            reservations.filter(r => r.statut === "CONFIRMEE").length;

        document.getElementById("converties").textContent =
            reservations.filter(r => r.statut === "CONVERTIE").length;

        afficherReservations();

    } catch (error) {
        message.textContent = error.message;
    }
}

function remplirSelect(select, elements, libelle) {
    select.replaceChildren();

    elements.forEach(element => {
        const option = document.createElement("option");

        option.value = element.id;
        option.textContent = libelle(element);

        select.appendChild(option);
    });
}

async function chargerOptions() {
    try {
        const response = await fetch(
            "/api/reservations/options",
            { cache: "no-store" }
        );

        if (!response.ok) return;

        options = await response.json();

        document.getElementById("ajouter").hidden = false;

        afficherReservations();

    } catch (error) {
        message.textContent = "Options indisponibles.";
    }
}

function actualiserVehicule() {
    const vehicule = options.vehicules.find(
        v => v.id === champ("vehiculeId").value
    );

    if (!vehicule) return;

    champ("agenceDepart").value = vehicule.agence;
    champ("agenceRetour").value = vehicule.agence;

    actualiserEstimation();
}

function actualiserEstimation() {
    const vehicule = options.vehicules.find(
        v => v.id === champ("vehiculeId").value
    );

    const estimation = document.getElementById("estimation");

    if (!vehicule) {
        estimation.textContent = "Sélectionnez un véhicule.";
        return;
    }

    const debut = new Date(champ("dateDebut").value);
    const fin = new Date(champ("dateFin").value);

    let texte =
        `Tarif journalier : ${tarifDH(vehicule.tarif)}\n` +
        `Forfait quotidien : ${vehicule.forfaitKm} km`;

    const jours = Math.ceil((fin - debut) / 86400000);

    if (jours > 0) {
        texte +=
            `\nEstimation pour ${jours} jour(s) : ` +
            tarifDH(vehicule.tarif * jours);
    }

    estimation.textContent = texte;
}

document.getElementById("ajouter")
    .addEventListener("click", () => {
        form.reset();

        document.getElementById("formMessage").textContent = "";

        remplirSelect(
            champ("clientId"),
            options.clients.filter(c => c.actif),
            c => c.nom
        );

        remplirSelect(
            champ("vehiculeId"),
            options.vehicules.filter(
                v => !["HORS_SERVICE", "MAINTENANCE"]
                    .includes(v.statut)
            ),
            v => `${v.nom} — ${v.immatriculation}`
        );

        remplirSelect(
            champ("agenceDepart"),
            options.agences,
            a => `${a.nom} — ${a.ville}`
        );

        remplirSelect(
            champ("agenceRetour"),
            options.agences,
            a => `${a.nom} — ${a.ville}`
        );

        actualiserVehicule();

        dialog.showModal();
    });

champ("vehiculeId").addEventListener(
    "change", actualiserVehicule
);

champ("dateDebut").addEventListener(
    "change", actualiserEstimation
);

champ("dateFin").addEventListener(
    "change", actualiserEstimation
);

async function envoyer(url, body) {
    const response = await fetch(url, {
        method: "POST",
        body
    });

    const data = await response.json();

    if (!response.ok) {
        throw new Error(data.message);
    }

    return data;
}

form.addEventListener("submit", async event => {
    event.preventDefault();

    const info = document.getElementById("formMessage");

    const debut = new Date(champ("dateDebut").value);
    const fin = new Date(champ("dateFin").value);

    if (!(fin > debut)) {
        info.textContent = "La date de retour doit être après le départ.";
        return;
    }

    const bouton = form.querySelector("[type=submit]");
    bouton.disabled = true;

    try {
        const parametres =
            new URLSearchParams(new FormData(form));

        parametres.set("dateDebut", debut.toISOString());
        parametres.set("dateFin", fin.toISOString());

        const data = await envoyer(
            "/api/reservations/creer",
            parametres
        );

        dialog.close();

        await chargerReservations();

        message.textContent = data.message;

    } catch (error) {
        info.textContent = error.message;
    } finally {
        bouton.disabled = false;
    }
});

async function actionReservation(r, action, confirmation) {
    if (!confirm(confirmation)) return;

    try {
        const data = await envoyer(
            "/api/reservations/" + action,
            new URLSearchParams({ id: r.id })
        );

        await chargerReservations();

        message.textContent = data.message;

    } catch (error) {
        message.textContent = error.message;
    }
}

document.getElementById("annuler")
    .addEventListener("click", () => dialog.close());

document.getElementById("recherche")
    .addEventListener("input", afficherReservations);

document.getElementById("filtre")
    .addEventListener("change", afficherReservations);

document.getElementById("logout")
    .addEventListener("click", async () => {
        try {
            await envoyer(
                "/api/auth/deconnexion",
                new URLSearchParams()
            );

            window.location.replace("/login.html");

        } catch (error) {
            message.textContent = error.message;
        }
    });

async function initialiser() {
    await chargerReservations();

    if (peutGerer) {
        await chargerOptions();
    }
}

initialiser();