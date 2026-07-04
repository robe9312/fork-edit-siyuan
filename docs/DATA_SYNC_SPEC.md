# DATA_SYNC_SPEC.md

**RØHDINN — Especificación del motor de sincronización de datos**

> **Versión:** 1.0  
> **Estado:** Draft  
> **Precedencia:** Complementa `BLOCKENGINE_SPEC.md`  
> **Ámbito:** Define cómo `DatabaseBlock` intercambia datos con orígenes externos sin violar la arquitectura del BlockEngine.

---

## 1. Objetivo

Permitir que un `DatabaseBlock` pueda actualizar parcial o totalmente su contenido desde un origen externo sin perder la estructura del documento.

La sincronización debe permitir importar datos nuevos, actualizar registros existentes y, opcionalmente, eliminar registros obsoletos.

La sincronización nunca modifica el documento directamente. Toda modificación pasa por el BlockEngine.

---

## 2. Principio fundamental

El documento continúa siendo el propietario de los datos. Excel, CSV, Google Sheets o cualquier otro sistema únicamente actúan como origen temporal de información. Nunca existe una dependencia permanente del formato externo.

```
Excel
     │
     ▼
DataSyncEngine
     │
     ▼
BlockEngine
     │
     ▼
DatabaseBlock
```

---

## 3. Integración con la arquitectura existente

La arquitectura queda:

```
Documento
    │
BlockEngine
    │
DatabaseBlock
    │
DataSyncEngine
    │
DataConnector
    │
Excel / CSV / ODS / Google Sheets / API
```

### 3.1 BlockEngine

Responsable de:
- crear filas
- eliminar filas
- modificar filas
- mantener Undo/Redo
- mantener historial

Nunca lee Excel.

### 3.2 DatabaseBlock

Responsable de:
- almacenar registros
- columnas
- tipos
- relaciones

Nunca interpreta archivos.

### 3.3 DataConnector

Responsable únicamente de leer formatos y producir un `Dataset`. Nada más.

### 3.4 DataSyncEngine

Responsable de comparar dos datasets. Es el único componente que decide:
- filas nuevas
- filas modificadas
- filas eliminadas
- conflictos

### 3.5 ExportEngine

Responsable de escribir un `Dataset` en un formato de destino. Independiente de la sincronización.

---

## 4. Modelo de datos común

Todos los conectores generan exactamente el mismo modelo.

```
Dataset
├── columns[]
├── rows[]
└── metadata
```

Cada fila:

```
Row
├── id
└── values{}
```

El motor nunca trabaja directamente con Excel. Solo con `Dataset`.

---

## 5. Clave primaria

Toda sincronización requiere una clave única. Puede ser: AlumnoID, EmpleadoID, UUID, DNI, Email, Código, etc.

El usuario decide qué columna identifica el registro.

Sin clave no existe sincronización. Solo importación.

---

## 6. Modos de sincronización

### 6.1 Importación

Crea un `DatabaseBlock` nuevo. No existe relación posterior con el archivo.

### 6.2 Actualización

Solo modifica registros existentes. Nunca crea nuevos.

### 6.3 Inserción

Solo añade registros nuevos. Nunca modifica existentes.

### 6.4 Eliminación

Elimina registros que ya no existen en el origen. Siempre requiere confirmación.

### 6.5 Sincronización completa

Combina insertar + actualizar + eliminar.

---

## 7. Flujo completo

```
Usuario
    │
    ▼
Actualizar datos
    │
    ▼
Seleccionar origen (Excel, CSV, etc.)
    │
    ▼
DataConnector → Dataset
    │
    ▼
DataSyncEngine
    │
    ▼
Comparación con DatabaseBlock actual
    │
    ▼
Plan de cambios
    │
    ▼
Confirmación del usuario
    │
    ▼
BlockEngine → DatabaseBlock
```

---

## 8. Plan de cambios

Antes de modificar nada se genera un plan:

```
+ 18 filas nuevas
~ 6  filas modificadas
- 2  filas eliminadas
! 1  conflicto
```

Hasta que el usuario confirme, no cambia absolutamente nada.

---

## 9. Conflictos

Si un registro fue modificado en el documento después de la última sincronización y el origen también presenta un valor distinto, se produce un conflicto.

Ejemplo:

| | Documento | Origen |
|---|---|---|
| Alumno 25 — Nota | 8 | 9 |

Opciones de resolución:
- conservar documento
- usar origen
- editar manualmente

---

## 10. Metadatos de sincronización

Cada `DatabaseBlock` puede almacenar:

```
sourceType:     "Excel"
sourcePath:     "alumnos.xlsx"
sheet:          "Alumnos"
primaryKey:     "AlumnoID"
lastSync:       <timestamp>
syncMode:       "full"
```

Estos metadatos pertenecen al bloque, no al documento.

---

## 11. Operaciones del DataSyncEngine

- `loadDataset()`
- `compare()`
- `detectInserted()`
- `detectUpdated()`
- `detectDeleted()`
- `detectConflicts()`
- `buildSyncPlan()`
- `apply()`
- `rollback()`

Ninguna modifica el documento directamente. Siempre utilizan `BlockEngine`.

---

## 12. Compatibilidad futura

El diseño permite añadir nuevos orígenes sin modificar el motor:

- ExcelImporter
- CSVImporter
- ODSImporter
- GoogleSheetsImporter
- RESTImporter
- SQLImporter
- NotionImporter
- AirtableImporter

Todos producen `Dataset`.

---

## 13. Integración con Undo/Redo

La sincronización completa debe registrarse como una única operación lógica.

```
Undo → Revierte toda la sincronización
Redo → La reaplica completa
```

Nunca se generan cientos de operaciones individuales.

---

## 14. Integración con el historial

Cada sincronización registra:
- fecha
- usuario
- origen
- filas añadidas
- filas modificadas
- filas eliminadas
- conflictos resueltos

Esto permite auditoría completa.

---

## 15. Integración con RBAC

El `DataSyncEngine` consulta los permisos antes de aplicar cambios. Se requieren permisos independientes:

- `canImport`
- `canExport`
- `canSync`
- `canResolveConflicts`

No todos los usuarios que pueden editar una base de datos necesariamente pueden sincronizarla con un origen externo.

---

## 16. Estado dentro de RØHDINN

```
MASTER.md
│
├── Filosofía
├── UX
└── Roadmap

BLOCKENGINE_SPEC.md
│
├── Documento
├── BlockEngine
└── IBlock

DATA_SYNC_SPEC.md        ← este documento
│
├── Dataset
├── DataSyncEngine
├── DataConnector
├── ExportEngine
├── Conflictos
└── Integración con BlockEngine

ARCHITECTURE.md
│
├── Qt
├── SQLite
├── QML
└── Organización técnica
```

---

*Este documento complementa `BLOCKENGINE_SPEC.md`. No lo sustituye. Todas las operaciones estructurales continúan pasando por el BlockEngine.*
