const statusElement = document.getElementById("status");

document.getElementById("date").textContent =
    new Date().toLocaleDateString("fr-FR", {
        weekday: "long",
        day: "numeric",
        month: "long",
        year: "numeric"
    });

async function chargerDashboard() {
    statusElement.textContent = "Chargement des données...";

    try {
        const response = await fetch("/api/dashboard", {
            cache: "no-store"
        });

        if (response.status === 401 || response.status === 403) {
            window.location.replace("/login.html?acces=refuse");
            return;
        }

        if (!response.ok) {
            throw new Error("Erreur serveur");
        }

        const data = await response.json();

        const indicateurs = [
            "total",
            "disponibles",
            "enLocation",
            "maintenance"
        ];

        indicateurs.forEach(key => {
            document.getElementById(key).textContent = data[key];
        });

        const repartition = [
            ["Disponibles", data.disponibles, "#C5F34A"],
            ["Réservés", data.reserves, "#E9B949"],
            ["En location", data.enLocation, "#60A5FA"],
            ["Maintenance", data.maintenance, "#F59E0B"],
            ["Hors service", data.horsService, "#F87171"]
        ];

        const container = document.getElementById("distribution");

        container.replaceChildren();

        repartition.forEach(([label, valeur, couleur]) => {
            const pourcentage = data.total > 0
                ? valeur / data.total * 100
                : 0;

            const item = document.createElement("div");
            item.className = "bar-item";

            const titre = document.createElement("div");
            titre.className = "bar-label";

            const nom = document.createElement("span");
            nom.textContent = label;

            const nombre = document.createElement("span");
            nombre.textContent = valeur;

            titre.append(nom, nombre);

            const track = document.createElement("div");
            track.className = "bar-track";

            const fill = document.createElement("div");
            fill.className = "bar-fill";
            fill.style.width = pourcentage + "%";
            fill.style.background = couleur;

            track.appendChild(fill);
            item.append(titre, track);
            container.appendChild(item);
        });

        const disponibilite = data.total > 0
            ? Math.round(data.disponibles / data.total * 100)
            : 0;

        document.getElementById("availability").textContent =
            disponibilite + "%";

        document.getElementById("availabilityCircle")
            .style.background =
                `conic-gradient(
                    #C5F34A ${disponibilite}%,
                    #111417 ${disponibilite}%
                )`;

        statusElement.textContent =
            "Dernière actualisation : " +
            new Date().toLocaleTimeString("fr-FR");

    } catch (error) {
        statusElement.textContent =
            "Impossible de charger les données.";
    }
}

document.getElementById("refresh")
    .addEventListener("click", chargerDashboard);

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
            statusElement.textContent =
                "La déconnexion a échoué. Réessayez.";
        }
    });

chargerDashboard();