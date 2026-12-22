BEGIN;

-- Rule 1: Prevent overpayments

ALTER TABLE dryft.factures
ADD COLUMN montant_encaisse BIGINT NOT NULL DEFAULT 0;

UPDATE dryft.factures f
SET montant_encaisse = p.total
FROM (
    SELECT facture_id, SUM(montant) AS total
    FROM dryft.paiements
    GROUP BY facture_id
) p
WHERE f.id = p.facture_id;

ALTER TABLE dryft.factures
ADD CONSTRAINT chk_montant_encaisse
CHECK (
    montant_encaisse >= 0
    AND montant_encaisse <= montant_total
);

CREATE FUNCTION dryft.actualiser_paiement()
RETURNS TRIGGER
LANGUAGE plpgsql
AS $$
BEGIN

    IF TG_OP = 'INSERT' THEN

        UPDATE dryft.factures
        SET montant_encaisse = montant_encaisse + NEW.montant
        WHERE id = NEW.facture_id;

    ELSIF TG_OP = 'UPDATE' THEN

        IF OLD.facture_id <> NEW.facture_id THEN
            RAISE EXCEPTION
                'Impossible de transferer un paiement vers une autre facture';
        END IF;

        UPDATE dryft.factures
        SET montant_encaisse =
            montant_encaisse - OLD.montant + NEW.montant
        WHERE id = NEW.facture_id;

    ELSIF TG_OP = 'DELETE' THEN

        UPDATE dryft.factures
        SET montant_encaisse = montant_encaisse - OLD.montant
        WHERE id = OLD.facture_id;

    END IF;

    RETURN NULL;
END;
$$;

CREATE TRIGGER trg_actualiser_paiement
AFTER INSERT OR UPDATE OR DELETE ON dryft.paiements
FOR EACH ROW
EXECUTE FUNCTION dryft.actualiser_paiement();


-- Rule 2: Invoice only closed rentals

CREATE FUNCTION dryft.verifier_facturation()
RETURNS TRIGGER
LANGUAGE plpgsql
AS $$
DECLARE
    statut_location VARCHAR(30);
BEGIN

    SELECT statut
    INTO statut_location
    FROM dryft.locations
    WHERE id = NEW.location_id
    FOR UPDATE;

    IF statut_location IS DISTINCT FROM 'CLOTUREE' THEN
        RAISE EXCEPTION
            'La location doit etre cloturee avant la facturation'
            USING ERRCODE = '23514';
    END IF;

    RETURN NEW;
END;
$$;

CREATE TRIGGER trg_verifier_facturation
BEFORE INSERT OR UPDATE OF location_id ON dryft.factures
FOR EACH ROW
EXECUTE FUNCTION dryft.verifier_facturation();


-- Rule 3: Prevent reopening closed rentals

CREATE FUNCTION dryft.proteger_location_cloturee()
RETURNS TRIGGER
LANGUAGE plpgsql
AS $$
BEGIN

    IF OLD.statut = 'CLOTUREE'
       AND NEW.statut <> 'CLOTUREE' THEN

        RAISE EXCEPTION
            'Une location cloturee ne peut pas etre rouverte'
            USING ERRCODE = '23514';

    END IF;

    RETURN NEW;
END;
$$;

CREATE TRIGGER trg_proteger_location
BEFORE UPDATE OF statut ON dryft.locations
FOR EACH ROW
EXECUTE FUNCTION dryft.proteger_location_cloturee();


-- Rule 4: Prevent conflicts between rentals and maintenance

CREATE FUNCTION dryft.verifier_conflit_vehicule()
RETURNS TRIGGER
LANGUAGE plpgsql
AS $$
BEGIN

    IF TG_TABLE_NAME = 'locations' AND NEW.statut = 'ACTIVE' THEN

        PERFORM id
        FROM dryft.vehicules
        WHERE id = NEW.vehicule_id
        FOR NO KEY UPDATE;

        IF EXISTS (
            SELECT 1
            FROM dryft.maintenances
            WHERE vehicule_id = NEW.vehicule_id
            AND statut = 'EN_COURS'
        ) THEN

            RAISE EXCEPTION
                'Ce vehicule est actuellement en maintenance'
                USING ERRCODE = '23514';

        END IF;

    ELSIF TG_TABLE_NAME = 'maintenances'
          AND NEW.statut = 'EN_COURS' THEN

        PERFORM id
        FROM dryft.vehicules
        WHERE id = NEW.vehicule_id
        FOR NO KEY UPDATE;

        IF EXISTS (
            SELECT 1
            FROM dryft.locations
            WHERE vehicule_id = NEW.vehicule_id
            AND statut = 'ACTIVE'
        ) THEN

            RAISE EXCEPTION
                'Ce vehicule est actuellement en location'
                USING ERRCODE = '23514';

        END IF;

    END IF;

    RETURN NEW;
END;
$$;

CREATE TRIGGER trg_conflit_location
BEFORE INSERT OR UPDATE ON dryft.locations
FOR EACH ROW
EXECUTE FUNCTION dryft.verifier_conflit_vehicule();

CREATE TRIGGER trg_conflit_maintenance
BEFORE INSERT OR UPDATE ON dryft.maintenances
FOR EACH ROW
EXECUTE FUNCTION dryft.verifier_conflit_vehicule();

COMMIT;