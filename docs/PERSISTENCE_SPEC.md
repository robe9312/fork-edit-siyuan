# PERSISTENCE_SPEC.md

**RØHDINN — Especificación del sistema de persistencia**

> **Versión:** 1.0  
> **Estado:** Draft  
> **Precedencia:** Complementa `DOCUMENT_MODEL_SPEC.md` y `BLOCKENGINE_SPEC.md`. Define cómo se guarda y recupera un documento, independientemente del medio.  
> **Ámbito:** Define la API de persistencia. No prescribe tecnologías concretas (SQLite, PostgreSQL, etc. son implementaciones).

---

## 1. Objetivo

Permitir que un documento se guarde y recupere a través de una API abstracta, independiente del medio de almacenamiento.

La persistencia nunca modifica la estructura del documento. Solo lo serializa, almacena, recupera y deserializa.

---

## 2. Principios

### 2.1 El documento es la unidad de persistencia

Se guardan y recuperan documentos completos. No existen operaciones de persistencia a nivel de bloque individual.

### 2.2 El medio de almacenamiento es intercambiable

SQLite, PostgreSQL, sistema de archivos, almacenamiento en la nube: todos implementan la misma API de persistencia. El motor no sabe cuál está en uso.

### 2.3 La serialización es responsabilidad del motor

El motor (BlockEngine) serializa el documento. La persistencia solo almacena y recupera el resultado serializado.

### 2.4 La integridad es responsabilidad de la persistencia

El sistema de persistencia garantiza que un documento almacenado puede recuperarse íntegramente. Si el medio falla, la persistencia debe detectarlo y notificarlo.

---

## 3. API de persistencia

### 3.1 Operaciones

```
save(documentoId) → resultado
    → Serializa el documento y lo almacena.
    → Devuelve éxito o error con descripción.

load(documentoId) → documento
    → Recupera y deserializa un documento.
    → Devuelve el documento o error.

delete(documentoId) → resultado
    → Elimina un documento del almacenamiento.

list() → lista de documentos
    → Devuelve los identificadores y metadatos básicos
      de todos los documentos almacenados.

exists(documentoId) → booleano
    → Verifica si un documento existe en el almacenamiento.

getMetadata(documentoId) → metadatos
    → Devuelve los metadatos del documento sin cargar su contenido.

getVersion(documentoId) → entero
    → Devuelve la versión actual del documento almacenado.
```

### 3.2 Operaciones transaccionales

```
beginTransaction()
commit()
rollback()
```

Todas las operaciones de escritura deben ejecutarse dentro de una transacción. Si una operación falla, la transacción se revierte y el documento permanece en su estado anterior.

### 3.3 Operaciones de migración

```
export(documentoId, formato) → archivo
    → Exporta un documento a un formato externo (Markdown, JSON, etc.).
    → No modifica el almacenamiento interno.

import(archivo, formato) → documentoId
    → Importa un archivo externo como un nuevo documento.
    → El archivo origen no se modifica.
```

---

## 4. Ciclo de guardado

```
Documento modificado
    │
    ▼
BlockEngine.serialize()
    │
    ▼
Representación serializada
    │
    ▼
Persistence.save(documentoId, representación)
    │
    ▼
Medio de almacenamiento
```

El guardado puede ser:
- **Automático**: tras cada operación del BlockEngine (con throttle configurable).
- **Manual**: por solicitud explícita del usuario.
- **Al cerrar**: antes de destruir el documento en memoria.

---

## 5. Ciclo de carga

```
Usuario abre documento
    │
    ▼
Persistence.load(documentoId)
    │
    ▼
Representación serializada
    │
    ▼
BlockEngine.deserialize(representación)
    │
    ▼
Documento en memoria
```

---

## 6. Serialización

### 6.1 Formato interno

El formato de serialización interno es JSON. Cada bloque implementa `serialize()` y `deserialize(data)` según el contrato IBlock (`BLOCKENGINE_SPEC.md §6.2.2`).

### 6.2 Estructura del documento serializado

```json
{
  "version": 1,
  "documento": {
    "id": "uuid",
    "nombre": "string",
    "creado": "timestamp",
    "modificado": "timestamp",
    "etiquetas": ["string"],
    "raiz": { ... }
  },
  "bloques": {
    "uuid-1": { "tipo": "paragraph", "data": { ... } },
    "uuid-2": { "tipo": "database", "data": { ... } }
  },
  "arbol": {
    "raizId": "uuid-raiz",
    "hijos": [
      { "id": "uuid-1", "hijos": [] },
      {
        "id": "uuid-2",
        "hijos": [
          { "id": "uuid-3", "hijos": [] }
        ]
      }
    ]
  }
}
```

### 6.3 Separación de datos y estructura

Los datos de cada bloque se almacenan en un mapa plano (`bloques`), separado de la estructura del árbol (`arbol`). Esto permite:
- acceder a cualquier bloque por UUID sin recorrer el árbol
- modificar la estructura del árbol sin tocar los datos de los bloques
- paralelizar la deserialización de bloques

---

## 7. Implementaciones

### 7.1 SQLite (implementación por defecto)

- Cada documento se almacena en una fila de la tabla `documentos`.
- Los documentos serializados se guardan en una columna BLOB o TEXT.
- Los metadatos se guardan en columnas indexadas para búsqueda rápida.
- Soporta transacciones ACID.

### 7.2 Sistema de archivos

- Cada documento es un archivo `.rohdinn` en el sistema de archivos.
- Los metadatos se guardan en un archivo índice separado.
- No soporta transacciones (el sistema de archivos no las garantiza).

### 7.3 Almacenamiento remoto

- API REST para guardar y recuperar documentos.
- Autenticación y cifrado en tránsito.
- Caché local para operación offline con sincronización diferida.

---

## 8. Migración y versiones

### 8.1 Versionado del formato

El formato de serialización tiene un número de versión. Los documentos se migran al abrirlos si su versión es anterior a la versión actual del motor.

### 8.2 Estrategia de migración

1. Se lee el documento con su versión original.
2. Se aplican transformaciones secuenciales hasta alcanzar la versión actual.
3. Cada transformación es una función pura: `versión N → versión N+1`.
4. Si la migración falla, el documento original no se modifica.

### 8.3 Compatibilidad hacia atrás

El motor puede leer documentos de hasta 3 versiones anteriores. No hay garantía para versiones más antiguas.

---

## 9. Copias de seguridad

### 9.1 Instantáneas

La persistencia puede crear instantáneas del estado actual de todos los documentos. Una instantánea es una copia completa del almacenamiento en un momento dado.

### 9.2 Recuperación

Ante un fallo, la persistencia puede restaurar la instantánea más reciente. Si no hay instantáneas, se recupera el último estado consistente conocido.

### 9.3 Integridad

Antes de cada guardado, la persistencia verifica la integridad del documento serializado (checksum). Si el checksum no coincide, el guardado falla y se notifica al usuario.

---

## 10. Relación con el DocumentModel

La persistencia almacena documentos según `DOCUMENT_MODEL_SPEC.md`. No conoce la estructura interna de los bloques. Solo almacena el árbol serializado que el BlockEngine produce.

---

## 11. Relación con el BlockEngine

La serialización y deserialización son responsabilidad del BlockEngine. La persistencia solo recibe y entrega representaciones serializadas.

Flujo de guardado:

```
BlockEngine.serialize() → string JSON
Persistence.save(id, string)
```

Flujo de carga:

```
Persistence.load(id) → string JSON
BlockEngine.deserialize(string)
```

---

## 12. Criterios de congelación

- [ ] La API de persistencia (save, load, delete, list, exists, getMetadata, getVersion) está definida.
- [ ] Las operaciones transaccionales (begin, commit, rollback) están definidas.
- [ ] El ciclo de guardado y carga están definidos.
- [ ] El formato de serialización está definido con separación de datos y estructura.
- [ ] La estrategia de migración de versiones está definida.
- [ ] SQLite está identificado como implementación por defecto.
- [ ] La relación con DocumentModel está documentada.
- [ ] La relación con BlockEngine está documentada (serialización/deserialización).
- [ ] Puede añadirse un nuevo backend de almacenamiento sin modificar el motor.
