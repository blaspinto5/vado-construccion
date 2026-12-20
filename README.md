# VADO · Construcción voxel 0.1

[Impacto · Cuerpos, obra y custodia](IMPACTO.md) · Incluye el ejercicio de doce troncos, los límites del prototipo y el diseño de rotura por contacto.

[Azahar · Obras reversibles y restauración](AZAHAR.md) · Ejemplo C++20 que recupera el estado previo de una parcela, criterios de integración con NPC y tratamiento de conflictos. El adaptador 3D sigue en diseño.

[Contrato de edición y evolución](ESPECIFICACION.md) · Formato BUILD, límites, soporte, restauración, pruebas reproducibles y métricas propuestas.

Prototipo de lógica local C++20 para integrar en el motor. Sin SDL, GPU ni red. La prueba construye dos paredes de 3 × 3, gira una, excava el suelo y restaura las 19 ediciones de example.save.

## Probar desde la raíz

```sh
g++ -std=c++20 -O2 -DNDEBUG tests.cpp -o pruebas
./pruebas nueva-partida.save
```

Usar una ruta de prueba nueva. El argumento opcional se sobrescribe. Sin argumento se ejecutan 26 comprobaciones en memoria. Con ruta se suman dos de disco. En Windows con herramientas de Visual Studio se puede usar CMake.

```sh
cmake -S . -B build
cmake --build build --config Debug
ctest --test-dir build -C Debug --output-on-failure
```

Probado en Linux con GCC 14.2.0, -O0 -g -fsanitize=undefined y -O2 -DNDEBUG, ambos con -Wall -Wextra -Werror. 28 comprobaciones correctas por configuración. CMake, Windows, Android y rendimiento gráfico pendientes.

## Integración propuesta

Copiar los archivos de este módulo en engine/construction. Con CMake raíz, habilitar CTest allí, añadir add_subdirectory(engine/construction) y enlazar vado_construction al ejecutable de ejemplo con target_link_libraries. Mantener El Faro como prueba separada. Sin dependencia de reglas de misiones.

```cpp
#include "Build.hpp"
using namespace vado;
World world(42);
std::vector<Part> pillar{{{0,0,0},Stone},{{0,1,0},Wood}};
auto plan = place(pillar, {15,1,3}, 0);
auto ghost = world.preview(plan); // Pintar la silueta según el resultado.
// Al confirmar en el paso de simulación, volver a validar.
if (ghost == Result::Ok && world.commit(plan) == Result::Ok) {
    auto regions = world.takeDirty(); // Entregar el conjunto a mallas y colisiones.
}
```

- Y crece hacia arriba. Una posición es una celda entera. Usar división de piso en coordenadas negativas. El tamaño físico de un bloque lo decide el proyecto.
- place rota alrededor del origen local en cuartos de vuelta. Para retirar una pieza, enviar cambios de material esperado a Air. Para sustituir un material, indicar el anterior y el nuevo. El mundo comprueba el estado otra vez al confirmar.
- Cada bloque añadido exige apoyo inferior en el estado final del lote. El orden de los bloques es indiferente. No hay derrumbes al demoler. Para puentes y techos, sustituir esta política por conectividad con anclajes y límites de voladizo.
- Procesar órdenes en un hilo por paso y secuencia. Enviar una vez por paso takeDirty() a todos los consumidores. Incluye vecinos por cara en bordes de regiones de 16³. Ampliar a diagonales si el sombreado consulta esquinas. Los cambios de celdas internas solo ensucian una región.
- El ejemplo usa suelo plano y subsuelo determinista. El guardado de texto contiene esquema, versión del generador, semilla, cantidad, registros ordenados x y z material y marcador END. Aire explícito representa excavación. Volver al material original elimina el registro. El cargador valida antes de reemplazar el mundo. No detecta toda alteración sintácticamente válida.
- Antes de producción añadir identificador de mundo, versión del catálogo, suma de verificación, escritura temporal y reemplazo seguro por plataforma. El mapa ordenado mantiene hasta un millón de cambios en RAM. Dividir por región para streaming. No se ha medido el coste a esa escala.

## Primera prueba jugable propuesta

1. Apuntar con un rayo a una cara sólida. Usar la celda adyacente para construir y la impactada para demoler. Limitar alcance y rechazar intersecciones con el jugador.
2. Mostrar la pieza translúcida y el motivo de rechazo. Girar con tecla o botón táctil. Confirmar una sola vez por acción. Cancelar sin modificar el mundo.
3. Construir una pared entre x=15 y x=16. Verificar visualmente que no hay caras internas ni grietas. Demoler un bloque, atravesar el hueco con una cápsula de prueba adecuada y regresar tras recargar.
4. Incorporar inventario en la capa de juego. Reservar materiales antes de confirmar, descontar solo tras éxito. Para puertas o cofres guardar identidad, orientación y estado por separado de la ocupación voxel.
5. Medir p95 de edición, cola de mallas, bytes transferidos y tiempo de colisión en PC y móvil. Comparar una edición interior y otra de borde manteniendo fija la carga visible.
