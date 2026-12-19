# Construcción · contrato de edición y evolución

Revisión del 19 de diciembre de 2026. Referencia ejecutable en [Build.hpp](Build.hpp), [tests.cpp](tests.cpp) y [example.save](example.save). Esta especificación distingue los comportamientos verificables de los cambios propuestos. El encabezado sigue siendo C++20 independiente del renderizador.

## 1. Contrato vigente

| Operación | Semántica | Caso límite |
|---|---|---|
| `World(seed)`, `base(p)`, `at(p)` | Semilla uint32. Sobre Y=0 hay aire, la superficie es tierra y el subsuelo mezcla tierra y piedra. Una diferencia local prevalece sobre la base. | El subsuelo depende de X, Z y la semilla. La base plana carece de pendientes y cuevas generadas. |
| `place(parts,anchor,turns)` | Gira cada desplazamiento alrededor de Y mediante (x,z) → (−z,x), módulo cuatro. Traslada y exige Air como valor previo. | Ancla o desplazamiento inválido producen un plan vacío. Validar también la suma en preview. |
| `preview(plan)` | Valida antes de mutar. Dominio de edición por eje de −10 000 000 a +10 000 000 inclusive. Máximo 1 000 000 de diferencias finales. | Un lote que restaura celdas puede liberar espacio para otras. Una coordenada se declara una sola vez. |
| `commit(plan)` | Repite la validación. Aplica el lote o devuelve error de validación sin cambios parciales. Elimina diferencias iguales a la base. | Un segundo envío normal devuelve Conflict. Para reintentos de red hace falta deduplicación externa. |
| `takeDirty()` | Extrae y vacía el conjunto de regiones que deben actualizarse. | Un único consumidor debe distribuir el resultado a dibujo, colisión y navegación. |
| `save()`, `load(text)` | Formato de texto ordenado por posición. La carga valida un mapa temporal y reemplaza las diferencias tras leer el final. | Cargar valida estructura y semilla. No recalcula estabilidad ni implica escritura segura en disco. |

### Precondiciones observables

- Empty indica lote sin ediciones. Invalid cubre coordenadas fuera del dominio, cambios sin efecto y material de destino fuera del rango. Duplicate señala una celda repetida. Conflict indica que el material actual difiere del esperado.
- Full evalúa el total de diferencias resultantes. Unsupported comprueba apoyo inmediatamente inferior para altas desde Air, incluyendo el estado final dentro del lote. Ok permite aplicar.
- Quitar un apoyo existente puede dejar una pieza flotante. Reemplazar un sólido por otro no exige un nuevo apoyo. La detección de derrumbes queda fuera de este contrato.
- La validación y el commit pertenecen al mismo hilo de simulación. No hay sincronización incorporada ni garantía de reversión ante agotamiento de memoria.

### Límites espaciales y reconstrucción

Para lado 16, región = floor(coordenada / 16). El índice local se obtiene restando 16 × región. Así −1 pertenece a −1 con índice 15, y −17 a −2 con índice 15. El cambio de una celda interior marca una región. En una esquina se marcan hasta cuatro por las caras compartidas. Un suavizado con muestras diagonales necesitará ampliar el halo y probar costuras en ocho regiones contiguas.

Con D diferencias, P ediciones y R regiones pendientes, la validación usa mapas ordenados y cuesta O(P log(1+D) + P log(1+P)). Confirmar añade actualizaciones de mapas e invalidación O(P log(1+R)). Guardar recorre D entradas. La capacidad lógica de un millón no constituye una medición de RAM.

## 2. Partida mínima reproducible

```text
BUILD 1 1 42 1
15 1 2 2
END
```

La cabecera contiene esquema, generador, semilla y número de diferencias. Las filas indican X Y Z y material (0 aire, 1 tierra, 2 madera, 3 piedra). Esta pieza de madera ocupa el borde de dos regiones. Cargarla en World(42) debe marcar (0,0,0) y (1,0,0). Cargar en World(43) debe fallar. El formato rechaza posiciones repetidas, diferencias redundantes, versiones desconocidas, recuentos fuera de rango y contenido extra tras END. Para borrar la pieza, confirmar una edición Wood → Air. El siguiente guardado debe tener cero diferencias si esa era la única.

## 3. Evolución propuesta para construcción progresiva

El modelo de pieza almacena identificador estable, plano y versión, transformación, anclajes, fase, integridad, materiales acreditados y revisiones de las regiones afectadas. El volumen de ocupación se calcula aparte de la malla visual.

**Decisión de escala pendiente.** Una celda candidata de 0,25 m no representa exactamente un módulo de 3,20 m (12,8 celdas). Conservar anclajes en milímetros enteros y giro en pasos de 15° en el modelo de pieza. Rasterizar su huella con una regla de intersección documentada. El prototipo solo acepta giros de 90°. Un adaptador debe rechazar ángulos incompatibles hasta implementar esa regla. Comparar otra resolución midiendo memoria, huecos y falsos solapes.

| Fase | Reserva y consumo | Fallo recuperable |
|---|---|---|
| Plano | Reservar huella y accesos con vencimiento. Mostrar vista previa y causa del rechazo. | Si cambia la revisión, volver a calcular sin descontar inventario. |
| Preparación | Registrar superficie anterior, corte, relleno y transición exterior. | Si afecta agua, vía o parcela vecina, pedir otro emplazamiento o apoyos elevados. |
| Obra | Registrar recibos únicos por entrega. Jugador y NPC utilizan los mismos puestos y acciones. | Liberar puesto y conservar aportes al interrumpir. Repetir un recibo devuelve el resultado anterior. |
| Habilitación | Validar apoyo y salida libre antes de activar colisión y navegación. | Esperar evacuación si el nuevo sólido atraparía a un agente. |
| Demolición | Recalcular el componente conectado a los anclajes retirados. Devolver recursos una vez. | Previsualizar las piezas dependientes y resolver la caída en orden estable. |
| Restauración | Retirar únicamente la contribución de la obra seleccionada y recomponer las capas posteriores. | Ante edición posterior incompatible, conservarla y señalar conflicto. |

Una capa por intervención evita que restaurar el terreno de una casa borre un camino posterior. Conservar el generador original y un registro ordenado de cambios por parcela. Al compactar, preservar las capas aún reversibles. No deducir el terreno anterior únicamente desde el último material.

## 4. Protocolo propuesto

1. Recibir (worldId, opId, actorId, tick, revisiones, plan). Consultar el recibo existente antes de reservar. Rechazar reutilización del mismo opId con otro contenido.
2. Comprobar autorización, coste, geometría, acceso y soporte en una instantánea estable. Preparar los cambios contables junto a las celdas.
3. Persistir lote y recibo como una unidad recuperable. Publicar una revisión por región tocada. Un consumidor tardío descarta resultados si ya existe una revisión más reciente.
4. Cargar última instantánea válida y reproducir operaciones confirmadas posteriores. Si la migración falla, mantener intacta la copia anterior.

## 5. Verificación y proyecciones

```sh
g++ -std=c++20 -O2 tests.cpp -o vado_tests
./vado_tests
./vado_tests comprobacion.save
cmp comprobacion.save example.save
```

El 19 de diciembre, Linux con GCC 14.2 completó 26 comprobaciones en memoria y 28 en la ejecución con archivo. La comparación binaria coincidió. Son dos ejecuciones con pruebas compartidas. Los identificadores Git de Build.hpp y tests.cpp fueron ef9b6168 y ee745a6d respectivamente.

Para la próxima iteración medir 1, 100 y 1 000 ediciones por lote con 0, 10 000 y 100 000 diferencias iniciales. Registrar p50, p95, p99, memoria máxima, bytes de partida y regiones invalidadas tras 30 repeticiones. Comparar cuatro casos antes de cambiar la representación.

| Caso nuevo | Resultado exigido |
|---|---|
| Dos constructores compiten por la misma base | Una reserva y un solo débito. |
| Se pierde la respuesta después de confirmar | El reintento recupera el recibo sin aplicar otra vez. |
| Se derriba una estructura que cruza regiones | Misma lista de caídas tras recargar y al cambiar la cámara. |
| Se restaura junto a una carretera modificada después | Se conserva el camino y su revisión. |

Primero medir la estructura actual. Si la memoria de los mapas domina, comparar páginas dispersas y bloques densos por región. Una página de un byte por celda requiere 4 KiB para 16³ o 32 KiB para 32³, antes de índices, mallas, colisiones y capas reversibles. Las cifras describen un formato hipotético.
