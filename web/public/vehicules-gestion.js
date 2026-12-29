let optionsGestion = null;

function creerActionsVehicule(v) {
    if (!optionsGestion) {
        return null;
    }

    const td = document.createElement("td");
    td.className = "vehicle-actions";

    if (["DISPONIBLE", "HORS_SERVICE"].includes(v.statut)) {
        const modifier = document.createElement("button");

        modifier.textContent = "Modifier";
        modifier.className = "edit-button";

        modifier.addEventListener("click", () => {
            ouvrirFormulaireVehicule(v);
        });

        td.appendChild(modifier);
    }

    if (v.statut === "DISPONIBLE") {
        const desactiver = document.createElement("button");

        desactiver.className = "danger-button";
        desactiver.textContent = "Hors service";

        desactiver.addEventListener("click", () => {
            mettreHorsService(v);
        });

        td.appendChild(desactiver);
    }

    return td;
}

function ajouterOption(select, valeur, texte) {
    const option = document.createElement("option");
    option.value = valeur;
    option.textContent = texte;

    select.appendChild(option);
}

function ouvrirFormulaireVehicule(v = null) {
    const form = document.getElementById("vehicleForm");

    form.reset();

    document.getElementById("formMessage").textContent = "";

    document.getElementById("dialogTitle").textContent =
        v ? "Modifier le véhicule" : "Ajouter un véhicule";

    const agences = form.elements.namedItem("agence");
    const categories = form.elements.namedItem("categorie");

    agences.replaceChildren();
    categories.replaceChildren();

    optionsGestion.agences.forEach(a => {
        ajouterOption(agences, a.id, `${a.nom} — ${a.ville}`);
    });

    optionsGestion.categories.forEach(c => {
        ajouterOption(categories, c.code, c.libelle);
    });

    form.elements.namedItem("id").value = v?.id || "";

    form.elements.namedItem("immatriculation").value =
        v?.immatriculation || "";

    form.elements.namedItem("marque").value =
        v?.marque || "";

    form.elements.namedItem("modele").value =
        v?.modele || "";

    form.elements.namedItem("annee").value =
        v?.annee || new Date().getFullYear();

    form.elements.namedItem("kilometrage").value =
        v?.kilometrage || 0;

    if (v) {
        agences.value = v.agence;
        categories.value = v.categorie;
    }

    document.getElementById("vehicleDialog").showModal();
}

async function envoyerGestion(url, body) {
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

async function mettreHorsService(v) {
    const confirmation = confirm(
        `Mettre ${v.marque} ${v.modele} hors service ?`
    );

    if (!confirmation) {
        return;
    }

    try {
        const data = await envoyerGestion(
            "/api/vehicules/hors-service",
            new URLSearchParams({ id: v.id })
        );

        await chargerVehicules();

        document.getElementById("message").textContent =
            data.message;

    } catch (error) {
        document.getElementById("message").textContent =
            error.message;
    }
}

document.addEventListener("DOMContentLoaded", async () => {
    const form = document.getElementById("vehicleForm");
    const dialog = document.getElementById("vehicleDialog");
    const ajouter = document.getElementById("ajouterVehicule");

    document.getElementById("annulerVehicule")
        .addEventListener("click", () => dialog.close());

    ajouter.addEventListener("click", () => {
        ouvrirFormulaireVehicule();
    });

    form.addEventListener("submit", async event => {
        event.preventDefault();

        const bouton = form.querySelector("[type=submit]");
        const message = document.getElementById("formMessage");

        bouton.disabled = true;
        message.textContent = "Enregistrement...";

        try {
            const data = await envoyerGestion(
                "/api/vehicules/enregistrer",
                new URLSearchParams(new FormData(form))
            );

            dialog.close();

            await chargerVehicules();

            document.getElementById("message").textContent =
                data.message;

        } catch (error) {
            message.textContent = error.message;
        } finally {
            bouton.disabled = false;
        }
    });

    try {
        const response = await fetch(
            "/api/vehicules/options",
            { cache: "no-store" }
        );

        if (response.ok) {
            optionsGestion = await response.json();

            ajouter.hidden = false;

            document.getElementById("actionsHeader")
                .hidden = false;

            afficherVehicules();
        }

    } catch (error) {
        console.error("Options de gestion indisponibles.");
    }
});
