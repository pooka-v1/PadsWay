# PadsWay

## Qué es

Es una aplicación que permite gestionar y personalizar mandos de juegos de PC por medio de
virtualización. PadsWay admite mandos por USB y Bluetooth, que la aplicación esconde al resto del
sistema gracias a un driver llamado **HidHide**, y expone uno virtual al sistema, creado por el
driver **ViGEmBus**, de tipo **Xbox 360** (XInput) o **DualShock 4** (DirectInput), que podemos
personalizar libremente.

Ponemos a PadsWay entre el mando y el resto del sistema:

🎮 → **PadsWay** → 🖥️

Las personalizaciones pueden ser un tipo de input distinto (que un mando de Sony, de tipo
DirectInput, se muestre como uno de Xbox, de tipo XInput, o al revés), recolocación de botones,
macros, perfiles para distintos juegos y hasta bots de automatización de tareas, adaptando la
experiencia de juego a nuestros gustos.

[Read in English](README.md)

## Ventajas

- **Cambia lo que hace cada botón sin tocar el juego** ni depender de otras herramientas como
  Steam Input.
- **Cambia de mando en plena partida.** Algunos juegos hay que reiniciarlos si se desconecta el
  mando (por ejemplo, si se queda sin batería). Con PadsWay el mando virtual sigue conectado y solo
  cambias el físico.
- **Usa mandos que no son Xbox en juegos modernos**, sin otras herramientas y sin que el juego
  tenga que admitirlos.
- **Y al revés: mandos Xbox en juegos que no los admiten**, como los antiguos que solo leen
  DirectInput.
- **Juega con mando a juegos que solo admiten teclado y ratón.**
- **Acciones según cuánto hundes el stick o el gatillo**: divide su recorrido en rangos y asigna
  una acción a cada uno. Por ejemplo, en Final Fantasy VII, con el stick a fondo una macro pulsa
  la dirección junto con el botón de correr: corres sin tocar ese botón.
- **Dale uso a los botones que el juego deja libres**: por ejemplo, en Castlevania, un botón para
  arriba + ataque (arma secundaria).
- **Macros**: combos complejos en un solo botón (el fatality de Sub-Zero) o un turbo, una macro que
  repite un botón mientras lo mantienes pulsado.
- **Aprovecha el touchpad** de mandos como el DualShock 4 o el DualSense: úsalo como ratón, asigna
  acciones a zonas del touchpad o usa gestos para lanzarlas.
- **Aprovecha el giroscopio y el acelerómetro** para hacer acciones: mueve el mando para conducir
  (como en Mario Kart) o pilotar tu nave (como en Lair). Casi ningún juego de PC usa el touchpad
  ni el giroscopio, porque el estándar es el mando de Xbox, que no los tiene; con PadsWay, sí.
- **Ligero**: ocupa muy poco, no afecta al rendimiento del juego y apenas tiene requisitos
  (probado en un Intel Atom a 1,44 GHz con 4 GB de RAM).
- **Instalable o portable**: el instalador incluye los drivers; la versión portable va en una
  carpeta y necesita que instales tú ViGEmBus y HidHide.
- **Gratis y de código abierto.**

## Para qué no está pensado

PadsWay está pensado para jugar en local, sin competir. No está optimizado para el juego
competitivo: aunque no se note, añade un pequeño retardo a la señal del mando (imperceptible).

> ⚠️ **En juegos online competitivos es muy fácil que te pillen usándolo.** El identificador del
> mando virtual delata a gritos que es virtual. Si no quieres que te expulsen, mejor no lo uses.

PadsWay se ha probado sin problemas en juegos no competitivos de Steam, GOG, Epic, Prime Gaming y
otras plataformas.

---

## Requisitos

| Dependencia | Motivo |
|---|---|
| Windows 10/11 | API requeridas: HID, DirectX 11 |
| [ViGEmBus driver](https://github.com/nefarius/ViGEmBus/releases) **1.17 o posterior** (probado con 1.22.0) | Crea el mando virtual (Xbox 360 o DualShock 4). Si ya lo tenías en una versión anterior, actualízalo: el instalador no lo hace |
| [HidHide driver](https://github.com/nefarius/HidHide/releases) | Oculta el mando físico a los juegos para evitar doble input |
| Pantalla | **1280×800 o más.** La ventana se abre a 1150×780 y necesita ese espacio, sobre todo de ancho: los paneles principales solo tienen scroll vertical, así que en una ventana más estrecha algunos controles se cortan |
| PC | Modesto. Cualquier GPU: DirectX 11, con respaldo a DirectX 10 y a render por software (WARP). Probado en un Intel Atom a 1,44 GHz con 4 GB de RAM |
| Permisos de administrador | Para instalar los drivers ViGEmBus y HidHide (una sola vez). Para usar PadsWay después no hacen falta |

> **ViGEmBus** y **HidHide** son del mismo autor (Nefarius). El **instalador**
> (`PadsWay-v<ver>-setup.exe`) los instala por ti si faltan; con el **zip portable** se instalan a
> mano, como cualquier driver de Windows — ver [Instalación](#instalación).
> PadsWay los controlará automáticamente — no hace falta tocar sus interfaces manualmente.
>
> ¿Vas a compilarlo tú? → [Para desarrolladores](docs/TECHNICAL.es.md#para-desarrolladores).

---

## Mandos aceptados

PadsWay está pensado para mandos **XInput** (mandos Xbox y licenciados) y mandos **DirectInput**:
mandos antiguos, mandos para Android o Linux, y los DualShock 4 y DualSense y sus clónicos.

Por ahora no se admiten los mandos de Nintendo (conectados directamente) ni el Steam Controller,
ni el antiguo ni el nuevo; están en los planes de futuro.

Muchos mandos tienen dos modos: **D-mode** (DirectInput) y **X-mode** (XInput). PadsWay se ha
probado con:

- **8BitDo Pro 3**: D-mode (USB y Bluetooth) y X-mode (receptor 2.4G).
- **8BitDo Pro 2**: D-mode (USB y Bluetooth) y X-mode (USB y Bluetooth).
- **8BitDo Zero 2**: D-mode (USB y Bluetooth) y X-mode (Bluetooth).
- **Logitech F310**: D-mode y X-mode (cable).
- **Sony DualShock 4 v2**: USB y Bluetooth.
- **Sony DualSense**: USB y Bluetooth.
- **8BitDo GBros. Adapter** con un mando de GameCube o un Wii Classic Controller: se presenta
  como mando Xbox (XInput). Probado por USB y Bluetooth. Funciona, con estas limitaciones:
  - PadsWay no puede saber qué mando hay conectado al adaptador: los dos se presentan igual. Se
    configura uno solo; si usas los dos, configura el Wii Classic, que tiene más botones.
  - Con el mando de GameCube, la Z llega como Select (debería ser R1), y al final del recorrido de
    L/R se pulsan también L1/R1. Se corrige con un perfil de juego.
  - El botón Home no llega por USB y por Bluetooth no responde siempre.

> **Salida DualShock 4 y mandos con el mismo identificador.** La salida virtual DualShock 4 se
> presenta como un DualShock 4 v1 (`054C:05C4`), y PadsWay reconoce su propio mando virtual por
> ese identificador. Por eso, con la salida DualShock 4, ignora un **DualShock 4 v1 físico** y un
> **8BitDo Zero 2 emparejado en modo macOS**, que usa el mismo. Solución: usa la salida Xbox, o
> pon `"virtual_direct_pid": "09CC"` en `data/virtualpad.json` (si no tienes también un
> DualShock 4 v2, que usa ese). Con un v1 y un v2 a la vez, por ahora no hay solución.

---

## Instalación

PadsWay se descarga desde la página de
[Releases](https://github.com/pooka-v1/PadsWay/releases) y se distribuye de dos formas:

| | Instalador (`PadsWay-vX.Y-setup.exe`) | Portable (`PadsWay-vX.Y-win64.zip`) |
|---|---|---|
| Drivers | **Los instala él** si faltan | **A mano**, una sola vez |
| Permisos de administrador | Sí (para el programa y los drivers) | Solo para instalar los drivers |
| Dónde va el programa | `C:\Archivos de programa\PadsWay` | Donde lo descomprimas |
| Dónde van tus ajustes | `%LOCALAPPDATA%\PadsWay` | En la propia carpeta, junto a `PadsWay.exe` |
| Accesos directos | Menú Inicio (y escritorio, si lo eliges) | Ninguno |
| Desinstalar | Configuración > Aplicaciones > Aplicaciones instaladas | Borrar la carpeta |

¿Cuál elegir? El **instalador** es lo más cómodo si vas a usar PadsWay en tu PC. El **portable**
no deja nada en el sistema salvo los drivers: sirve para probarlo, o para llevarlo en un USB.

### Con el instalador

1. Ejecuta `PadsWay-vX.Y-setup.exe`. Windows pedirá permisos de administrador.
2. Sigue los pasos. Al final, el instalador pone **ViGEmBus** y **HidHide** si aún no están en
   el equipo, en silencio y dentro de la misma instalación. Si ya estaban, no los toca.
3. Si la última página ofrece reiniciar el equipo, hazlo antes de jugar: algún driver lo
   necesita para terminar de instalarse.

En el primer arranque, PadsWay copia a `%LOCALAPPDATA%\PadsWay` los ficheros de fábrica que van
junto al programa (layouts de mandos y configuración por defecto). A partir de ahí trabaja
siempre con esa copia.

### Con el zip portable

1. **Instala los drivers** (solo la primera vez), desde sus páginas oficiales:
   [ViGEmBus](https://github.com/nefarius/ViGEmBus/releases) y
   [HidHide](https://github.com/nefarius/HidHide/releases). Reinicia si te lo piden.
   Versiones validadas con PadsWay: `ViGEmBus_1.22.0_x64_x86_arm64` y `HidHide_1.5.230_x64`.
2. **Descomprime el zip en una carpeta con permiso de escritura**: `Documentos`, el
   `Escritorio` o una carpeta propia como `C:\PadsWay`. **No** en `C:\Archivos de programa`:
   ahí Windows no deja guardar la configuración.
3. Ejecuta `PadsWay.exe`.

La carpeta trae un `portable.txt` vacío. **No lo borres**: es lo que hace que PadsWay guarde sus
ajustes en su propia carpeta. Sin él, se comporta como una copia instalada y los guarda en
`%LOCALAPPDATA%\PadsWay`.

### Primer arranque

- La interfaz arranca **en inglés**. Para pasarla a español, cierra PadsWay, pon
  `"locale": "es"` en `data/virtualpad.json` (dentro de la carpeta de tus ajustes, ver la tabla) y
  vuelve a abrirlo.
- Arranca **sin ningún mando configurado**: es normal. Lo configuras con el
  [asistente de emparejamiento](docs/MANUAL.es.md#asistente-de-emparejamiento-de-mando); la
  [guía rápida](QUICK_START.es.md) lo explica paso a paso.

### Actualizar

- **Instalador**: ejecuta el instalador de la versión nueva encima de la anterior, sin
  desinstalar. Tus ajustes, perfiles y macros siguen en `%LOCALAPPDATA%\PadsWay` y no se tocan.
- **Portable**: descomprime la versión nueva en otra carpeta y copia desde la vieja tus ficheros:
  `data/controllers.json`, `data/virtualpad.json`, `data/macros.json`, `data/pad_layouts.json`
  y la carpeta `data/profiles/`.

### Desinstalar

- **Instalador**: desde Configuración > Aplicaciones > Aplicaciones instaladas. Al terminar
  pregunta si borrar también tus ajustes, perfiles y macros; si dices que no, una reinstalación
  los encuentra intactos.
- **Portable**: borra la carpeta.

En los dos casos los drivers **ViGEmBus** y **HidHide se quedan instalados**, porque otros
programas pueden usarlos. Si ya no los necesitas, quítalos también desde Aplicaciones instaladas.

---

## Licencia

PadsWay se distribuye bajo la [Licencia MIT](LICENSE) — © 2026 pooka-v1.

Se apoya en el trabajo (también MIT) de [Nefarius](https://github.com/nefarius)
([ViGEmBus](https://github.com/nefarius/ViGEmBus), [HidHide](https://github.com/nefarius/HidHide))
e incluye las librerías MIT [Dear ImGui](https://github.com/ocornut/imgui),
[nlohmann/json](https://github.com/nlohmann/json) y [spdlog](https://github.com/gabime/spdlog).

### Marcas

Xbox es una marca de Microsoft; PlayStation, DualShock y DualSense, de Sony Interactive
Entertainment; Nintendo y Switch, de Nintendo; 8BitDo, Logitech y Steam, de sus respectivas
compañías. Estas y las demás marcas, logos y símbolos que aparecen en PadsWay pertenecen a sus
propietarios.

Los dibujos de los mandos incluyen símbolos y logos de esas compañías (los botones △ ○ ✕ □, el
logo de Xbox...) solo para representar cómo son los mandos reales y que reconozcas cada botón.
PadsWay es un proyecto independiente: no está afiliado, patrocinado ni aprobado por ninguna de
ellas. La licencia MIT cubre el código y las imágenes propias de PadsWay, no esas marcas.
