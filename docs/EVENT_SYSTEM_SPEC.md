# EVENT_SYSTEM_SPEC.md

**RØHDINN — Especificación del sistema de eventos**

> **Versión:** 1.0  
> **Estado:** Draft  
> **Precedencia:** Complementa `BLOCKENGINE_SPEC.md`. Define cómo viajan los eventos, independientemente del motor.  
> **Ámbito:** Define el ciclo de vida, el enrutamiento y las reglas de los eventos. No define qué eventos existen (eso pertenece a cada bloque o al BlockEngine).

---

## 1. Objetivo

Establecer un sistema de eventos único y predecible que gobierne toda la comunicación entre la UI, el BlockEngine y los bloques.

Cualquier interacción —teclado, ratón, programática, interna— debe expresarse como un evento que sigue las mismas reglas.

---

## 2. Principios

### 2.1 Todo es un evento

No existe comunicación directa entre componentes. Toda interacción se modela como un evento. Esto incluye:
- pulsaciones de teclado
- clics de ratón
- cambios de estado internos
- notificaciones del sistema
- operaciones del motor

### 2.2 Bus de eventos — unidireccional

Los eventos de entrada (usuario, sistema, DataSyncEngine, Persistence) viajan siempre **hacia el motor**. El motor nunca inyecta eventos en el bus. El motor actualiza el modelo; la UI reacciona al modelo.

### 2.3 Notificaciones de modelo — canal separado

Las notificaciones de cambio de estado (modelo actualizado, bloque creado/eliminado, estructura modificada) viajan del **motor hacia la UI** a través del sistema de señales de Qt (`Q_PROPERTY NOTIFY`, `Q_SIGNAL`), **no** a través del bus de eventos del EventDispatcher.

La existencia de dos canales es explícita e intencional:
- **Bus de eventos** (EventDispatcher): unidireccional, entrada → motor, con cola, prioridad y fases.
- **Notificaciones de modelo** (Qt signals): motor → UI, sin cola ni prioridad (la notificación es inmediata).

### 2.4 El emisor no decide el receptor

Un evento se lanza al sistema. El `EventDispatcher` determina qué componentes lo reciben. El emisor no conoce ni elige los receptores.

### 2.5 Un evento tiene un solo flujo

No existen rutas alternativas para el mismo tipo de evento. Si hay dos formas de que un evento llegue a un bloque, el diseño está mal.

---

## 3. Ciclo de vida de un evento

### 3.1 Creación

Un evento se crea cuando ocurre una interacción. Todo evento tiene:

```
id:           UUID del evento
tipo:         identificador del tipo de evento
origen:       componente que lo generó
destino:      bloque destino (opcional, puede determinarse por contexto)
datos:        payload específico del evento
timestamp:    momento de creación
cancelado:    booleano (inicia false)
detenido:     booleano (inicia false)
prioridad:    entero (mayor = más prioritario)
```

### 3.2 Enrutamiento

El `EventDispatcher` recibe el evento y determina su recorrido según el tipo de evento:
- eventos dirigidos: se envían a un bloque específico
- eventos de difusión: se envían a todos los bloques suscritos
- eventos de sistema: se envían a componentes internos del motor

### 3.3 Fases

Cada evento atraviesa hasta tres fases:

1. **Captura**: el evento viaja desde la raíz hacia el bloque destino. Cada bloque en la ruta puede interceptarlo.
2. **Entrega**: el evento llega al bloque destino y se procesa.
3. **Burbujeo**: el evento viaja desde el bloque destino hacia la raíz. Cada bloque en la ruta puede interceptarlo.

### 3.4 Cancelación

Un evento puede cancelarse en cualquier fase. Una vez cancelado:
- las fases restantes no se ejecutan
- el evento se marca como `cancelado`
- los componentes que ya lo procesaron no se notifican de la cancelación

### 3.5 Detención

Un evento puede detenerse (marcar como `detenido`). A diferencia de la cancelación:
- la detención solo afecta a la fase actual
- las fases posteriores continúan
- un evento detenido en captura aún se entrega al destino
- un evento detenido en burbujeo simplemente deja de burbujear

---

## 4. Tipos de eventos

### 4.1 Eventos de usuario

Originados por interacción física del usuario. Ejemplos:

```
keyDown
keyUp
mouseClick
mouseDoubleClick
mouseDrag
touchStart
touchEnd
scroll
gesture
```

### 4.2 Eventos de bloque

Originados por un bloque. Ejemplos:

```
contentChanged
focusGained
focusLost
selectionChanged
stateChanged
```

### 4.3 Eventos del BlockEngine

Originados por el motor como consecuencia de una operación. Son **eventos internos**: circulan dentro de la capa del motor para coordinar componentes (p. ej. notificar al historial de undo/redo, invalidar cachés). **No se envían a la UI a través del bus de eventos.** La UI recibe los cambios de estado exclusivamente a través de notificaciones de modelo (`Q_PROPERTY NOTIFY`, `Q_SIGNAL`).

Ejemplos:

```
blockCreated
blockRemoved
blockMoved
blockSplit
blockMerged
focusChanged
selectionChanged
undoPerformed
redoPerformed
structureChanged
```

### 4.4 Eventos del sistema

Originados por infraestructura. Ejemplos:

```
documentLoaded
documentSaved
documentClosed
syncStarted
syncCompleted
syncConflict
error
warning
```

### 4.5 Eventos de sincronización

Originados por `DataSyncEngine`. Ejemplos:

```
datasetLoaded
planBuilt
planConfirmed
syncApplied
syncRolledBack
conflictDetected
```

---

## 5. Prioridad de eventos

La prioridad determina el orden de procesamiento cuando múltiples eventos están en cola.

| Prioridad | Rango | Ejemplos |
|-----------|-------|----------|
| Crítica | 100 | eventos de sistema, error, shutdown |
| Alta | 75 | eventos de usuario (teclado, clic) |
| Normal | 50 | eventos de bloque y motor |
| Baja | 25 | notificaciones, eventos de sincronización |
| Background | 0 | eventos de logging, telemetría |

Los eventos de mayor prioridad se procesan antes que los de menor prioridad. A igual prioridad, se procesan en orden FIFO.

---

## 6. EventDispatcher

### 6.1 Responsabilidades

- Recibir todos los eventos del sistema.
- Mantener la cola de eventos ordenada por prioridad.
- Enrutar cada evento a los componentes adecuados.
- Gestionar el ciclo de vida (captura, entrega, burbujeo).
- Notificar cancelaciones.

### 6.2 Operaciones

```
postEvent(evento)
    → Añade el evento a la cola.

dispatch()
    → Procesa el siguiente evento de la cola.

dispatchAll()
    → Procesa todos los eventos pendientes.

cancelEvent(eventoId)
    → Cancela un evento pendiente o en curso.

flush(tipo)
    → Elimina todos los eventos pendientes de un tipo dado.
```

### 6.3 Suscripción

Los componentes pueden suscribirse a eventos:

```
subscribe(componente, tipoEvento, filtroOpcional)
unsubscribe(componente, tipoEvento)
```

Un componente suscrito recibe el evento durante la fase de burbujeo (a menos que especifique `fase: captura`).

### 6.4 Relación EventDispatcher ↔ BlockEngine

El EventDispatcher envuelve al BlockEngine. No son el mismo componente. Sus responsabilidades están separadas:

| Aspecto | EventDispatcher | BlockEngine |
|---------|----------------|-------------|
| Entrada | Recibe eventos de cualquier origen (UI, DataSyncEngine, Persistence, sistema) | Solo recibe llamadas del EventDispatcher |
| Cola | Mantiene cola ordenada por prioridad | No tiene cola |
| Enrutamiento | Determina bloque destino y ruta de ancestros | Expone `getAncestors(id)` para que el Dispatcher construya la ruta |
| Fases | Gestiona captura → delivery → burbujeo | No conoce fases |
| Ejecución | Invoca `manejarEvento()` en el bloque destino | Ejecuta la operación solicitada vía callback |
| Árbol | No conoce el árbol directamente | Es el único propietario del árbol |

#### 6.4.1 Cadena de llamadas

```
Origen (UI/sistema/sync)
    │
    ▼
EventDispatcher.postEvent(evento)
    │
    ▼
EventDispatcher.dispatch()
    ├── BlockEngine.getAncestors(destino)
    ├── Fase captura (ancestros)
    ├── destino.manejarEvento(evento, "delivery", callback)
    ├── Fase bubble (ancestros)
    └── callback → BlockEngine.ejecutaOperacion()
```

#### 6.4.2 El BlockEngine no conoce al EventDispatcher

El BlockEngine es ajeno al sistema de eventos. Expone `getAncestors()` como operación del contrato, pero no sabe que el EventDispatcher lo usa para construir rutas de captura/burbujeo. Esto garantiza que el motor pueda probarse y validarse independientemente del sistema de eventos.

#### 6.4.3 Orígenes del EventDispatcher

No solo la UI genera eventos. Cualquier componente puede postear eventos al EventDispatcher siempre que:
- el evento tenga un tipo definido en la categorización de §4
- el evento tenga una prioridad asignada
- el componente no acceda directamente al BlockEngine sin pasar por el Dispatcher

Esto incluye:
- `DataSyncEngine` (eventos de sincronización, prioridad Baja)
- `Persistence` (eventos de guardado/carga, prioridad Normal)
- Componentes internos del motor (eventos del sistema, prioridad Crítica)

---

## 7. Burbujeo y captura

### 7.1 Captura

Durante la fase de captura, el evento viaja desde la raíz del documento hacia el bloque destino. Cada bloque en el camino puede:
- ignorar el evento (continúa)
- interrumpir la captura (no se entrega al destino)
- modificar el evento (añadir datos, cambiar prioridad)

### 7.2 Entrega

El evento se entrega al bloque destino. El bloque procesa el evento mediante `manejarEvento(evento, callback)` según el contrato IBlock.

### 7.3 Burbujeo

Durante el burbujeo, el evento viaja desde el bloque destino hacia la raíz. Cada bloque en el camino puede:
- ignorar el evento (continúa)
- detener el burbujeo
- responder al evento

### 7.4 Ejemplo

```
Usuario pulsa ↑ en un ParagraphBlock anidado dentro de un ColumnBlock.

Captura:
    Documento (raíz) → ColumnBlock → ParagraphBlock

Entrega:
    ParagraphBlock.manejarEvento(evento, callback)
    → detecta cursor al inicio
    → solicita callback({operacion: "focusPrevious"})

Burbujeo:
    ParagraphBlock → ColumnBlock → Documento (raíz)
    → si ColumnBlock tiene un handler para ↑, lo procesa
    → si no, el evento se extingue
```

---

## 8. Eventos del sistema vs. eventos de usuario

### 8.1 Eventos de usuario

- Se generan en la capa de UI (QML).
- Se convierten a eventos del sistema mediante un adaptador.
- Tienen prioridad Alta.
- Son dirigidos (tienen un bloque destino explícito o determinable).

### 8.2 Eventos del sistema

- Se generan internamente (motor, persistencia, sincronización).
- Pueden ser dirigidos o de difusión.
- Tienen prioridad variable según su naturaleza.

Regla: los eventos de sistema nunca pueden generar eventos de usuario. Los eventos de usuario pueden generar eventos de sistema (como consecuencia).

---

## 9. Cancelación de eventos

### 9.1 Cancelación explícita

Cualquier componente puede cancelar un evento llamando `evento.cancelar()` durante la captura o el burbujeo.

### 9.2 Cancelación implícita

Un evento se cancela automáticamente si:
- el bloque destino ha sido eliminado
- el documento ha sido cerrado
- se ha producido un error no recuperable

### 9.3 Efectos de la cancelación

Un evento cancelado:
- no se entrega al destino
- no burbujea
- se marca como cancelado
- se notifica al emisor original (si está suscrito)

---

## 10. Cola de eventos

### 10.1 Estructura

La cola de eventos es única en el sistema. Todos los eventos pasan por ella, independientemente de su tipo o prioridad.

### 10.2 Ordenamiento

La cola se mantiene ordenada por:
1. prioridad (mayor primero)
2. timestamp (FIFO dentro de la misma prioridad)

### 10.3 Procesamiento

El `EventDispatcher` procesa la cola en un bucle:
1. tomar el evento de mayor prioridad
2. ejecutar su ciclo de vida completo (captura → entrega → burbujeo)
3. pasar al siguiente evento

### 10.4 Eventos síncronos vs. asíncronos

Los eventos de usuario se procesan de forma síncrona (se entregan inmediatamente después de la captura). Los eventos de sistema pueden ser asíncronos (se encolan y procesan en el siguiente ciclo).

---

## 11. Relación con IBlock

El contrato IBlock (`BLOCKENGINE_SPEC.md §6.1`) define dos métodos relacionados con eventos:

- `puedeRecibirEvento(evento) → booleano`: el bloque consulta si procesa el evento.
- `manejarEvento(evento, callback)`: el bloque procesa el evento y solicita operaciones al motor mediante el callback.

El sistema de eventos entrega el evento al bloque, pero el bloque nunca enruta, cancela ni propaga eventos. Esa responsabilidad es exclusiva del `EventDispatcher`.

---

## 12. Relación con la UI

La UI (QML) captura eventos físicos (teclado, ratón, gestos) y los convierte a eventos del bus. Es el principal productor de eventos, pero **no es el único**. Otros orígenes válidos son `DataSyncEngine`, `Persistence` y los componentes internos del sistema (ver §6.4).

### 12.1 Entrada (UI → bus)

La UI inyecta eventos al EventDispatcher mediante `postEvent()`. No existe ningún otro canal de entrada al bus de eventos.

### 12.2 Salida (modelo → UI)

La UI **no** lee el bus de eventos para conocer el estado del documento. La UI se suscribe a **notificaciones de modelo del motor** vía el sistema de señales de Qt (`Q_PROPERTY NOTIFY`, `Q_SIGNAL`). Estas notificaciones:
- son inmediatas (no pasan por la cola del EventDispatcher)
- no tienen prioridad
- pueden tener un valor de payload asociado
- pueden ser escuchadas por cualquier ventana o componente QML

### 12.3 Limitación explícita

La UI nunca toma decisiones de comportamiento en respuesta a notificaciones de modelo. Las notificaciones son exclusivamente para actualizar la presentación (p. ej. re-renderizar un bloque que cambió). Toda decisión de comportamiento viaja en dirección contraria: la UI envía un evento al bus; el bloque (a través del Dispatcher y el motor) toma la decisión.

### 12.4 Anatomía de una actualización visible

```
Modelo cambia (BlockEngine.updateContent)
    │
    ▼
Qt signal emitido (Q_PROPERTY NOTIFY)
    │
    ▼
QML binding se reevalúa
    │
    ▼
Render se actualiza
```

Este flujo **no** atraviesa el EventDispatcher. La mezcla de canales es deliberada: el bus de eventos es para entrada; las notificaciones Qt son para observación del estado.

---

## 13. Criterios de congelación

- [ ] El ciclo de vida del evento (creación, enrutamiento, fases, cancelación) está definido.
- [ ] Los tipos de eventos (usuario, bloque, motor, sistema, sincronización) están categorizados.
- [ ] La prioridad de eventos está definida con rangos y ejemplos.
- [ ] El EventDispatcher tiene responsabilidades y operaciones definidas.
- [ ] Las fases de captura, entrega y burbujeo están definidas con ejemplos.
- [ ] La cancelación y detención están definidas y diferenciadas.
- [ ] La cola de eventos y su ordenamiento están definidos.
- [ ] La relación con IBlock está documentada: el bloque recibe eventos pero no los enruta.
- [ ] La relación con la UI está documentada con la separación entre bus (entrada) y notificaciones Qt (observación).
- [ ] La separación entre canal de entrada (bus, unidireccional hacia el motor) y canal de notificación (Qt signals, motor → UI) está explícitamente definida.
- [ ] Puede añadirse un nuevo tipo de evento sin modificar el sistema de enrutamiento.
- [ ] Puede añadirse un nuevo origen de eventos (DataSyncEngine, Persistence, sistema) sin modificar la UI.
- [ ] La relación EventDispatcher ↔ BlockEngine está definida con responsabilidades separadas y la existencia de `getAncestors()` como única operación compartida.
