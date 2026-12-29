
const form = document.getElementById("loginForm");
const message = document.getElementById("message");
const button = document.getElementById("loginButton");

const password = document.getElementById("password");
const passwordToggle = document.getElementById("passwordToggle");

function afficherMotDePasse(visible) {

    password.type = visible ? "text" : "password";

    passwordToggle.textContent =
        visible ? "Masquer" : "Afficher";

    passwordToggle.setAttribute(
        "aria-pressed",
        String(visible)
    );
}

passwordToggle.addEventListener("click", () => {

    afficherMotDePasse(password.type === "password");

});

form.addEventListener("submit", async (event) => {

    event.preventDefault();

    message.textContent = "";
    message.className = "";

    button.disabled = true;
    button.textContent = "Connexion en cours...";

    form.setAttribute("aria-busy", "true");

    try {

        const response = await fetch("/api/auth/connexion", {

            method: "POST",

            body: new URLSearchParams(new FormData(form))

        });

        const data = await response.json();

        if (response.ok) {

            window.location.replace("/dashboard");
            return;

        }

        message.className = "error";

        message.textContent =
            data.message || "Connexion refusée.";

    } catch (error) {

        message.className = "error";
        message.textContent = "Serveur inaccessible.";

    } finally {

        password.value = "";
        afficherMotDePasse(false);

        button.disabled = false;
        button.textContent = "Se connecter";

        form.removeAttribute("aria-busy");
    }

});

if (new URLSearchParams(window.location.search)
        .get("acces") === "refuse") {

    message.className = "error";

    message.textContent =
        "Session invalide ou accès non autorisé.";
}

