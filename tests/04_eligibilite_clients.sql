BEGIN;

DO $$
DECLARE
    v_client_id BIGINT;

    v_eco BIGINT;
    v_suv BIGINT;
    v_premium BIGINT;

    v_debut TIMESTAMPTZ;
    v_fin TIMESTAMPTZ;

    v_total INTEGER := 0;
    v_reussis INTEGER := 0;

    v_erreur TEXT;
    t RECORD;

BEGIN

    -- Periode de location de reference

    v_debut := TIMESTAMP '2030-06-15 10:00:00'
        AT TIME ZONE 'Africa/Casablanca';

    v_fin := TIMESTAMP '2030-06-17 10:00:00'
        AT TIME ZONE 'Africa/Casablanca';


    -- Recuperation d'un vehicule par categorie

    SELECT
        MIN(v.id) FILTER (
            WHERE c.code = 'ECONOMIQUE'
        ),
        MIN(v.id) FILTER (
            WHERE c.code = 'SUV'
        ),
        MIN(v.id) FILTER (
            WHERE c.code = 'PREMIUM'
        )

    INTO v_eco, v_suv, v_premium

    FROM dryft.vehicules v

    JOIN dryft.categories_vehicules c
        ON c.id = v.categorie_id;

    IF v_eco IS NULL
       OR v_suv IS NULL
       OR v_premium IS NULL THEN

        RAISE EXCEPTION
            'Les trois categories sont necessaires';

    END IF;


    -- Client temporaire

    INSERT INTO dryft.clients (
        nom,
        prenom,
        cin,
        numero_permis,
        date_expiration_permis,
        telephone,
        date_naissance
    )
    VALUES (
        'Test',
        'Eligibilite',
        'ELIG' || txid_current(),
        'PER' || txid_current(),
        DATE '2035-12-31',
        '0600000000',
        DATE '1990-01-01'
    )
    RETURNING id INTO v_client_id;


    -- Scenarios de test

    FOR t IN

        SELECT * FROM (
            VALUES

            (
                'Economique - 20 ans refuse',
                DATE '2010-06-15',
                DATE '2035-12-31',
                TRUE, v_eco, 'Age insuffisant'
            ),
            (
                'Economique - 21 ans accepte',
                DATE '2009-06-15',
                DATE '2035-12-31',
                TRUE, v_eco, NULL
            ),
            (
                'SUV - 21 ans refuse',
                DATE '2009-06-15',
                DATE '2035-12-31',
                TRUE, v_suv, 'Age insuffisant'
            ),
            (
                'SUV - 23 ans accepte',
                DATE '2007-06-15',
                DATE '2035-12-31',
                TRUE, v_suv, NULL
            ),
            (
                'Premium - 23 ans refuse',
                DATE '2007-06-15',
                DATE '2035-12-31',
                TRUE, v_premium, 'Age insuffisant'
            ),
            (
                'Premium - 25 ans accepte',
                DATE '2005-06-15',
                DATE '2035-12-31',
                TRUE, v_premium, NULL
            ),
            (
                'Anniversaire non atteint',
                DATE '2009-06-16',
                DATE '2035-12-31',
                TRUE, v_eco, 'Age insuffisant'
            ),
            (
                'Permis expire',
                DATE '1990-01-01',
                DATE '2030-06-14',
                TRUE, v_eco, 'Permis de conduire'
            ),
            (
                'Permis expire pendant la location',
                DATE '1990-01-01',
                DATE '2030-06-16',
                TRUE, v_eco, 'Permis de conduire'
            ),
            (
                'Permis valable jusquau retour',
                DATE '1990-01-01',
                DATE '2030-06-17',
                TRUE, v_eco, NULL
            ),
            (
                'Date de naissance manquante',
                NULL::DATE,
                DATE '2035-12-31',
                TRUE, v_eco, 'Date de naissance'
            ),
            (
                'Client desactive',
                DATE '1990-01-01',
                DATE '2035-12-31',
                FALSE, v_eco, 'Client desactive'
            )

        ) AS scenarios (
            nom,
            naissance,
            expiration,
            actif,
            vehicule_id,
            erreur_attendue
        )

    LOOP

        v_total := v_total + 1;

        UPDATE dryft.clients
        SET
            date_naissance = t.naissance,
            date_expiration_permis = t.expiration,
            actif = t.actif
        WHERE id = v_client_id;

        v_erreur := NULL;

        BEGIN

            PERFORM dryft.verifier_eligibilite_client(
                v_client_id,
                t.vehicule_id,
                v_debut,
                v_fin
            );

        EXCEPTION
            WHEN raise_exception THEN
                v_erreur := SQLERRM;
        END;


        -- Comparaison avec le resultat attendu

        IF (
            t.erreur_attendue IS NULL
            AND v_erreur IS NULL
        ) OR (
            t.erreur_attendue IS NOT NULL
            AND v_erreur IS NOT NULL
            AND position(
                t.erreur_attendue IN v_erreur
            ) > 0
        ) THEN

            v_reussis := v_reussis + 1;

            RAISE NOTICE '[PASS] %', t.nom;

        ELSE

            RAISE EXCEPTION
                '[FAIL] % - Erreur obtenue : %',
                t.nom,
                v_erreur;

        END IF;

    END LOOP;

    RAISE NOTICE 'SUCCESS: %/% TESTS PASSED',
        v_reussis,
        v_total;

END;
$$;

ROLLBACK;