BEGIN;

REVOKE SELECT ON dryft.vehicules FROM dryft_app;

DO $$
BEGIN

    IF has_any_column_privilege(
        'dryft_app',
        'dryft.vehicules',
        'SELECT'
    ) THEN

        RAISE EXCEPTION
            'Un droit de lecture residuel existe';

    END IF;

    RAISE NOTICE
        'SUCCESS: Acces direct aux vehicules interdit';

END;
$$;

COMMIT;