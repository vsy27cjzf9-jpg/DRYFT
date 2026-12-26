BEGIN;

-- Ajout du nouveau role
INSERT INTO dryft.roles (code, libelle)
VALUES ('RESPONSABLE_AGENCE', 'Responsable d''agence')
ON CONFLICT (code) DO NOTHING;

-- Association des utilisateurs aux agences
ALTER TABLE dryft.utilisateurs
ADD COLUMN agence_id INTEGER
REFERENCES dryft.agences(id) ON DELETE RESTRICT;

CREATE INDEX idx_utilisateurs_agence
ON dryft.utilisateurs(agence_id);

-- Verification de l'affectation obligatoire
CREATE FUNCTION dryft.verifier_agence_responsable()
RETURNS TRIGGER
LANGUAGE plpgsql
SECURITY DEFINER
SET search_path = pg_catalog, pg_temp
AS $$
BEGIN
    IF EXISTS (
        SELECT 1
        FROM dryft.roles
        WHERE id = NEW.role_id
          AND code = 'RESPONSABLE_AGENCE'
    )
    AND NEW.agence_id IS NULL THEN
        RAISE EXCEPTION
            'Un responsable d''agence doit etre affecte a une agence';
    END IF;

    RETURN NEW;
END;
$$;

REVOKE ALL ON FUNCTION
dryft.verifier_agence_responsable() FROM PUBLIC;

CREATE TRIGGER trg_verifier_agence_responsable
BEFORE INSERT OR UPDATE
ON dryft.utilisateurs
FOR EACH ROW
EXECUTE FUNCTION dryft.verifier_agence_responsable();

COMMIT;

SELECT id, code, libelle
FROM dryft.roles
ORDER BY id;