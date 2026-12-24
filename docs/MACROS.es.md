# PadsWay — Sintaxis de macros

Cómo se escribe una macro como texto: el campo **DSL** del editor de macros. Para crearlas con el
editor visual (iconos, pasos, repeticiones) no hace falta nada de esto: ver
[Biblioteca de macros](MANUAL.es.md#biblioteca-de-macros) en el manual. Dónde se guardan las macros
y cómo se asignan en los ficheros JSON →
[referencia técnica](TECHNICAL.es.md#acción-macro--de-la-biblioteca-o-escrita-en-el-botón).

El editor tiene además una chuleta desplegable, **Referencia DSL**, debajo del campo de texto.

Mayúsculas y minúsculas valen igual, y los espacios no cuentan: `cd=80,cl+y` es lo mismo que
`CD=80, CL + Y`.

---

## Botones

Las macros se escriben siempre con los nombres de un mando Xbox. Con la salida DualShock 4 se
traducen por posición: A es Cruz, B es Círculo, X es Cuadrado e Y es Triángulo.

| Nombre | Botón |
|---|---|
| `A` `B` `X` `Y` | A, B, X, Y |
| `L1` `R1` | LB, RB |
| `L2` `R2` | Gatillos, siempre a fondo |
| `L3` `R3` | Clic de los sticks |
| `ST` `SE` | Start, Select (Back) |
| `CU` `CD` `CL` `CR` | Cruceta: arriba, abajo, izquierda, derecha |
| `CUR` `CUL` `CDR` `CDL` | Cruceta en diagonal: arriba-derecha, arriba-izquierda, abajo-derecha, abajo-izquierda |

El botón Home y el clic del touchpad no se pueden usar en macros. `HO` (Home) se acepta, pero no hace
nada.

## Sticks

El nombre del eje seguido de su valor, de `-1` a `1`: `LAX0.5`, `RAY-1`.

| Nombre | Eje | -1 | 1 |
|---|---|---|---|
| `LAX` | Stick izquierdo, horizontal | Izquierda | Derecha |
| `LAY` | Stick izquierdo, vertical | Abajo | Arriba |
| `RAX` | Stick derecho, horizontal | Izquierda | Derecha |
| `RAY` | Stick derecho, vertical | Abajo | Arriba |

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

- **El número es el tiempo, no las veces.** `(A, B)*1` no la ejecuta una vez: la corta al cabo de 1 ms.
  Para una sola vez, no pongas repetición.
- Si el tiempo se acaba a mitad de la secuencia, la macro se corta ahí.
- **Volver a pulsar para la macro.** También las que tienen una duración fija: si sigue en marcha, la
  segunda pulsación la detiene en vez de empezarla de nuevo. Con `*UP` se detiene al soltar.

### Repetir solo una parte

Pon entre paréntesis lo que se repite: `A, 200, (B + X)*3000` pulsa A, espera y repite B + X durante 3
segundos. Dos cosas a tener en cuenta:

- **Sin paréntesis, el `*` del final repite toda la macro**: `A, B*3000` es lo mismo que `(A, B)*3000`.
  Para repetir solo B, `A, (B)*3000`.
- **Si la macro empieza por la repetición y sigue con más pasos, mete todo entre otros paréntesis**:
  `((A)*3000, B)`. Escrito `(A)*3000, B`, el paso B se pierde, sin ningún aviso.

`*UP` y `*DO` solo valen para la macro entera, nunca para una parte.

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
hueco:

```
(LAX1 + A=200)*UP
```

Mantiene el stick a la derecha y A pulsado, sin cortes, mientras no sueltes el botón.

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

Todos se pueden copiar tal cual en el campo DSL.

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
