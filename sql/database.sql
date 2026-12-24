-- Sistema di Gestione delle Spese Personali e del Budget (SQLite)
PRAGMA foreign_keys = ON;

-- a) Creazione del database
CREATE TABLE IF NOT EXISTS categorie (
    id    INTEGER PRIMARY KEY AUTOINCREMENT,
    nome  TEXT NOT NULL UNIQUE COLLATE NOCASE CHECK (length(trim(nome)) > 0)
);

CREATE TABLE IF NOT EXISTS spese (
    id           INTEGER PRIMARY KEY AUTOINCREMENT,
    data         TEXT    NOT NULL CHECK (date(data) IS NOT NULL AND date(data) = data),
    importo      REAL    NOT NULL CHECK (importo > 0),
    categoria_id INTEGER NOT NULL,
    descrizione  TEXT,
    FOREIGN KEY (categoria_id) REFERENCES categorie(id)
);

CREATE TABLE IF NOT EXISTS budget (
    id           INTEGER PRIMARY KEY AUTOINCREMENT,
    mese         TEXT    NOT NULL CHECK (date(mese || '-01') IS NOT NULL AND length(mese) = 7),
    categoria_id INTEGER NOT NULL,
    importo      REAL    NOT NULL CHECK (importo > 0),
    UNIQUE (mese, categoria_id),
    FOREIGN KEY (categoria_id) REFERENCES categorie(id)
);

-- b) Dati di esempio (OR IGNORE: non vengono duplicati se lo script viene rieseguito)
INSERT OR IGNORE INTO categorie (id, nome) VALUES
    (1, 'Alimentari'),
    (2, 'Trasporti'),
    (3, 'Svago');

INSERT OR IGNORE INTO spese (id, data, importo, categoria_id, descrizione) VALUES
    (1, '2025-01-15',  25.00, 1, 'Pranzo'),
    (2, '2025-01-18', 295.50, 1, 'Spesa del mese'),
    (3, '2025-01-20',  70.00, 2, 'Carburante'),
    (4, '2025-02-03',  50.00, 2, 'Abbonamento bus'),
    (5, '2025-02-10',  18.00, 3, 'Cinema');

INSERT OR IGNORE INTO budget (id, mese, categoria_id, importo) VALUES
    (1, '2025-01', 1, 300.00),
    (2, '2025-01', 2, 100.00),
    (3, '2025-02', 3,  60.00);
