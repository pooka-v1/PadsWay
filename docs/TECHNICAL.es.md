# PadsWay — Referencia técnica

[Read in English](TECHNICAL.md)

Cómo funciona PadsWay por debajo, qué hay en sus ficheros y cómo tocarlos a mano. Para el uso
normal no hace falta nada de esto: ver el [Manual de usuario](MANUAL.es.md).

**Contenido**

- [HID, XInput y DirectInput](#hid-xinput-y-directinput)
- [Motor — qué pasa por debajo](#motor--qué-pasa-por-debajo)
- [Archivos de datos](#archivos-de-datos)
- [Configuración — `virtualpad.json`](#configuración--datavirtualpadjson)
- [Salida DualShock 4 — réplica de movimiento](#salida-dualshock-4--réplica-de-movimiento)
- [Añadir un mando nuevo — `controllers.json`](#añadir-un-mando-nuevo--datacontrollersjson):
  [ejes](#ejes), [botones](#botones), [acciones](#acciones),
  [cruceta, gatillos y medios ejes](#acciones-en-la-cruceta-los-gatillos-y-los-medios-ejes),
  [calibración](#calibración-imu-y-touchpad)
- [Cómo descubrir el mapping de un mando nuevo](#cómo-descubrir-el-mapping-de-un-mando-nuevo)
- [Movimiento del ratón](#movimiento-del-ratón--formato-json)
- [Perfiles de juego](#perfiles-de-juego--formato-json)
- [Layouts](#layouts--datapad_layoutsjson) y [mapa de estados](#mapa-de-estados-datastate_mapjson)
- [Touchpad](#touchpad--configurar-un-mando-nuevo-con-touch)
- [Mapa de botones por mando](#mapa-de-botones-por-mando)
- [Limitaciones conocidas](#limitaciones-conocidas)
- [Para desarrolladores](#para-desarrolladores)

---

## HID, XInput y DirectInput

Tres nombres que salen en todo este documento:

- **HID** (*Human Interface Device*) es el estándar con el que teclados, ratones y mandos hablan con
  el sistema, por USB o por Bluetooth. El mando envía paquetes de bytes (*reports*) y, aparte, un
  **descriptor** que explica qué hay en ellos: tantos botones, tal eje con tal rango. Cada dato se
  identifica por una **página** y un **usage** (p. ej. página `0x01`, usage `0x30` = eje X). El
  descriptor no dice qué botón es "A": solo que existe el botón 1.
- **DirectInput** es la API antigua de Microsoft para mandos. Acepta casi cualquier mando HID, pero
  hereda ese problema: botones numerados, cada fabricante con su orden, y el juego o el usuario
  tienen que configurarlos.
- **XInput** es la API que llegó con la Xbox 360. Fija un mando único (A, B, X, Y, dos gatillos
  analógicos...), así que los juegos funcionan sin configurar nada. A cambio, solo ve mandos que se
  presenten como uno de Xbox, admite **cuatro** como máximo y no sabe nada de giroscopios,
  touchpads ni botones extra.

De ahí vienen los **modos** de muchos mandos, los de 8BitDo por ejemplo: el mismo aparato se presenta
de una forma u otra según cómo se encienda. En **D-mode** es un mando HID genérico y suele enseñar
todo lo que tiene; en **X-mode** se hace pasar por uno de Xbox y se queda en lo que ese tiene. El
**S-mode** imita a los de Switch. Para Windows son dispositivos distintos, con otro VID/PID y otra
numeración de botones.

PadsWay **lee** los mandos por HID y **emite** un mando virtual de uno de los dos mundos: Xbox 360
(XInput) o DualShock 4 (HID, visible por DirectInput).

---

## Motor — qué pasa por debajo

```
mando físico ──► lectura HID ──► mapeo ──► estado interno ──► ViGEmBus ──► juego
(oculto por      (o XUSB)        (controllers.json   (forma Xbox)     (mando virtual
 HidHide)                         + perfil activo)                     X360 o DS4)
```

El estado interno siempre tiene forma de mando Xbox, sea cual sea la salida. Con la salida
DualShock 4 los botones se traducen por posición en el último paso (A → Cruz, B → Círculo, X →
Cuadrado, Y → Triángulo) y se añaden giroscopio, acelerómetro y touchpad. Las teclas y el ratón no
pasan por el mando virtual: se envían a Windows con `SendInput`.

**Lectura**
- PadsWay interpreta los reports con el descriptor del propio mando (funciones `HidP_*` de Windows).
- **DualShock 4 y DualSense** tienen decodificador propio. Por Bluetooth arrancan con un report corto,
  sin sensores ni touchpad; PadsWay les pide el completo y lo convierte al formato del de USB, así
  que una sola configuración vale para las dos conexiones.
- **Los mandos en X-mode por Bluetooth** (8BitDo Pro 2 y Zero 2, por ejemplo) pasan por el filtro
  `xinputhid` de Windows, que solo entrega su entrada HID a la ventana en primer plano. Es la única
  excepción a la lectura por HID: PadsWay los lee por su interfaz XUSB, la misma que usa XInput por
  dentro, y así siguen funcionando mientras juegas.

**Ocultación**
- Al activar un mando, HidHide lo oculta al resto del sistema, Steam incluido, para que los juegos
  solo vean el virtual. PadsWay se añade solo a la lista de aplicaciones que sí pueden verlo.
- Los mandos en X-mode con cable o con receptor tienen además un segundo nodo, el que lee XInput:
  también se oculta.
- Un programa que ya tuviera el mando abierto puede tardar en dejar de verlo.
- **Liberar** deja de leer el mando y lo vuelve a hacer visible.
- Sin HidHide instalado PadsWay funciona igual, pero los juegos ven los dos mandos.

**Mandos fantasma.** Windows puede mantener presente un mando Sony por Bluetooth mucho después de
apagarlo. PadsWay pregunta por el enlace a la pila Bluetooth y lo ignora si está caído. Steam puede
seguir mostrándolo: apaga y enciende el Bluetooth de Windows para que desaparezca.

---

## Archivos de datos

### Dónde se guardan estos archivos

PadsWay se puede **instalar** (recomendado: el instalador trae los drivers ViGEmBus y HidHide) o
**descomprimir** desde un zip (menos recomendado: tienes que instalar ViGEmBus y HidHide por tu
cuenta). Por eso los ficheros pueden estar en dos lugares distintos:

| | Lo que tú configuras | Lo que trae la aplicación |
|---|---|---|
| **Instalado** | `%LOCALAPPDATA%\PadsWay\data\` | Carpeta `data\` que está junto a `PadsWay.exe` |
| **Portable** (el zip) | Carpeta `data\` que está junto a `PadsWay.exe` | La misma carpeta `data\` |
| **Desde Visual Studio** | `PadsWay\data\` del repositorio, si [creas `portable.txt`](#ejecutar-desde-el-código-fuente) | `PadsWay\data\` del repositorio |

Fuera de `data\` solo hay dos carpetas. `logs\` está al lado de la `data\` donde se guarda lo tuyo.
`images\` está siempre al lado de la que trae la aplicación, y contiene sus imágenes y los diseños que tú
añadas.

Lo que decide es un fichero vacío, `portable.txt`: si está al lado de la carpeta `data\`, todo se guarda
ahí; si no, lo tuyo va a `%LOCALAPPDATA%`. El zip lo trae y el instalador no lo pone. La versión
instalada separa las dos cosas porque Windows no deja escribir en sitios como `Archivos de programa`;
por lo mismo, no descomprimas ahí el zip.

### Lo que tú configuras

PadsWay escribe estos ficheros cuando guardas algo:

| Archivo | Contenido |
|---|---|
| `data/controllers.json` | Los mandos configurados, con lo que guardan el Mapeador y Calibración |
| `data/profiles/` | Perfiles de juego, un JSON por perfil |
| `data/macros.json` | Biblioteca de macros |
| `data/pad_layouts.json` | Los layouts: qué elementos tiene cada mando (botones, sticks, cruceta...), dónde va colocado cada uno y con qué imagen se ve |
| `data/virtualpad.json` | Configuración general |
| `data/touch_zone_templates.json` | Plantillas del modo Zonas del touchpad |
| `logs/padsway.log` | Log: 1 MB por fichero, se conservan los últimos |

**Editar a mano**: cierra PadsWay antes. La configuración se lee al arrancar, y al guardar desde la
app se reescribe el fichero, así que un cambio hecho con ella abierta se puede perder. Los JSON no
admiten comentarios.

### Lo que trae la aplicación

PadsWay solo lee estos ficheros, nunca los modifica:

| Archivo | Contenido |
|---|---|
| `data/known_controllers.json` | VID/PID conocidos; el asistente propone el modo a partir de él |
| `data/state_map.json` | Qué pide el asistente para cada elemento del layout |
| `data/strings/strings_*.json` | Textos de la interfaz, un fichero por idioma |
| `data/bots/` | Bots (`.dll`). La carpeta la creas tú |
| `images/` | Imágenes de los layouts y de la interfaz, y [las que tú añadas](MANUAL.es.md#antes-de-empezar--tus-propias-imágenes) |

### Volver a la configuración de fábrica

Se pierde lo que tuvieras en ese fichero: guarda antes una copia. Las macros y los perfiles no tienen
versión de fábrica; si los borras, no vuelven.

- **Instalado**: borra de `%LOCALAPPDATA%\PadsWay\data\` el fichero que quieras recuperar y arranca
  PadsWay, que lo repone. Vale para `controllers.json`, `pad_layouts.json`, `virtualpad.json` y
  `touch_zone_templates.json`: la copia de fábrica de esos cuatro está en la carpeta `data`, junto a
  `PadsWay.exe`. No edites esa copia: no tiene efecto mientras exista el tuyo.
- **Portable**: saca otra vez del zip el fichero que quieras recuperar.

---

## Configuración — `data/virtualpad.json`

| Clave | Si falta | Qué hace |
|---|---|---|
| `output_type` | `"xbox"` | Mando virtual: `"xbox"` o `"dualshock"`. Es lo que se elige en la pestaña Motor. También valen `"xinput"`, y `"ds4"` / `"dinput"` / `"directinput"`; cualquier otro valor cuenta como `"xbox"` |
| `virtual_x_vid` / `virtual_x_pid` | `5650` / `0001` | Identidad del Xbox 360 virtual, en hexadecimal |
| `virtual_direct_vid` / `virtual_direct_pid` | `054C` / `05C4` | Identidad del DualShock 4 virtual |
| `locale` | `"en"` | Idioma de la interfaz: `"en"` o `"es"` (ver [Localización](#localización)) |
| `font_size` | `17` | Tamaño de letra de la interfaz, en píxeles |
| `console` | `false` | Abre una ventana de consola con el log en vivo |
| `log_level` | `"info"` | `trace`, `debug`, `info`, `warn` o `error`. `trace` vuelca los reports en crudo: solo para diagnosticar |

Dentro de `"pad_configurations"`, ajustes del Mapeador:

| Clave | Si falta | Qué hace |
|---|---|---|
| `stick_select_threshold` | `0.85` | Cuánto hay que inclinar un stick (0 a 1) para seleccionar esa dirección |
| `stick_hold_ms` | `2000` | Cuánto tiempo hay que mantenerlo, en milisegundos |
| `gyro_select_threshold` | `0.24` | Lo mismo para seleccionar un giro |
| `accel_select_threshold` | `0.5` | Lo mismo para seleccionar una inclinación |
| `mouse_speed_min` / `mouse_speed_max` | `100` / `18000` | Rango del deslizador de velocidad del ratón, en px/s |
| `accepted_xbox_buttons` | — | Botones que se ofrecen como destino. No hace falta tocarlo |

**Identidad del mando virtual.** PadsWay reconoce su propio mando virtual por el VID/PID, para no leerse
a sí mismo. La del Xbox 360 es inventada a propósito, para que no coincida con la de ningún mando real.
La del DualShock 4 tiene que ser la de uno auténtico, y eso trae una
[limitación](#con-la-salida-dualshock-4-padsway-ignora-los-mandos-con-su-mismo-vidpid).

### Localización

Los textos salen de `data/strings/strings_{locale}.json`. Si falta una clave, se ve el nombre de la
clave en su lugar. Para añadir un idioma, copia `strings_en.json` como `strings_xx.json`, traduce los
valores (nunca las claves) y pon `"locale": "xx"`.

---

## Salida DualShock 4 — réplica de movimiento

El DS4 virtual recibe las lecturas **sin calibrar** del giroscopio y el acelerómetro del mando
físico, multiplicadas por un factor por sensor que convierte sus unidades a las de un DualShock 4.
Los factores se ponen a mano en el bloque `"imu"` del mando, en `data/controllers.json`:

```json
"imu": {
  "gyro_replica_scale":  1.0,
  "accel_replica_scale": 2.0
}
```

- `1` (valor si falta la clave): mismas unidades que un DS4.
- `0`: no replicar ese sensor. El DS4 virtual se ve como un mando sin él.
- **El asistente no los escribe**: un mando recién emparejado queda a 1, y volver a emparejarlo los
  borra. La calibración ni los usa ni los toca.
- **Calcular el del acelerómetro**: su máximo calibrado sale de la gravedad, que es igual para todos.
  En un Sony es 0.25, así que factor = 0.25 / máximo de tu mando. El máximo del giroscopio sale de un
  gesto hecho a mano: solo orienta.

| Mando | `gyro_replica_scale` | `accel_replica_scale` | Notas |
|---|---|---|---|
| DualShock 4, DualSense | 1 | 1 | Réplica exacta |
| 8BitDo Pro 3 (D-mode) | 1 | 2 | Su acelerómetro se calibra a 0.12–0.13, la mitad que un Sony |
| 8BitDo Pro 2 (D-mode) | 0 | 0 | No envía el movimiento de forma fiable: mejor no replicarlo |

Otros detalles:
- La batería se envía como llena y con cable; no todos los programas la muestran.
- El informe completo necesita ViGEmBus 1.17 o posterior. Con uno anterior, el DS4 virtual funciona
  sin movimiento ni touchpad.

---

## Añadir un mando nuevo — `data/controllers.json`

Cada elemento de `"controllers"` describe **un mando físico en un modo**: el mismo mando en D-mode y
en X-mode son dos entradas. Lo normal es que la cree el
[asistente](MANUAL.es.md#asistente-de-emparejamiento-de-mando) y que el Mapeador y Calibración
la vayan completando; editarla a mano es para ajustes finos.

Ejemplo completo, un 8BitDo Pro 2 en D-mode:

```json
{
  "controllers": [
    {
      "config_id": "8bitdo-pro-2-d-mode",
      "source_name": "8BitDo Pro 2 (D-mode)",
      "mode": "d",
      "layout_id": "8BitDo-Pro2",
      "product_name": "8BitDo Pro 2",
      "ids": [ { "vid": "2DC8", "pid": "6006" } ],
      "buttons": {
        "1":  { "physical": "a", "virtual": "a" },
        "2":  { "physical": "b", "virtual": "b" },
        "3":  { "physical": "rp" },
        "4":  { "physical": "x", "virtual": "x" },
        "5":  { "physical": "y", "virtual": "y" },
        "6":  { "physical": "lp" },
        "7":  { "physical": "l1", "virtual": "l1" },
        "8":  { "physical": "r1", "virtual": "r1" },
        "11": { "physical": "select", "virtual": "select" },
        "12": { "physical": "start", "virtual": "start" },
        "13": { "physical": "home", "virtual": "home" },
        "14": { "physical": "l3", "virtual": "l3" },
        "15": { "physical": "r3", "virtual": "r3" }
      },
      "axes": {
        "hid_x":     { "target": "left_x",    "invert": false },
        "hid_y":     { "target": "left_y",    "invert": true  },
        "hid_z":     { "target": "right_x",   "invert": false },
        "hid_rz":    { "target": "right_y",   "invert": true  },
        "hid_accel": { "target": "trigger_l", "invert": false },
        "hid_brake": { "target": "trigger_r", "invert": false }
      },
      "dpad": "hid_hat"
    }
  ]
}
```

| Campo | Significado |
|---|---|
| `config_id` | **Obligatorio** y único. Identifica la entrada dentro de PadsWay. El asistente lo crea a partir del nombre y ya no cambia, aunque renombres el mando |
| `source_name` | **Obligatorio**. Nombre que se ve en la interfaz |
| `ids` | **Obligatorio**, con al menos uno. Los VID/PID (hexadecimal) con los que aparece este mando en este modo, uno por conexión. Se ven en la pestaña Escáner |
| `buttons`, `axes` | **Obligatorios**, aunque estén vacíos (`{}`) |
| `mode` | `"d"` (HID genérico, también PlayStation), `"x"` (Xbox) o `"s"` (Switch, futuro) |
| `layout_id` | El `id` del [layout](#layouts--datapad_layoutsjson) que se dibuja |
| `product_name` | Si está, el nombre HID del mando tiene que contenerlo (sin distinguir mayúsculas). Imprescindible cuando varios mandos comparten VID/PID: `045E:02E0` son el Pro 2 y el Zero 2 en X-mode. Un `id` puede llevar el suyo propio |
| `dpad` | `"hid_hat"` si la cruceta es un *hat switch*, lo habitual. Si no, se omite |
| `protocol` | Fuerza un decodificador: `"generic_hid"`, `"dualshock4"` o `"dualsense"`. Sin él, se elige por el VID/PID |

> **Un error en una sola entrada deja PadsWay sin mandos**: si falta algo obligatorio, se repite un
> `config_id` o el JSON está mal escrito, el motor no arranca y la pestaña Motor muestra
> `Config error: ...` con el motivo.

**Qué hace el asistente con una entrada:**
- **Emparejar de nuevo** un mando ya configurado la sustituye entera. Solo sobreviven `config_id`,
  `ids` y `product_name`: se pierde lo guardado en el Mapeador y en Calibración.
- **Usar ese mapeo** (otra conexión del mismo mando) solo añade el VID/PID nuevo a los `ids` de la
  entrada elegida. Se ofrecen las que tienen el mismo `layout_id` y `mode`.
- **Separar este mando** saca su VID/PID de la entrada compartida y crea otra.
- `imu` y `touchpad` solo se escriben si su paso terminó bien.

### Ejes

Las claves de `"axes"` son los ejes que envía el mando:

| Clave | Usage | En la pestaña Escáner | Uso típico |
|---|---|---|---|
| `hid_x` | `0x30` | X | Stick izquierdo X |
| `hid_y` | `0x31` | Y | Stick izquierdo Y |
| `hid_z` | `0x32` | Z | Stick derecho X, o los dos gatillos juntos en X-mode |
| `hid_rx` | `0x33` | Rx | Stick derecho X en X-mode; L2 en los Sony |
| `hid_ry` | `0x34` | Ry | Stick derecho Y en X-mode; R2 en los Sony |
| `hid_rz` | `0x35` | Rz | Stick derecho Y |
| `hid_brake` | `0xC4` | Brake | Un gatillo |
| `hid_accel` | `0xC5` | Accel | El otro gatillo |

Los seis primeros son de la página *Generic Desktop* (`0x01`). Los dos últimos son el freno y el
acelerador de los volantes (*Simulation Controls*, `0x02`), que muchos mandos reutilizan para los
gatillos. No te fíes del nombre: en los 8BitDo, `hid_accel` es L2 y `hid_brake` es R2.

`target` es a qué corresponde cada eje:

| `target` | Rango | Descripción |
|---|---|---|
| `left_x`, `left_y`, `right_x`, `right_y` | -1 a +1 | Sticks. Positivo = **derecha** y **arriba** |
| `trigger_l`, `trigger_r` | 0 a 1 | **L2** y **R2**, cada uno en su eje |
| `trigger_combined` | -1 a +1 | Los dos en un eje: positivo = L2, negativo = R2. Pulsados a la vez se anulan |

`"invert": true` cambia el signo. En HID el eje Y suele crecer hacia **abajo**, así que los ejes Y casi
siempre lo necesitan. El interruptor **Invertir** de Calibración escribe este mismo campo.

### Botones

Las claves de `"buttons"` son los números que enseña el Escáner, de 1 a 32. Cada botón separa dos
cosas:

- **`physical`** — qué botón es en el mando real. Es lo que se ilumina en el dibujo del mando físico
  y no cambia aunque un perfil le dé otra acción. Valores: los de la tabla siguiente, más `l4`, `r4`,
  `lp`, `rp` (paletas) y `mute`.
- **`virtual`**, o una [acción](#acciones) — qué hace al pulsarlo. Sin nada, solo se ilumina.

| `virtual` | Mando virtual |
|---|---|
| `a`, `b`, `x`, `y` | A, B, X, Y (Cruz, Círculo, Cuadrado, Triángulo) |
| `l1`, `r1` | LB, RB |
| `l2`, `r2` | Gatillos, a fondo |
| `l3`, `r3` | Clic de los sticks |
| `select`, `start` | Back, Start (Share, Options) |
| `home` | Guide (PS) |
| `touch_btn` | Clic del touchpad, **solo con la salida DualShock 4** |
| `dpad_up`, `dpad_down`, `dpad_left`, `dpad_right` | Cruceta |
| `left_x_pos`, `left_x_neg`, `left_y_pos`... `right_y_neg` | Una dirección de un stick, a fondo |

La forma corta `"1": "b"` equivale a `"1": { "physical": "b", "virtual": "b" }`.

### Acciones

Lo que se puede poner en lugar de `virtual`:

```json
{ "physical": "home", "type": "keyboard",    "keys": ["alt", "tab"] }
{ "physical": "l3",   "type": "mouse_click", "button": "left" }
{ "physical": "rp",   "type": "macro",       "name": "MiMacro" }
{ "physical": "lp",   "type": "bot",         "name": "LightningBot" }
{ "physical": "l2",   "type": "trigger",     "target": "l2" }
```

- **`keyboard`** pulsa las teclas en orden y las suelta al soltar el botón. Nombres: `alt`, `ctrl`,
  `shift`, `win`, `tab`, `enter`, `esc`, `space`, `backspace`, `delete`, `insert`, `home_key`, `end`,
  `pageup`, `pagedown`, `up`, `down`, `left`, `right`, `f1` a `f12`, letras y números. `home_key` es
  la tecla Inicio; `home` a secas es el botón del mando. Un nombre desconocido se ignora.
- **`mouse_click`**: `left`, `right` o `middle`.
- **`macro`**: ver el apartado siguiente.
- **`bot`** enciende o apaga el bot con cada pulsación.
- **`trigger`** lleva el gatillo (`l2` o `r2`) a fondo. Es para mandos con gatillos digitales.

#### Acción `macro` — de la biblioteca o escrita en el botón

La biblioteca, `data/macros.json`, es un objeto con el nombre de cada macro y su texto:

```json
{
  "MiMacro": "A, B, X",
  "Turbo A": "A*DO"
}
```

Un botón puede apuntar a una macro de la biblioteca o llevarla escrita:

```json
"15": { "physical": "r3", "type": "macro", "name": "MiMacro" }
"15": { "physical": "r3", "type": "macro", "name": "", "execution": "A, B, X" }
```

Si hay `execution`, se usa esa y no se mira la biblioteca; es lo que guarda **Editar inline...**. `name`
tiene que estar siempre, aunque sea vacío: sin él, el fichero no carga. Si el nombre no existe en la
biblioteca, el botón no hace nada. La sintaxis de las macros → [MACROS.es.md](MACROS.es.md).

### Acciones en la cruceta, los gatillos y los medios ejes

Los botones no son los únicos que llevan acciones. Todos estos bloques son opcionales; lo que no está
en ellos funciona como en un mando normal:

| Bloque | Claves | Origen |
|---|---|---|
| `dpad_remap` | `up`, `down`, `left`, `right` | Cruceta |
| `trigger_actions` | `l2`, `r2` | Gatillos |
| `axis_actions` | `left_x_pos`, `left_x_neg`... `right_y_neg` | Cada dirección de los sticks |
| `gyro_actions` | `x_pos`, `x_neg`... `z_neg` | Giroscopio: X = cabeceo, Y = giro a los lados, Z = alabeo |
| `accel_actions` | `x_pos`, `x_neg`... `z_neg` | Acelerómetro: X = inclinación lateral, Y = frontal |
| `touch_zone_actions` | El `id` de la zona | Touchpad, modo Zonas |
| `touch_gesture_actions` | El gesto | Touchpad, modo Gestos |

Los gestos son `up`, `up_right`, `right`, `down_right`, `down`, `down_left`, `left`, `up_left` (un
dedo) y `parallel_up`, `parallel_down`, `twist_up_down`, `twist_down_up`, `pinch_close`, `pinch_open`
(dos dedos).

```json
"dpad_remap": {
  "up":   "left_y_pos",
  "down": { "type": "keyboard", "keys": ["s"] }
},
"trigger_actions": {
  "l2": { "virtual": "l1" },
  "r2": { "ranges": [
    { "from": 0.1,  "to": 0.55, "action": { "virtual": "a" } },
    { "from": 0.55, "to": 1.0,  "action": { "type": "macro", "name": "MiMacro" } }
  ] }
},
"axis_actions": {
  "left_x_pos": { "virtual": "dpad_right" },
  "left_x_neg": { "virtual": "dpad_left" }
}
```

- **`ranges`** reparte el recorrido (0 a 1) entre varias acciones. Vale en los gatillos y en
  cualquier medio eje. Un tramo sin `action` no hace nada. Las macros,
  [solo de la biblioteca](#en-los-rangos-las-macros-tienen-que-ser-de-la-biblioteca).
- Un origen analógico con un destino digital (botón, tecla, macro...) lo pulsa a partir del 10 % del
  recorrido. En los medios ejes se cambia con `"threshold": 0.3`.
- `axis_actions` es también la forma de configurar una **cruceta que llega como ejes** en lugar de
  *hat switch*, como la del 8BitDo Zero 2: `hid_x` → `left_x`, `hid_y` → `left_y`, y las cuatro
  direcciones a `dpad_*`.

### Calibración, IMU y touchpad

```json
"stick_calibration":   { "left": { "deadzone": 0.04, "max": 1.0 }, "right": { "deadzone": 0.04, "max": 1.0 } },
"trigger_calibration": { "l2":   { "deadzone": 0.0,  "max": 1.0 }, "r2":    { "deadzone": 0.0,  "max": 1.0 } }
```

`deadzone` y `max` son los ajustes interior y exterior del
[Panel de Calibración](MANUAL.es.md#panel-de-calibración), como fracción del recorrido.

**`imu`** — dónde están el giroscopio y el acelerómetro dentro del report. Lo escribe el asistente:

| Campo | Significado |
|---|---|
| `enabled` | `true` para usar los sensores |
| `gyro_x_offset`, `gyro_y_offset`, `gyro_z_offset` | Byte donde empieza cada eje, contando desde 0 (el 0 es el identificador del report). Cada eje son 16 bits con signo, *little-endian* |
| `gyro_scale` | Pasa la lectura a -1..+1: `1/32768` |
| `gyro_x_invert`... | Cambia el signo del eje |
| `gyro_x_deadzone`, `gyro_x_max`... | Calibración. `max` puede pasar de 1 (menos sensible) |
| `accel_...` | Lo mismo para el acelerómetro |
| `gyro_replica_scale`, `accel_replica_scale` | Ver [réplica de movimiento](#salida-dualshock-4--réplica-de-movimiento) |

El bloque `touchpad` está en [Touchpad](#touchpad--configurar-un-mando-nuevo-con-touch).

---

## Cómo descubrir el mapping de un mando nuevo

El asistente hace todo esto solo. Para hacerlo a mano, o para entender por qué algo no cuadra:

1. Conecta el mando y elígelo en la pestaña **Escáner**. Ahí están su nombre y su VID/PID.
2. Pulsa cada botón y anota el número que se enciende.
3. Mueve cada stick y mira qué barra cambia. Si hacia arriba o hacia la derecha va a **negativo**, ese
   eje necesita `"invert": true`.
4. Aprieta los gatillos:
   - cada uno mueve su barra, de -1 a +1 → `trigger_l` y `trigger_r`;
   - los dos mueven la misma, que en reposo está en el centro → `trigger_combined`;
   - no se mueve ninguna barra, solo se encienden botones → gatillos digitales, acción `trigger`.
5. Pulsa la cruceta. Si se mueve la brújula **Hat**, `"dpad": "hid_hat"`. Si se mueven ejes,
   `axis_actions`.
6. Cierra PadsWay, añade la entrada a `controllers.json` y vuelve a abrirlo.

Algunos mandos envían L2 y R2 dos veces, como eje y como botón. Usa el eje y deja sin poner los
botones.

Para el giroscopio y el touchpad, **Bytes en crudo** enseña el report completo, con el índice de cada
byte encima. Encontrar los sensores a ojo es laborioso: mejor el asistente.

---

## Movimiento del ratón — formato JSON

Se pone por medio eje, en `axis_actions` (sticks), `gyro_actions` o `accel_actions`. El editor escribe
siempre las dos mitades del eje:

```json
"axis_actions": {
  "right_x_pos": { "target": "mouse_x", "speed": 6000 },
  "right_x_neg": { "target": "mouse_x", "speed": 6000 },
  "right_y_pos": { "target": "mouse_y", "speed": 6000 },
  "right_y_neg": { "target": "mouse_y", "speed": 6000 }
}
```

- `speed`: velocidad del cursor en **píxeles por segundo con el eje a fondo** (6000 si falta). Va por
  tiempo, así que se siente igual en un mando que envía 100 reports por segundo y en uno que envía
  1000.
- `"invert": true` invierte el sentido, solo de esa mitad. El editor lo ofrece con el giroscopio; en
  un stick se añade a mano.
- El deslizador del editor va de 100 a 18000 px/s. En un monitor de mucha resolución puede quedarse
  corto: se cambia con `mouse_speed_min` y `mouse_speed_max` en
  [`virtualpad.json`](#configuración--datavirtualpadjson).

---

## Perfiles de juego — formato JSON

Un perfil es una capa sobre la entrada del mando activo. No dice para qué mando es: el mismo fichero
sirve para todos.

```json
{
  "profile_name": "Final Fantasy X",
  "buttons": {
    "r3":   { "type": "macro",       "name": "LuluOverdrive" },
    "home": { "type": "keyboard",    "keys": ["alt", "tab"]  },
    "l3":   { "type": "mouse_click", "button": "left"        },
    "lp":   { "virtual": "a" }
  },
  "context_bots": ["LightningBot"]
}
```

**Claves de `"buttons"`.** Son el nombre **virtual** que produce el botón en el Mapeador: `"a"` es el
botón que ahí hace de A, sea cual sea en cada mando. Los que no producen ninguno (`lp`, `rp`, `l4`,
`r4`, `mute`, `touch_btn`) van por su nombre físico. Si hace falta señalar un botón físico concreto,
se antepone `phys:`, como en `"phys:a"`; el editor lo pone solo cuando el nombre sería ambiguo.

**Los demás bloques** se llaman igual que en `controllers.json`, pero no todos se combinan igual con
la base:

| Bloque | Qué pasa con lo que no declaras |
|---|---|
| `buttons` | Se hereda, botón a botón |
| `trigger_actions` | Se hereda, gatillo a gatillo. `"l2": null` devuelve ese gatillo a su función normal |
| `touchpad` | Se hereda, campo a campo. Solo admite `surface_mode`, `analog_target`, `zone_template_id` y `zones` |
| `axis_actions`, `gyro_actions`, `accel_actions`, `dpad_remap`, `touch_zone_actions`, `touch_gesture_actions` | **No se hereda**: si el bloque está, sustituye entero al del Mapeador, y lo que falte vuelve a su función normal |

- `context_bots`: bots que se encienden mientras el perfil está activo.
- Lo que el mando activo no tenga se ignora, sin error.
- El editor guarda solo lo que difiere del Mapeador.
- Las macros con `name` se guardan por nombre: para compartir un perfil, comparte también sus macros.

**Crear uno a mano**: guarda el JSON en `data/profiles/` con cualquier nombre de fichero y reinicia
PadsWay. En la lista sale el `profile_name`; un fichero sin él, o mal escrito, no aparece.

---

## Layouts — `data/pad_layouts.json`

Un layout define cómo se ve un mando en PadsWay: qué elementos tiene, dónde va cada uno, con qué imagen
y qué dato del mando lo mueve o lo ilumina. Las imágenes no están aquí, sino en `images/`. Es lo que se
edita en la pestaña [Layout](MANUAL.es.md#editor-de-layouts):

```json
{
  "layouts": [
    {
      "id": "8BitDo-Zero2",
      "canvas": { "W": 480, "FrontH": 200, "TopH": 320 },
      "components": [
        { "id": "btnA", "type": "button", "view": "top", "state": "btnA",
          "image": "buttons/CircularButton.png", "cx": 350, "cy": 300, "w": 40, "h": 40 }
      ]
    }
  ]
}
```

- **`id`** es lo que se pone en el `layout_id` del mando. Si cambias uno, cambia el otro.
- **`components`** se dibujan en orden: el último queda encima.
- **`cx`, `cy`** son el **centro** del elemento, en píxeles del lienzo.
- **`image`** es una ruta relativa a `images/`. Carpetas y tamaños → manual,
  [tus propias imágenes](MANUAL.es.md#antes-de-empezar--tus-propias-imágenes).
- **`state`** (o `state_x`, `state_up`...) dice qué dato del mando lo ilumina o lo mueve: `btnA`,
  `leftX`, `dpadUp`, `triggerL`...

**Copia de seguridad.** La primera vez que guardas, el fichero anterior se copia a
`pad_layouts.json.bak`. Si ya hay un `.bak` no se sobrescribe: para tener una copia nueva, borra la
vieja. Si `pad_layouts.json` no se puede leer al arrancar, PadsWay usa el `.bak` y avisa.

### Mapa de estados (`data/state_map.json`)

Une los `state` del layout con lo que el asistente tiene que preguntar y escribir:

```json
{
  "state_map": {
    "btnA":     { "physical": "a",  "type": "button" },
    "btnLP":    { "physical": "lp", "type": "physical_only" },
    "triggerL": { "physical": "l2", "type": "trigger", "axis_target": "trigger_l",
                  "prompt_key": "wizard.press_trigger_l", "invert_if_positive": false },
    "leftY":    { "type": "axis", "axis_target": "left_y",
                  "prompt_key": "wizard.push_left_y", "invert_if_positive": true },
    "dpadUp":   { "type": "dpad", "direction": "up" }
  }
}
```

- `button` escribe `physical` y `virtual`; `physical_only`, solo `physical` (paletas, Mute, clic del
  touchpad).
- `prompt_key`: clave del texto que pide el movimiento. El texto está en `data/strings/strings_*.json`, uno
  por idioma (`wizard.push_left_y` es "Empuja el stick izquierdo hacia ABAJO").
- `invert_if_positive`: si al hacer lo que pide ese texto el eje va a positivo, se guarda invertido.
- Un elemento cuyo `state` no esté aquí no genera ningún paso en el asistente.

---

## Touchpad — configurar un mando nuevo con touch

Para que el asistente busque el touchpad, el layout del mando tiene que incluir un elemento de tipo
touchpad. El asistente localiza los datos dentro del report y mide la superficie; el resto lo añaden
el Mapeador y Calibración:

```json
"touchpad": {
  "enabled": true,
  "data_offset": 35,
  "max_x": 1919,
  "max_y": 942,
  "surface_mode": "zones",
  "analog_target": "left",
  "zone_template_id": "split-lr-2",
  "zones": [ ],
  "x_max": 1.0,
  "y_max": 1.0
}
```

| Campo | Significado |
|---|---|
| `data_offset` | Byte donde empiezan los datos del primer dedo |
| `max_x`, `max_y` | Coordenadas máximas de la superficie |
| `surface_mode` | `unassigned`, `mouse`, `analog`, `gesture` o `zones` |
| `analog_target` | Modo Analógico: `left`, `right` o `both` |
| `zone_template_id`, `zones` | Modo Zonas: la plantilla elegida y su copia ajustada para este mando |
| `x_max`, `y_max` | Calibración de los bordes |

> **Solo se entiende el formato de Sony**: 4 bytes por dedo y dos dedos seguidos. En el primero, el
> bit 7 a 0 significa "tocando"; los otros tres llevan X e Y, de 12 bits cada una. Un touchpad que
> envíe otra cosa no se puede configurar, ni con el asistente ni a mano.

**Plantillas de zonas** (`data/touch_zone_templates.json`). Cada una es un `id` y una lista de
`regions` con coordenadas de 0 a 1, origen arriba a la izquierda. Formas:
- `rect`: `x_min`, `x_max`, `y_min`, `y_max`.
- `wedge`, una porción desde el centro: `angle_from`, `angle_to`, en grados. 0 = derecha, 90 = abajo.
- `circle`, un disco en el centro: `radius`.

Si dos zonas se pisan, gana la primera de la lista; por eso los círculos centrales van delante. Las
plantillas que añadas aparecen en el Mapeador con su `id` como nombre.

---

## Mapa de botones por mando

Los mandos que vienen en el `controllers.json` de fábrica. "Físico" es la letra impresa en el mando,
y si no se dice otra cosa cada botón produce su mismo nombre. Los marcados con **—** no tienen
equivalente en un mando Xbox: no hacen nada hasta que les asignas algo.

> **Las letras de 8BitDo.** El Pro 2 y el Zero 2 llevan las letras al estilo de Nintendo (abajo = B) y
> PadsWay las respeta: el botón impreso B hace de B, aunque en un mando Xbox en ese sitio esté la A.
> El Pro 3 está mapeado como uno de Xbox (abajo = A). Si prefieres el otro criterio, cámbialo en el
> Mapeador.

### 8BitDo Pro 3 y Pro 2 — D-mode

Pro 3: `2DC8:6009`. Pro 2: `2DC8:6006`. Mismo VID/PID por USB y por Bluetooth.

| Botón HID | Pro 3 | Pro 2 |
|---|---|---|
| 1 | B | A |
| 2 | A | B |
| 3 | Rp **—** | Rp **—** |
| 4 | Y | X |
| 5 | X | Y |
| 6 | Lp **—** | Lp **—** |
| 7 / 8 | L1 / R1 | L1 / R1 |
| 11 / 12 | Select / Start | Select / Start |
| 13 | Home | Home |
| 14 / 15 | L3 / R3 | L3 / R3 |
| 17 / 18 | L4 **—** / R4 **—** | no tiene |

- Sticks: `hid_x`, `hid_y`, `hid_z`, `hid_rz`. Gatillos: L2 = `hid_accel`, R2 = `hid_brake`,
  independientes.
- Los gatillos envían además un botón digital, que PadsWay no usa.
- Giroscopio y acelerómetro solo en este modo. En el Pro 2 no llegan de forma fiable.

### Mandos en X-mode

Todos usan la numeración de Xbox:

| Botón HID | 1 | 2 | 3 | 4 | 5 | 6 | 7 | 8 | 9 | 10 |
|---|---|---|---|---|---|---|---|---|---|---|
| Pro 3 (`2DC8:310B`), F310 (`046D:C21D`) | A | B | X | Y | L1 | R1 | Select | Start | L3 | R3 |
| Pro 2 (`045E:028E` USB, `045E:02E0` BT) | B | A | Y | X | L1 | R1 | Select | Start | L3 | R3 |
| Zero 2 (`045E:02E0` BT) | B | A | Y | X | L1 | R1 | Select | Start | no tiene | no tiene |

- Sticks: `hid_x`, `hid_y`, `hid_rx`, `hid_ry`.
- **L2 y R2 comparten eje** (`hid_z` → `trigger_combined`): apretados a la vez, se anulan. El Zero 2 no
  tiene gatillos.
- Las paletas y L4/R4 no llegan en este modo.
- **Home del Pro 2 por Bluetooth**: es el botón 11 y viene sin asignar a propósito. Llega como un
  pulso de 15 a 47 ms aunque lo mantengas, y se pierden pulsaciones; pasa igual sin PadsWay.
- `045E:028E` es también el VID/PID del mando de Xbox 360 con cable. La entrada del Pro 2 lleva
  `product_name` para no confundirlos.

### Logitech F310 — D-mode

`046D:C216`

| Botón HID | Físico |
|---|---|
| 1 / 2 / 3 / 4 | X / A / B / Y |
| 5 / 6 | LB / RB |
| 7 / 8 | LT / RT |
| 9 / 10 | Back / Start |
| 11 / 12 | L3 / R3 |

- Sticks: `hid_x`, `hid_y`, `hid_z`, `hid_rz`.
- **Los gatillos son botones, sin recorrido.** El propio mando los da por pulsados hacia la mitad, y
  PadsWay no puede adelantarlo: antes de ahí no llega nada. Si necesitas el recorrido, usa el X-mode.
- Figuran como `lp` y `rp`, con la acción `trigger` a L2 y R2. Si vuelves a pasar el asistente quedan
  sin acción: asígnalos en el Mapeador.
- No tiene Home.

### DualShock 4 v2 y DualSense

DualShock 4 v2: `054C:09CC`. DualSense: `054C:0CE6`. Mismo VID/PID por USB y por Bluetooth, y todo
funciona en las dos conexiones.

| Botón HID | Físico | Virtual |
|---|---|---|
| 1 / 2 / 3 / 4 | Cuadrado / Cruz / Círculo / Triángulo | X / A / B / Y |
| 5 / 6 | L1 / R1 | LB / RB |
| 9 | Share (DS4), Create (DualSense) | Back |
| 10 | Options | Start |
| 11 / 12 | L3 / R3 | L3 / R3 |
| 13 | PS | Guide |
| 14 | Clic del touchpad | **—** Con la salida DualShock 4, el clic del virtual |
| 15 | Mute (solo DualSense) | **—** |

- Sticks: `hid_x`, `hid_y`, `hid_z`, `hid_rz`. Gatillos: L2 = `hid_rx`, R2 = `hid_ry`, independientes.
- Touchpad: DS4 `data_offset` 35, 1919 × 942; DualSense `data_offset` 33, 1919 × 1079.
- Si el DualSense no conecta por Bluetooth, ver
  [Limitaciones conocidas](#el-dualsense-no-aparece-por-bluetooth-y-se-apaga-a-los-pocos-segundos).

### 8BitDo Zero 2 — D-mode

`2DC8:3230` por Bluetooth, `2DC8:9018` por USB. Los dos en la misma entrada.

| Botón HID | Físico |
|---|---|
| 1 / 2 / 4 / 5 | A / B / X / Y |
| 7 / 8 | L1 / R1 |
| 11 / 12 | Select / Start |

- La cruceta llega como los ejes `hid_x` y `hid_y`, no como *hat switch*, también en X-mode.
- **Por cable siempre es D-mode**: aunque esté en X-mode por Bluetooth, al enchufarlo aparece como
  `2DC8:9018`.
- En su modo macOS se presenta como un DualShock 4 v1 (`054C:05C4`), y eso
  [choca con la salida DualShock 4](#con-la-salida-dualshock-4-padsway-ignora-los-mandos-con-su-mismo-vidpid).

---

## Limitaciones conocidas

Las que son propias de un mando concreto están en el [mapa de botones](#mapa-de-botones-por-mando).

### No hay vibración

PadsWay va en un solo sentido, del mando al juego. Lo que el juego envía de vuelta se queda en el mando
virtual: la vibración, con las dos salidas, y la barra de luz del DualShock 4. Los gatillos adaptativos
del DualSense tampoco funcionan, porque el juego no ve un DualSense. Por ahora no hay forma de activarlo.

### Con la salida DualShock 4, PadsWay ignora los mandos con su mismo VID/PID

El DualShock 4 virtual se presenta como un DS4 **v1** auténtico (`054C:05C4`), y PadsWay no puede
distinguirlo de uno físico: descarta los dos. Afecta al DS4 v1 y al 8BitDo Zero 2 en modo macOS, que usa
el mismo VID/PID. Con la salida Xbox no pasa.

| Tus mandos | Qué hacer |
|---|---|
| DS4 v1, o Zero 2 en modo macOS | Usa la salida Xbox, o pon `"virtual_direct_pid": "09CC"` en [`virtualpad.json`](#configuración--datavirtualpadjson): el virtual pasa a presentarse como un DS4 v2. Con el Zero 2 también puedes usar otro de sus modos |
| DS4 v2 (`054C:09CC`) | Nada: con los valores de fábrica funciona |
| Un v1 y un v2 | Usa la salida Xbox y elige el que quieras. Con la salida DualShock 4, uno de los dos se ignora siempre. A futuro, cuando PadsWay admita varios mandos a la vez, los dos juntos solo se podrán usar con la salida Xbox |

### Un juego que solo usa XInput ve cuatro mandos como máximo

Es un límite de XInput. Cuentan los Xbox 360 virtuales y los mandos físicos en X-mode. Con la salida
DualShock 4, el mando virtual no ocupa ninguno de esos cuatro puestos, pero el juego tiene que admitir
mandos DualShock 4 o DirectInput.

### En X-mode no hay giroscopio, paletas ni gatillos independientes

El mando se queda en lo que tiene uno de Xbox 360, y PadsWay lee los dos gatillos en un solo eje:
apretados a la vez, se anulan. Si el mando tiene D-mode, úsalo.

### Solo se admiten touchpads con el formato de Sony

Por ahora, solo los mandos DualShock 4, DualSense y los que envíen los datos igual. Ver
[Touchpad](#touchpad--configurar-un-mando-nuevo-con-touch).

### El asistente puede guardar un stick al revés

Pasa si ya estás empujando el stick cuando empieza su paso: PadsWay toma esa posición como el reposo.
Suéltalo entre un paso y el siguiente. Si ya ha pasado, marca **Invertir** en ese eje, en el
[Panel de Calibración](MANUAL.es.md#panel-de-calibración).

### En los rangos, las macros tienen que ser de la biblioteca

Al repartir el recorrido de un gatillo, un stick o un giro en [rangos](MANUAL.es.md#rangos), cada tramo
puede lanzar una macro guardada, pero no una escrita en el momento con **Editar inline...**. Guárdala antes en
la biblioteca y elígela por su nombre. En el JSON, un `execution` dentro de un tramo se ignora.

### El DualSense no aparece por Bluetooth y se apaga a los pocos segundos

El emparejamiento está roto en Windows; no depende de PadsWay. Quítalo en Configuración → Bluetooth y
vuelve a emparejarlo (Create + PS hasta que parpadee doble), con la batería cargada.

### Nombres de usuario en un alfabeto distinto al de Windows

El problema es la mezcla: un nombre de usuario en cirílico o en chino en un Windows en español, por
ejemplo. En ese caso, la versión instalada puede no encontrar tu carpeta de datos. En un Windows ruso o
chino, esos mismos nombres funcionan; y en uno en español, las tildes y la ñ también.

Lo que cuenta es el **idioma para programas no Unicode** (Configuración regional del sistema), que suele
coincidir con el de Windows. Unos pocos alfabetos, como el hindi o el georgiano, no tienen esa opción y
pueden fallar siempre. La solución es la versión portable, en una carpeta sin esos caracteres.

---
## Para desarrolladores

### Compilar

- **Visual Studio 2026** con las herramientas de C++ (toolset v145, C++20) y el SDK de Windows.
- **[ViGEmClient](https://github.com/nefarius/ViGEmClient) no está en el repositorio.** Clónalo en una
  carpeta `Git` que esté al lado de la de PadsWay, y compila su configuración `Release_LIB | x64` con el
  mismo Visual Studio:

  ```
  <tu carpeta>\
  ├── PadsWay\            este repositorio
  └── Git\
      └── ViGEmClient\
  ```

  Si lo prefieres en otro sitio, cambia `$(SolutionDir)..\Git\ViGEmClient` en *Directorios de inclusión
  adicionales* y *Directorios de bibliotecas adicionales* de `PadsWay` y de `PadsWayE2E`.
- ImGui, nlohmann/json, spdlog y Catch2 sí están incluidos.
- **Compila `Release | x64`.** `ViGEmClient.lib` es solo Release, así que Debug no enlaza. Para
  depurar, F5 en Release: genera PDB.

El resultado es `x64\Release\PadsWay.exe`. La solución tiene además:

| Proyecto | Qué es |
|---|---|
| `PadsWayTests` | Tests unitarios (Catch2) |
| `PadsWayE2E` | Tests de extremo a extremo de las asignaciones, con un DS4 simulado → [`PadsWayE2E/cases/README.md`](../PadsWayE2E/cases/README.md) |
| `LightningBotDLL`, `TestBotDLL` | El bot de ejemplo y el que usan los tests |

### Ejecutar desde el código fuente

Al arrancar con F5 desde Visual Studio, el directorio de trabajo es la carpeta del proyecto
(`PadsWay\`): de ahí salen los datos de fábrica, pero tu configuración va a `%LOCALAPPDATA%\PadsWay`.
Para que se quede todo en `PadsWay\data\`, crea un `portable.txt` vacío en `PadsWay\`. Está en
`.gitignore`.

### Escribir un bot

Un bot es una DLL de 64 bits con las funciones de `PadsWay/bots/bot_api.h`. `LightningBotDLL` sirve de
plantilla. Seis son obligatorias, con enlace C (`extern "C"`) y `__cdecl`; si falta una, el bot se
descarta con un aviso en el log:

| Función | Cuándo se llama |
|---|---|
| `bot_name` | Al cargar. El nombre que se ve en la interfaz y se guarda en los JSON |
| `bot_create` / `bot_destroy` | Al cargar y al descargar. `bot_create` devuelve el *handle* que reciben las demás |
| `bot_start` / `bot_stop` | Al encenderlo y al apagarlo |
| `bot_tick` | En cada vuelta del motor mientras está encendido. Rellena un `BotOutput` (botones, gatillos, sticks) y devuelve distinto de cero si hay que aplicarlo |

`bot_tick` corre en el hilo que lee el mando: si tarda, el mando va con retraso. El trabajo pesado, como
mirar la pantalla, va en un hilo propio. Un bot es código que se ejecuta dentro de PadsWay, con sus
mismos permisos: instala solo los de quien te fíes.

### Generar una release (instalador + zip portable)

1. Compila `Release | x64` en Visual Studio.
2. Desde la raíz del repositorio, con la versión que toque:
   ```powershell
   powershell -ExecutionPolicy Bypass -File installer\package.ps1 -Version 1.0
   ```

Deja en `dist\`:
- `PadsWay-v<ver>-win64\` — la carpeta con el contenido,
- `PadsWay-v<ver>-win64.zip` — la versión portable,
- `PadsWay-v<ver>-setup.exe` — el instalador.

`-SkipZip` y `-SkipInstaller` generan solo una parte. El instalador necesita
[**Inno Setup 7**](https://jrsoftware.org/isdl.php); si no lo encuentra, pásale
`-Iscc <ruta a ISCC.exe>`.

**Qué entra** lo decide solo el script: el ejecutable, los datos de fábrica (con los mandos de
`controllers.json` del repositorio), las imágenes y la documentación. Nunca entran perfiles, macros ni
bots. `virtualpad.json` sale con la consola desactivada, en inglés y con salida Xbox; el resto, como
esté en el repositorio.

**Drivers.** El instalador lleva dentro ViGEmBus y HidHide y los instala en silencio si faltan; el zip
no los incluye. El script los descarga una vez a `installer\redist\` y comprueba su SHA-256 en cada
ejecución. Para subir de versión uno, cambia nombre, URL y hash en `package.ps1` **y** el nombre del
fichero en `PadsWay.iss`.

**`portable.txt`** se añade directamente al zip, no a la carpeta, porque la carpeta es también lo que
empaqueta el instalador.
