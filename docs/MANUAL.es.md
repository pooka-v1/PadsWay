# PadsWay — Manual de usuario

[Read in English](MANUAL.md)

Cómo se usa PadsWay, pestaña a pestaña. Los detalles técnicos (ficheros JSON, HID, formatos)
están en la [Referencia técnica](TECHNICAL.es.md).

---

## Consejos de uso

- **Abre PadsWay antes que los juegos y antes que Steam** (o Epic, GOG Galaxy, etc.). Si una de
  esas aplicaciones ve el mando físico antes de que PadsWay lo oculte, puede quedarse con él un
  rato: el juego recibe a la vez el mando físico y el virtual, o la plataforma le aplica su propia
  configuración encima de la tuya. Se arregla solo cuando lo suelta, o cerrándola y volviéndola a
  abrir.
- **Desactiva Steam Input** en los juegos que juegues con PadsWay (en Steam: propiedades del juego
  → Mando), o en general en la configuración de Mando de Steam. Steam Input también reasigna
  botones, y si los dos lo hacen a la vez el resultado es difícil de predecir. PadsWay se ha
  probado con éxito con Steam Input activo a la vez, pero el resultado puede variar según el juego.

---

## Pestaña Motor — el mando activo

Es la pestaña con la que se abre PadsWay, y la que usarás cada vez que juegues: aquí eliges qué
mando usas, con qué perfil y como qué tipo de mando lo ve el juego.

**Estado**, arriba del todo:

- 🟢 **Conectado - *nombre del mando***: todo en marcha. Ese mando mueve el mando virtual.
- 🟡 **Selecciona un controlador** o **Esperando dispositivo...**: aún no hay mando activo. Elige
  uno de la lista, o conecta uno.
- 🔴 **Motor detenido**: PadsWay no está funcionando (por ejemplo, falta el driver ViGEmBus).

Debajo, la línea **Estado** da el detalle de lo que está haciendo o de por qué ha fallado.

**Lista de mandos conectados.** Solo hay **un mando activo cada vez**, marcado con `>`: PadsWay es
para **un jugador**, y el mando activo es el que mueve el único mando virtual.

- **Activar** (en los demás mandos) lo convierte en el activo, y PadsWay lo oculta al resto del
  sistema para que el juego no reciba dos señales a la vez: la del mando físico y la del virtual.
  Puedes cambiar de mando en plena
  partida, por ejemplo si al que usabas se le acaba la batería: el juego no nota nada, porque el
  mando virtual no se desconecta.
- **Liberar** (en el activo) lo suelta sin elegir otro: vuelve a estar disponible para el resto del
  sistema. El mando virtual sigue conectado, sin moverse, hasta que actives uno.

**Perfil de juego.** Elige el perfil del juego al que vas a jugar. Con **(ninguno)** se usa tu
configuración del Mapeador. El cambio se aplica al momento, también en plena partida, y debajo
aparece **(activo: *nombre*)**. Ver [Perfiles de juego](#perfiles-de-juego).

**Salida virtual.** Elige si los juegos ven un mando **Xbox** o un **DualShock**. Pide
confirmación, porque para cambiarlo el mando virtual se desconecta y se vuelve a conectar: cierra
el juego antes. Ver [Tipo de salida virtual](#tipo-de-salida-virtual--xbox-360-o-dualshock-4).

> **XInput tiene un techo de 4 mandos.** Un juego que lee *solo* XInput ve como mucho 4 mandos tipo
> Xbox, contando los Xbox 360 virtuales y los mandos físicos con identidad Xbox (X-mode). Los juegos
> y lanzadores que usan GameInput o Steam Input no tienen ese techo. Si te pasa, cambia la salida a
> DualShock 4 (abajo).

---

## Tipo de salida virtual — Xbox 360 o DualShock 4

El mando virtual puede presentarse al sistema como uno de dos tipos:

| Tipo | Ideal para |
|---|---|
| **Xbox (XInput)** | Mejor compatibilidad con juegos modernos. Es el valor por defecto. |
| **DualShock (DirectInput)** | Juegos antiguos, emuladores y conseguir **más de 4 mandos** (XInput tiene un techo de 4). |

Se elige en **Salida virtual**, en la pestaña Motor. Cambiarlo muestra un diálogo de confirmación y
se aplica **en caliente**: el mando virtual se desconecta y reconecta al vuelo, así que **cierra
cualquier juego abierto antes de cambiar** o perderá el mando.

> **Por ahora no hay vibración**, con ninguna de las dos salidas: lo que el juego manda al mando virtual
> no llega al tuyo. Tampoco la barra de luz ni los gatillos adaptativos de los mandos de Sony.

### Giroscopio, acelerómetro y touchpad en la salida DualShock 4

Además de botones, sticks, cruceta, gatillos analógicos y el botón PS, el DS4 virtual es una
**réplica** del giroscopio, el acelerómetro y el touchpad del mando físico (superficie con dos
dedos, y clic): manda lo que leen los sensores físicos, en las unidades y el formato de un
DualShock 4 real, así que un juego o emulador que lea movimiento o touch de DS4 ve un DS4 de verdad.

La vista del mando virtual DS4 (en azul, para no confundirlo con el físico) muestra la réplica en
vivo (giroscopio y dedos sobre el touchpad).
El giroscopio y la superficie del touchpad no se pueden asignar en el lado virtual: la réplica es
automática. El **clic del touchpad** sí: es un botón virtual más, y se le puede asignar cualquier
botón, cruceta, gatillo, medio eje, rango, gesto o zona (solo tiene efecto con la salida DualShock).

- **Solo se replica lo que no está asignado.** Un medio eje de gyro/accel asignado a una acción
  (ratón, stick, botón...) no existe en el mando virtual, igual que un botón físico asignado a otra
  cosa. La superficie del touchpad se replica solo con el modo *Sin asignar*; su clic, mientras no
  esté asignado.
- **Un mando sin giroscopio o sin touchpad** (Xbox, F310, Zero 2...) manda 0: el DS4 virtual se
  ve como un DS4 quieto y sin tocar.
- **Cada mando tiene su propia sensibilidad de movimiento.** En las acciones que asignes (ratón,
  stick, botones), la calibración lo iguala. En la réplica del DS4 virtual, la calibración no
  influye: con DualShock 4 y DualSense es exacta; con otros mandos puede notarse más fuerte o más
  floja (el acelerómetro del 8BitDo Pro 3, por ejemplo, llega a la mitad que el de un Sony) y se
  corrige con un ajuste a mano → [Referencia técnica](TECHNICAL.es.md#salida-dualshock-4--réplica-de-movimiento).
- **Steam muestra menos de lo que manda PadsWay**: su vista del mando pinta un solo dedo y nada de
  gyro/accel del DS4 virtual. Hace lo mismo con un DualShock 4 real sin PadsWay, así que es un límite
  de Steam: los juegos y emuladores que leen el DS4 directamente reciben los dos dedos y el movimiento.

---

## Pestaña Escáner

Muestra lo que PadsWay lee de cada mando **tal cual llega**, sin configuración ni mapeo de por
medio. Sirve para comprobar que un mando se lee bien antes de emparejarlo, y para ver qué pasa
cuando un botón o un stick no responde como esperas.

> Si un mando no aparece en el Escáner, PadsWay no puede usarlo. Comprueba el cable o el
> emparejamiento Bluetooth en Windows.

**Lista de mandos (izquierda).** Todos los mandos y joysticks conectados. Se actualiza sola cada
segundo; **Actualizar** fuerza una búsqueda al momento. De cada uno se ve su nombre, su
identificador (VID/PID) y, si ya está configurado, el nombre de su configuración.
- El mando virtual de PadsWay no aparece en la lista.
- Un mismo mando conectado a la vez por USB y por Bluetooth sale dos veces, una por conexión.
- La separación entre la lista y el monitor se puede arrastrar para hacer más ancho uno u otro.

**Monitor (derecha).** Al elegir un mando de la lista, se ve en vivo todo lo que envía:

- **Cabecera**: nombre e identificador del mando. Debajo, en verde, **Config: *nombre*** si ya está
  configurado, o en amarillo **Sin configuración** si todavía no: hay que pasarle el
  [asistente de emparejamiento](#asistente-de-emparejamiento-de-mando).
- **Hat**: la cruceta, como una brújula.
- **Botones**: 32 casillas numeradas que se encienden en verde al pulsar. El número es el que el
  propio mando da a cada botón, y no tiene por qué seguir el orden en que están colocados.
- **Ejes**: una barra por eje, de -1 a +1 — sticks y gatillos analógicos. Un stick en reposo casi
  nunca marca 0 exacto: es normal, y para eso está la zona muerta del
  [Panel de Calibración](#panel-de-calibración).
- **Gyro/Accel (IMU)**: al elegir el mando, PadsWay busca durante unos instantes su giroscopio y su
  acelerómetro (**Detectando... %**). Si los encuentra, muestra hasta 6 barras que se mueven al
  girar el mando. Es un vistazo rápido para saber si el mando tiene sensores de movimiento; la
  calibración de verdad la hace el asistente.
- **Touch**: los dedos sobre el touchpad (DualShock 4, DualSense) y su posición. En un mando
  configurado, **Offset** ya viene puesto; no hace falta tocarlo.
- **Bytes en crudo**: todo lo que envía el mando, byte a byte. Solo para diagnóstico o para
  investigar un mando que PadsWay aún no conoce
  ([Referencia técnica](TECHNICAL.es.md#cómo-descubrir-el-mapping-de-un-mando-nuevo)).

El Escáner puede mostrar también el mando activo mientras lo estás usando: lee lo mismo que el
motor, sin interferir con él.

---

## Pestaña Mandos

Muestra el mando activo en vivo y es la puerta a todo lo que se configura sobre él. Si no hay
ningún mando activo, en lugar de los dibujos aparece **Esperando dispositivo...**: elige uno en la
[pestaña Motor](#pestaña-motor--el-mando-activo).

**Los dos mandos.** A la izquierda, el **mando físico**: se iluminan los botones que pulsas y se
mueven sus sticks, tal como llegan del mando. A la derecha, tras la flecha, el **mando virtual**:
lo que reciben los juegos después de aplicar tu configuración y el perfil activo. Compararlos es la
forma más rápida de comprobar una asignación: si pulsas un botón y en el virtual se enciende otro,
eso es lo que verá el juego. El virtual se dibuja como un mando Xbox o como un DualShock 4, según la
[salida virtual](#tipo-de-salida-virtual--xbox-360-o-dualshock-4) elegida.

> **Las letras de los 8BitDo.** El Pro 3 se dibuja y responde como un mando Xbox (A abajo). El
> Pro 2 y el Zero 2 siguen las letras de Nintendo que llevan impresas (B abajo). Si prefieres el
> otro criterio, cámbialo en el [Mapeador](#mapeador).

**Los cuatro botones de arriba** abren cada parte de la configuración:
- **Mapeador**: cambia el comportamiento por defecto del mando, el que tiene siempre que no haya
  un perfil de juego activo. Por ejemplo, un 8BitDo Pro 2 tiene los botones de cara colocados como
  en Switch; con el Mapeador puedes hacer que respondan por posición, como en Xbox: el de abajo (B)
  hace de A, el de la derecha (A) de B, el de arriba (X) de Y y el de la izquierda (Y) de X.
  Ver [Mapeador](#mapeador).
- **Perfiles de juego**: cambian el comportamiento del mando para una situación concreta,
  normalmente un juego. Por ejemplo, que un botón que ese juego no usa lance una macro pensada
  para él. Ver [Perfiles de juego](#perfiles-de-juego).
- **Macros**: la biblioteca de macros, que se pueden usar tanto en el Mapeador como en los
  perfiles. Ver [Biblioteca de macros](#biblioteca-de-macros).
- **Calibración**: ajusta el mando físico. Por ejemplo, corregir el drift de un stick con su zona
  muerta, ajustar el giroscopio y el acelerómetro, o limitar el recorrido de un gatillo. Ver
  [Panel de Calibración](#panel-de-calibración).

> **Mientras el Mapeador o Perfiles de juego están abiertos, el mando virtual se bloquea.** No
> responde a nada: ni botones, ni sticks, ni macros, teclas, clics o bots. Si tienes un juego
> abierto, parecerá que el mando ha dejado de funcionar, pero no es un fallo: vuelve a funcionar al
> cerrarlos. Los cambios que hagas tampoco se pueden probar ahí; se ven al volver a la vista de
> Mandos.

**Últimas acciones.** Debajo de los mandos, las cuatro últimas acciones especiales que se han
lanzado, cada tipo con su color: macros (`[MACRO]`, amarillo), bots (`[BOT]`, azul al encender y
naranja al apagar), teclas (`[KB]`, cian) y clics de ratón (`[MOUSE]`, verde). Sirve para confirmar
que una macro o un bot ha saltado de verdad.

### Mapeador

El comportamiento por defecto del mando se define al emparejarlo con el
[asistente](#asistente-de-emparejamiento-de-mando). El Mapeador lo altera: cambia lo que hace cada
botón, cruceta, stick, gatillo, touchpad o sensor de movimiento cuando no hay ningún perfil de juego
activo. Cada mando tiene su propio mapeo.

Se ven los mismos dos mandos que en la vista de Mandos: el **físico** a la izquierda y el
**virtual** a la derecha. Un recuadro marca en qué lado toca actuar, y debajo de los mandos un texto
en amarillo dice qué hacer a continuación.

**Asignar algo, en dos pasos:**

1. **Elige qué quieres cambiar (el origen)**, de una de estas formas:
   - Con el ratón, haz clic sobre ese elemento en el dibujo del mando físico.
   - O úsalo en el mando, **manteniéndolo al máximo** hasta que quede elegido:
     - un botón;
     - una dirección de la cruceta;
     - un gatillo;
     - una dirección de un stick;
     - una dirección del giroscopio, moviendo el mando (aquí no hay que llegar al máximo: ver
       [Las seis direcciones](#las-seis-direcciones));
     - el touchpad, tocándolo (sin pulsarlo: pulsarlo es un botón más).
2. **Elige qué hará (el destino)**:
   - Si es algo del mando virtual (un botón, una dirección de la cruceta o de un stick, un
     gatillo), haz clic en él en el dibujo del virtual, o pulsa ese mismo botón en el mando físico.
     Así se intercambian botones, como en el ejemplo del Pro 2.
   - Si no, elígelo en el menú que aparece debajo:
     - **Mando**: lo mismo que hacer clic en el virtual.
     - **Macro**: una macro de la [biblioteca](#biblioteca-de-macros). También se puede crear o
       editar una al momento con **Editar inline...**.
     - **Teclado**: una tecla o combinación. Pulsa las teclas y luego **Asignar**; **Limpiar**
       borra las teclas capturadas, y **L1+R1** o **A+B** en el mando cancela.
     - **Ratón**: un clic (izquierdo, derecho, central, atrás o adelante).
     - **Mov.Ratón**: mover el cursor. Ver
       [Movimiento del ratón](#movimiento-del-ratón--stick-giroscopio-o-touchpad).
     - **Bot**: un [bot](#bots).
     - **Rangos**: divide el recorrido en zonas y da a cada una su propia acción. Ver
       [De analógico a digital](#de-analógico-a-digital--sticks-gatillos-y-movimiento-como-botones).

**Qué se puede asignar a cada cosa:**

| Origen | Botón | Cruceta | Gatillo | Stick | Macro | Teclado | Clic ratón | Mov. ratón | Bot | Rangos |
|---|---|---|---|---|---|---|---|---|---|---|
| Botón | ✓ | ✓ | ✓ | ✓ | ✓ | ✓ | ✓ | | ✓ | |
| Dirección de la cruceta | ✓ | ✓ | ✓ | ✓ | ✓ | ✓ | ✓ | | ✓ | |
| Gatillo | ✓ | ✓ | ✓ | ✓ | ✓ | ✓ | ✓ | | ✓ | ✓ |
| Dirección de un stick | ✓ | ✓ | ✓ | ✓ | ✓ | ✓ | ✓ | ✓ | ✓ | ✓ |
| Giroscopio / acelerómetro | ✓ | ✓ | ✓ | ✓ | ✓ | ✓ | ✓ | ✓ | ✓ | ✓ |
| Touchpad: zona | ✓ | ✓ | ✓ | ✓ | ✓ | ✓ | ✓ | | ✓ | |
| Touchpad: gesto | ✓ | ✓ | ✓ | ✓ | ✓ | ✓ | ✓ | | ✓ | |

- Dentro de un rango se puede asignar lo mismo que en su fila, salvo Rangos y Mov. ratón. Un gatillo
  como destino de un rango solo da 0 o el máximo.
- El touchpad entero también puede hacer de stick (izquierdo, derecho o los dos) o de ratón. Ver
  [Touchpad](#touchpad).

**Para devolver un botón a su función original**, asígnale como destino su propio botón: por
ejemplo, A → A. En el giroscopio, el acelerómetro y el touchpad hay además un botón **Limpiar** que
quita la asignación.

Para **invertir un eje** no hace falta el Mapeador: usa la casilla **Invertir** del
[Panel de Calibración](#panel-de-calibración).

**Los componentes que no existen en el mando virtual** (paletas traseras, L4/R4...) no pueden ser
destino: ni un Xbox ni un DualShock 4 los tienen, así que no llegarían a ningún juego. Si en el paso 2
pulsas uno de ellos en el mando físico, el texto de ayuda avisa en rojo. Lo que sí puedes es usarlos
como **origen** y asignarles cualquier otra cosa: un botón del virtual, una macro, una tecla, un clic
o un bot.

El touchpad y el giroscopio/acelerómetro tienen sus propias opciones: ver [Touchpad](#touchpad) y
[Giroscopio / Acelerómetro](#giroscopio--acelerómetro-imu).

**Guardar** aplica los cambios y vuelve a la vista de Mandos. **← Atrás** vuelve **sin guardar**:
se pierde todo lo que hayas cambiado desde que abriste el Mapeador.

### Giroscopio / Acelerómetro (IMU)

Algunos mandos llevan sensores de movimiento: un **giroscopio**, que mide lo rápido que giras el
mando, y un **acelerómetro**, que mide hacia dónde está inclinado. De los que PadsWay trae
configurados, los tienen el 8BitDo Pro 3, el DualShock 4 y el DualSense. El Pro 2 también lleva
giroscopio, pero hoy no lo envía de forma fiable (en D-mode llegó a funcionar y dejó de hacerlo).
Con PadsWay, mover el mando puede hacer lo mismo que un botón o un stick: girar en un juego de
coches inclinando el mando, apuntar moviéndolo, lanzar una macro con un gesto...

**Antes de usarlo**, el mando tiene que estar emparejado con el giroscopio calibrado. Los mandos
que vienen con PadsWay ya lo están; en uno nuevo lo hace el
[asistente](#3-pulsar-cada-botón). La zona muerta, el recorrido y la inversión de cada eje se
ajustan en el [Panel de Calibración](#panel-de-calibración), como en un stick.

#### Las seis direcciones

En el [Mapeador](#mapeador) (y en los perfiles de juego), el giroscopio aparece en el dibujo del mando
físico con seis flechas, una por dirección:

| Dirección | Movimiento |
|---|---|
| **Adelante** / **Atrás** | Inclinar el mando hacia delante o hacia ti. |
| **Derecha** / **Izquierda** | Inclinarlo hacia un lado. |
| **Giro horario** / **antihorario** | Girarlo como un volante, con el mando de pie mirándote (tumbado, es girarlo en plano sobre la mesa). |

Cada dirección se asigna por separado, como las de un stick. Para elegirla como origen, haz clic
en su flecha, o hazlo con el mando, partiendo de tenerlo plano:
- **Inclinaciones** (adelante, atrás, derecha, izquierda): inclínalo y mantenlo inclinado, **sin
  llegar a ponerlo vertical**. Si te pasas, no se elige: vuelve a ponerlo plano y repite. Hace falta
  que el mando tenga acelerómetro; si no, elígelas con el ratón.
- **Giros**: gíralo con decisión en ese sentido.

#### Giroscopio o acelerómetro

Al elegir una dirección (salvo los giros de volante), dos botones dejan escoger qué sensor la mueve.
La diferencia se nota mucho:

- **Gyro** (giroscopio) responde **mientras el mando se mueve**, y vuelve a reposo en cuanto lo
  paras, aunque lo dejes inclinado. Va bien para apuntar o para gestos rápidos.
- **Accel** (acelerómetro) responde a **cuánto está inclinado**, y se mantiene mientras sigas
  inclinado. Va bien para conducir: inclinar a la derecha y mantener es girar a la derecha.

Elige el sensor **antes** de asignar la acción: si no tocas nada, una dirección sin asignar usa
**Gyro**. Cada dirección usa un solo sensor a la vez.

Los giros de volante solo los mide el giroscopio, así que ahí no se elige.

#### Qué se le puede asignar

Lo mismo que a una dirección de un stick (ver la tabla del [Mapeador](#mapeador)):
- **Un botón, una tecla, una macro, un clic o un bot**: se activa al mover el mando en esa
  dirección. Para que haga falta moverlo más, o para tener varias acciones según cuánto lo muevas,
  usa [Rangos](#rangos).
- **Una dirección de un stick o un gatillo**: cuanto más lo mueves (o lo inclinas), más se mueve el
  stick. Con **Accel** en Derecha → stick izquierdo derecha e Izquierda → stick izquierdo izquierda,
  inclinar el mando a los lados dirige el coche.
- **Mov.Ratón**: mueve el cursor del ratón. Ver
  [Movimiento del ratón](#movimiento-del-ratón--stick-giroscopio-o-touchpad).

**Limpiar** quita la asignación de la dirección elegida.

> Con la salida DualShock 4, las direcciones que dejes sin asignar llegan al DS4 virtual como su
> propio giroscopio y acelerómetro (ver
> [Giroscopio, acelerómetro y touchpad en la salida DualShock 4](#giroscopio-acelerómetro-y-touchpad-en-la-salida-dualshock-4)).
> La salida Xbox no tiene sensores de movimiento: ahí solo cuentan las acciones que asignes.

### Touchpad

El DualShock 4 y el DualSense tienen un touchpad: una superficie táctil que además se puede pulsar.
PadsWay lo trata como **dos cosas separadas**:

- **El clic**: pulsar el touchpad. Es un botón más, y se asigna como cualquier otro.
- **La superficie**: dónde tienes el dedo y cómo lo mueves. Tiene sus propios **modos**.

Antes de usarlo, el mando tiene que estar emparejado con el touchpad calibrado: lo hace el
[asistente](#3-pulsar-cada-botón). El borde útil de la superficie se ajusta en el
[Panel de Calibración](#panel-de-calibración).

#### Elegirlo en el Mapeador

En el [Mapeador](#mapeador) (y en los perfiles de juego), el touchpad del dibujo tiene dos iconos:

- **El dedo** (mitad izquierda) abre la superficie. También se elige tocando el touchpad del mando.
- **El botón** (mitad derecha) elige el clic, que se asigna como un botón normal.

#### Los modos de la superficie

Al abrir la superficie salen cinco botones; el que está activo se ve marcado:

| Modo | Qué hace |
|---|---|
| **Mov.Ratón** | Mueve el cursor, como el touchpad de un portátil. No hay nada más que ajustar: pulsa **Asignar**. |
| **Analógico** | El touchpad hace de stick: el centro de la superficie es el stick en reposo, y cuanto más te alejas, más se inclina. Elige **Stick Izq**, **Stick Der** o **Ambos** (la mitad izquierda mueve el stick izquierdo y la derecha el derecho, cada una con un dedo) y pulsa **Asignar**. |
| **Gestos** | Deslizar el dedo, o dos dedos, en una dirección hace una acción. Ver abajo. |
| **Zonas** | La superficie se divide en zonas, y tocar cada una hace una acción. Ver abajo. |
| **Limpiar** | Sin asignar: la superficie no hace nada. |

> Con la [salida DualShock 4](#giroscopio-acelerómetro-y-touchpad-en-la-salida-dualshock-4), la
> superficie sin asignar no se pierde: llega tal cual al touchpad del DS4 virtual. Con cualquier
> otro modo, el juego ya no ve el touchpad.

#### Gestos

Hay 14 gestos, en una fila de iconos; al pasar el ratón por encima se ve el nombre de cada uno:

- **Un dedo**, en 8 direcciones: arriba, abajo, izquierda, derecha y las cuatro diagonales.
- **Dos dedos juntos** hacia arriba o hacia abajo.
- **Pinza**: cerrar los dos dedos hacia el centro, o abrirlos hacia el borde.
- **Giro**: un dedo sube y el otro baja, en un sentido o en el otro.

Elige un gesto y asígnale una acción: un botón del mando, una macro, una tecla, un clic o un bot.
El gesto se activa en cuanto PadsWay lo reconoce, sin esperar a que levantes el dedo, y sigue
activo mientras mantengas el dedo en el touchpad: si le asignas un botón, cuenta como mantenerlo
pulsado.

#### Zonas

1. Elige una **plantilla** en la lista: **Zona única**, **Izquierda / Derecha**, **Cruz en X (4)**,
   **Cruz en + (4)**, las dos cruces con un círculo en el centro (5), **Rejilla 2x3 (6)** y
   **Brújula** de 8 direcciones, sin centro o con él (9).
2. Las zonas se dibujan sobre el touchpad. Haz clic en una y asígnale una acción: un botón del
   mando, una macro, una tecla, un clic o un bot.

Cambiar de plantilla borra las acciones de las zonas, porque las zonas ya no son las mismas.

Tocar en el borde muerto que dejes en Calibración no activa ninguna zona: no cuenta como la zona
más cercana. Con los gestos es parecido: no se reconocen mientras el dedo está en ese borde.

#### En los perfiles de juego

Todo lo del touchpad se puede cambiar en un [perfil de juego](#perfiles-de-juego): el modo, el
stick del Analógico, la plantilla y sus zonas, y los gestos. Así un juego puede usar el touchpad de
ratón y otro como botones. Lo que no cambia por perfil es la calibración, que es del mando.

Cómo se configura un mando nuevo con touchpad →
[Referencia técnica](TECHNICAL.es.md#touchpad--configurar-un-mando-nuevo-con-touch).

---

## Movimiento del ratón — stick, giroscopio o touchpad

Un stick, el giroscopio o el touchpad pueden mover el cursor del ratón: para juegos que solo se
manejan con ratón, o para apuntar moviendo el mando.

**Con el touchpad** funciona como el de un portátil: elige el touchpad como origen en el
[Mapeador](#mapeador) (o en un perfil de juego), elige el modo **Mov.Ratón** y pulsa **Asignar**. No
hay nada más que ajustar. Ver [Touchpad](#touchpad).

**Con un stick o el giroscopio** se asigna así, en el Mapeador o en un perfil de juego:

1. Elige como origen una dirección del stick o del giroscopio.
2. En el menú de abajo, elige **Mov.Ratón**.
3. Ajusta **Vel.** (la velocidad del cursor) y **Eje** (**X** horizontal, **Y** vertical). Con el
   giroscopio hay además una casilla **Invertir**, para que el cursor vaya en sentido contrario.
4. Pulsa **Asignar**. Se asigna el eje entero: basta con una dirección, la contraria se asigna sola.

**La velocidad** es lo que recorre el cursor en un segundo con el stick al tope, en píxeles por
segundo. Se nota igual en cualquier mando. El deslizador va de 100 a 18000; **Ctrl+clic** sobre él
permite escribir un valor exacto, incluso fuera de ese rango. Solo en un monitor enorme, de más de
4K, podría quedarse corto: el rango se puede ampliar
([Referencia técnica](TECHNICAL.es.md#movimiento-del-ratón--formato-json)).

**Problemas conocidos**

- **El cursor se mueve solo.** Un stick en reposo nunca está en 0 exacto, y el ratón no añade zona
  muerta propia. En el [Panel de Calibración](#panel-de-calibración), sube la zona muerta del centro
  de ese stick hasta que la bolita verde se quede siempre gris con el stick suelto.

---

## De analógico a digital — sticks, gatillos y movimiento como botones

Cualquier origen analógico (un gatillo, una dirección de un stick o del giroscopio) puede activar un
destino digital: un botón, una dirección de la cruceta, una tecla, una macro, un clic de ratón o un
bot.

- **Asignado entero, todo el recorrido cuenta como pulsar.** Se activa en cuanto sale del reposo,
  pasado un margen del 10% que solo protege del ruido. En los sticks ese margen se cuenta después de
  la zona muerta, así que un stick que tiembla dentro de ella nunca pulsa nada. Si aun así un stick
  pulsa solo, sube su zona muerta en el [Panel de Calibración](#panel-de-calibración).
- **Para que se active más tarde, o para varias acciones en el mismo recorrido, usa Rangos.**

### Rangos

**Rangos** está en el menú de destino del Mapeador (y de los perfiles) para gatillos, sticks y
giroscopio. Abre una ventana con una barra que representa el recorrido:

- **Partición** divide el recorrido en zonas **iguales**, desde el 10% hasta el final. Cada vez que
  la pulsas añade una zona y reparte de nuevo; como máximo, 10.
- **Haz clic en una zona** de la barra para elegirla, y asígnale una acción: **Mando**, **Macro**,
  **Teclado**, **Ratón** o **Bot**. Un gatillo como destino de un rango solo da 0 o el máximo, y
  **Macro** solo ofrece las guardadas en la [Biblioteca de macros](#biblioteca-de-macros).
- **Quitar zona** elimina la zona elegida (y reparte de nuevo); **Borrar acción** la deja vacía.
- Una zona vacía no hace nada, y solo está activa la zona en la que esté el gatillo o el stick: al
  pasar a la siguiente, la acción de la anterior se suelta.

Ejemplos:
- **Solo a fondo**: 10 zonas, acción solo en la última (del 91% al 100%).
- **Dos acciones en un gatillo**: 2 zonas, una acción distinta en cada mitad; a medio recorrido se
  activa la primera, y a fondo, solo la segunda.

---

## Perfiles de juego

Un perfil de juego es una capa de cambios **encima del Mapeador**, pensada para un juego concreto.
Solo guarda lo que cambias en él: todo lo demás sigue funcionando como en el Mapeador. Si más tarde
cambias algo en el Mapeador que el perfil no toca, el perfil también lo recoge.

**Un perfil sirve para todos tus mandos.** No se guarda por mando, sino por el botón Xbox que
produce cada uno en el Mapeador. Si en un perfil haces que A lance una macro, la lanzará el botón
que haga de A en cualquier mando que uses con ese perfil. En un mando PlayStation el equivalente va
por posición: Cruz hace de A, Círculo de B, Cuadrado de X y Triángulo de Y (salvo que lo hayas
cambiado en el Mapeador). Los botones que no tienen equivalente
Xbox (paletas, L4/R4...) se guardan por su nombre, así que solo cuentan en los mandos que los tienen.

**Lo que tu mando no tiene, se ignora.** Si un perfil asigna algo a un botón, un giroscopio o un
touchpad que el mando activo no tiene, esa asignación simplemente no hace nada; el resto del perfil
funciona igual. Puedes usar el mismo perfil con un DualSense y con un mando sin touchpad sin
tocar nada.

### Crear y editar un perfil

Se abre con el botón **Perfiles de juego** de la [pestaña Mandos](#pestaña-mandos). Se edita sobre
el mando activo, con los mismos dos mandos y los mismos pasos que el [Mapeador](#mapeador): todo lo
que se puede asignar allí se puede asignar también en un perfil. Lo que el perfil no cambia se ve
tal como está en el Mapeador.

Al entrar se abre el perfil que esté activo en la pestaña Motor. Si no hay ninguno, se abre
**— Nuevo perfil —**: un perfil sin crear todavía.

> **Un perfil nuevo no existe hasta que pulsas Crear**, y para eso necesita un nombre. Puedes
> asignar cosas antes de ponérselo, pero si sales con **Atrás** o cambias de perfil en el
> desplegable sin haberlo creado, esas asignaciones se pierden sin aviso. Lo más seguro: escribe
> el nombre y pulsa **Crear** nada más empezar, y luego ve guardando.

En la fila de arriba:
- **El desplegable de perfiles**: elige uno para editarlo, o **— Nuevo perfil —** para crear otro.
- **Nombre**: el nombre con el que aparece en las listas. Para un perfil nuevo, escríbelo y pulsa
  **Crear** (hace falta un mando activo). En uno existente puedes cambiarlo y guardar.
- **Guardar** y **Borrar** (pide confirmación; no se puede deshacer).
- **Bot del perfil**: un bot que se enciende solo mientras el perfil está activo, y se apaga al
  quitarlo. Ver [Bots](#bots).

Al guardar sale **Guardado**. Si el perfil está activo en ese momento, los cambios se aplican al
momento, sin reconectar el mando.

### Activar un perfil

En la [pestaña Motor](#pestaña-motor--el-mando-activo), elige el perfil en **Perfil de juego:**.
Se aplica en el acto al mando activo, y debajo aparece **(activo: nombre)** en verde. Para volver al
comportamiento del Mapeador, elige **(ninguno)**. Solo hay un perfil activo a la vez, y PadsWay no
lo recuerda al cerrarse: al abrirlo de nuevo arranca sin perfil.

> Cada perfil se guarda como un fichero propio; su formato está en la
> [referencia técnica](TECHNICAL.es.md#perfiles-de-juego--formato-json).

---

## Biblioteca de macros

Una macro es una secuencia de pulsaciones del mando virtual que se lanza con una sola acción: un
combo de lucha, un giro completo del stick, una ráfaga de un botón... Se guardan en una biblioteca
común, y cualquier macro se puede asignar desde el [Mapeador](#mapeador) o desde un
[perfil de juego](#perfiles-de-juego), en cualquier mando.

Se abre con el botón **Macros** de la [pestaña Mandos](#pestaña-mandos).

### La biblioteca

A la izquierda, la lista de macros por orden alfabético, cada una con el principio de su texto
debajo del nombre. Al elegir una, a la derecha aparece su **Vista previa**: sus pasos dibujados con
los iconos de los botones.

- **Nuevo**: abre el editor con una macro vacía.
- **Editar**: abre la macro elegida.
- **Copiar**: abre el editor con una copia de la macro elegida (con " Copy" al final del nombre),
  para hacer una variante sin tocar la original.
- **Borrar**: la quita de la biblioteca (pide confirmación; no se puede deshacer).

### El editor

Arriba, el **Nombre** de la macro, **Guardar** y **Cancelar**, y un aviso en verde (**Valido**) o
en rojo que dice si la macro se puede guardar. **Guardar** solo se activa con un nombre y una macro
válida, y no deja repetir el nombre de otra macro. Al guardar, la macro ya se puede usar en el
momento, sin reiniciar.

Debajo, de arriba abajo:

**Las acciones disponibles**, por secciones. Cada icono es una acción que puede formar parte de un
paso:
- **Botones**: A, B, X, Y, bumpers, gatillos, clic de los sticks, Start y Select.
- **Cruz**: las 8 direcciones de la cruceta.
- **Analogico**: las 8 direcciones de cada stick, en dos filas (**L** y **R**).
- Junto a la cruceta y a cada stick, unos atajos que añaden varios pasos de golpe:
  - **Giro horario / antihorario**: una vuelta completa (8 pasos de 30 ms).
  - **Cuarto de círculo** y **medio círculo**, a derecha o izquierda: los movimientos típicos de
    los juegos de lucha (pasos de 40 ms).
- **Macros**: **Insertar macro...** añade al final una copia de otra macro de la biblioteca. Es una
  copia: si después cambias la original, esta no cambia.

**La secuencia**: los pasos de la macro, en orden, de izquierda a derecha.
- **Haz clic en una acción** y se añade un paso nuevo al final con ella.
- **Haz clic en un paso** para elegirlo. Con un paso elegido, al hacer clic en una acción se suma
  a ese paso (se pulsan a la vez, por ejemplo Abajo + A); otro clic en la misma acción la quita
  del paso. Si un paso se queda sin acciones, desaparece.
- **Para elegir varios pasos seguidos**, haz clic en el primero y luego en el último. Haz clic otra
  vez en un paso elegido para soltarlo.

**Los controles del paso elegido**:
- **Hold ms**: cuánto tiempo se mantiene pulsado el paso, en milisegundos. Con 0 se usa el tiempo
  por defecto.
- **Añadir espera**: añade al final una pausa de los milisegundos que pongas al lado. Si eliges
  una pausa de la secuencia, ese mismo campo cambia su duración.
- **Repetir**: elige cómo se repite el paso, o el grupo de pasos elegido, y pulsa
  **Crear repeticion**:
  - **Bucle (ms)**: se repite durante un tiempo. Pon en **Duracion (ms)** cuánto dura el bucle,
    en milisegundos.
  - **N veces en (ms)**: se repite un número de veces en un tiempo. Pon en **Duracion (ms)** el
    tiempo que tiene para repetirse, y en **N (veces)** cuántas repeticiones. Por ejemplo, con 5000
    y 5 reparte 5 repeticiones en 5 segundos: una por segundo.
  - **Mientras pulsado**: se repite mientras mantengas pulsado el botón que lanza la macro.
  - **Alternar**: una pulsación lo pone en marcha y la siguiente lo para.

  Estas dos últimas solo valen para la macro entera: elige todos los pasos antes de pulsar
  **Crear repeticion**.
- **Eliminar paso** (o **Eliminar rango**, con varios elegidos) y **Borrar todo**.

**El texto de la macro** (la sección **DSL**): la misma macro escrita como texto, que se
actualiza sola mientras construyes los pasos. También se puede escribir o pegar a mano, por ejemplo
una macro copiada de otra persona. Si lo que escribes no se puede mostrar como pasos (macros muy
elaboradas), la secuencia se oculta y los clics en las acciones las añaden al final del texto.
Debajo, **Referencia DSL** despliega una chuleta del formato.

> El formato del texto, con todas sus opciones y ejemplos probados (combos de lucha, ráfagas,
> giros...), está en [Sintaxis de macros](MACROS.es.md).

---

## Bots

Una macro repite siempre la misma secuencia, sin saber lo que pasa en el juego. Un **bot** es un
pequeño programa que se añade a PadsWay para lo que una macro no puede hacer: decidir **cuándo**
actuar. Por ejemplo, vigilar la pantalla y pulsar un botón en el momento justo, para automatizar
una tarea repetitiva.

> **Por ahora solo hay un bot, y es un primer ejemplo.** **LightningBot** esquiva los rayos de la
> Llanura de los Rayos de Final Fantasy X: vigila el brillo de la pantalla y, cuando detecta el
> destello que avisa de un rayo, pulsa A. Siendo sinceros, no es ni mucho menos perfecto: puede
> fallar esquivas.

**Instalar un bot.** Cada bot es un fichero `.dll`. Dentro de la carpeta `data` que está junto a
`PadsWay.exe`, crea una carpeta `bots` si no existe, copia ahí el fichero y reinicia PadsWay: los
bots se cargan al arrancar.
<!-- TODO: de dónde se descarga LightningBot.dll (hoy no se puede descargar en ningún sitio;
ver IDEAS.md, "Repo(s) de bots"). -->

**Usar un bot.** Hay dos formas:
- **Asignarlo a un botón**, en el [Mapeador](#mapeador) o en un [perfil de juego](#perfiles-de-juego):
  elige **Bot** como acción y el bot en la lista. Vale para cualquier origen de la tabla del
  Mapeador: un botón, una dirección de la cruceta o de un stick, un gatillo, el giroscopio, una zona
  o un gesto del touchpad, o una zona de [Rangos](#rangos). Cada pulsación lo enciende o lo apaga.
- **Como bot del perfil**: en [Perfiles de juego](#crear-y-editar-un-perfil), **Bot del perfil**
  elige un bot que se enciende solo mientras ese perfil está activo.

Cada vez que un bot se enciende o se apaga aparece en **Últimas acciones** de la
[pestaña Mandos](#pestaña-mandos) (`[BOT]`, azul al encender y naranja al apagar). Al cambiar de
perfil o de mando se apagan los bots que estén encendidos; si el perfil nuevo tiene bot, ese se
enciende.

---

## Panel de Calibración

Se abre desde la [pestaña Mandos](#pestaña-mandos) con el botón **Calibración**, y ajusta el
**mando activo**. Corrige cómo llega la señal del mando, antes de que PadsWay decida qué hace
cada cosa: un stick que no vuelve del todo al centro (drift), un gatillo que nunca llega al
fondo, un giroscopio demasiado sensible... Aquí no se tocan los botones, solo lo que tiene
recorrido: gatillos, touchpad, sticks, giroscopio y acelerómetro. Qué hace cada uno se cambia en el
[Mapeador](#mapeador).

Arriba están **Atrás**, **Guardar** y el nombre del mando. Los gatillos aparecen siempre; el touchpad,
solo si el mando lo tiene. Si le falta un stick o los sensores de movimiento, en su sitio lo indica.

### Los dos ajustes: interior y exterior

Cada eje tiene dos marcas que se arrastran con el ratón, y debajo sus valores:

- **Int (zona muerta)**: el movimiento por debajo de esta marca no cuenta. Es lo que quita el
  drift: si el stick en reposo se queda un poco fuera del centro, sube Int hasta que lo tape.
- **Ext (máximo)**: a partir de esta marca el eje ya cuenta como recorrido completo. Si un stick o
  un gatillo no llega al 100 % aunque lo lleves al tope, baja Ext hasta donde sí llega.
- **Actual**: lo que lee el mando en ese momento.

**Actual** se ve en el dibujo con tres colores: **gris** dentro de la zona muerta, **verde** en el
recorrido útil y **naranja** más allá del máximo. El touchpad no tiene gris, porque no tiene zona
muerta.

### Cada componente

En el orden en que aparecen, de arriba abajo y de izquierda a derecha:

- **Gatillos**: una barra con las dos marcas.
- **Touchpad**: una cruz con solo el máximo de cada eje; no tiene zona muerta en el centro. La
  marca se mueve a la vez a los dos lados del eje (izquierda y derecha, arriba y abajo) y deja un
  borde muerto alrededor, en la misma proporción por los dos lados. Sirve para reducir la zona
  sensible, por ejemplo si al sujetar el mando rozas el borde: un toque ahí no mueve el cursor, ni
  activa zonas o gestos. En modo Analógico, en ese borde el stick está al máximo. También puede ir
  más allá del borde (hasta un 120 %), si la calibración del asistente se quedó corta y el dedo no
  llega al 100 % en el borde.
- **Sticks**: dos círculos; el de dentro es Int y el de fuera Ext. Debajo, **Invertir X** e
  **Invertir Y** dan la vuelta a cada eje.
- **Giroscopio**: una esfera con una cruz. La marca vertical es el cabeceo (inclinar hacia delante
  o atrás), la horizontal es el alabeo (inclinar a un lado), y el arco de arriba es el giro de
  volante (con el mando de pie, mirándote). Cada uno tiene sus marcas y su casilla de invertir.
  Aquí Ext puede pasar del círculo interior: por debajo hace el giroscopio más sensible, y por
  encima, menos.
- **Acelerómetro**: igual, sin el arco.
- **Accel Z**: si el mando lo mide, una barra vertical al lado del acelerómetro, también con sus
  marcas y su casilla de invertir. Indica si el mando está boca arriba o boca abajo; no es un gesto y
  no se puede asignar a nada.

### Guardar

Nada cambia hasta pulsar **Guardar**: si sales con **Atrás** sin guardar, se pierde lo que
hayas tocado. La casilla de invertir sí se ve al momento en el dibujo, para comprobar el sentido
antes de guardar.

La calibración es del mando, no de un perfil: vale para el Mapeador y para todos los perfiles de
juego. Dónde se guarda → [Referencia técnica](TECHNICAL.es.md#añadir-un-mando-nuevo--datacontrollersjson).

---

## Editor de layouts

Un **layout** es el dibujo de un mando: dónde está cada botón, stick y cruceta, y con qué imagen
se pinta. PadsWay lo usa en dos sitios:
- En la [pestaña Mandos](#pestaña-mandos), para dibujar el mando físico y encender lo que pulsas.
  El mando virtual también tiene el suyo: `xbox_one` o `dualshock4_virtual`, según la
  [salida virtual](#tipo-de-salida-virtual--xbox-360-o-dualshock-4).
- En el [asistente de emparejamiento](#asistente-de-emparejamiento-de-mando), que recorre los
  elementos del layout y te pide que pulses cada uno en el mando.

PadsWay ya trae el layout de todos los mandos que soporta. **El editor solo hace falta para un
mando que aún no tiene layout**, o para retocar el dibujo de uno existente. Se abre en la pestaña
**Layout**.

> **Los layouts `xbox_one` y `dualshock4_virtual` dibujan el mando virtual**: si los borras o los
> cambias, cambia (o desaparece) el dibujo del mando virtual en la pestaña Mandos.

### Antes de empezar — tus propias imágenes

El editor no dibuja: coloca imágenes. Para dibujar un mando con tu propio diseño, prepara antes
las imágenes en PNG (con fondo transparente, salvo las de fondo) y cópialas en la carpeta `images`
que está junto a `PadsWay.exe`, cada una en su subcarpeta:

| Carpeta | Qué va ahí |
|---|---|
| `templates` | Las dos imágenes de fondo: el canto del mando y su cara. |
| `buttons` | Botones y gatillos. |
| `cross` | Las cuatro direcciones de la cruceta, una imagen por dirección. |
| `analogics` | Los sticks. |
| `decorations` | Adornos (logo, puerto USB...) y los overlays de los botones (la letra o el símbolo que va encima). |

- **Fondos**: la zona frontal mide 480 × 200 px y la superior 480 × 320 px. La imagen se estira
  hasta llenar su zona, así que a ese tamaño exacto se ve sin deformarse ni perder calidad.
- **Botones y adornos**: al elegir la imagen, el elemento toma su tamaño. Hazlas al tamaño al que
  quieres verlas en el dibujo.
- **Reinicia PadsWay** después de copiar imágenes nuevas: la lista de imágenes se lee una vez por
  sesión.
- Con PadsWay **instalado** en `Archivos de programa`, copiar en `images` pide permisos de
  administrador. La versión portable no los necesita.

Las imágenes que vienen con PadsWay están en esas mismas carpetas: sirven de ejemplo de tamaño y
estilo, y puedes mezclarlas con las tuyas. Están todas dibujadas a mano con
[Krita](https://krita.org), un programa de dibujo libre y gratuito, por si buscas uno para hacer
las tuyas. Las que llevan símbolos o logos de Xbox, PlayStation u otras marcas están ahí solo para
representar los mandos reales; pertenecen a sus compañías ([Marcas](../README.es.md#marcas)).

### Abrir, crear y copiar

A la izquierda, la lista **Layouts**. Un clic en uno lo abre en el editor; si el que tenías abierto
tiene cambios sin guardar, pide confirmación antes de cambiar.

- **Nuevo**: empieza un layout vacío, con las dos zonas de fondo (frontal y superior) ya puestas.
- **Copiar**: duplica el layout seleccionado y pide al momento el nombre del nuevo. Es la forma más
  rápida de hacer el de un mando parecido a otro que ya existe.

Un layout nuevo o copiado no existe hasta que lo guardas: al pulsar **Guardar** pide su
identificador, que no puede repetir el de otro layout.

### El lienzo

En el centro, el mando a tamaño real, en dos zonas: **FRONTAL** arriba (el canto del mando, donde
están los gatillos y los botones de hombro) y **SUPERIOR** debajo (la cara del mando, vista desde
arriba).

- **Clic** en un elemento: lo selecciona, y sus propiedades aparecen a la derecha. También se
  puede seleccionar en la lista **Elementos** de la izquierda.
- **Arrastrar**: lo mueve.
- **Flechas del teclado**: lo mueven de píxel en píxel, para ajustarlo fino (después de hacer clic
  en el lienzo).

Las dos zonas de fondo se pueden seleccionar para cambiarles la imagen, pero no se mueven.

### Añadir y quitar elementos

Con un layout abierto, los botones de la izquierda añaden un elemento en el centro de la zona
superior; de ahí se arrastra a su sitio:

| Botón | Para qué |
|---|---|
| **+ Boton** | Un botón o un gatillo. |
| **+ Cruceta** | Una cruceta normal, con una imagen por dirección. |
| **+ Cruceta Analog.** | Una cruceta que el mando envía como si fuera un stick (p. ej. el 8BitDo Zero 2). |
| **+ Analogico** | Un stick, con su clic. |
| **+ Deco** | Un adorno sin función: logo, puerto USB, una etiqueta... |
| **+ Giroscopio** | Un indicador que se mueve al girar el mando. No lleva imagen. |
| **+ Touchpad** | La superficie táctil (DualShock 4, DualSense). |

Para quitar uno, selecciónalo y pulsa **Eliminar elemento** (en rojo, abajo a la derecha).

### Propiedades

A la derecha, las del elemento seleccionado. Cuáles aparecen depende del tipo:

- **ID**: el nombre del elemento. La lista propone los habituales (`btnA`, `leftStick`,
  `dpad`...) y abajo, en **Personalizado**, se puede escribir otro.
- **Vista**: una etiqueta con la zona a la que pertenece, **Frontal** o **Superior**. Cambiarla no
  mueve el elemento: dónde se dibuja lo decide su posición.
- **Posición / Tamaño**: posición (`cx`, `cy`) y tamaño (`w`, `h`) en píxeles. Se pueden arrastrar
  con el ratón o escribir. **Mantener proporción** cambia alto y ancho a la vez. Los sticks y el
  giroscopio tienen en su lugar `size` (diámetro) y `max_offset` (cuánto se desplaza al moverse);
  las crucetas, `scale`.
- **Imagenes**: la imagen del elemento (una por dirección, en las crucetas). La lista las agrupa por
  carpeta; en los adornos, las de `decorations` salen al final. En un botón o un adorno, elegir
  imagen pone el tamaño de la imagen. Botones y adornos admiten además un **overlay**, una segunda imagen
  encima (la letra o el símbolo); en los botones, con su propia escala.
- **Estado / Estados**: qué entrada del mando enciende o mueve el elemento. Un botón tiene uno; un
  stick, sus dos ejes y su clic; una cruceta, sus cuatro direcciones; una cruceta analógica, sus dos
  ejes y un umbral (`thr`: cuánto hay que moverla para que se encienda); el giroscopio, sus tres ejes.
  Sin estado, el elemento se dibuja pero nunca se enciende. **Esto es lo que el asistente usa para
  saber qué pedirte**: un elemento sin estado no se empareja.
- **Colores**: **Base** (en reposo) y **Act** (pulsado); en los botones, otros dos para el overlay.
  Los adornos solo tienen **Base**, las zonas de fondo un **Tinte**, y el giroscopio ninguno.

### Guardar

- **Guardar** guarda el layout, y la pestaña Mandos lo dibuja con los cambios al momento.
- **Descartar cambios** cierra el layout sin guardar lo que hayas cambiado.
- **Borrar layout** lo elimina, previa confirmación. No se puede deshacer.
- **Emparejar mando** abre el [asistente](#asistente-de-emparejamiento-de-mando) con el layout
  abierto. **Guarda antes el layout**, sobre todo si es nuevo o copiado: si no, el mando queda
  emparejado con un layout que no existe.

El fichero donde se guardan los layouts y su copia de seguridad →
[Referencia técnica](TECHNICAL.es.md#layouts--datapad_layoutsjson).

---

## Asistente de emparejamiento de mando

Emparejar es enseñarle a PadsWay un mando: qué botón es cada uno, qué eje mueve cada stick, dónde
están su giroscopio y su touchpad. Se hace una vez por mando y modo (D-mode y X-mode son dos
emparejamientos distintos). Los mandos que PadsWay ya soporta vienen emparejados: el asistente
hace falta para **un mando nuevo**, para **una conexión nueva** de uno que ya tienes (ver más
abajo) o para **repetir** un emparejamiento que salió mal.

**Cómo se abre.** Desde el [Editor de layouts](#editor-de-layouts): abre en la lista el layout que
corresponde a tu mando (o crea uno y guárdalo) y pulsa **Emparejar mando**. El asistente recorre los
elementos de ese layout, así que el layout tiene que ser el de ese mando.

Puedes **Cancelar** en cualquier momento: no se guarda nada hasta el último paso.

### 1. Elegir el mando

La lista muestra los mandos conectados, con su identificador (VID:PID) y la conexión (USB o BT). Si
el tuyo no aparece, conéctalo y pulsa **Actualizar**. Un mismo mando por USB y por Bluetooth sale
dos veces: elige la conexión que quieres emparejar.

**Un mando, varias conexiones.** Muchos mandos se identifican distinto por USB, por Bluetooth o
por su receptor: para PadsWay, cada conexión es un mando nuevo. No hace falta mapearlo otra vez:
al emparejar la segunda conexión con el mismo layout y el mismo modo, el asistente ofrece **usar
el mapeo** de la primera (ver el paso 2). Con otro modo es otro emparejamiento, porque en cada
modo el mando tiene botones distintos.

Los mandos de Sony (DualShock 4, DualSense) se identifican igual por USB que por Bluetooth:
emparejados por una conexión, ya funcionan por las dos.

### 2. Nombre y modo

- **Nombre para mostrar**: el que verás en la pestaña Motor y en el Escáner. Puedes cambiarlo.
- **Modo del mando**: **D-mode** (HID genérico / DirectInput, también los mandos PlayStation),
  **X-mode** (Xbox / XInput) o **S-mode** (Switch). Muchos mandos tienen un interruptor o una
  combinación de botones para elegir modo, y en cada uno cambian sus botones. Si PadsWay conoce el
  mando, ya viene marcado; comprueba que coincide con el modo en que lo tienes.

Al pulsar **Continuar** pueden salir dos preguntas:

- **El mando ya está emparejado.** Volver a emparejarlo **sustituye su configuración entera**: se
  pierden sus ajustes del [Mapeador](#mapeador) y de [Calibración](#panel-de-calibración) (gatillos,
  touchpad...). Los perfiles de juego no cambian. Si esa configuración la comparte con otras
  conexiones, puedes **Remapear mandos** (cambia para todas) o **Separar este mando** (este se
  empareja aparte y las demás conexiones se quedan como estaban).
- **¿Es otra conexión de un mando que ya tienes?** Si hay mandos emparejados con el mismo layout y
  el mismo modo, PadsWay pregunta si este es uno de ellos: por ejemplo, el mismo mando por
  Bluetooth después de emparejarlo por USB. Si hay varios, se elige de una lista. **Usar ese
  mapeo** lo une al mando elegido, con toda su
  configuración, y termina ahí, sin pasar por los botones. **Mapear como nuevo** sigue con el
  asistente.

Si el layout tiene elementos con un estado que PadsWay no sabe emparejar, avisa de cuántos son
antes de empezar: puedes seguir, y esos elementos se quedan sin asignar.

### 3. Pulsar cada botón

El asistente va elemento a elemento, **en el orden en que están en el layout**: el de la lista
**Elementos** del [editor](#añadir-y-quitar-elementos), es decir, el orden en que se añadieron. Los
ejes de los sticks van siempre al final. El editor no permite reordenar la lista: si quieres otro
orden, conviene pensarlo al crear el layout. A la derecha,
**Paso *n* / *total*** y, en amarillo, lo que
tienes que hacer; en el dibujo se enciende el elemento que toca. Cada uno se completa solo al
detectarlo, y en el dibujo aparece el número de botón que el mando ha enviado.

- **Botones**: pulsa el que se ilumina.
- **Cruceta**: pulsa cualquier dirección.
- **Gatillos**: apriétalos a fondo.
- **Sticks**: empuja el stick a fondo en la dirección que se pide (derecha, y luego abajo) y suéltalo
  antes del paso siguiente. Los sticks van al final, después de todos los botones. Si después alguno
  va al revés, no hace falta repetir el asistente: marca **Invertir** en ese eje en el
  [Panel de Calibración](#panel-de-calibración).
- **Cruceta que el mando envía como stick** (p. ej. el 8BitDo Zero 2): pulsa abajo, y luego
  derecha.

Abajo, tres botones: **Atrás** deshace el último paso para repetirlo, **Saltar** deja este elemento
sin asignar (por ejemplo, un botón que tu mando no tiene) y **Cancelar** sale sin guardar.

**Giroscopio y acelerómetro.** Si el layout tiene giroscopio, en su paso el asistente lo calibra.
Cada fase empieza cuando pulsas cualquier botón del mando, para que puedas colocarte con las dos
manos en el mando; las fases de reposo se cierran con **Listo, siguiente fase** o con cualquier
botón del mando. (Los textos de ayuda del asistente llaman **Continuar** a ese botón.)
1. **Quieto, boca arriba**: la cruceta y los botones mirando al techo, sin tocar nada, unos segundos.
2. **Boca abajo**, quieto (solo si el mando tiene acelerómetro).
3. **Tres giros**, uno por eje: inclinar a la derecha y a la izquierda; hacia adelante y hacia
   atrás; con el mando de pie, mirándote, girarlo como un volante a la derecha y a la izquierda.
   En cada uno, lleva el mando a un lado y mantenlo quieto, luego al otro y quieto otra vez. No
   hay que pulsar nada: el
   asistente detecta solo cuándo has llegado y cuándo estás quieto, y repite el giro (**Ronda**) hasta
   estar seguro (**Confianza**).

Si un mando lee algún eje al revés, el asistente lo detecta y lo corrige solo. Si no consigue
encontrar el giroscopio, lo dice en naranja: **Listo, siguiente fase** salta este paso, y **Atrás**
vuelve al paso anterior; complétalo otra vez y el giroscopio empieza de cero. Si un giro no se aclara
después de varias rondas, el paso termina igualmente, el resultado lo marca en naranja y el mando se
guarda sin giroscopio. **Atrás**, en mitad del giroscopio, repite la fase anterior.

**Touchpad.** Primero pide pulsar su clic, como un botón más. Después, la superficie (las dos
primeras fases empiezan, igual que en el giroscopio, al pulsar un botón del mando):
1. **Levanta el dedo** del touchpad unos instantes.
2. **Toca 5 veces**, cada vez en un punto claramente distinto (por ejemplo en diagonal, de una
   esquina a la contraria), soltando del todo entre toque y toque. Abajo se ve cuántos toques ha
   contado.
3. **Desliza el dedo hasta el borde derecho**, varias veces, mirando el número de abajo; cuando deje
   de subir, pulsa cualquier botón del mando (el clic del touchpad no cuenta) o **Listo, siguiente
   fase**.
4. Lo mismo **hacia el borde inferior**.

Si falla, **Listo, siguiente fase** salta la superficie. **Atrás** vuelve a la fase anterior o, si ha
fallado la primera, al clic del touchpad: púlsalo y la superficie empieza de nuevo.

### 4. Resultado

Un resumen de lo emparejado: cuántos botones y ejes, la cruceta y, si los hay, el giroscopio y el
touchpad (en naranja si no se pudieron calibrar). Debajo, la lista botón a botón. Los botones
marcados **(solo visual)** no tienen equivalente en un mando Xbox (paletas traseras, botón de
silencio, clic del touchpad...): se ven en el dibujo, pero no hacen nada hasta que les asignes algo
en el [Mapeador](#mapeador). El clic del touchpad es la excepción con la
[salida DualShock 4](#giroscopio-acelerómetro-y-touchpad-en-la-salida-dualshock-4), que lo tiene.

- **Guardar**: guarda el emparejamiento. El mando funciona con él al momento, sin reiniciar.
- **Repetir**: vuelve a empezar desde el primer botón (nombre y modo se mantienen).
- **Cancelar**: sale sin guardar.

Qué escribe el asistente → [Referencia técnica](TECHNICAL.es.md#añadir-un-mando-nuevo--datacontrollersjson).
