#!/usr/bin/env python3
"""Copia app/index.html dentro de firmware/edificio_esp32/web_app.h.

Ejecútalo cada vez que cambies la app:  python3 tools/generar_web_app.py
"""
from pathlib import Path

raiz = Path(__file__).resolve().parent.parent
html = (raiz / "app" / "index.html").read_text(encoding="utf-8")
if ')APP"' in html:
    raise SystemExit('La app no puede contener el texto )APP"')

salida = raiz / "firmware" / "edificio_esp32" / "web_app.h"
salida.write_text(
    "#pragma once\n"
    "// Generado por tools/generar_web_app.py a partir de app/index.html. No lo edites a mano.\n"
    'const char WEB_APP[] PROGMEM = R"APP(' + html + ')APP";\n',
    encoding="utf-8",
)
print(f"{salida.relative_to(raiz)} listo ({len(html.encode('utf-8')) / 1024:.1f} KB)")
