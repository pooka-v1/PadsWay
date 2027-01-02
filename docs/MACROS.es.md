# PadsWay — Sintaxis de macros

[Read in English](MACROS.md)

Una **macro** es una secuencia de pulsaciones y movimientos de stick que PadsWay hace por ti al pulsar un
solo botón: un combo de lucha, una ráfaga, un código.

Cada macro se guarda como una línea de texto. Por ejemplo, `CD, CR + X` es "cruceta abajo y, después,
cruceta a la derecha y X a la vez". PadsWay lee ese texto de izquierda a derecha y lo convierte en una lista
de pasos, cada uno con sus botones y su duración. Al lanzar la macro, los ejecuta en orden en el mando
virtual, y el juego los recibe como si los pulsaras tú.

Aquí se explica cómo escribir ese texto: los botones y los sticks, cómo combinarlos y repetirlos, cuánto
dura cada paso y qué pasa si pulsas algo mientras la macro corre. Al final hay ejemplos para copiar.

**No hace falta saber esto para crear macros**: el editor visual escribe el texto por ti. Ver
[Biblioteca de macros](MANUAL.es.md#biblioteca-de-macros) en el manual. Te servirá para escribirlas a mano,
retocarlas o entender las de otra persona.

El texto se escribe en el campo **DSL** del editor de macros. DSL son las siglas de *Domain-Specific
Language*, "lenguaje específico de dominio": un lenguaje pequeño, hecho para una sola cosa. El de PadsWay
solo sirve para escribir macros. Debajo del campo hay una chuleta desplegable,
**Referencia DSL**. Dónde se guardan las macros y cómo se asignan en los ficheros JSON →
[referencia técnica](TECHNICAL.es.md#acción-macro--de-la-biblioteca-o-escrita-en-el-botón).

Mayúsculas y minúsculas valen igual, y los espacios no cuentan: `cd=80,cl+y` es lo mismo que
`CD=80, CL + Y`.

---

## Botones

`A`, `B`, `X` e `Y` son siempre los botones de un mando Xbox. Con la salida DualShock 4 se traducen por
posición: A es Cruz, B es Círculo, X es Cuadrado e Y es Triángulo.

Los nombres son cortos para que una macro larga quepa en una línea. Casi todos son iniciales en inglés:
`L` es *Left* (izquierda), `R` *Right* (derecha), `U` *Up* (arriba), `D` *Down* (abajo) y `C` *Cross*
(cruceta).

| Nombre | Botón | De dónde viene |
|---|---|---|
| `A` `B` `X` `Y` | A, B, X, Y | La letra del propio botón |
| `L1` `R1` | LB, RB | *Left* / *Right* 1, como en PlayStation |
| `L2` `R2` | Gatillos LT, RT, siempre a fondo | *Left* / *Right* 2, como en PlayStation |
| `L3` `R3` | Clic de los sticks | *Left* / *Right* 3, como en PlayStation |
| `ST` | Start | Las dos primeras letras de *Start* |
| `SE` | Select (Back) | Las dos primeras letras de *Select* |
| `CU` | Cruceta arriba | *Cross Up* |
| `CD` | Cruceta abajo | *Cross Down* |
| `CL` | Cruceta izquierda | *Cross Left* |
| `CR` | Cruceta derecha | *Cross Right* |
| `CUR` | Cruceta arriba-derecha | *Cross Up Right* |
| `CUL` | Cruceta arriba-izquierda | *Cross Up Left* |
| `CDR` | Cruceta abajo-derecha | *Cross Down Right* |
| `CDL` | Cruceta abajo-izquierda | *Cross Down Left* |

El botón Home y el clic del touchpad no se pueden usar en macros. `HO` (Home) se acepta, pero no hace
nada.

## Sticks

El nombre del eje seguido de su valor, de `-1` a `1`: `LAX0.5`, `RAY-1`.

La primera letra es el stick, izquierdo (`L`) o derecho (`R`); la `A` es de *Analog* (analógico), y la
última es el eje: `X` horizontal, `Y` vertical.

| Nombre | Eje | -1 | 1 | De dónde viene |
|---|---|---|---|---|
| `LAX` | Stick izquierdo, horizontal | Izquierda | Derecha | *Left Analog X* |
| `LAY` | Stick izquierdo, vertical | Abajo | Arriba | *Left Analog Y* |
| `RAX` | Stick derecho, horizontal | Izquierda | Derecha | *Right Analog X* |
| `RAY` | Stick derecho, vertical | Abajo | Arriba | *Right Analog Y* |

- El decimal va con punto y con un número delante: `0.5`, no `.5`. Los positivos van sin signo:
  `LAX+0.5` da error.
- **Diagonales**: usa `0.71` en cada eje, no `0.5`. Con `0.5` la dirección es la misma, pero el stick
  solo llega al 70 % del recorrido.

---

## Combinar

| Se escribe | Qué hace |
|---|---|
| `A, B, C` | Secuencia: A, luego B, luego C. Cada paso empieza 200 ms después del anterior |
| `A + Y` | A e Y a la vez |
| `B=1000` | Mantiene B pulsado 1000 ms |
| `A + Y=1000` | Mantiene A e Y pulsados 1000 ms |
| `A, 500, B` | Un número suelto es una pausa: aquí, 500 ms más antes de B |

## Repetir

| Se escribe | Qué hace |
|---|---|
| `A*5000` | Repite A durante 5000 ms, una vez cada 200 ms |
| `A*1000/10` | Repite A 10 veces en 1000 ms |
| `A*UP` | Repite A mientras mantengas pulsado el botón que lanza la macro |
| `A*DO` | Empieza al pulsar y para al volver a pulsar |
| `(A, B)*5000` | Repite la secuencia entera. Vale con las cuatro formas |

- **`UP` y `DO` vienen de lo que hace el botón**: *Up* es soltarlo y *Down*, pulsarlo. `*UP` repite hasta
  que lo sueltas; `*DO`, hasta que lo vuelves a pulsar, así que puedes soltarlo y la macro sigue sola.
- **El número es el tiempo, no las veces.** `(A, B)*1` no la ejecuta una vez: la corta al cabo de 1 ms.
  Para una sola vez, no pongas repetición.
- Si el tiempo se acaba a mitad de la secuencia, la macro se corta ahí.
- **Volver a pulsar para la macro.** También las que tienen una duración fija: si sigue en marcha, la
  segunda pulsación la detiene en vez de empezarla de nuevo. Con `*UP` se detiene al soltar.

### Repetir solo una parte

El `*` repite solo el paso que lleva delante. Para repetir varios pasos, ponlos entre paréntesis:

| Se escribe | Qué hace |
|---|---|
| `A, B*3000` | Pulsa A una vez y luego repite B durante 3 segundos |
| `A*3000, B` | Repite A durante 3 segundos y luego pulsa B una vez |
| `A, B + X*3000` | Pulsa A una vez y luego repite B + X, los dos a la vez |
| `A, (B, X)*3000, Y` | Pulsa A, repite la secuencia B, X durante 3 segundos y termina con Y |

`*UP` y `*DO` solo valen para la macro entera: `A*UP` o `(A, B)*UP`. En una parte, como en `A, B*UP`, dan
error.

Si sobra texto que no se entiende, como en `A B` (falta la coma), el editor da error y dice en qué
posición está.

---

## Tiempos

Sin indicar nada, cada paso mantiene el botón pulsado **80 ms** y dura en total **200 ms**: los otros
120 ms el botón está suelto. Con `=`, el botón está pulsado todo el paso: `A=80` pulsa 80 ms y pasa al
siguiente sin hueco.

| | Pulsado | Duración del paso | Para qué |
|---|---|---|---|
| `A` | 80 ms | 200 ms | Menús, códigos, machacar un botón |
| `A=80` | 80 ms | 80 ms | Movimientos rápidos, mantener algo sin cortes |

**Mantener algo sin cortes.** En una repetición, el hueco se nota: el botón se suelta y se vuelve a pulsar
en cada vuelta. Para machacar un botón es lo que quieres; para correr o apuntar, no. Con `=` no hay
hueco.

Un ejemplo: en *Final Fantasy VII* quieres andar y correr con el stick izquierdo, según cuánto lo empujes.
Para andar no hace falta ninguna macro: basta con el stick. Para correr hay que mantener además el botón de
correr, así que creas una macro para cada dirección. El botón tiene que estar pulsado todo el tiempo, o el
personaje correrá a tirones. Esta es la de la derecha:

```
(LAX1 + A=200)*UP
```

Mantiene el stick a la derecha y A pulsado, sin cortes, hasta que sueltes el stick. Las otras tres cambian
solo la dirección: `LAX-1` izquierda, `LAY1` arriba y `LAY-1` abajo.

Para usarlas, divide cada dirección del stick en dos [rangos](MANUAL.es.md#rangos) en el Mapeador o en el
perfil del juego: en la primera mitad del recorrido, el propio stick (andar); en la segunda, la macro
(correr).

**Pasos demasiado cortos.** La mayoría de los juegos leen el mando una vez por fotograma, cada 16 ms a 60
fps: un paso más corto se puede perder. Para una dirección, 30-40 ms suelen bastar; para un botón, unos
80 ms. Si una macro falla a veces, prueba a alargar los pasos.

---

## Qué pasa con lo que pulsas tú

Mientras corre una macro, tu mando sigue funcionando y se suma a ella. Hay dos casos especiales:

- **Cruceta**: mientras un paso tiene pulsada una dirección de la cruceta, la tuya no cuenta. Si vas hacia
  la derecha y la macro manda abajo, el juego recibe abajo, no la diagonal. En los pasos sin cruceta, la
  tuya funciona.
- **Sticks**: en la dirección en la que empuja la macro, gana el que más empuje de los dos; en la
  contraria, gana la macro. En el eje que la macro deja a `0`, manda tu stick: `LAX0` no lo centra.

---

## Ejemplos

Todos se pueden copiar tal cual en el campo DSL. Si un ejemplo trae varias macros, hay una por línea: crea
cada una por separado.

**Dos botones a la vez** (presas de Soul Calibur, incómodas en un mando de PlayStation)
```
A + Y
```

**Ráfaga** mientras mantienes el botón, y 10 pulsaciones exactas en un segundo
```
A*UP
A*1000/10
```

**Hadouken** (juegos de lucha), mirando a la derecha y a la izquierda
```
CD=30, CDR=50, CR + X=80
CD=30, CDL=50, CL + X=80
```
`CDR` es la diagonal: abajo y derecha a la vez. No es lo mismo que `CD, CR`, que son dos pasos seguidos.

**Shoryuken**, mirando a la derecha y a la izquierda
```
CR=30, CD=50, CDR + L1=80
CL=30, CD=50, CDL + L1=80
```

**Código Konami**
```
CU, CU, CD, CD, CL, CR, CL, CR, B, A, ST
```

**Correr con el stick** (*Final Fantasy VII*): cuatro macros, una por dirección (derecha, izquierda, arriba y
abajo). Cómo se montan, en [Tiempos](#tiempos)
```
(LAX1 + A=200)*UP
(LAX-1 + A=200)*UP
(LAY1 + A=200)*UP
(LAY-1 + A=200)*UP
```
Si en tu juego se corre con otro botón, cambia la `A` por el que sea.

**Límite de Auron** (*Final Fantasy X*, Banishing Blade)
```
CU, L1, CD, R1, CR, CL, Y
```

**Overdrive de Lulu** (*Final Fantasy X*): pulsa A, espera a que empiece y gira el stick derecho durante 7
segundos, unas cuatro vueltas por segundo
```
A, 1500, (RAX0+RAY1=30, RAX0.71+RAY0.71=30, RAX1+RAY0=30, RAX0.71+RAY-0.71=30,
RAX0+RAY-1=30, RAX-0.71+RAY-0.71=30, RAX-1+RAY0=30, RAX-0.71+RAY0.71=30)*7000
```
Los 8 pasos del giro son los que añade el atajo **Giro horario** del editor. Con más puntos intermedios,
escritos a mano, el giro sale más fino: con 16 puntos de 17 ms el juego llegó a contar 10 vueltas; a mano,
el máximo ronda las 6.
