let clients = [];
let peutGerer = false;

const form = document.getElementById("clientForm");
const dialog = document.getElementById("clientDialog");
const message = document.getElementById("message");

function ouvrirClient(client = null) {
    form.reset();

    document.getElementById("dialogTitle").textContent =
        client ? "Modifier le client" : "Nouveau client";

    document.getElementById("formMessage").textContent = "";

    const champs = [
        "id",
        "nom",
        "prenom",
        "cin",
        "dateNaissance",
        "numeroPermis",
        "dateExpirationPermis",
        "telephone",
        "email",
        "adresse"
    ];

    champs.forEach(champ => {
        form.elements.namedItem(champ).value =
            client?.[champ] ?? "";
    });

    dialog.showModal();
}

function cellule(texte) {
    const td = document.createElement("td");
    td.textContent = texte;
    return td;
}

function boutonAction(texte, classe, action) {
    const bouton = document.createElement("button");
    bouton.textContent = texte;
    bouton.className = classe;
    bouton.addEventListener("click", action);
    return bouton;
}

function afficherClients() {
    const recherche = document.getElementById("recherche")
        .value.toLowerCase().trim();

    const filtre = document.getElementById("filtre").value;

    const resultats = clients.filter(c => {
        const texte =
            `${c.nom} ${c.prenom} ${c.cin} ${c.telephone}`
                .toLowerCase();

        return texte.includes(recherche)
            && (!filtre ||
                (filtre === "actif" && c.actif) ||
                (filtre === "inactif" && !c.actif));
    });

    const tbody = document.getElementById("clients");
    tbody.replaceChildren();

    document.getElementById("nombre").textContent =
        `${resultats.length} client(s)`;

    resultats.forEach(c => {
        const tr = document.createElement("tr");

        tr.append(
            cellule(`${c.prenom} ${c.nom}`),
            cellule(c.cin),
            cellule(c.telephone),
            cellule(c.numeroPermis),
            cellule(c.dateExpirationPermis)
        );

        const statut = document.createElement("td");
        const badge = document.createElement("span");

        badge.className = "status-badge " +
            (c.actif ? "client-active" : "client-inactive");

        badge.textContent = c.actif ? "Actif" : "Inactif";

        statut.appendChild(badge);
        tr.appendChild(statut);

        if (peutGerer) {
            const actions = document.createElement("td");
            actions.className = "vehicle-actions";

            if (c.actif) {
                actions.append(
                    boutonAction(
                        "Modifier",
                        "edit-button",
                        () => ouvrirClient(c)
                    ),
                    boutonAction(
                        "Désactiver",
                        "danger-button",
                        () => desactiverClient(c)
                    )
                );
            }

            tr.appendChild(actions);
        }

        tbody.appendChild(tr);
    });

    message.textContent = resultats.length === 0
        ? "Aucun client trouvé."
        : "";
}

async function chargerClients() {
    try {
        const response = await fetch("/api/clients", {
            cache: "no-store"
        });

        if (response.status === 401) {
            window.location.replace("/login.html");
            return;
        }

        if (!response.ok) {
            throw new Error("Accès aux clients impossible.");
        }

        const data = await response.json();

        clients = data.clients;
        peutGerer = data.peutGerer;

        document.getElementById("ajouter").hidden = !peutGerer;

        document.getElementById("actionsHeader").hidden =
            !peutGerer;

        document.getElementById("total").textContent =
            clients.length;

        document.getElementById("actifs").textContent =
            clients.filter(c => c.actif).length;

        document.getElementById("inactifs").textContent =
            clients.filter(c => !c.actif).length;

        afficherClients();

    } catch (error) {
        message.textContent = error.message;
    }
}

async function envoyerClient(url, body) {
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

    const submit = form.querySelector("[type=submit]");
    const info = document.getElementById("formMessage");

    submit.disabled = true;

    try {
        const data = await envoyerClient(
            "/api/clients/enregistrer",
            new URLSearchParams(new FormData(form))
        );

        dialog.close();

        await chargerClients();

        message.textContent = data.message;

    } catch (error) {
        info.textContent = error.message;
    } finally {
        submit.disabled = false;
    }
});

async function desactiverClient(client) {
    if (!confirm(
        `Désactiver ${client.prenom} ${client.nom} ?`
    )) {
        return;
    }

    try {
        const data = await envoyerClient(
            "/api/clients/desactiver",
            new URLSearchParams({ id: client.id })
        );

        await chargerClients();

        message.textContent = data.message;

    } catch (error) {
        message.textContent = error.message;
    }
}

document.getElementById("ajouter")
    .addEventListener("click", () => ouvrirClient());

document.getElementById("annuler")
    .addEventListener("click", () => dialog.close());

document.getElementById("recherche")
    .addEventListener("input", afficherClients);

document.getElementById("filtre")
    .addEventListener("change", afficherClients);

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

chargerClients();