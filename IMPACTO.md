# Impacto · Cuerpos, obra y custodia

[Obra disponible](OBRA-CORDILLERA.md) · [Demo del motor](https://github.com/blaspinto5/motor-multiplataforma/blob/main/VADO-Impacto.html) · [Regresión](https://github.com/blaspinto5/motor-multiplataforma/blob/main/verificar-impacto.cjs) · [Consecuencias tácticas](https://github.com/blaspinto5/los-sellos-del-vado/blob/main/IMPACTO.md)

## Qué existe en esta revisión

La demo web usa dos escenarios separados. En la batalla hay contacto con el suelo y separación aproximada de cuerpos. En la aldea hay entrega de madera, una cubierta que crece por etapas y trabajadores que pueden interrumpir su tarea. El sistema articulado solo se activa en batalla. El prototipo C++ de construcción conserva sus reglas actuales.

| Elemento | Comportamiento actual | Límite observable |
|---|---|---|
| Suelo | Cada punto consulta floorY y corrige su altura | No resuelve el volumen completo de la pieza |
| Soldado | Pelvis, pecho y cabeza participan en la separación | Un brazo puede penetrar una viga |
| Caja | smash marca la caja rota y genera partículas al recibir un ataque válido | Una proyección contra la caja no calcula daño estructural |
| Cubierta | El total instalado determina la geometría dibujada | Las vigas no forman un grafo físico de apoyo |
| Partida | checkpoint valida el campamento y guarda en almacenamiento local | La batalla carece de guardado y no comparte inventario |

### Control contable reproducible

En la aldea de semilla 998, retirar dos troncos con E en la bandera azul, entregarlos en la naranja y activar la cuadrilla. Interrumpirla con material en tránsito. Recargar en el mismo navegador y ubicación con almacenamiento permitido. Verificar el diario y reanudar hasta terminar.

En cada transición debe cumplirse `stock + built + hand + crew[0] + crew[1] = 12`. Las cantidades son pares, cada transporte admite dos unidades y la obra instalada cuenta como destino final. Estado de ejemplo con tres cargas simultáneas y una instalada, en ese orden de campos, `[4,2,2,2,2]`. Si se devuelve la carga del jugador, el resultado contable esperado sería `[6,2,0,2,2]`. Esta última transición es un vector de diseño. El HTML no ofrece devolución libre.

## Diseño propuesto para impactos sobre piezas

Un objeto que puede bloquear, romper o entregar material necesita un identificador estable. Una astilla decorativa desaparece sin modificar saldos. Usar tres etapas.

1. **Detectar.** Barrer cápsulas simplificadas desde la posición anterior a la actual. Consultar solo piezas cuyas cajas envolventes intersectan la trayectoria. Ordenar contactos por tiempo de impacto y luego por ID estable. Agrupar contactos de varios huesos contra la misma pieza.
2. **Resolver.** Calcular la velocidad relativa de aproximación normal. Para un obstáculo fijo y masa de 80 kg a 7 m/s perpendiculares hay 1.960 J disponibles. A 7 m/s tangenciales y sin aproximación, la contribución normal es cero. Son ejemplos de cálculo. La demo usa umbrales de velocidad y carece de masa por cuerpo.
3. **Confirmar.** Validar revisión del elemento y del entorno. En una sola operación registrar daño, cambio de apoyo, salvamento autorizado y recibo. Descontar del presupuesto la energía absorbida antes de evaluar el siguiente contacto. Repetir el identificador con la misma carga devuelve el recibo existente.

El contacto debe incluir mundo, tick, ataque, cuerpo, pieza, revisión esperada, posición local, normal y velocidad relativa. El receptor de construcción controla resistencia, rotura y propiedad del salvamento. La capa visual consume el resultado para generar polvo o fragmentos.

### Caída de un operario

La primera versión debería conservar la carga durante un tropiezo leve. En una muerte confirmada debe pasar al suelo en la misma operación, preservando propietario y reserva. El esquema actual no representa lotes en el suelo. Antes de habilitar esa función hay que ampliar y versionar el guardado.

| Paso propuesto | Depósito | Instalado | Jugador | Inés | Tomás | Suelo |
|---|---:|---:|---:|---:|---:|---:|
| Transporte | 6 | 2 | 0 | 2 | 2 | 0 |
| Caída y liberación | 6 | 2 | 0 | 0 | 2 | 2 |
| Recogida del jugador | 6 | 2 | 2 | 0 | 2 | 0 |
| Entrega | 6 | 4 | 0 | 0 | 2 | 0 |

Al migrar una partida válida anterior, inicializar suelo a cero. Preservar la copia previa hasta comprobar una recarga completa. Separar la madera recuperada de otras construcciones para impedir que aparezca de nuevo como suministro del puente.

### Invalidación y aceptación pendientes

- Una tabla quebrada modifica la ocupación y bloquea la ruta peligrosa en el tick de confirmación. Recalcular apoyo solo en el componente afectado. Una tarea antigua con revisión anterior debe descartarse.
- Si el apoyo cruza regiones, actualizar ambas o rechazar todo. El render puede tardar en rehacerse. La colisión de seguridad debe seguir vigente.
- Lanzar el mismo cuerpo contra caja y piedra con idéntica velocidad. Comparar material, recibo, desplazamiento y energía restante. Verificar que los contactos de pecho y pelvis no dupliquen un único impacto.
- Recargar cada fila del ejercicio, repetir la operación y verificar doce unidades. Una orden de entrega posterior a la muerte debe fallar por custodia.
- Restaurar terreno bajo una fundación ocupada requiere revalidar apoyo y acceso. Rechazar si deja una estructura suspendida.

Estos criterios son trabajo de integración. La regresión web actual comprueba la obra original y los cuerpos en escenarios independientes.
