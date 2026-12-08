DROP TABLE IF EXISTS column_state;
DROP TABLE IF EXISTS list_state;
DROP TABLE IF EXISTS log;
DELETE FROM setting WHERE key IN ('language_id', 'update_checks.url');
