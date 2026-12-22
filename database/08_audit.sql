BEGIN;

CREATE TABLE dryft.journal_audit (
    id BIGINT GENERATED ALWAYS AS IDENTITY PRIMARY KEY,

    utilisateur_id BIGINT,

    acteur_bdd NAME NOT NULL DEFAULT SESSION_USER,

    action VARCHAR(50) NOT NULL,

    entite VARCHAR(100) NOT NULL,

    entite_id TEXT,

    resultat VARCHAR(20) NOT NULL DEFAULT 'SUCCES'
        CHECK (resultat IN ('SUCCES', 'ECHEC', 'REFUSE')),

    details JSONB NOT NULL DEFAULT '{}'::JSONB,

    date_action TIMESTAMPTZ NOT NULL
        DEFAULT CURRENT_TIMESTAMP
);

CREATE INDEX idx_audit_utilisateur
    ON dryft.journal_audit(utilisateur_id);

CREATE INDEX idx_audit_date
    ON dryft.journal_audit(date_action DESC);

CREATE INDEX idx_audit_entite
    ON dryft.journal_audit(entite, entite_id);


CREATE FUNCTION dryft.audit_modification()
RETURNS TRIGGER
LANGUAGE plpgsql
SECURITY DEFINER
SET search_path = pg_catalog, pg_temp
AS $$
DECLARE
    identifiant TEXT;
BEGIN

    IF TG_TABLE_NAME = 'role_permissions' THEN

        IF TG_OP = 'DELETE' THEN
            identifiant := OLD.role_id::TEXT
                || ':' || OLD.permission_id::TEXT;
        ELSE
            identifiant := NEW.role_id::TEXT
                || ':' || NEW.permission_id::TEXT;
        END IF;

    ELSE

        IF TG_OP = 'DELETE' THEN
            identifiant := OLD.id::TEXT;
        ELSE
            identifiant := NEW.id::TEXT;
        END IF;

    END IF;

    INSERT INTO dryft.journal_audit (
        action,
        entite,
        entite_id
    )
    VALUES (
        TG_OP,
        TG_TABLE_NAME,
        identifiant
    );

    IF TG_OP = 'DELETE' THEN
        RETURN OLD;
    END IF;

    RETURN NEW;
END;
$$;


DO $$
DECLARE
    nom_table TEXT;
BEGIN
    FOREACH nom_table IN ARRAY ARRAY[
        'roles',
        'permissions',
        'role_permissions',
        'utilisateurs',
        'agences',
        'categories_vehicules',
        'vehicules',
        'clients',
        'reservations',
        'locations',
        'factures',
        'paiements',
        'maintenances'
    ]
    LOOP
        EXECUTE format(
            'CREATE TRIGGER trg_journal_audit
             AFTER INSERT OR UPDATE OR DELETE ON dryft.%I
             FOR EACH ROW
             EXECUTE FUNCTION dryft.audit_modification()',
            nom_table
        );
    END LOOP;
END;
$$;

REVOKE ALL ON dryft.journal_audit
FROM PUBLIC, dryft_app;

REVOKE EXECUTE ON FUNCTION dryft.audit_modification()
FROM PUBLIC;

COMMIT;