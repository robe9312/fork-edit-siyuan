# BlockEngine — Especificación formal del núcleo de RØHDINN

> **Versión:** 1.0  
> **Estado:** Constitución técnica — Pendiente de congelación hasta validar implementación  
> **Precedencia:** Este documento prevalece sobre cualquier implementación parcial existente.  
> **Ámbito:** Define el contrato del motor de bloques. No prescribe tecnologías, lenguajes ni implementaciones concretas.

---

## 1. Objetivo del BlockEngine

El BlockEngine es el **único responsable de gestionar el documento**. Ninguna otra capa decide comportamiento estructural.

### Qué es

- El intermediario obligatorio entre la UI y el modelo del documento.
- El responsable de todas las operaciones de navegación, inserción, eliminación, movimiento y transformación de bloques.
- La capa que garantiza que cualquier tipo de bloque se comporte según las mismas reglas universales.

### Qué no es

- **No** es un gestor de widgets ni un layout.
- **No** contiene lógica de renderizado.
- **No** conoce la existencia de QML, DOM, HTML ni ningún sistema de presentación.
- **No** implementa la lógica interna de ningún tipo de bloque concreto (p. ej. cómo se edita una celda de tabla).

### Consecuencia fundamental

Todos los bloques —Paragraph, Heading, Table, Database, Calendar, Form, Chart, Button, etc.— pasan por el BlockEngine para cualquier operación que afecte al documento. Ningún bloque implementa navegación, inserción o eliminación por sí mismo.

---

## 2. Principios

### 2.1 El documento es la fuente de verdad

El estado del documento reside en el motor. La UI es una proyección efímera de ese estado. Si la UI se destruye y reconstruye, el documento permanece intacto.

### 2.2 Todo es un bloque

No hay distinciones de primera clase entre tipos de contenido. Un párrafo, una tabla, un calendario, un botón: todos son bloques. Todos ocupan una posición en el árbol del documento. Todos siguen el mismo contrato.

### 2.3 Todo bloque obedece las mismas reglas

Las operaciones de navegación, inserción, eliminación, movimiento, foco y selección son universales. Un bloque puede veto (p. ej. "no me elimines si estoy sucio"), pero la decisión final la toma el motor consultando el contrato del bloque.

### 2.4 La UI nunca decide comportamiento

La UI envía eventos. El motor responde. La UI no decide qué ocurre cuando se pulsa Enter, ni qué bloque recibe el foco, ni si una operación es válida.

### 2.5 Ningún tipo de bloque es especial

El motor no tiene `if tipo == "table"` en ninguna parte. Si un bloque necesita comportamiento diferenciado, lo declara a través de su contrato. El motor lo consulta; no lo adivina.

### 2.6 El motor conoce bloques, no widgets

El motor trabaja con nodos (bloques). No sabe si un bloque se representa como un TextArea, un Canvas o un SVG. La UI decide la representación; el motor decide el comportamiento.

---

## 3. Modelo del documento

### 3.1 Documento

Un documento es un árbol ordenado de bloques. Todo documento tiene exactamente un bloque raíz que actúa como contenedor del resto del árbol.

### 3.2 Árbol de bloques

Los bloques se organizan jerárquicamente. Un bloque puede contener cero o más bloques hijos. El árbol no es necesariamente homogéneo: un bloque Table puede contener bloques Row y Cell; un bloque Column puede contener cualquier tipo.

### 3.3 Relaciones padre/hijo

Cada bloque (excepto la raíz) tiene exactamente un padre. La relación padre/hijo implica contención: el padre es responsable del ciclo de vida de sus hijos.

### 3.4 Orden

Los hijos de un bloque están ordenados secuencialmente. El orden es la única garantía de posición. No existe un sistema de coordenadas independiente.

### 3.5 Posición

La posición de un bloque se define mediante una ruta desde la raíz: una secuencia de índices de hijo. Toda posición es absoluta dentro del documento.

### 3.6 Identidad

Cada bloque tiene un identificador único (UUID) que persiste durante toda la vida del bloque. El identificador es independiente de la posición. El motor garantiza que no existen dos bloques con el mismo identificador en el mismo documento.

### 3.7 Selección

La selección es un conjunto (posiblemente vacío) de identificadores de bloque. No está vinculada al foco. La selección puede cruzarse con la jerarquía (p. ej. seleccionar bloques de distintas ramas).

### 3.8 Cursor

El cursor es un concepto interno de cada bloque. Un bloque de texto tiene una posición de cursor; una tabla tiene una celda activa; un calendario tiene un día seleccionado. El motor no conoce ni interpreta el cursor de ningún bloque. Solo existe un cursor activo en todo el documento; su gestión es responsabilidad exclusiva del bloque que lo contiene.

### 3.9 Foco

El foco indica qué bloque recibe eventos de teclado. Solo existe un bloque con foco. El foco es independiente de la selección (un bloque puede tener foco sin estar seleccionado, y viceversa).

---

## 4. BlockRegistry

El BlockEngine no conoce tipos de bloque. En su lugar, existe un BlockRegistry que mapea identificadores de tipo a fábricas de IBlock.

### 4.1 Responsabilidades del Registry

- Registrar nuevos tipos de bloque en tiempo de ejecución.
- Resolver un identificador de tipo a una fábrica concreta.
- Permitir que cualquier plugin o extensión añada tipos sin modificar el núcleo.

### 4.2 Operaciones del Registry

- **registerType(idTipo, fabrica)**: asocia un identificador de tipo a una fábrica que produce IBlock.
- **resolve(idTipo) → fabrica**: devuelve la fábrica para un tipo dado.
- **tiposDisponibles() → lista de idTipo**: enumera todos los tipos registrados.

### 4.3 Flujo de creación

```
UI solicita crear bloque
        │
        ▼
BlockEngine.createBlock(posición)
        │
        ▼
BlockEngine consulta BlockRegistry
(según contexto, el tipo se conoce)
        │
        ▼
BlockRegistry.resolve("paragraph")
        │
        ▼
Fabrica → nuevo IBlock
        │
        ▼
BlockEngine.inserta en el árbol
```

El motor nunca menciona "paragraph", "table" ni ningún otro tipo concreto. Solo trabaja con el identificador que recibe del Registry.

---

## 5. Contrato del BlockEngine

El BlockEngine expone las siguientes operaciones. Todas son universales: funcionan igual independientemente del tipo de bloque involucrado.

### 5.1 createBlock(posición)

Crea un nuevo bloque en la posición especificada. El tipo se determina por contexto a través del BlockRegistry. Devuelve el identificador del bloque creado.

### 5.2 removeBlock(id)

Elimina el bloque con el identificador dado. Si el bloque tiene hijos, se eliminan recursivamente. El motor consulta al bloque si permite la eliminación (veto).

### 5.3 duplicateBlock(id → id)

Duplica el bloque y su subárbol. El duplicado se inserta inmediatamente después del original.

### 5.4 moveBlock(id, posiciónDestino)

Mueve el bloque (con sus hijos) a otra posición del árbol. Reordena los bloques en la posición de origen y destino.

### 5.5 splitBlock(id, payload → id)

Divide un bloque en dos. El payload contiene información específica del bloque (p. ej. posición del cursor en un Paragraph, celda activa en una Table). El motor no interpreta el payload; lo entrega al bloque. El nuevo bloque se inserta después del original. Si el bloque no soporta división, la operación falla.

### 5.6 mergeBlock(id)

Fusiona el bloque con su siguiente hermano. El contenido combinado reside en el primer bloque; el segundo se elimina.

### 5.7 focusNext() / focusPrevious()

Mueve el foco al bloque siguiente/anterior en un recorrido en profundidad preorden del árbol (primero los hijos, luego los hermanos). Ignora bloques que declaran no aceptar foco.

### 5.8 insertBefore(id) / insertAfter(id)

Crea un nuevo bloque y lo inserta antes o después del bloque de referencia. El tipo se determina por contexto (BlockRegistry).

### 5.9 getNextBlock(id → id) / getPreviousBlock(id → id)

Devuelve el bloque siguiente/anterior en el recorrido en profundidad preorden. No modifica el foco ni la selección.

### 5.10 serialize(documento → representación)

Exporta el documento completo a una representación serializada independiente del formato (JSON, Markdown, binario, etc.). La serialización es responsabilidad del motor; los bloques solo serializan sus datos propios.

### 5.11 deserialize(representación → documento)

Construye el documento completo a partir de una representación serializada.

### 5.12 undo() / redo()

El motor mantiene un historial de operaciones. Cada operación del contrato produce una entrada en el historial. undo revierte la última operación; redo la restaura.

### 5.13 getFocus() / setFocus(id)

Consulta o establece qué bloque tiene el foco.

### 5.14 getSelection() / setSelection(conjunto de ids)

Consulta o establece la selección actual.

### 5.15 validatePosition(posición → booleano)

Verifica si una posición es válida dentro del árbol actual.

### 5.16 getAncestors(id → lista de ids)

Devuelve la cadena de bloques desde la raíz hasta el bloque dado (excluyendo el propio bloque), en orden raíz → destino. Usada por el EventDispatcher para construir las fases de captura y burbujeo. Error si el bloque no existe.

---

## 6. Contrato del bloque

El contrato se divide en dos planos ortogonales: **comportamiento** (IBlock) y **estado** (IBlockData). Esta separación permite que un mismo comportamiento opere sobre distintos almacenamientos, y que un mismo almacenamiento sea manipulado por distintos comportamientos.

---

### 6.1 IBlock — Comportamiento

Define qué hace el bloque. El motor solo interactúa con IBlock. Nunca accede a datos internos del bloque.

#### 6.1.1 Consultas universales

- **id()**: identificador único del bloque (inalterable).
- **tipo()**: identificador del tipo (p. ej. "paragraph", "table").
- **data() → IBlockData**: devuelve el objeto de estado asociado.
- **permiteFoco**: booleano; indica si el bloque puede recibir foco.
- **permiteDivision**: booleano; indica si puede dividirse.
- **permiteFusion**: booleano; indica si puede fusionarse con el siguiente.
- **permiteEliminacion**: booleano; indica si puede eliminarse.
- **permiteDuplicacion**: booleano; indica si puede duplicarse.
- **longitudMinima**: número mínimo de hijos requerido en este nivel.

#### 6.1.2 Métodos de ciclo de vida

- **onCreate()**: inicialización tras la creación.
- **onRemove()**: limpieza antes de la eliminación; puede vetar la operación.
- **onFocusGained()**: el bloque recibe el foco.
- **onFocusLost()**: el bloque pierde el foco.

#### 6.1.3 Métodos de evento

- **puedeRecibirEvento(evento) → booleano**: determina si el bloque puede procesar un evento dado.
- **manejarEvento(evento, fase, callback)**: procesa un evento. `fase` es uno de `"capture"`, `"delivery"`, `"bubble"`. Si requiere una operación del motor, la solicita a través del callback. El callback acepta: `{operacion, bloqueId, payload}` donde payload es opaco para el motor.

La mayoría de los bloques (Paragraph, Heading, etc.) solo responden en fase `"delivery"`; los bloques contenedores (Column, Form) pueden interceptar en `"capture"` (antes de que el evento llegue al hijo) o `"bubble"` (después de que el hijo lo procese). El EventDispatcher gestiona las tres fases; el bloque solo consulta el valor de `fase` si es relevante para su comportamiento.

#### 6.1.4 Reglas de IBlock

1. Ningún bloque modifica el árbol directamente.
2. Ningún bloque mueve el foco directamente.
3. Ningún bloque elimina otro bloque.
4. Toda operación estructural se solicita al motor vía callback.

---

### 6.2 IBlockData — Estado

Define qué almacena el bloque. Es un contenedor pasivo de datos. No contiene lógica de comportamiento.

#### 6.2.1 Responsabilidades

- Almacenar el estado interno del bloque (p. ej. texto, propiedades, referencias).
- Proveer acceso a ese estado para serialización y renderizado.
- Notificar cambios de estado (el motor puede escuchar estas notificaciones para actualizar el historial de undo/redo).

#### 6.2.2 Métodos

- **serialize()**: devuelve el estado en formato serializable.
- **deserialize(data)**: restaura el estado desde datos serializados.
- **onStateChanged**: señal/notificación de que el estado interno ha cambiado.

#### 6.2.3 Notas

- IBlockData no conoce el árbol, el motor ni la UI.
- Un mismo IBlock puede funcionar con distintos IBlockData (p. ej. ParagraphData local, ParagraphData remoto, ParagraphData en memoria).
- Un IBlockData puede ser compartido entre varios IBlock (p. ej. una DatabaseBlock que expone el mismo conjunto de registros con distintos filtros).

---

### 6.3 Relación entre IBlock e IBlockData

```
IBlock (comportamiento)
    │
    ├── consulta: data() → IBlockData
    ├── mutación: manejarEvento() modifica data() internamente
    └── notificación: data().onStateChanged → motor
```

El motor solo conoce IBlock. IBlock conoce su IBlockData. La UI puede consultar IBlockData para renderizar, pero nunca modificarlo directamente.

---

## 7. Flujo de eventos

### 7.1 Dirección

Los eventos viajan siempre **de la UI al motor**. El motor actualiza el modelo, y el modelo notifica a la UI. Nunca al revés.

### 7.2 Recorrido

```
   UI (QML)     DataSyncEngine     Persistence     Sistema
       │              │                │              │
       └──────────────┴────────────────┴──────────────┘
                              │
                              ▼
       Convierte a evento genérico del motor
       (capa de entrada, no interpreta semánticamente)
                              │
                              ▼
     ┌──────────────────────────────────────────┐
     │            EventDispatcher               │
     │                                          │
     │  1. Encola evento (por prioridad)        │
     │  2. Determina bloque destino             │
     │  3. getAncestors(destino) → ruta         │
     │  4. Fase captura: raíz → destino         │
     │     (cada bloque en ruta puede           │
     │      interceptar)                        │
     │  5. Fase delivery: destino.              │
     │     manejarEvento(evento, "delivery",    │
     │     callback)                            │
     │  6. Bloque solicita operación vía        │
     │     callback si procede                  │
     │  7. Fase bubble: destino → raíz          │
     │     (cada bloque en ruta puede           │
     │      interceptar)                        │
     │  8. Ejecuta operación solicitada         │
     │     (si aplica)                          │
     └────────────────────┬─────────────────────┘
                          │
                          ▼
                  ┌──────────────┐
                  │  BlockEngine │
                  │              │
                  │  Árbol       │
                  │  Undo/Redo   │
                  │  Historial   │
                  └──────────────┘
                          │
                          ▼
                  Modelo actualizado
                          │
                          ▼
          UI re-renderiza (Qt signals)
```

### 7.3 Ejemplo: Enter en ParagraphBlock

1. Usuario pulsa Enter en un ParagraphBlock.
2. QML construye el evento `{tipo: "enter", bloqueId: "abc-123"}` y lo envía al EventDispatcher.
3. El EventDispatcher determina el bloque destino y obtiene ancestros via `BlockEngine.getAncestors("abc-123")`.
4. Fase captura: cada ancestro (raíz → padre directo) puede interceptar. Ninguno lo hace.
5. Fase delivery: el EventDispatcher invoca `bloque.manejarEvento(evento, "delivery", callback)`.
6. El bloque procesa el Enter (conoce su posición de cursor internamente) y solicita: `callback({operacion: "splitBlock", bloqueId: "abc-123", payload: {...}})`.
7. Fase bubble: cada ancestro (padre directo → raíz) puede interceptar. Ninguno lo hace.
8. El EventDispatcher ejecuta la operación contra BlockEngine.
9. BlockEngine ejecuta `splitBlock`, actualiza el árbol, emite notificación de modelo.

### 7.4 Ejemplo: ↑ en ParagraphBlock (cursor al inicio)

1. Usuario pulsa ↑ con el cursor en posición 0.
2. QML construye el evento `{tipo: "keyUp", bloqueId: "abc-123"}` y lo envía al EventDispatcher.
3. Fase captura: ancestros pueden interceptar. Ninguno lo hace.
4. Fase delivery: EventDispatcher invoca `bloque.manejarEvento(evento, "delivery", callback)`.
5. El bloque detecta que el cursor está al inicio y solicita: `callback({operacion: "focusPrevious"})`.
6. Si no hay bloque anterior, el EventDispatcher ignora la solicitud.
7. Si hay bloque anterior, el EventDispatcher ejecuta `BlockEngine.focusPrevious()`.

---

## 8. Responsabilidades

| Componente  | Responsable de |
|-------------|----------------|
| **QML / UI** | Renderizar el estado del modelo; capturar eventos de entrada y convertirlos a eventos del motor; no contiene lógica de comportamiento. |
| **BlockEngine** | Gestionar el árbol del documento; ejecutar todas las operaciones estructurales; dirigir eventos al bloque correcto; mantener historial de operaciones (undo/redo); garantizar la integridad del árbol. |
| **IBlock** | Almacenar datos propios del tipo; procesar eventos dirigidos (edición de contenido interno); determinar permisos (puede dividirse, eliminarse, etc.); serializar/deserializar sus datos. |
| **Theme** | Proporcionar tokens de apariencia (colores, medidas, tipografías); no contiene lógica de comportamiento. |
| **Persistence** | Guardar y recuperar documentos serializados; no conoce la estructura interna de los bloques. |
| **History (undo/redo)** | Almacenar y revertir operaciones del motor; es parte del BlockEngine o una capa independiente que lo envuelve. |

---

## 9. Migración del Sprint 1

El Sprint 1 actual contiene lógica que debe trasladarse al motor. Esta sección documenta qué debe migrarse y dónde debe residir finalmente.

### 9.1 Lógica que debe salir de QML

| Lógica actual | Ubicación actual | Destino final |
|---------------|------------------|---------------|
| Navegación ↑↓ entre bloques | `ParagraphBlock.qml` + `DocumentView.qml` | `BlockEngine.focusNext()` / `focusPrevious()` |
| Enter → crear bloque | `DocumentView.qml` (signal handler) | `BlockEngine.splitBlock()` + `createBlock()` |
| Backspace en bloque vacío → eliminar | `DocumentView.qml` (signal handler) | `BlockEngine.removeBlock()` + `focusPrevious()` |
| Creación de página | `Sidebar.qml` (onClicked) | `BlockEngine.createBlock()` en raíz del documento |
| Foco dirigido (targetBlockId) | `DocumentView.qml` + `ParagraphBlock.qml` | `BlockEngine.setFocus()` |
| Scroll dirigido al bloque enfocado | `DocumentView.qml` (positionViewAtIndex) | La UI debe reaccionar al foco, no decidir el scroll |
| Determinar si un bloque es el primero | `BlockModel.cpp` (IsFirstRole) | El motor conoce la posición; la UI solo la consulta |

### 9.2 Lógica existente que debe permanecer en QML

| Lógica | Justificación |
|--------|---------------|
| Captura de teclas (Keys.onPressed) | La UI debe capturar eventos físicos; el motor recibe eventos semánticos |
| Renderizado del bloque | La UI decide cómo se ve un bloque; el motor no tiene opinión estética |
| Animaciones y transiciones | Son puramente visuales |
| Posicionamiento y layout | El layout es responsabilidad de la UI |
| Scroll y viewport | La UI gestiona qué parte del documento es visible |

### 9.3 Estrategia de migración

La migración debe ser progresiva:

1. **Fase 1 (inmediata)**: Definir el contrato IBlock y la interfaz del BlockEngine (este documento).
2. **Fase 2**: Implementar el BlockEngine en C++ con las operaciones que ya se usan (focusNext, focusPrevious, splitBlock, removeBlock, createBlock). Los handlers de QML deben redirigirse al motor en lugar de ejecutar lógica directamente.
3. **Fase 3**: Refactorizar ParagraphBlock para que implemente IBlock y delegue toda navegación/inserción al motor.
4. **Fase 4**: Congelar Sprint 1 y verificar que todas las operaciones del checklist siguen funcionando a través del motor.

---

## 10. Extensibilidad

Esta sección demuestra cómo se añadirían nuevos tipos de bloque sin modificar el BlockEngine.

### 10.1 Heading

1. Crear `HeadingBlock` que implementa `IBlock`.
2. Declarar `permiteDivision: true`, `permiteFoco: true`.
3. En `manejarEvento`, procesar Enter → split, solicitar `splitBlock`.
4. Registrar el tipo en el BlockRegistry como "heading".
5. En la UI, registrar `HeadingRenderer` para el tipo "heading".
6. El motor trata Heading como cualquier otro bloque. Sin cambios en el motor.

### 10.2 Table

1. Crear `TableBlock` que implementa `IBlock`.
2. Declarar `permiteDivision: false`, `permiteFusion: false` (la tabla como unidad no se divide).
3. La tabla contiene hijos Row y Cell como subbloques.
4. En `manejarEvento`, Enter dentro de una celda → edición interna; Tab → `callback({operacion: "focusNext"})`.
5. La UI renderiza la tabla como una cuadrícula.
6. El motor navega entre celdas como entre cualquier bloque, usando el recorrido preorden.

### 10.3 Database

1. Crear `DatabaseBlock` que implementa `IBlock`.
2. Declarar `permiteDivision: false` (la base de datos como unidad no se divide).
3. Administra internamente un conjunto de registros como bloques.
4. La UI renderiza como una vista de tabla o tarjetas.
5. El motor no necesita saber que es una base de datos: solo ve un bloque con hijos.

> **Nota:** DatabaseBlock es la demostración definitiva del principio "el documento es el núcleo; la base de datos es un bloque". No estás construyendo un gestor de bases de datos al que se le añade un editor de documentos. Estás construyendo un motor documental universal donde una base de datos es simplemente otro nodo del árbol que implementa IBlock. Eso cambia completamente la arquitectura y es la idea central que diferencia RØHDINN de herramientas como Notion.

### 10.4 Calendar

1. Crear `CalendarBlock` que implementa `IBlock`.
2. Declarar `permiteDivision: false` (un calendario no se parte en dos).
3. Maneja eventos de navegación interna (día → día).
4. El motor navega hacia/desde el calendario como cualquier bloque.

### 10.5 Form / Chart / Button

Todos siguen el mismo patrón: implementar `IBlock`, registrar el tipo en el BlockRegistry, registrar un renderizador en la UI. El motor nunca necesita modificarse.

### 10.6 Composición

Cualquier bloque puede contener otros bloques como hijos. Un `Column` puede contener `Paragraph`, `Table`, `Calendar`. Un `Form` puede contener `Field`, `Button`, `Paragraph`. La composición es libre porque todos implementan el mismo contrato y todos se resuelven a través del BlockRegistry.

---

## 11. Criterios de congelación

El BlockEngine (y por tanto, el Sprint 1) solo podrá considerarse congelado cuando se cumplan TODAS las condiciones siguientes:

### 11.1 Condiciones del contrato

- [ ] El contrato IBlock está definido y revisado (este documento).
- [ ] Las operaciones del BlockEngine cubren todas las necesidades conocidas de navegación, inserción, eliminación, movimiento y transformación.
- [ ] Se ha verificado que ningún bloque necesita saltarse el motor para operaciones estructurales.

### 11.2 Condiciones de implementación

- [ ] El BlockEngine está implementado en C++ y es el único punto de entrada para operaciones estructurales.
- [ ] ParagraphBlock se ha refactorizado para implementar IBlock y delegar toda navegación/inserción al motor.
- [ ] Los handlers de QML ya no contienen lógica de comportamiento estructural (solo envían eventos al motor).
- [ ] Todas las operaciones del checklist de Sprint 1 funcionan a través del motor.

### 11.3 Condiciones de extensibilidad

- [ ] Se puede añadir un nuevo tipo de bloque (p. ej. Heading) implementando IBlock y registrándolo en el BlockRegistry, sin modificar el BlockEngine.
- [ ] Se puede cambiar el renderizado de cualquier bloque sin afectar al motor.
- [ ] Se puede serializar/deserializar el documento completo sin pérdida de información.

### 11.4 Prueba de fuego

> Cualquier nuevo bloque debe poder añadirse implementando únicamente `IBlock`, sin modificar el BlockEngine.

Si esta condición se cumple, el diseño es correcto. Si no, el contrato del BlockEngine debe revisarse antes de continuar.

---

*Este documento es la constitución técnica de RØHDINN. No debe modificarse sin consenso explícito.*
