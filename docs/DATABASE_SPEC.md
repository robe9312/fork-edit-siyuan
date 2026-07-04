# DATABASE_SPEC.md

**RØHDINN — Especificación de DatabaseBlock**

> **Versión:** 1.0  
> **Estado:** Draft  
> **Precedencia:** Complementa `BLOCKENGINE_SPEC.md` y `DATA_SYNC_SPEC.md`. Define exclusivamente el bloque Database, su estructura interna y su comportamiento.  
> **Ámbito:** Define columnas, registros, tipos, relaciones, vistas, filtros, ordenaciones, fórmulas, índices y metadatos de DatabaseBlock. No define sincronización con orígenes externos (eso pertenece a `DATA_SYNC_SPEC.md`).

---

## 1. Objetivo

Definir `DatabaseBlock` como un tipo de bloque especializado que administra datos estructurados en forma de tabla, dentro del árbol del documento, respetando el contrato IBlock y las reglas del BlockEngine.

DatabaseBlock no es un conector a una base de datos externa. Es un bloque nativo de RØHDINN que almacena, organiza y consulta datos internamente.

---

## 2. Principios

### 2.1 DatabaseBlock es un bloque

No existe ninguna distinción arquitectónica entre un DatabaseBlock y un ParagraphBlock. Ambos implementan IBlock. Ambos son nodos del árbol del documento. El motor los trata igual.

### 2.2 Los datos pertenecen al documento

Los registros almacenados en un DatabaseBlock son propiedad del documento. No dependen de ningún origen externo. Si el origen externo desaparece, los datos permanecen.

### 2.3 Cada registro es un subbloque

Cada fila de la base de datos es un bloque hijo del DatabaseBlock. Esto permite que el BlockEngine navegue, seleccione, elimine y modele los registros como cualquier otro bloque.

### 2.4 La estructura es independiente de la presentación

Las columnas, tipos y relaciones definen la estructura de datos. Las vistas definen cómo se presentan. Una misma base de datos puede tener múltiples vistas sin duplicar datos.

---

## 3. Estructura

### 3.1 DatabaseBlock

Un DatabaseBlock contiene:

```
id:            UUID
tipo:          "database"
columnas:      lista de Column
registros:     lista de RowBlock (subbloques)
relaciones:    lista de Relation (opcional)
vistas:        lista de View
filtros:       lista de Filter (opcional)
ordenacion:    Sort (opcional)
metadata:      DatabaseMetadata
```

### 3.2 Column

```
id:            UUID (único dentro del DatabaseBlock)
nombre:        string
tipo:          TipoColumna
orden:         entero (posición en la tabla)
visible:       booleano
ancho:         entero (en píxeles, para la UI)
requerido:     booleano
valorDefecto:  any (opcional)
descripcion:   string (opcional)
```

### 3.3 Tipos de columna

```
texto
numero
fecha
booleano
selector (lista cerrada de opciones)
referencia (a otro bloque o documento)
archivo (imagen, documento adjunto)
formula (calculado a partir de otras columnas)
enlace (URL)
email
telefono
```

Cada tipo de columna define:
- formato de almacenamiento
- reglas de validación
- operadores de comparación y filtrado
- representación por defecto en la UI

### 3.4 RowBlock

Cada registro es un bloque hijo de tipo `row`. Un RowBlock contiene:

```
id:            UUID
tipo:          "row"
valores:       mapa {columnaId: valor}
creado:        timestamp
modificado:    timestamp
```

RowBlock implementa IBlock:
- `permiteDivision: false` (una fila no se divide)
- `permiteFusion: false` (una fila no se fusiona)
- `permiteEliminacion: true`
- `permiteFoco: true`
- `manejarEvento`: procesa edición de celdas, navegación entre columnas

---

## 4. Relaciones

### 4.1 Relación entre DatabaseBlocks

Un DatabaseBlock puede relacionarse con otro DatabaseBlock mediante una columna de tipo `referencia`.

```
Alumnos (DatabaseBlock)
    ├── id (texto)
    ├── nombre (texto)
    └── clase (referencia → Clases.id)

Clases (DatabaseBlock)
    ├── id (texto)
    └── nombre (texto)
```

### 4.2 Tipos de relación

- **uno a uno**: cada registro de A se relaciona con exactamente un registro de B.
- **uno a muchos**: cada registro de A se relaciona con varios registros de B (el inverso de muchos a uno).
- **muchos a muchos**: los registros de A se relacionan con varios registros de B, y viceversa.

### 4.3 Comportamiento en cascada

Al eliminar un registro referenciado:
- **Restringir**: no se permite la eliminación si hay referencias activas.
- **Nullificar**: las referencias al registro eliminado pasan a null.
- **En cascada**: se eliminan también los registros que referencian al eliminado.

La acción por defecto es `Nullificar`.

---

## 5. Vistas

### 5.1 Vista de tabla

La vista por defecto. Muestra columnas como columnas y filas como filas. Soporta:
- ordenación por cualquier columna
- filtrado por cualquier columna
- redimensionamiento de columnas
- reordenación de columnas por arrastre
- selección de filas
- edición inline de celdas

### 5.2 Vista de tarjetas

Cada fila se muestra como una tarjeta. Las columnas se distribuyen como campos de la tarjeta. Soporta:
- diseño personalizable por tarjeta
- agrupación por columna
- búsqueda

### 5.3 Vista de calendario

Las filas se muestran en un calendario. Requiere que al menos una columna sea de tipo `fecha`. Soporta:
- vista por día, semana, mes
- arrastre para cambiar fechas
- codificación por color según columna

### 5.4 Vista de galería

Las filas se muestran como una cuadrícula de imágenes. Requiere que al menos una columna sea de tipo `archivo` (imagen).

### 5.5 Vista de formulario

Cada fila se muestra como un formulario editable. Una fila por página.

---

## 6. Filtros

### 6.1 Filtro por columna

```
{
  columnaId: "uuid",
  operador: "igual" | "distinto" | "mayorQue" | "menorQue" |
            "contiene" | "noContiene" | "vacio" | "noVacio" |
            "entre" | "enLista",
  valor: any,
  valorSecundario: any (opcional, para "entre")
}
```

### 6.2 Filtros compuestos

Los filtros pueden combinarse con operadores lógicos:

```
AND
OR
NOT
```

### 6.3 Filtros guardados

Un filtro puede guardarse con un nombre y reaplicarse posteriormente. Los filtros guardados pertenecen a la vista.

---

## 7. Ordenaciones

### 7.1 Regla de ordenación

```
{
  columnaId: "uuid",
  direccion: "ascendente" | "descendente"
}
```

### 7.2 Ordenación múltiple

Se pueden aplicar múltiples reglas de ordenación secuencialmente. La primera regla tiene prioridad, la segunda desempata, etc.

---

## 8. Fórmulas

### 8.1 Definición

Una columna de tipo `formula` contiene una expresión calculada a partir de otras columnas del mismo registro.

### 8.2 Operaciones soportadas

```
aritméticas:       +, -, *, /, %
comparación:       ==, !=, >, <, >=, <=
lógicas:           AND, OR, NOT
texto:             CONCAT, MAYUSCULAS, minusculas, LONGITUD
fecha:             AHORA, HOY, AÑO, MES, DIA, DIFFERENCIA
agregación:        SUMA, PROMEDIO, CONTAR, MAX, MIN (sobre relaciones)
condicional:       SI(condición, valorSi, valorNo)
```

### 8.3 Referencias en fórmulas

Las fórmulas pueden referenciar:
- otras columnas del mismo registro: `[nombreColumna]`
- columnas de registros relacionados: `[relacion].[columna]`

### 8.4 Actualización

Las fórmulas se reevalúan automáticamente cuando cambia cualquiera de sus dependencias.

---

## 9. Índices

### 9.1 Definición

Un índice acelera las operaciones de búsqueda y filtrado sobre una columna. Los índices son opcionales y no afectan al comportamiento funcional.

### 9.2 Tipos de índice

- **simple**: sobre una columna
- **compuesto**: sobre múltiples columnas
- **único**: impide valores duplicados

### 9.3 Gestión

Los índices se definen a nivel del DatabaseBlock. No se heredan en las vistas.

---

## 10. Metadatos de DatabaseBlock

```
nombre:          string (visible para el usuario)
descripcion:     string (opcional)
color:           string (opcional, para identificación visual)
icono:           string (opcional, identificador de icono)
modoEdicion:     "inline" | "formulario" | "modal"
permitirDuplicados: booleano
permitirVacios:     booleano
registrosPorPagina: entero (para paginación en UI)
```

---

## 11. Comportamiento IBlock

DatabaseBlock implementa IBlock según `BLOCKENGINE_SPEC.md §6.1`:

| Propiedad | Valor |
|-----------|-------|
| permiteFoco | true |
| permiteDivision | false (la base de datos no se divide) |
| permiteFusion | false |
| permiteEliminacion | true |
| permiteDuplicacion | true (duplica estructura y datos) |
| longitudMinima | 0 |

Eventos que maneja DatabaseBlock:
- `keyDown`, `keyUp`: navegación entre registros y columnas
- `tab`: navegación entre columnas
- `enter`: edición de celda / creación de nuevo registro
- `delete`: eliminación de registro seleccionado
- `contentChanged`: modificación de celda
- `structureChanged`: modificación de columnas, relaciones o vistas

---

## 12. Serialización

DatabaseBlock serializa su estado según el contrato IBlockData:

```json
{
  "columnas": [ ... ],
  "relaciones": [ ... ],
  "vistas": [ ... ],
  "filtros": [ ... ],
  "ordenacion": { ... },
  "metadata": { ... },
  "indices": [ ... ]
}
```

Los datos de los registros se serializan a través de los RowBlock hijos, siguiendo la estructura estándar del árbol del documento.

---

## 13. Relación con el resto del sistema

| Componente | Relación |
|------------|----------|
| Documento | DatabaseBlock es un nodo del árbol del documento. Persiste como parte del documento. |
| BlockEngine | DatabaseBlock se crea, elimina, mueve y navega a través del BlockEngine. No tiene acceso directo al motor. |
| EventDispatcher | DatabaseBlock recibe eventos a través del EventDispatcher. No los enruta. |
| DataSyncEngine | DatabaseBlock puede sincronizarse con orígenes externos a través del DataSyncEngine. No implementa sincronización directamente. |
| Persistence | DatabaseBlock se serializa como parte del documento. No tiene su propio sistema de persistencia. |
| UI | La UI renderiza DatabaseBlock según la vista activa. No contiene lógica de base de datos. |

---

## 14. Criterios de congelación

- [ ] La estructura de DatabaseBlock (columnas, registros, relaciones, vistas) está definida.
- [ ] Los tipos de columna están definidos con sus reglas de validación.
- [ ] Las relaciones entre DatabaseBlocks (uno a uno, uno a muchos, muchos a muchos) están definidas.
- [ ] Los tipos de vista (tabla, tarjetas, calendario, galería, formulario) están definidos.
- [ ] Los filtros (por columna, compuestos, guardados) están definidos.
- [ ] La ordenación (simple y múltiple) está definida.
- [ ] Las fórmulas (operaciones, referencias, reevaluación) están definidas.
- [ ] Los índices están definidos.
- [ ] El comportamiento IBlock de DatabaseBlock está definido.
- [ ] La serialización está definida.
- [ ] Las relaciones con el resto del sistema están documentadas.
- [ ] DatabaseBlock puede crearse, modificarse y eliminarse sin modificar el BlockEngine.
