const { Pool } = require("pg");

const pool = new Pool({
  connectionString: process.env.DATABASE_URL,
  max: 10,
});

const ESQUEMA = `
CREATE TABLE IF NOT EXISTS departamentos (
  id      SERIAL PRIMARY KEY,
  codigo  TEXT UNIQUE NOT NULL,   -- '101', '201', '301'
  indice  INT  UNIQUE NOT NULL    -- posición de su luz en el ESP32 (0, 1, 2)
);

CREATE TABLE IF NOT EXISTS usuarios (
  id               SERIAL PRIMARY KEY,
  nombre           TEXT NOT NULL,
  usuario          TEXT UNIQUE NOT NULL,
  clave_hash       TEXT NOT NULL,
  rol              TEXT NOT NULL CHECK (rol IN ('admin', 'residente')),
  departamento_id  INT REFERENCES departamentos(id) ON DELETE SET NULL,
  creado           TIMESTAMPTZ NOT NULL DEFAULT now()
);

CREATE TABLE IF NOT EXISTS tarjetas (
  id          SERIAL PRIMARY KEY,
  uid         TEXT UNIQUE NOT NULL,
  usuario_id  INT REFERENCES usuarios(id) ON DELETE CASCADE,
  nombre      TEXT NOT NULL,            -- lo que muestra el LCD: "Ana · 201"
  creado      TIMESTAMPTZ NOT NULL DEFAULT now()
);

CREATE TABLE IF NOT EXISTS eventos (
  id               BIGSERIAL PRIMARY KEY,
  tipo             TEXT NOT NULL,       -- a acceso · d denegado · x alarma · p puerta · l luz · c cochera · t tarjeta · s sistema · w acción web
  texto            TEXT NOT NULL,
  uid              TEXT,
  usuario_id       INT REFERENCES usuarios(id) ON DELETE SET NULL,
  departamento_id  INT REFERENCES departamentos(id) ON DELETE SET NULL,
  creado           TIMESTAMPTZ NOT NULL DEFAULT now()
);
CREATE INDEX IF NOT EXISTS eventos_creado ON eventos (creado DESC);

CREATE TABLE IF NOT EXISTS fotos (
  id         BIGSERIAL PRIMARY KEY,
  evento_id  BIGINT NOT NULL REFERENCES eventos(id) ON DELETE CASCADE,
  jpeg       BYTEA NOT NULL,
  creado     TIMESTAMPTZ NOT NULL DEFAULT now()
);
CREATE INDEX IF NOT EXISTS fotos_evento ON fotos (evento_id);

CREATE TABLE IF NOT EXISTS ajustes (
  clave  TEXT PRIMARY KEY,
  valor  TEXT NOT NULL
);

INSERT INTO departamentos (codigo, indice) VALUES ('101', 0), ('201', 1), ('301', 2)
ON CONFLICT (codigo) DO NOTHING;
INSERT INTO ajustes (clave, valor) VALUES ('tarjetas_version', '1'), ('camara_rotacion', '0')
ON CONFLICT (clave) DO NOTHING;
`;

async function preparar() {
  await pool.query(ESQUEMA);
}

module.exports = { pool, preparar };
