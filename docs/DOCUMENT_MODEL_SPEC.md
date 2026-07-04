# DOCUMENT_MODEL_SPEC.md

**RØHDINN — Especificación del modelo de documento**

> **Versión:** 1.0  
> **Estado:** Draft  
> **Precedencia:** Este documento define qué es un documento. Prevalece sobre `BLOCKENGINE_SPEC.md` y cualquier otra especificación.  
> **Ámbito:** Define la estructura, identidad, relaciones y metadatos del documento. No describe manipulación (eso pertenece al BlockEngine) ni persistencia (eso pertenece a `PERSISTENCE_SPEC.md`).

---

## 1. Objetivo

Definir formalmente qué es un documento en RØHDINN, independientemente del motor que lo manipule, del sistema que lo renderice o del medio que lo persista.

El BlockEngine manipula el documento, pero no define qué es.

---

## 2. Principios

### 2.1 El documento es la fuente de verdad

No existe estado duplicado. Toda proyección (UI, exportación, vista impresa) es efímera y derivada del documento.

### 2.2 Todo documento es un árbol

No hay documentos planos. No hay documentos sin estructura. La jerarquía es intrínseca.

### 2.3 Todo nodo tiene identidad propia

La identidad es independiente de la posición, el contenido y el tipo. Un nodo sigue siendo el mismo aunque se mueva, se edite o cambie de tipo.

### 2.4 Las referencias son ciudadanos de primera clase

Un documento puede contener referencias a otros nodos del mismo documento o de documentos distintos. Las referencias son explícitas y navegables.

### 2.5 El modelo no conoce presentación

El modelo de documento no contiene información de layout, estilo, color, tamaño, animación ni ninguna otra propiedad visual.

---

## 3. Estructura del árbol

### 3.1 Nodo raíz

Todo documento tiene exactamente un nodo raíz. El nodo raíz es un bloque contenedor. No tiene contenido propio. No puede eliminarse.

### 3.2 Nodos

Cada nodo del árbol es un bloque. Los bloques son los únicos componentes del árbol. No existe ningún otro tipo de nodo.

### 3.3 Relaciones padre-hijo

Cada nodo (excepto la raíz) tiene exactamente un padre. Un padre puede tener cero o más hijos. La relación padre-hijo implica contención: eliminar un padre elimina a todos sus hijos.

### 3.4 Orden entre hermanos

Los hijos de un nodo están ordenados secuencialmente. El orden es significativo y se mantiene explícitamente. No se deriva de ninguna otra propiedad.

### 3.5 Árbol no homogéneo

Un nodo puede contener hijos de tipos distintos. No existe restricción de homogeneidad en la jerarquía.

---

## 4. Identidad de nodos

### 4.1 UUID

Cada nodo tiene un identificador único universal (UUID) que:
- se asigna en el momento de creación
- nunca cambia durante la vida del nodo
- es único dentro del documento
- es único globalmente (entre documentos)

### 4.2 Inmutabilidad del identificador

El UUID es inmutable. No cambia al mover el nodo, al editarlo, al cambiar su tipo, al exportarlo e importarlo de vuelta.

### 4.3 Reutilización

Cuando un nodo se elimina, su UUID no se reutiliza.

---

## 5. Rutas

### 5.1 Ruta de posición

La posición de un nodo en el árbol se expresa como una secuencia de índices de hijo desde la raíz:

```
/0/2/1
```

Cada segmento es un índice de hijo en el nivel correspondiente.

### 5.2 Ruta semántica (opcional)

Un nodo puede tener una ruta semántica definida por el usuario, independiente de su posición:

```
/Clases/Matemáticas/Alumnos
```

Las rutas semánticas:
- son definidas por el usuario
- no tienen por qué ser únicas
- pueden cambiar sin afectar al árbol
- son un alias de navegación, no una posición

### 5.3 Resolución

La ruta de posición es la única referencia inequívoca a un nodo. La ruta semántica se resuelve al primer nodo que coincida, o a ninguno.

---

## 6. Referencias entre nodos

### 6.1 Referencia directa

Un nodo puede contener una referencia UUID a otro nodo del mismo documento. La referencia es navegable: el motor puede resolver el UUID a su nodo destino.

### 6.2 Referencia entre documentos

Un nodo puede referenciar un nodo de otro documento mediante el par `{documentoId, nodoUUID}`.

### 6.3 Integridad referencial

Cuando se elimina un nodo referenciado:
- la referencia pasa a estado "huérfana"
- el nodo que contiene la referencia puede:
  - ignorarla (referencia muerta)
  - eliminarla automáticamente
  - mostrar un marcador de referencia rota
- la decisión corresponde al bloque, no al motor

### 6.4 Referencias débiles vs. fuertes

Una referencia fuerte impide la eliminación del nodo destino. Una referencia débil no. El tipo de referencia lo define el bloque origen.

---

## 7. Metadatos del documento

### 7.1 Metadatos del documento

Cada documento tiene metadatos a nivel de raíz:

```
id:          UUID del documento
nombre:      string
creado:      timestamp
modificado:  timestamp
version:     entero (incrementa en cada modificación estructural)
etiquetas:   lista de strings
bloqueRaiz:  UUID del nodo raíz
```

### 7.2 Metadatos de nodo

Cada nodo tiene metadatos propios:

```
id:          UUID
tipo:        string (identificador de tipo registrado en BlockRegistry)
creado:      timestamp
modificado:  timestamp
posicion:    ruta de posición (derivada, no almacenada)
etiquetas:   lista de strings (opcional)
bloqueado:   booleano (impide modificaciones)
oculto:      booleano (excluido de navegación)
```

---

## 8. Documentos embebidos

Un nodo puede actuar como contenedor de un subdocumento con su propia raíz independiente.

### 8.1 Subdocumento

Un subdocumento es un árbol completo dentro de un nodo. Tiene su propia raíz, sus propios metadatos y sus propias referencias internas.

### 8.2 Aislamiento

Las referencias dentro de un subdocumento no pueden alcanzar nodos fuera de él, a menos que se declaren explícitamente como referencias entre documentos.

### 8.3 Herencia

Un subdocumento hereda los metadatos del documento padre, pero puede sobrescribirlos.

---

## 9. Namespaces

### 9.1 Definición

Un namespace es un prefijo que agrupa documentos relacionados. No implica una jerarquía de almacenamiento. Es una agrupación lógica.

### 9.2 Formato

Los namespaces usan el formato `dominio.aplicacion.contexto`. Ejemplos:

```
rohdinn.database.alumnos
rohdinn.calendar.2026
usuario.proyecto.notas
```

### 9.3 Resolución

El namespace se utiliza para:
- evitar colisiones de identidad entre documentos
- definir ámbitos de búsqueda
- establecer permisos por grupo

---

## 10. Relaciones entre documentos

### 10.1 Documento independiente

Por defecto, un documento es independiente. No conoce otros documentos.

### 10.2 Documento vinculado

Un documento puede declarar una lista de documentos vinculados. La vinculación es bidireccional: si A vincula a B, B aparece en la lista de vinculados de A.

### 10.3 Documento derivado

Un documento puede declarar que deriva de otro. Un documento derivado:
- hereda la estructura del documento origen en el momento de creación
- no se actualiza automáticamente cuando el origen cambia
- puede tener modificaciones propias que no afectan al origen

---

## 11. Inmutabilidad y versiones

### 11.1 Versión de documento

Cada modificación estructural incrementa la versión del documento. Las modificaciones de contenido (edición de texto, cambio de valor en una celda) NO incrementan la versión estructural.

### 11.2 Instantáneas

Un documento puede congelarse en una instantánea de solo lectura. Una instantánea preserva el árbol completo en un momento dado.

### 11.3 Diferencias

Dos versiones de un documento pueden compararse para generar una lista de cambios estructurales. El formato de diferencias opera a nivel de nodo (añadido, eliminado, movido, modificado).

---

## 12. Relación con el BlockEngine

El BlockEngine es el manipulador del documento. Esta separación implica:

- El documento se puede inspeccionar sin el motor (lectura del árbol).
- El motor no puede violar las reglas del modelo (no puede crear un nodo sin UUID, no puede tener dos raíces, etc.).
- El modelo no depende del motor. Se podría reemplazar el BlockEngine por otro manipulador sin cambiar la estructura del documento.

---

## 13. Criterios de congelación

- [ ] La estructura del árbol (raíz, nodos, padre-hijo, orden) está definida sin ambigüedad.
- [ ] La identidad de nodos (UUID, inmutabilidad, no reutilización) está definida.
- [ ] Las rutas (posición y semántica) están definidas.
- [ ] Las referencias entre nodos (directas, entre documentos, integridad) están definidas.
- [ ] Los metadatos de documento y nodo están definidos.
- [ ] Los documentos embebidos están definidos.
- [ ] Los namespaces están definidos.
- [ ] Las relaciones entre documentos están definidas.
- [ ] La separación entre modelo y motor está explícitamente documentada.
- [ ] Cualquier implementación del BlockEngine puede validarse contra este modelo.
