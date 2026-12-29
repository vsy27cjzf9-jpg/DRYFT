
const filters = document.querySelectorAll(".filter-btn");
const cards = document.querySelectorAll(".catalogue-card");
const count = document.getElementById("catalogueCount");

filters.forEach(button => {

    button.addEventListener("click", () => {

        const selected = button.dataset.filter;

        filters.forEach(item => {
            const active = item === button;

            item.classList.toggle("active", active);
            item.setAttribute("aria-pressed", String(active));
        });

        let visible = 0;

        cards.forEach(card => {

            const show =
                selected === "all" ||
                card.dataset.type === selected;

            card.hidden = !show;

            if (show) {
                visible++;
            }
        });

        count.textContent =
            visible + (visible === 1 ? " véhicule" : " véhicules");

    });

});

const reducedMotion =
    window.matchMedia("(prefers-reduced-motion: reduce)");

const road = document.querySelector(".road-showcase");
const motionButton = document.querySelector(".road-motion");

if (road && motionButton && !reducedMotion.matches) {

    road.classList.add("is-animated");
    motionButton.hidden = false;

    motionButton.addEventListener("click", () => {

        const paused = road.classList.toggle("paused");

        motionButton.textContent =
            paused ? "Reprendre animation" : "Pause animation";

        motionButton.setAttribute(
            "aria-pressed",
            String(paused)
        );
    });
}

if ("IntersectionObserver" in window && !reducedMotion.matches) {

    const observer = new IntersectionObserver(entries => {

        entries.forEach(entry => {

            if (entry.isIntersecting) {
                entry.target.classList.remove("reveal-pending");
                observer.unobserve(entry.target);
            }

        });

    }, { threshold: 0.08 });

    document.querySelectorAll(".catalogue-card, .journey-grid li")
        .forEach(element => {

            if (element.getBoundingClientRect().top > window.innerHeight) {

                element.classList.add("reveal-pending");
                observer.observe(element);
            }
        });
}

document.querySelectorAll(".mobile-menu nav a")
    .forEach(link => {

        link.addEventListener("click", () => {

            const menu = link.closest("details");

            if (menu) {
                menu.open = false;
            }
        });
    });

