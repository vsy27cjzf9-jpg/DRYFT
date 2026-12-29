(() => {

    const heading = document.querySelector(".table-heading");
    const table = document.querySelector(".table-wrapper");
    const message = document.getElementById("message");

    if (!heading || !table || !message) {
        return;
    }

    const switcher = document.createElement("div");
    switcher.className = "view-switch";

    switcher.innerHTML = `
        <button type="button" id="viewCatalogue"
                class="active" aria-pressed="true">
            Catalogue
        </button>

        <button type="button" id="viewTable"
                aria-pressed="false">
            Tableau
        </button>
    `;

    heading.insertBefore(
        switcher,
        document.getElementById("nombreResultats")
    );

    const catalogue = document.createElement("div");
    catalogue.className = "vehicle-catalogue";

    message.after(catalogue);

    const catalogueButton =
        document.getElementById("viewCatalogue");

    const tableButton =
        document.getElementById("viewTable");

    function changerVue(mode) {

        const isCatalogue = mode === "catalogue";

        catalogue.hidden = !isCatalogue;
        table.hidden = isCatalogue;

        catalogueButton.classList.toggle("active", isCatalogue);
        tableButton.classList.toggle("active", !isCatalogue);

        catalogueButton.setAttribute(
            "aria-pressed", String(isCatalogue)
        );

        tableButton.setAttribute(
            "aria-pressed", String(!isCatalogue)
        );
    }

    catalogueButton.addEventListener(
        "click", () => changerVue("catalogue")
    );

    tableButton.addEventListener(
        "click", () => changerVue("table")
    );

    changerVue("catalogue");

    function normaliser(texte) {

        return texte
            .normalize("NFD")
            .replace(/[\u0300-\u036f]/g, "")
            .toLowerCase()
            .replace(/[^a-z0-9]+/g, " ")
            .trim();
    }

    const photos = {
        "toyota yaris": ["categories.png", "top"],
        "renault clio": ["catalogue.png", "top"],
        "hyundai tucson": ["categories.png", "center"],
        "volkswagen tiguan": ["catalogue.png", "center"],
        "bmw serie 3": ["categories.png", "bottom"],
        "mercedes benz classe c": ["catalogue.png", "bottom"]
    };

    function creerElement(tag, clase, texte) {

        const element = document.createElement(tag);

        if (clase) {
            element.className = clase;
        }

        if (texte !== undefined) {
            element.textContent = texte;
        }

        return element;
    }

    function creerCarte(v) {

        const carte = creerElement(
            "article", "vehicle-card"
        );

        const nomComplet = `${v.marque} ${v.modele}`;

        const photo = creerElement(
            "div", "vehicle-card-photo"
        );

        const image = photos[normaliser(nomComplet)];

        if (image) {

            photo.style.backgroundImage =
                `url("/images/${image[0]}")`;

            photo.style.backgroundPosition =
                `center ${image[1]}`;

            photo.setAttribute("role", "img");

            photo.setAttribute(
                "aria-label",
                `Illustration de ${nomComplet}`
            );

        } else {

            photo.classList.add("no-photo");
            photo.textContent = "Visuel non disponible";
        }

        const badge = creerElement(
            "span",
            "status-badge " + v.statut,
            statuts[v.statut] || v.statut
        );

        photo.appendChild(badge);

        const contenu = creerElement(
            "div", "vehicle-card-content"
        );

        const categorie = creerElement(
            "p",
            "vehicle-category",
            categories[v.categorie] || v.categorie
        );

        const titre = creerElement(
            "h3", "", nomComplet
        );

        const identification = creerElement(
            "p",
            "vehicle-identification",
            `${v.annee} · ${v.immatriculation}`
        );

        const specifications = creerElement(
            "div", "vehicle-specifications"
        );

        const kilometrage = creerElement(
            "div", "vehicle-specification"
        );

        kilometrage.append(
            creerElement("span", "", "Kilométrage"),
            creerElement(
                "strong",
                "",
                Number(v.kilometrage).toLocaleString("fr-FR") + " km"
            )
        );

        const agence = creerElement(
            "div", "vehicle-specification"
        );

        let nomAgence = `Agence ${v.agence}`;

        if (typeof optionsGestion !== "undefined" && optionsGestion) {

            const trouvee = optionsGestion.agences.find(
                a => String(a.id) === String(v.agence)
            );

            if (trouvee) {
                nomAgence = trouvee.nom;
            }
        }

        agence.append(
            creerElement("span", "", "Agence"),
            creerElement("strong", "", nomAgence)
        );

        specifications.append(kilometrage, agence);

        const tarif = creerElement(
            "div", "vehicle-card-price"
        );

        const montant = creerElement(
            "strong",
            "",
            (Number(v.tarif) / 100).toFixed(2) + " DH"
        );

        tarif.append(
            montant,
            creerElement("span", "", " / jour")
        );

        const forfait = creerElement(
            "p",
            "vehicle-forfait",
            `${v.forfaitKm} km inclus par jour`
        );

        contenu.append(
            categorie,
            titre,
            identification,
            specifications,
            tarif,
            forfait
        );

        // Réutilisation des actions existantes.
        if (typeof creerActionsVehicule === "function") {

            const actions = creerActionsVehicule(v);

            if (actions && actions.childElementCount > 0) {

                const footer = creerElement(
                    "div", "vehicle-card-actions"
                );

                footer.append(...Array.from(actions.children));

                contenu.appendChild(footer);
            }
        }

        carte.append(photo, contenu);

        return carte;
    }

    function afficherCatalogue(resultats) {

        catalogue.replaceChildren();

        resultats.forEach(vehicule => {

            catalogue.appendChild(creerCarte(vehicule));

        });
    }

    window.addEventListener("dryft:vehicules", event => {

        afficherCatalogue(event.detail);

    });

    // Si la requête initiale est déjà terminée.
    if (typeof flotte !== "undefined" && flotte.length > 0) {

        afficherVehicules();

    }

})();