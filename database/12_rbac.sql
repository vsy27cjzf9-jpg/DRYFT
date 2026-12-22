BEGIN;

INSERT INTO dryft.permissions (code, description)
VALUES
    ('TABLEAU_BORD', 'Consulter le tableau de bord'),

    ('VEHICULES_LECTURE', 'Consulter les vehicules'),
    ('VEHICULES_GESTION', 'Gerer les vehicules'),

    ('CLIENTS_LECTURE', 'Consulter les clients'),
    ('CLIENTS_GESTION', 'Gerer les clients'),

    ('LOCATIONS_LECTURE', 'Consulter les locations'),
    ('LOCATIONS_GESTION', 'Gerer les reservations et locations'),

    ('FACTURES_LECTURE', 'Consulter les factures'),
    ('FACTURES_GESTION', 'Generer les factures'),
    ('PAIEMENTS_GESTION', 'Gerer les paiements'),

    ('MAINTENANCE_LECTURE', 'Consulter les maintenances'),
    ('MAINTENANCE_GESTION', 'Gerer les maintenances'),

    ('TELEMETRIE_LECTURE', 'Consulter les releves'),
    ('TELEMETRIE_IMPORT', 'Importer les trames telemetriques'),

    ('UTILISATEURS_GESTION', 'Gerer les utilisateurs'),
    ('AUDIT_LECTURE', 'Consulter le journal audit'),

    ('RAPPORTS_LECTURE', 'Consulter les rapports'),

    ('MES_LOCATIONS', 'Consulter ses propres locations'),
    ('MES_FACTURES', 'Consulter ses propres factures'),
    ('PROFIL_PERSONNEL', 'Acceder a son profil')

ON CONFLICT (code) DO NOTHING;


INSERT INTO dryft.role_permissions (
    role_id,
    permission_id
)

SELECT r.id, p.id

FROM dryft.roles r
CROSS JOIN dryft.permissions p

WHERE

    -- Administrator
    r.code = 'ADMIN'

    OR

    -- Rental agent
    (
        r.code = 'AGENT_LOCATION'

        AND p.code IN (
            'TABLEAU_BORD',
            'VEHICULES_LECTURE',
            'CLIENTS_LECTURE',
            'CLIENTS_GESTION',
            'LOCATIONS_LECTURE',
            'LOCATIONS_GESTION',
            'FACTURES_LECTURE',
            'FACTURES_GESTION',
            'PAIEMENTS_GESTION',
            'PROFIL_PERSONNEL'
        )
    )

    OR

    -- Fleet manager
    (
        r.code = 'RESPONSABLE_FLOTTE'

        AND p.code IN (
            'TABLEAU_BORD',
            'VEHICULES_LECTURE',
            'VEHICULES_GESTION',
            'LOCATIONS_LECTURE',
            'MAINTENANCE_LECTURE',
            'MAINTENANCE_GESTION',
            'TELEMETRIE_LECTURE',
            'RAPPORTS_LECTURE',
            'PROFIL_PERSONNEL'
        )
    )

    OR

    -- Technician
    (
        r.code = 'TECHNICIEN'

        AND p.code IN (
            'VEHICULES_LECTURE',
            'MAINTENANCE_LECTURE',
            'MAINTENANCE_GESTION',
            'TELEMETRIE_LECTURE',
            'TELEMETRIE_IMPORT',
            'PROFIL_PERSONNEL'
        )
    )

    OR

    -- Customer
    (
        r.code = 'CLIENT'

        AND p.code IN (
            'MES_LOCATIONS',
            'MES_FACTURES',
            'PROFIL_PERSONNEL'
        )
    )

ON CONFLICT (role_id, permission_id) DO NOTHING;

COMMIT;