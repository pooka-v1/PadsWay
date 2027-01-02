# PadsWay — Guía de instalación (Quick Start)

Guía rápida para dejar PadsWay funcionando desde cero: instalarlo (con el instalador, que pone
los drivers por ti, o con el zip portable y los drivers a mano) y emparejar tu mando. Para el detalle técnico (formato de `controllers.json`, edición
manual, mapa de botones por mando, etc.) consulta el [README completo](README.es.md).

[Read in English](QUICK_START.md)

---

## Resumen en 4 pasos

1. Ejecuta el instalador `PadsWay-vX.Y-setup.exe` — instala también los drivers **ViGEmBus** y
   **HidHide** si faltan. *(Con el zip portable: instala los dos drivers a mano y descomprime
   PadsWay en una carpeta con permiso de escritura — ver sección 3.)*
2. Reinicia el equipo si el instalador lo pide.
3. Ejecuta `PadsWay.exe` y empareja tu mando con el asistente.
4. Abre tu juego: aparecerá un mando Xbox 360 virtual (puedes cambiarlo a un DualShock 4).

---

## 1. Requisitos

| Requisito | Detalle |
|---|---|
| Sistema | Windows 10 de 64 bits (o posterior) |
| GPU | Cualquiera — la app usa DirectX 11 con fallback a DX10 y a render por software (WARP) |
| Hardware | Modesto. Funciona en equipos de gama baja (probado en Intel Atom de 1,44 GHz con 4 GB de RAM) |
| Pantalla | 1280×800 o más — la ventana necesita espacio, sobre todo de ancho |
| ViGEmBus | **Obligatorio** — crea el mando virtual (Xbox 360 o DualShock 4) |
| HidHide | **Recomendado** — oculta el mando físico a los juegos para evitar doble entrada |

> ViGEmBus y HidHide son del mismo autor (Nefarius). El instalador los pone por ti; con el zip
> portable se instalan a mano, como cualquier driver de Windows. En ambos casos PadsWay los
> controla automáticamente: no tienes que abrir sus interfaces a mano.

---

## 2. Instalar PadsWay

PadsWay se distribuye de dos formas. Elige una:

| | Instalador (`PadsWay-vX.Y-setup.exe`) | Portable (`PadsWay-vX.Y-win64.zip`) |
|---|---|---|
| Drivers | **Los instala él** si faltan | **A mano** (sección 3) |
| Permisos de administrador | Sí (para instalar los drivers) | Solo para instalar los drivers |
| Desinstalar | Configuración > Aplicaciones > Aplicaciones instaladas | Borrar la carpeta |

### Opción A — Instalador

1. Descarga `PadsWay-vX.Y-setup.exe` y ejecútalo. Windows pedirá permisos de administrador.
2. Sigue los pasos. Al final, el instalador pone **ViGEmBus** y **HidHide** si aún no están en
   el equipo — sin ventanas aparte, todo dentro de la misma instalación. Si ya estaban
   instalados, no los toca.
3. Si la última página ofrece reiniciar el equipo, hazlo antes de jugar.

Listo — pasa a la [sección 4](#4-primer-arranque).

> **Al desinstalar** se quita PadsWay y se pregunta si borrar también tus ajustes. Los drivers
> ViGEmBus y HidHide **se quedan instalados** (otros programas pueden usarlos); si ya no los
> necesitas, puedes quitarlos desde Configuración > Aplicaciones > Aplicaciones instaladas.

### Opción B — Zip portable

Sigue la sección 3: drivers a mano y después descomprimir.

---

## 3. Zip portable: drivers y descompresión

### 3.1 Instalar los drivers

Solo se hace una vez.

1. **ViGEmBus** — descarga el instalador desde los releases oficiales:
   https://github.com/nefarius/ViGEmBus/releases
   Ejecútalo y sigue los pasos (pedirá permisos de administrador).

2. **HidHide** — descarga el instalador desde:
   https://github.com/nefarius/HidHide/releases
   Ejecútalo igual. Reinicia el equipo si el instalador lo pide.

> **Versiones validadas con PadsWay:** `ViGEmBus_1.22.0_x64_x86_arm64` y
> `HidHide_1.5.230_x64`. Instala exactamente estas versiones; no actualices los drivers por tu
> cuenta a menos que sepas lo que haces.

### 3.2 Descargar y descomprimir PadsWay

1. Descarga el paquete `PadsWay-vX.Y-win64.zip`.
2. Descomprímelo en una carpeta **con permiso de escritura** — por ejemplo en `Documentos`,
   en el `Escritorio`, o en una carpeta propia tipo `C:\PadsWay`.
   - **No** lo dejes dentro de `C:\Archivos de programa`: ahí Windows (UAC) bloquea el guardado
     de la configuración.
3. PadsWay es **portable**: no instala nada, no toca el registro y guarda tus ajustes dentro de
   esa misma carpeta. Para desinstalarlo basta con borrar la carpeta.

La carpeta descomprimida contiene:

```
PadsWay.exe
portable.txt  (vacío — hace que los ajustes se guarden junto a PadsWay.exe)
data/         (textos, layouts, mapa de estados)
images/       (iconos del mando y de las macros)
```

> **No borres `portable.txt`.** Sin él, la copia del zip se comporta como una instalada y guarda sus
> ajustes en `%LOCALAPPDATA%\PadsWay` en vez de en su propia carpeta.

---

## 4. Primer arranque

1. Ejecuta `PadsWay.exe`.
2. La interfaz arranca **en inglés** por defecto. Para cambiarla a español, cierra la app y
   cambia `"locale"` en `data/virtualpad.json` a:

   ```json
   "locale": "es"
   ```

   El fichero se crea en el primer arranque. Con el zip portable está dentro de la carpeta de
   PadsWay; con el instalador, en `%LOCALAPPDATA%\PadsWay\data\` (pega esa ruta en la barra de
   direcciones del Explorador). Guarda y vuelve a abrir la app.
3. Los [mandos que PadsWay soporta](README.es.md#mandos-aceptados) vienen **ya emparejados**, menos el
   adaptador GBros. Si el tuyo es uno de ellos, conéctalo y pasa a la
   [sección 6](#6-usarlo-en-un-juego). Si no, configúralo en el paso siguiente.

---

## 5. Configura y prueba tu mando

Cuatro pasos rápidos te llevan de "recién enchufado" a "funcionando en los juegos":

**1. Comprueba la detección — pestaña Escáner.** Conecta tu mando, abre la pestaña **Escáner**
y selecciona tu dispositivo. Pulsa algunos botones: el escáner debería reaccionar. Esto
confirma que PadsWay lee tu mando por HID.

**2. Consigue un layout — pestaña Layout.** Abre la pestaña **Layout**. Si ya existe un layout
para tu mando, úsalo. Si no, crea uno con **[Nuevo]** (te pedirá un ID). No tiene por qué ser
una réplica exacta — puedes reutilizar las imágenes de otro mando (p. ej. el arte del
DualShock) para montar, digamos, un mando estilo Xbox.

**3. Empareja el mando.** Con tu layout seleccionado, pulsa **Emparejar mando** y completa los
5 pasos del asistente:
   1. **Seleccionar mando** — elige tu dispositivo (el mando virtual de ViGEm se oculta solo).
   2. **Nombre y modo** — ponle un nombre descriptivo y comprueba su modo (D-mode, X-mode o
      S-mode). En los mandos que PadsWay conoce, el modo ya viene elegido.
   3. **Botones** — pulsa cada botón cuando el asistente lo pida.
   4. **Ejes y gatillos** — mueve cada stick / aprieta cada gatillo a fondo en la dirección de
      las flechas (stick izquierdo X → **derecha**; Y → **abajo**; gatillos → a fondo).
   5. **Revisar** — comprueba y guarda. Esto crea/actualiza `data/controllers.json`.

   > **Volver a emparejar** un mando que ya configuraste sustituye su configuración entera (se
   > pierden sus ajustes del Mapeador; los perfiles de juego se conservan) — el asistente pregunta
   > antes. Si es el mismo mando por otra conexión (Bluetooth en vez de USB, por ejemplo), el
   > asistente ofrece reutilizar su mapeo.

   > **Mandos con giroscopio (8BitDo Pro 3 / Pro 2 D-mode, DualShock 4, DualSense):** el asistente añade un
   > paso extra de calibración IMU justo después de los ejes — mantén el mando quieto, dale la
   > vuelta una vez, y repite un gesto de mover-al-extremo por cada eje. Ver
   > [*Giroscopio / Acelerómetro (IMU)*](docs/MANUAL.es.md#giroscopio--acelerómetro-imu) en el
   > manual para mapearlo a acciones después.

   > **Mandos con touchpad (DualShock 4, DualSense):** el asistente añade también un
   > paso de calibración `touch_surface` — levanta el dedo, toca un patrón corto de confirmación,
   > y luego barre el rango completo en X y en Y. Ver [*Touchpad*](docs/MANUAL.es.md#touchpad) en el
   > manual para los 5 modos de superficie (Ratón/Analógico/Gestos/Zonas/Sin asignar) que puedes
   > elegir después.

**4. Pruébalo — pestaña Mandos.** Abre la pestaña **Mandos** y comprueba que el mando responde. Si
responde, ya está listo para usarlo en tus juegos.

---

## 6. Usarlo en un juego

1. Con el mando ya emparejado, elígelo en la pestaña **Motor** con **Activar** (si es el único,
   PadsWay lo elige solo). PadsWay emite un **mando Xbox 360 virtual** — o un **DualShock 4**, a
   elegir en el combo junto al selector de perfil; cierra el juego antes de cambiarlo.
2. Abre tu juego o Steam: debería detectar un "Xbox 360 Controller" (o un DualShock 4).
3. HidHide oculta el mando físico para que el juego no reciba la entrada por duplicado.
   **Liberar**, en la pestaña Motor, lo devuelve al resto del sistema.

---

## 7. (Opcional) Macros y perfiles de juego

- Desde la propia UI puedes crear **macros** y **perfiles por juego**.
- La sintaxis completa de macros está en [MACROS.es.md](docs/MACROS.es.md).
- Hay perfiles y macros por juego listos para usar en el repositorio
  [PadsWay-Presets](https://github.com/pooka-v1/PadsWay-Presets).

---

## 8. (Opcional) Touchpad

Si tu mando tiene uno (DualShock 4, DualSense), abre el **Mapeador** (pestaña **Mandos**), haz clic en el
touchpad de la imagen del mando, y elige un modo de superficie — Ratón, Analógico, Gestos o
Zonas. Detalle completo de los 5 modos, el catálogo de gestos y las plantillas de zonas →
[*Touchpad*](docs/MANUAL.es.md#touchpad) en el manual.

---

## Solución de problemas

| Síntoma | Causa probable / solución |
|---|---|
| El juego no detecta ningún mando | ViGEmBus no está instalado o el equipo no se reinició tras instalarlo |
| El juego recibe entrada doble | Falta HidHide, o no está ocultando el mando físico |
| No se guarda la configuración | La carpeta está en `Archivos de programa`; muévela a una con permiso de escritura |
| Un DualSense por Bluetooth no aparece nunca y se apaga solo a los pocos segundos | Emparejamiento roto en Windows: quítalo en Configuración → Bluetooth y vuelve a emparejarlo, con la batería cargada |
| Steam sigue mostrando un mando PlayStation que ya apagaste | Windows lo mantiene "conectado" un rato; PadsWay ya lo ignora. Apaga y enciende el Bluetooth de Windows |
| Un juego que solo lee XInput no ve todos los mandos | XInput tiene un techo de 4 mandos tipo Xbox (Xbox 360 virtuales + físicos en X-mode). Cambia la salida a DualShock 4 |
| Arranque con problemas gráficos | El fallback a render por software debería cubrirlo; actualiza los drivers de la GPU |

---

> Más documentación → [README](README.es.md) · [Manual de usuario](docs/MANUAL.es.md) ·
> [Referencia técnica](docs/TECHNICAL.es.md) · [Sintaxis de macros](docs/MACROS.es.md)
