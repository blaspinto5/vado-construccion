# Cordillera · Obra del puente

[Demo en el repositorio del motor](https://github.com/blaspinto5/motor-multiplataforma/blob/main/cordillera.html) · [Pruebas en Node](https://github.com/blaspinto5/motor-multiplataforma/blob/main/verificar-cordillera.cjs) · [Memoria y batalla](https://github.com/blaspinto5/los-sellos-del-vado/blob/main/CORDILLERA.md)

## Qué se puede construir

El puente ya tiene tablero, barandas y acceso. La intervención añade una cubierta a dos aguas sobre el tramo frente a la fortaleza. El objetivo permite evaluar reparto de materiales, interrupciones y reconstrucción visual en el laboratorio web. La cubierta se dibuja en cada fotograma a partir del total instalado. Sus vigas son visuales y quedan fuera del cálculo de colisión, apoyo, iluminación estática y navegación.

Al abrir el HTML descargado en Chrome, elige **Empezar en el puente**. Acércate a la bandera azul y pulsa E. Avanza hacia la bandera naranja y vuelve a pulsar E. Puedes completar seis viajes o pulsar **Cuadrilla** y compartir el trabajo con Inés y Tomás. Si guardas la última carga, la obra espera tu entrega. La tala libre del resto de la aldea usa un contador independiente.

## Estado de la obra

El almacén está en Z = 44 m y la obra en Z = 30 m. La zona de interacción del jugador exige |X| < 2,2 m y una distancia longitudinal menor de 2,3 m al destino. Los dos trabajadores recorren carriles de X = ±0,83 m a 1,85 m/s. La puerta está al norte de la obra. No hace falta abrirla para instalar materiales.

| Material instalado | Cambio visible |
|---:|---|
| 0 | Dos banderas y acopio |
| 2, 4, 6 | Un par adicional de pilares por entrega |
| 8 | Vigas longitudinales |
| 10 | Cinco pares de cabios |
| 12 | Dos faldones de tejas |

## Conservación y exclusión

En cada transición se verifica la igualdad siguiente.

    stock + hand + crew[0] + crew[1] + built = 12

Cada portador tiene capacidad de dos unidades. Las cantidades son enteras, pares y no negativas. Al recoger, el agente transfiere inmediatamente dos unidades del depósito a su carga. Al entregar, la carga pasa a instalado. El bucle procesa eventos de JS y trabajadores en serie. Si queda un único par, el primero que lo toma deja el depósito en cero. La segunda recogida vuelve a comprobar el saldo. No hay concurrencia de red en este laboratorio.

Pausar conserva posiciones y cargas. Un golpe al trabajador activa una espera de seis segundos de trabajo, además de la reacción física. Con el paso cerrado desde el plano, el trabajador que debe cruzar se detiene cerca de Z = 37. La ruta se reanuda al abrir. No hay un vado alternativo en esta escena. El plano reconstruye la representación de trabajadores desde el último estado de recorrido.

## Persistencia y recuperación

La clave local cordillera1:SEMILLA guarda una instantánea JSON. Se escribe al registrar un acontecimiento, cada 240 pasos de la aldea y al salir de la página. El validador comprueba el saldo, capacidades básicas y forma parcial del estado. Si el navegador no permite almacenamiento, el diario lo indica. No usar dos pestañas para editar la misma semilla, ya que prevalece la última escritura. Una nueva semilla separa el progreso. Los datos del archivo local pueden depender de su ubicación y del perfil del navegador.

El registro de ocho noticias es informativo. No constituye un diario transaccional. La posición del jugador se reinicia al entrar, aunque su carga permanece. El puente abierto o cerrado, daños pasajeros, cajas y puertas no se recuperan. Calles y relieve tienen almacenamiento independiente.

## Prueba reproducible

En una copia del motor ejecuta `node verificar-cordillera.cjs`. La prueba de semilla 998 hace una entrega manual, activa la cuadrilla y bloquea el cruce durante diez segundos simulados. Debe haber dos instalados y dos en manos de cada trabajador. Se lee la instantánea serializada, se reabre el paso y se avanza un minuto. El resultado exigido es doce instalados y cero en depósito. La prueba recarga el objeto dentro del proceso. Falta repetir con cierre abrupto en dispositivos físicos.

## Puente hacia C++20

Build.hpp sigue siendo el laboratorio independiente de construcción. Para integrar la obra habría que representar cada par de pilares y cada tramo de cubierta mediante un plano de piezas con identificadores estables. La confirmación debe validar apoyo, reservas, revisión de las regiones y recibo de la operación en una sola transacción. Reintentar una entrega confirmada debe devolver el recibo dentro del horizonte admitido. Una secuencia compactada sin recibo se rechaza. Si se cancela la obra, se devuelve solo el material aún bajo custodia y se contabiliza por separado el salvamento de las piezas instaladas.

El próximo ensayo debe interrumpir la obra entre la recogida y la llegada, descargar ambas regiones y reanudar sin materializar dos veces al trabajador. El escenario histórico de seis troncos instalados y seis almacenados permanece separado de esta variante de cubierta completa.
