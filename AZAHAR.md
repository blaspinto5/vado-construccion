# De una parcela de Azahar a una obra reversible

Revisión del 20 de diciembre de 2026. Guía de integración para [Build.hpp](Build.hpp) y el [laboratorio Azahar HD](https://github.com/blaspinto5/motor-multiplataforma/blob/main/04_AZAHAR_HD.md). Leer primero el [contrato vigente](ESPECIFICACION.md). Este documento conserva BUILD 1 1 y separa las comprobaciones actuales de los cambios que requiere una obra habitada.

## 1. Qué existe y qué falta

| Aspecto | Construcción 0.1 | Azahar HD | Decisión de integración propuesta |
|---|---|---|---|
| Coordenadas | Pos entera XYZ, región de lado 16 | XZ continuas, altura interpolada, Y vertical | Fijar origen y tamaño de celda por mundo antes de convertir |
| Terreno | Base plana y diferencias por celda | Campo de alturas, explanadas, riberas y puente | Conservar las dos representaciones hasta definir conversión y redondeo |
| Orientación | Giros de un cuarto de vuelta | Fachada orientada hacia una calle arbitraria | Distinguir rotación permitida, huella ocupada y decoración |
| Construcción | Lote con material esperado y final | Casas procedurales y puertas con colisión | Un plano versionado debe describir cimientos, aberturas y puntos de uso |
| Destrucción | Sustitución o retirada de celdas | Caída de árboles y rotura de cajas en memoria | Traducir solo efectos confirmados a órdenes de mundo |
| Restauración | Volver a base elimina la diferencia | El pincel retira una edición de altura | Deshacer la intervención de una obra exige conservar su estado previo |

Compartir la semilla 998 no produce el mismo terreno en C++ y en la página. En particular, un puente tiene dos superficies posibles en la misma columna. Consultar únicamente una altura podría colocar una pieza en el río o bloquear el paso bajo el tablero.

## 2. Prueba ejecutable de una intervención reversible

Desde la raíz, compilar y ejecutar la suite con una ruta temporal nueva. La prueba escribe el archivo indicado.

```sh
g++ -std=c++20 -O2 -DNDEBUG tests.cpp -o pruebas
./pruebas
./pruebas partida-temporal.save
```

En el corte revisado, la ejecución con archivo completó 28 comprobaciones. La variante en memoria contiene 26. Para estudiar una restauración sobre suelo ya modificado, guardar el siguiente ejemplo junto a Build.hpp como ensayo.cpp y ejecutar g++ -std=c++20 ensayo.cpp -o ensayo seguido de ./ensayo. Mantener habilitadas las aserciones.

```cpp
#include "Build.hpp"
#include <cassert>
using namespace vado;

int main() {
    World mundo(998);
    const Pos suelo{15,0,2};
    const Pos poste{15,1,2};
    assert(mundo.commit({{suelo,Soil,Stone}}) == Result::Ok);
    const auto previo = mundo.save();
    const Plan preparar{{suelo,Stone,Soil},{poste,Air,Wood}};
    assert(mundo.preview(preparar) == Result::Ok);
    assert(mundo.save() == previo);
    assert(mundo.commit(preparar) == Result::Ok);
    const auto enObra = mundo.save();

    World copia(998);
    assert(copia.load(enObra));
    const Plan restaurar{{poste,Wood,Air},{suelo,Soil,Stone}};
    assert(copia.commit(restaurar) == Result::Ok);
    assert(copia.save() == previo);
    assert(copia.commit(restaurar) == Result::Conflict);
    assert(copia.save() == previo);
}
```

El terreno previo tenía piedra añadida por otra intervención. Restaurar a tierra destruiría esa decisión. La posición X=15 toca la cara de la región contigua. El consumidor de takeDirty debe guardar el resultado una sola vez y repartirlo entre malla, colisión y navegación. Comparar las diferencias guardadas y las regiones pendientes por separado.

## 3. Adaptador de parcela propuesto

El primer corte admite una vivienda rectangular en un tramo recto, un acceso y una sola planta. El flujo parte de una parcela generada, no de los triángulos visibles.

1. Identificar el mundo mediante versión del generador, semilla y revisión de la red. Asignar un identificador estable a la parcela. El índice en plots cambia si se agrega una calle.
2. Resolver la puerta, el frente y el acceso. Calcular la orientación legal más cercana en múltiplos de 90 grados. Si el acceso resultante cruza una valla o una vía, rechazar y mostrar la huella conflictiva.
3. Convertir posiciones por eje con floor((posición − origen) / tamaño). Para tamaño 1 y origen cero, −0,2 corresponde a la celda −1. Guardar la transformación inversa para dibujar la previsualización.
4. Evaluar la huella completa, la entrada, la altura libre y una banda exterior. Excluir agua, tablero del puente, corredores reservados, otra propiedad y puntos de trabajo. Comprobar paso para los cuerpos configurados, incluyendo el de mayor altura.
5. Tomar la mediana de las alturas válidas como cota candidata. Mostrar corte, relleno y máximo desnivel. Si supera el límite definido para el plano, proponer basamento escalonado o pilotes. Los límites deben vivir en datos del plano.
6. Guardar diferencias anteriores antes de nivelar. En la banda de transición mezclar la cota con la altura anterior usando una curva suave que llegue a cero en el borde. No modificar el camino para esconder un error de alineación.
7. Crear un Plan con una entrada por celda. Una misma celda que se excava y rellena dentro de la fase debe acabar con un único par anterior/final. Eliminar operaciones sin efecto.
8. Ejecutar preview, reservar material y puesto y, al finalizar la fase, volver a comprobar revisión y ocupación. Ejecutar commit en el hilo propietario. Publicar el cambio visual solo después del resultado Ok.

### Datos mínimos de una orden futura

```json
{
  "world": "azahar-998-r1",
  "order": "obra-42-fase-2",
  "plot": "ribera-oeste-3",
  "blueprint": "poste-madera-v1",
  "expectedRevision": 17,
  "phase": "estructura",
  "cells": [{"p":[15,1,2],"before":"Air","after":"Wood"}],
  "receipt": "entrega-42-2"
}
```

Es un ejemplo del adaptador. load acepta exclusivamente el formato BUILD especificado. Los nombres textuales y la identidad de la obra pertenecen a una capa adicional.

## 4. Máquina de estados y cooperación

| Estado | Condición para avanzar | Interrupción recuperable |
|---|---|---|
| Boceto | Plano y acceso válidos | Cambiar orientación sin gastar recursos |
| Reservada | Huella y puesto disponibles | Caducar reservas sin borrar entregas aceptadas |
| Preparada | Superficie y drenaje validados | Conservar la instantánea para restaurar |
| En obra | Material entregado y trabajo acumulado | Reasignar a otro personaje sin duplicar aportes |
| Lista para habilitar | Apoyo válido, puerta libre y salida alcanzable | Esperar a que salga el último ocupante |
| Habitable | Colisión, navegación y malla en la misma revisión | Desactivar entrada antes de demoler |
| Demolida | Dependencias resueltas y salvamento registrado | Ofrecer restauración independiente |

Jugador y NPC deben emitir el mismo tipo de orden. Un porteador entrega, un constructor trabaja y el controlador confirma. Reservar dos troncos reduce la disponibilidad, pero la existencia física sigue en el almacén hasta su retiro. Si el trabajador recibe un impacto, liberar su puesto al interrumpirse la tarea y conservar el material depositado. La trayectoria visual de una caja rota nunca equivale a un recibo de entrega.

## 5. Restauración concurrente

Guardar por intervención el valor previo, el valor escrito y la revisión. Para cada muestra comparar el estado actual con el último valor escrito por esa obra. Si coincide y la revisión sigue siendo compatible, proponer el valor previo. Si otra obra alteró la muestra, registrar un conflicto y dejarla intacta. Un valor coincidente tras varias ediciones tampoco prueba propiedad. Para evitarlo se necesita un historial de revisiones.

La prioridad es que no queden personas dentro de sólidos ni edificios sin apoyo. Ante una dependencia estructural, aplazar la restitución completa. Una restauración parcial solo es válida si el subconjunto se comprueba como plan independiente. La lógica actual comprueba apoyo inferior al añadir desde aire. Quitar un cimiento no calcula por sí solo el derrumbe.

## 6. Matriz de aceptación del siguiente hito

| ID | Preparación | Resultado exigido |
|---|---|---|
| O1 | Parcela sobre una modificación previa de piedra | Tras demoler y restaurar, save coincide con el estado previo |
| O2 | Dos trabajadores presentan el mismo recibo | Un único abono y una única actualización de progreso |
| O3 | Modificación entre preview y commit | Conflicto sin mutación parcial ni descuento |
| O4 | Proyección de un personaje en la huella | Bloqueo temporal hasta que exista una salida |
| O5 | Edición en X=15 y X=−1 | Regiones vecinas actualizadas, sin grietas ni colisión antigua |
| O6 | Guardado tras recibir material y antes de instalar | Carga conserva custodia, progreso y revisiones |
| O7 | Demolición con otra obra apoyada encima | Vista previa enumera las dependencias y exige resolución |
| O8 | Calle nueva sobre la antigua parcela | Detectar incompatibilidad, conservar partida y ofrecer revisión |

Para el primer enlace con [Los Sellos del Vado](https://github.com/blaspinto5/los-sellos-del-vado/blob/main/AZAHAR.md), priorizar O1, O2, O3 y O6. Los criterios futuros requieren implementar el adaptador y el registro de recibos. La suite vigente solo acredita el núcleo que ejercita.
