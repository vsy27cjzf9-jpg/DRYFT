(() => {

const icons = {

    menu: '<rect x="3" y="4" width="18" height="16" rx="2"/><path d="M9 4v16"/>',

    dashboard: '<rect x="3" y="3" width="7" height="7" rx="1"/><rect x="14" y="3" width="7" height="7" rx="1"/><rect x="3" y="14" width="7" height="7" rx="1"/><rect x="14" y="14" width="7" height="7" rx="1"/>',

    chart: '<path d="M3 3v18h18M8 16v-5M13 16V7M18 16V4"/>',

    car: '<path d="m5 17-1-4 3-6h10l3 6-1 4M4 13h16M7 17h10M5 17v3M19 17v3M7 15h1M16 15h1"/>',

    users: '<circle cx="9" cy="7" r="3"/><path d="M3 20v-3a6 6 0 0 1 12 0v3M16 4a3 3 0 0 1 0 6M17 13a5 5 0 0 1 4 5v2"/>',

    calendar: '<rect x="3" y="5" width="18" height="16" rx="2"/><path d="M7 3v4M17 3v4M3 10h18M8 15h2M14 15h2"/>',

    contract: '<path d="M6 3h9l4 4v14H6zM14 3v5h5M9 12h7M9 16h7"/>',

    home: '<path d="m3 10 9-7 9 7v11H3zM9 21v-8h6v8"/>',

    logout: '<path d="M10 3H4v18h6M14 7l5 5-5 5M8 12h11"/>',

    refresh: '<path d="M20 7V3m0 4h-4M4 17v4m0-4h4M4 7a9 9 0 0 1 16 0M20 17a9 9 0 0 1-16 0"/>',

    check: '<circle cx="12" cy="12" r="9"/><path d="m8 12 3 3 5-6"/>',

    maintenance: '<path d="M14 6a5 5 0 0 0-6 6L3 17l4 4 5-5a5 5 0 0 0 6-6l-3 3-4-4z"/>'

};

document.querySelectorAll("[data-icon]").forEach(element => {

    const icon = icons[element.dataset.icon];

    if (icon) {

        element.innerHTML =
            `<svg viewBox="0 0 24 24"
                  fill="none"
                  stroke="currentColor"
                  stroke-width="1.7"
                  stroke-linecap="round"
                  stroke-linejoin="round"
                  aria-hidden="true">
                ${icon}
            </svg>`;

    }

});

const sidebarToggle = document.getElementById("sidebarToggle");

if (sidebarToggle) {

    const mobile = window.matchMedia("(max-width: 760px)");

    document.body.classList.add("shell-ready");

    function updateMenu() {

        const expanded = mobile.matches
            ? document.body.classList.contains("mobile-menu-open")
            : !document.body.classList.contains("sidebar-collapsed");

        sidebarToggle.setAttribute(
            "aria-expanded",
            String(expanded)
        );

        sidebarToggle.setAttribute(
            "aria-label",
            expanded ? "Réduire le menu" : "Ouvrir le menu"
        );

    }

    sidebarToggle.addEventListener("click", () => {

        if (mobile.matches) {

            document.body.classList.toggle("mobile-menu-open");

        } else {

            document.body.classList.toggle("sidebar-collapsed");

        }

        updateMenu();

    });

    mobile.addEventListener("change", updateMenu);

    updateMenu();

}



})();
