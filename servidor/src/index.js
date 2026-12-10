/*
  Servidor del Edificio IoT · Residencial 25

  - Usuarios con rol: admin (todo) o residente (solo la luz de su departamento, la cochera y la cámara)
  - El ESP32 del edificio se sincroniza cada segundo (POST /api/dispositivo/sync):
    manda su estado y sus eventos, y recibe las órdenes pendientes y la lista de tarjetas
  - La ESP32-CAM sube una imagen JPG cada 1-2 s (POST /api/camara/frame);
    cuando hay un acceso, un acceso denegado o una alarma, esa imagen se guarda como foto del evento
*/
const path = require("path");
const crypto = require("crypto");
const express = require("express");
const cookieParser = require("cookie-parser");
const bcrypt = require("bcryptjs");
const jwt = require("jsonwebtoken");
const { pool, preparar } = require("./db");

const PUERTO = Number(process.env.PORT || 3000);
const JWT_SECRET = process.env.JWT_SECRET;
const TOKEN_DISPOSITIVO = process.env.TOKEN_DISPOSITIVO;
const TOKEN_CAMARA = process.env.TOKEN_CAMARA;
for (const [k, v] of Object.entries({ JWT_SECRET, TOKEN_DISPOSITIVO, TOKEN_CAMARA, DATABASE_URL: process.env.DATABASE_URL })) {
  if (!v) { console.error(`Falta la variable de entorno ${k}`); process.exit(1); }
}

const app = express();
app.set("trust proxy", 1);
app.disable("x-powered-by");
app.use(cookieParser());
app.use((req, res, next) => {
  res.set("X-Content-Type-Options", "nosniff");
  res.set("Referrer-Policy", "same-origin");
  next();
});

// ------------------------------------------------------------------ estado en memoria
const dispositivo = { estado: null, ultimoContacto: 0 };
let comandos = [];              // órdenes que el ESP32 recoge en su próxima sincronización
let siguienteComando = 1;
let registro = null;            // { usuarioId, nombreLcd, hasta } mientras se espera una tarjeta nueva
const camara = { frame: null, ts: 0, vistaHasta: 0, rotacion: 0 };   // rotación en grados: 0, 90, 180 o 270
let fotosPendientes = [];       // [{ eventoId, hasta }]

const ahora = () => Date.now();
const enLinea = () => ahora() - dispositivo.ultimoContacto < 6000;
const encolar = (c) => { comandos.push({ id: siguienteComando++, ...c }); if (comandos.length > 50) comandos = comandos.slice(-50); };

async function versionTarjetas() {
  const r = await pool.query("SELECT valor FROM ajustes WHERE clave = 'tarjetas_version'");
  return Number(r.rows[0].valor);
}
async function subirVersionTarjetas(cliente = pool) {
  await cliente.query("UPDATE ajustes SET valor = (valor::int + 1)::text WHERE clave = 'tarjetas_version'");
}
function nombreLcd(usuario, codigo) {
  const primero = String(usuario.nombre).trim().split(/\s+/)[0] || usuario.usuario;
  return (codigo ? `${primero} ${codigo}` : primero).slice(0, 20);
}
async function registrarEvento({ tipo, texto, uid = null, usuarioId = null, departamentoId = null }) {
  const r = await pool.query(
    "INSERT INTO eventos (tipo, texto, uid, usuario_id, departamento_id) VALUES ($1, $2, $3, $4, $5) RETURNING id",
    [tipo, String(texto).slice(0, 300), uid, usuarioId, departamentoId]);
  return r.rows[0].id;
}

// ------------------------------------------------------------------ sesiones
function firmar(usuario) {
  return jwt.sign({ id: usuario.id }, JWT_SECRET, { expiresIn: "7d" });
}
async function cargarUsuario(req, res, next) {
  try {
    const datos = jwt.verify(req.cookies.sesion || "", JWT_SECRET);
    const r = await pool.query(
      `SELECT u.id, u.nombre, u.usuario, u.rol, u.departamento_id, d.codigo AS departamento, d.indice
         FROM usuarios u LEFT JOIN departamentos d ON d.id = u.departamento_id WHERE u.id = $1`, [datos.id]);
    if (!r.rows[0]) throw new Error("sin usuario");
    req.usuario = r.rows[0];
    next();
  } catch {
    res.status(401).json({ error: "Inicia sesión" });
  }
}
function soloAdmin(req, res, next) {
  if (req.usuario.rol !== "admin") return res.status(403).json({ error: "Solo el administrador puede hacer esto" });
  next();
}
const intentos = new Map();   // ip -> { n, desde }
function limitarLogin(req, res, next) {
  const ip = req.ip, t = ahora();
  const reg = intentos.get(ip);
  if (reg && t - reg.desde < 60000 && reg.n >= 8) return res.status(429).json({ error: "Demasiados intentos. Espera un minuto." });
  next();
}

const json = express.json({ limit: "200kb" });

app.post("/api/login", json, limitarLogin, async (req, res) => {
  const usuario = String(req.body.usuario || "").trim().toLowerCase();
  const clave = String(req.body.clave || "");
  const r = await pool.query("SELECT * FROM usuarios WHERE usuario = $1", [usuario]);
  const u = r.rows[0];
  if (!u || !(await bcrypt.compare(clave, u.clave_hash))) {
    const reg = intentos.get(req.ip);
    if (!reg || ahora() - reg.desde > 60000) intentos.set(req.ip, { n: 1, desde: ahora() });
    else reg.n++;
    return res.status(401).json({ error: "Usuario o clave incorrectos" });
  }
  intentos.delete(req.ip);
  res.cookie("sesion", firmar(u), { httpOnly: true, sameSite: "lax", secure: req.secure, maxAge: 7 * 24 * 3600 * 1000 });
  res.json({ ok: true });
});

app.post("/api/logout", (req, res) => {
  res.clearCookie("sesion");
  res.json({ ok: true });
});

app.get("/api/yo", cargarUsuario, (req, res) => {
  const u = req.usuario;
  res.json({ id: u.id, nombre: u.nombre, usuario: u.usuario, rol: u.rol, departamento: u.departamento });
});

app.post("/api/clave", json, cargarUsuario, async (req, res) => {
  const { actual = "", nueva = "" } = req.body;
  if (String(nueva).length < 6) return res.status(400).json({ error: "La clave nueva debe tener al menos 6 caracteres" });
  const r = await pool.query("SELECT clave_hash FROM usuarios WHERE id = $1", [req.usuario.id]);
  if (!(await bcrypt.compare(String(actual), r.rows[0].clave_hash))) return res.status(400).json({ error: "La clave actual no es correcta" });
  await pool.query("UPDATE usuarios SET clave_hash = $1 WHERE id = $2", [await bcrypt.hash(String(nueva), 10), req.usuario.id]);
  res.json({ ok: true });
});

// ------------------------------------------------------------------ estado y controles (web)
app.get("/api/estado", cargarUsuario, (req, res) => {
  const u = req.usuario, e = dispositivo.estado;
  const deptos = [["101", 0], ["201", 1], ["301", 2]];
  const lucesVisibles = deptos
    .filter(([, i]) => u.rol === "admin" || u.indice === i)
    .map(([codigo, i]) => ({ codigo, indice: i, on: !!(e && e.luces && e.luces[i]) }));
  const respuesta = {
    enLinea: enLinea(),
    haceSeg: dispositivo.ultimoContacto ? Math.round((ahora() - dispositivo.ultimoContacto) / 1000) : null,
    camaraEnLinea: ahora() - camara.ts < 15000,
    camaraRotacion: camara.rotacion,
    luces: lucesVisibles,
    cochera: e ? e.cochera : null,
    angulo: e ? e.angulo : 0,
    puerta: e ? e.puerta : null,
    alarma: e ? !!e.alarma : false,
  };
  if (u.rol === "admin") {
    Object.assign(respuesta, {
      acceso: e ? e.acceso : 0,
      armada: e ? e.armada : true,
      lcd: e ? e.lcd : ["", ""],
      rfid: e ? e.rfid : false,
      registro: registro && registro.hasta > ahora() ? { nombre: registro.nombreLcd, restanteSeg: Math.ceil((registro.hasta - ahora()) / 1000) } : null,
    });
  }
  res.json(respuesta);
});

app.post("/api/luz", json, cargarUsuario, async (req, res) => {
  const u = req.usuario;
  const n = Number(req.body.n), on = !!req.body.on;
  if (![0, 1, 2].includes(n)) return res.status(400).json({ error: "Luz no válida" });
  if (u.rol !== "admin" && u.indice !== n) return res.status(403).json({ error: "Solo puedes controlar la luz de tu departamento" });
  encolar({ tipo: "luz", n, on: on ? 1 : 0 });
  const codigo = ["101", "201", "301"][n];
  await registrarEvento({ tipo: "w", texto: `${u.nombre} ${on ? "encendió" : "apagó"} la luz del ${codigo} desde la app`, usuarioId: u.id, departamentoId: u.departamento_id });
  res.json({ ok: true, enLinea: enLinea() });
});

app.post("/api/cochera", json, cargarUsuario, async (req, res) => {
  const accion = req.body.accion === "abrir" ? "abrir" : req.body.accion === "cerrar" ? "cerrar" : null;
  if (!accion) return res.status(400).json({ error: "Usa abrir o cerrar" });
  encolar({ tipo: "cochera", accion });
  await registrarEvento({ tipo: "w", texto: `${req.usuario.nombre} ${accion === "abrir" ? "abrió" : "cerró"} la cochera desde la app`, usuarioId: req.usuario.id, departamentoId: req.usuario.departamento_id });
  res.json({ ok: true, enLinea: enLinea() });
});

app.post("/api/puerta/abrir", json, cargarUsuario, soloAdmin, async (req, res) => {
  encolar({ tipo: "puerta" });
  await registrarEvento({ tipo: "w", texto: `${req.usuario.nombre} dejó pasar desde la app`, usuarioId: req.usuario.id });
  res.json({ ok: true, enLinea: enLinea() });
});

app.post("/api/alarma", json, cargarUsuario, soloAdmin, async (req, res) => {
  const accion = ["silenciar", "armar", "desarmar"].includes(req.body.accion) ? req.body.accion : null;
  if (!accion) return res.status(400).json({ error: "Usa silenciar, armar o desarmar" });
  encolar({ tipo: "alarma", accion });
  await registrarEvento({ tipo: "w", texto: `${req.usuario.nombre} eligió «${accion}» la alarma desde la app`, usuarioId: req.usuario.id });
  res.json({ ok: true, enLinea: enLinea() });
});

// ------------------------------------------------------------------ cámara (web)
app.get("/api/camara/ultima.jpg", cargarUsuario, (req, res) => {
  camara.vistaHasta = ahora() + 10000;
  if (!camara.frame || ahora() - camara.ts > 15000) return res.status(404).json({ error: "La cámara no está enviando imágenes" });
  res.set("Cache-Control", "no-store");
  res.type("jpeg").send(camara.frame);
});

// Gira la imagen de la cámara 90° (para todos), por si la cámara quedó montada de lado
app.post("/api/camara/rotar", cargarUsuario, soloAdmin, async (req, res) => {
  camara.rotacion = (camara.rotacion + 90) % 360;
  await pool.query("UPDATE ajustes SET valor = $1 WHERE clave = 'camara_rotacion'", [String(camara.rotacion)]);
  res.json({ ok: true, rotacion: camara.rotacion });
});

// ------------------------------------------------------------------ administración
app.get("/api/departamentos", cargarUsuario, async (req, res) => {
  res.json((await pool.query("SELECT id, codigo FROM departamentos ORDER BY indice")).rows);
});

app.get("/api/usuarios", cargarUsuario, soloAdmin, async (req, res) => {
  const r = await pool.query(`
    SELECT u.id, u.nombre, u.usuario, u.rol, u.departamento_id, d.codigo AS departamento,
           COALESCE(json_agg(json_build_object('id', t.id, 'uid', t.uid)) FILTER (WHERE t.id IS NOT NULL), '[]') AS tarjetas
      FROM usuarios u
      LEFT JOIN departamentos d ON d.id = u.departamento_id
      LEFT JOIN tarjetas t ON t.usuario_id = u.id
     GROUP BY u.id, d.codigo, d.indice
     ORDER BY u.rol, d.indice NULLS FIRST, u.nombre`);
  res.json(r.rows);
});

function validarUsuario(b, nuevo) {
  const nombre = String(b.nombre || "").trim();
  const usuario = String(b.usuario || "").trim().toLowerCase();
  const rol = b.rol === "admin" ? "admin" : "residente";
  const departamentoId = b.departamento_id ? Number(b.departamento_id) : null;
  if (nombre.length < 2) return { error: "Escribe el nombre" };
  if (nuevo && !/^[a-z0-9._-]{3,30}$/.test(usuario)) return { error: "El usuario debe tener de 3 a 30 letras, números, punto o guion, sin espacios" };
  if (rol === "residente" && !departamentoId) return { error: "Elige el departamento del residente" };
  if ((nuevo || b.clave) && String(b.clave || "").length < 6) return { error: "La clave debe tener al menos 6 caracteres" };
  return { nombre, usuario, rol, departamentoId: rol === "admin" ? departamentoId : departamentoId };
}

async function renombrarTarjetas(usuarioId) {
  const r = await pool.query(
    "SELECT u.nombre, u.usuario, d.codigo FROM usuarios u LEFT JOIN departamentos d ON d.id = u.departamento_id WHERE u.id = $1", [usuarioId]);
  if (!r.rows[0]) return;
  await pool.query("UPDATE tarjetas SET nombre = $1 WHERE usuario_id = $2", [nombreLcd(r.rows[0], r.rows[0].codigo), usuarioId]);
  await subirVersionTarjetas();
}

app.post("/api/usuarios", json, cargarUsuario, soloAdmin, async (req, res) => {
  const v = validarUsuario(req.body, true);
  if (v.error) return res.status(400).json(v);
  try {
    const r = await pool.query(
      "INSERT INTO usuarios (nombre, usuario, clave_hash, rol, departamento_id) VALUES ($1, $2, $3, $4, $5) RETURNING id",
      [v.nombre, v.usuario, await bcrypt.hash(String(req.body.clave), 10), v.rol, v.departamentoId]);
    res.json({ ok: true, id: r.rows[0].id });
  } catch (e) {
    if (e.code === "23505") return res.status(400).json({ error: "Ese usuario ya existe" });
    throw e;
  }
});

app.patch("/api/usuarios/:id", json, cargarUsuario, soloAdmin, async (req, res) => {
  const id = Number(req.params.id);
  const v = validarUsuario(req.body, false);
  if (v.error) return res.status(400).json(v);
  if (id === req.usuario.id && v.rol !== "admin") return res.status(400).json({ error: "No puedes quitarte el rol de administrador" });
  await pool.query("UPDATE usuarios SET nombre = $1, rol = $2, departamento_id = $3 WHERE id = $4", [v.nombre, v.rol, v.departamentoId, id]);
  if (req.body.clave) await pool.query("UPDATE usuarios SET clave_hash = $1 WHERE id = $2", [await bcrypt.hash(String(req.body.clave), 10), id]);
  await renombrarTarjetas(id);
  res.json({ ok: true });
});

app.delete("/api/usuarios/:id", cargarUsuario, soloAdmin, async (req, res) => {
  const id = Number(req.params.id);
  if (id === req.usuario.id) return res.status(400).json({ error: "No puedes borrar tu propia cuenta" });
  await pool.query("DELETE FROM usuarios WHERE id = $1", [id]);
  await subirVersionTarjetas();
  res.json({ ok: true });
});

app.post("/api/tarjetas/registrar", json, cargarUsuario, soloAdmin, async (req, res) => {
  const r = await pool.query(
    "SELECT u.id, u.nombre, u.usuario, d.codigo FROM usuarios u LEFT JOIN departamentos d ON d.id = u.departamento_id WHERE u.id = $1",
    [Number(req.body.usuario_id)]);
  if (!r.rows[0]) return res.status(404).json({ error: "Usuario no encontrado" });
  const nombre = nombreLcd(r.rows[0], r.rows[0].codigo);
  registro = { usuarioId: r.rows[0].id, nombreLcd: nombre, hasta: ahora() + 20000 };
  encolar({ tipo: "registrar", nombre });
  res.json({ ok: true, enLinea: enLinea() });
});

app.post("/api/tarjetas/cancelar", cargarUsuario, soloAdmin, (req, res) => {
  registro = null;
  encolar({ tipo: "cancelar_registro" });
  res.json({ ok: true });
});

// Tarjetas que el lector conoce pero no son de ningún usuario (por ejemplo, las que el ESP32 tenía antes de conectarse)
app.get("/api/tarjetas/libres", cargarUsuario, soloAdmin, async (req, res) => {
  res.json((await pool.query("SELECT id, uid, nombre FROM tarjetas WHERE usuario_id IS NULL ORDER BY id")).rows);
});

app.delete("/api/tarjetas/:id", cargarUsuario, soloAdmin, async (req, res) => {
  const r = await pool.query("DELETE FROM tarjetas WHERE id = $1 RETURNING uid, nombre", [Number(req.params.id)]);
  if (r.rows[0]) {
    await subirVersionTarjetas();
    await registrarEvento({ tipo: "t", texto: `${req.usuario.nombre} quitó la tarjeta ${r.rows[0].uid} (${r.rows[0].nombre})`, uid: r.rows[0].uid, usuarioId: req.usuario.id });
  }
  res.json({ ok: true });
});

app.get("/api/eventos", cargarUsuario, soloAdmin, async (req, res) => {
  const antes = Number(req.query.antes) || null;
  const solo = req.query.solo === "accesos" ? ["a", "d", "x"] : null;
  const r = await pool.query(`
    SELECT e.id, e.tipo, e.texto, e.uid, e.creado, u.nombre AS usuario, d.codigo AS departamento,
           (SELECT f.id FROM fotos f WHERE f.evento_id = e.id ORDER BY f.id LIMIT 1) AS foto_id
      FROM eventos e
      LEFT JOIN usuarios u ON u.id = e.usuario_id
      LEFT JOIN departamentos d ON d.id = e.departamento_id
     WHERE ($1::bigint IS NULL OR e.id < $1) AND ($2::text[] IS NULL OR e.tipo = ANY($2))
     ORDER BY e.id DESC LIMIT 60`, [antes, solo]);
  res.json(r.rows);
});

app.get("/api/fotos/:id", cargarUsuario, soloAdmin, async (req, res) => {
  const r = await pool.query("SELECT jpeg FROM fotos WHERE id = $1", [Number(req.params.id)]);
  if (!r.rows[0]) return res.status(404).end();
  res.set("Cache-Control", "private, max-age=86400");
  res.type("jpeg").send(r.rows[0].jpeg);
});

// ------------------------------------------------------------------ ESP32 del edificio
function tokenValido(recibido, esperado) {
  const a = Buffer.from(String(recibido || "")), b = Buffer.from(esperado);
  return a.length === b.length && crypto.timingSafeEqual(a, b);
}

app.post("/api/dispositivo/sync", json, async (req, res) => {
  if (!tokenValido(req.get("X-Token"), TOKEN_DISPOSITIVO)) return res.status(401).json({ error: "Token inválido" });
  dispositivo.ultimoContacto = ahora();
  if (req.body.estado) dispositivo.estado = req.body.estado;

  for (const ev of Array.isArray(req.body.eventos) ? req.body.eventos.slice(0, 40) : []) {
    const tipo = String(ev.tipo || "s").slice(0, 1);
    const uid = ev.uid ? String(ev.uid).slice(0, 40) : null;
    let usuarioId = null, departamentoId = null, texto = String(ev.texto || "");

    if (tipo === "t" && ev.registro && uid) {
      // el lector leyó una tarjeta en modo registro
      const ya = (await pool.query("SELECT id, usuario_id, nombre FROM tarjetas WHERE uid = $1", [uid])).rows[0];
      const pendiente = registro && registro.hasta > ahora() ? registro : null;
      if (!ya) {
        const nombre = pendiente ? pendiente.nombreLcd : String(ev.nombre || "Tarjeta").slice(0, 20);
        await pool.query("INSERT INTO tarjetas (uid, usuario_id, nombre) VALUES ($1, $2, $3)", [uid, pendiente ? pendiente.usuarioId : null, nombre]);
        await subirVersionTarjetas();
        texto = `Tarjeta ${uid} registrada para ${nombre}`;
        usuarioId = pendiente ? pendiente.usuarioId : null;
      } else if (pendiente && ya.usuario_id !== pendiente.usuarioId) {
        // la tarjeta ya existía (sin dueño o de otra persona): pasa a ser de quien se está registrando
        await pool.query("UPDATE tarjetas SET usuario_id = $1, nombre = $2 WHERE id = $3", [pendiente.usuarioId, pendiente.nombreLcd, ya.id]);
        await subirVersionTarjetas();
        texto = `Tarjeta ${uid} asignada a ${pendiente.nombreLcd} (antes: ${ya.nombre})`;
        usuarioId = pendiente.usuarioId;
      } else if (pendiente) {
        texto = `La tarjeta ${uid} ya era de ${ya.nombre}`;
        usuarioId = pendiente.usuarioId;
      }
      if (usuarioId) departamentoId = (await pool.query("SELECT departamento_id FROM usuarios WHERE id = $1", [usuarioId])).rows[0]?.departamento_id ?? null;
      if (pendiente || !ya) registro = null;
    } else if (uid) {
      const t = await pool.query("SELECT t.usuario_id, u.departamento_id FROM tarjetas t LEFT JOIN usuarios u ON u.id = t.usuario_id WHERE t.uid = $1", [uid]);
      if (t.rows[0]) { usuarioId = t.rows[0].usuario_id; departamentoId = t.rows[0].departamento_id; }
    }

    const eventoId = await registrarEvento({ tipo, texto, uid, usuarioId, departamentoId });
    if (["a", "d", "x"].includes(tipo)) fotosPendientes.push({ eventoId, hasta: ahora() + 15000 });
  }

  const tv = await versionTarjetas();
  const respuesta = { comandos, tv, hora: Math.floor(ahora() / 1000) };
  comandos = [];
  if (Number(req.body.tv) !== tv) {
    respuesta.tarjetas = (await pool.query("SELECT uid, nombre FROM tarjetas ORDER BY id LIMIT 12")).rows;
  }
  res.json(respuesta);
});

// ------------------------------------------------------------------ ESP32-CAM
app.post("/api/camara/frame", express.raw({ type: "image/jpeg", limit: "800kb" }), async (req, res) => {
  if (!tokenValido(req.get("X-Token"), TOKEN_CAMARA)) return res.status(401).json({ error: "Token inválido" });
  if (!Buffer.isBuffer(req.body) || req.body.length < 100) return res.status(400).json({ error: "Falta la imagen" });
  camara.frame = req.body;
  camara.ts = ahora();
  const vigentes = fotosPendientes.filter((f) => f.hasta > ahora());
  fotosPendientes = [];
  for (const f of vigentes) {
    await pool.query("INSERT INTO fotos (evento_id, jpeg) VALUES ($1, $2)", [f.eventoId, req.body]);
  }
  // rápido si alguien mira la cámara o si hay una foto por tomar; si no, más lento para ahorrar datos
  const espera = camara.vistaHasta > ahora() || fotosPendientes.length ? 700 : 2000;
  res.json({ ok: true, espera });
});

// ------------------------------------------------------------------ app web
app.use(express.static(path.join(__dirname, "..", "public"), { maxAge: "5m", index: "index.html" }));
app.get("/salud", (req, res) => res.json({ ok: true, edificioEnLinea: enLinea() }));

app.use((err, req, res, next) => {
  console.error(err);
  res.status(500).json({ error: "Error del servidor" });
});

// ------------------------------------------------------------------ arranque
async function crearAdmin() {
  const r = await pool.query("SELECT COUNT(*)::int AS n FROM usuarios WHERE rol = 'admin'");
  if (r.rows[0].n > 0) return;
  const usuario = (process.env.ADMIN_USUARIO || "admin").toLowerCase();
  const clave = process.env.ADMIN_CLAVE;
  if (!clave) { console.error("No hay administrador: define ADMIN_CLAVE para crear el primero"); return; }
  await pool.query("INSERT INTO usuarios (nombre, usuario, clave_hash, rol) VALUES ($1, $2, $3, 'admin')",
    [process.env.ADMIN_NOMBRE || "Administrador", usuario, await bcrypt.hash(clave, 10)]);
  console.log(`Administrador «${usuario}» creado`);
}

(async () => {
  await preparar();
  await crearAdmin();
  camara.rotacion = Number((await pool.query("SELECT valor FROM ajustes WHERE clave = 'camara_rotacion'")).rows[0].valor) || 0;
  // fotos de más de 30 días se borran para no llenar la base de datos
  setInterval(() => pool.query("DELETE FROM fotos WHERE creado < now() - interval '30 days'").catch(() => {}), 3600 * 1000);
  app.listen(PUERTO, () => console.log(`Edificio IoT escuchando en el puerto ${PUERTO}`));
})().catch((e) => { console.error(e); process.exit(1); });
