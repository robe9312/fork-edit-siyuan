# RØHDINN — Documento maestro del proyecto

> **DOCUMENTO NORMATIVO — CONGELADO**
>
> A partir del 2 de julio de 2026 este documento es la constitución del proyecto.
> No se reescribe. Cualquier cambio futuro requiere un Decision Record (DR) aprobado.
> Solo se modificará para: añadir nuevos componentes, corregir contradicciones,
> documentar decisiones aprobadas.
>
> SiYuan es la referencia utilizada para validar la experiencia de usuario durante
> el desarrollo.

---

## 1. Visión del producto

RØHDINN es un constructor visual de aplicaciones donde una aplicación es simplemente un
documento compuesto por bloques inteligentes. El usuario diseña la aplicación directamente
sobre el documento. No existen diseñadores separados, formularios externos ni pantallas de
configuración para construir la interfaz.

El editor es la herramienta que utiliza el administrador para diseñar la aplicación.
Los usuarios finales interactúan con la aplicación diseñada, no con el editor.
Ambos coexisten en la misma aplicación; la diferencia son los permisos.

---

## 2. Principios del proyecto

1. **Referencia UX**: SiYuan es la referencia principal de experiencia de edición. Se
   reproducirá su comportamiento siempre que sea coherente con la visión de RØHDINN.
   Cuando el producto requiera capacidades propias, estas deberán integrarse de forma que
   parezcan una evolución natural de esa experiencia, no una ruptura de ella.
2. **Sólido antes que extenso**: una experiencia sólida y pocas funciones prevalece sobre
   muchas funciones inconsistentes.
3. **Simplicidad arquitectónica**: sin capas, patrones o abstracciones sin beneficio claro.
   Cada clase tiene una única responsabilidad y justifica su existencia.
4. **Un solo producto**: no existe "modo editor" vs "modo usuario". La diferencia son los
   permisos. El administrador modifica la estructura; los demás usuarios interactúan con
   la aplicación.
5. **Implementación incremental**: 7 pasos obligatorios por componente. Nada se apoya en
   componentes incompletos.
6. **Congelación**: aprobado = estable. Solo se modifica para corregir errores, mejorar
   rendimiento o ampliar capacidades sin romper el comportamiento aprobado.
7. **Prioridad UX**: la experiencia de usuario tiene prioridad sobre la cantidad de
   funcionalidades.

---

## 3. Filosofía del editor

### 3.1. Principio fundacional

> El usuario nunca construye una base de datos.
> El usuario construye un documento.
> Si ese documento necesita comportarse como una base de datos,
> el editor transforma ese bloque en una estructura inteligente sin romper
> la experiencia de edición.

No estás haciendo un clon de Airtable.
No estás haciendo un clon de Notion.
Estás haciendo un editor de documentos cuyos bloques pueden adquirir
comportamiento de aplicación.

### 3.2. Principios de edición

- **Todo es un bloque.** No hay elementos "especiales" fuera del sistema de bloques.
  Cada componente de la interfaz —incluidas las tablas, formularios y paneles— es un
  bloque o una agregación de bloques.
- **Todo se edita inline.** No existen diálogos de edición, paneles laterales de
  propiedades, ni pantallas de configuración de componentes. Lo que ves es lo que
  editas.
- **Nunca interrumpir el flujo de escritura.** El usuario debe poder escribir,
  estructurar y transformar su documento sin que una ventana emergente, un modal o un
  cambio de contexto lo saque del ritmo.
- **Una acción = una intención.** Cada interacción produce exactamente un resultado
  predecible. No hay acciones que hagan dos cosas a la vez, ni gestos que el usuario
  no pueda anticipar.
- **Ninguna ventana cuando una edición inline sea posible.** Si se puede editar en el
  lugar, se edita en el lugar. Los diálogos son el último recurso y deben justificarse.
- **El documento siempre es el protagonista.** La interfaz alrededor del documento
  existe para servir al documento, no al revés. La barra, la sidebar y los paneles son
  herramientas; el documento es el contenido.
- **El usuario nunca debe pensar en la estructura interna.** Los conceptos de bloque,
  ID, relación, tipo de dato, esquema, etc., son internos. El usuario ve contenido,
  no infraestructura.
- **El editor debe sentirse inmediato.** No hay tiempo de carga perceptible para
  ninguna operación de edición. La respuesta al teclado y al ratón es instantánea.

### 3.3. Principios de evolución

- Todo nuevo componente debe sentirse como si siempre hubiera pertenecido al editor.
- Ninguna funcionalidad nueva puede romper el flujo de edición existente.
- Una función nueva debe reutilizar comportamientos ya aprendidos por el usuario.
- Si existen dos maneras de hacer algo, una debe eliminarse.
- La complejidad debe crecer internamente, nunca visualmente.

### 3.4. Principios negativos (lo que jamás haremos)

- **Nunca** abrir un diálogo para editar una celda.
- **Nunca** abrir un diálogo para renombrar una columna.
- **Nunca** mostrar propiedades técnicas al usuario (IDs, tipos de dato, esquemas).
- **Nunca** obligar al usuario a cambiar de modo para editar.
- **Nunca** duplicar una funcionalidad en dos sitios distintos.
- **Nunca** crear una pantalla nueva si puede resolverse dentro del documento.
- **Nunca** pedir confirmación para una acción que pueda deshacerse.
- **Nunca** esconder funcionalidad detrás de clics sin retroalimentación visual.
- **Nunca** usar tooltips como única forma de acceder a una función primaria.

---

## 4. Especificación funcional

### 4.1. Sprint 1 — Lienzo del editor

**Objetivo**: construir el lienzo fundamental del editor. Que al abrir la aplicación se
sienta como abrir un documento nuevo en SiYuan. La evaluación es sensorial: proporciones,
espaciado, tipografía, animaciones, selección, foco, scroll, estética general.

**No implementar todavía**: bases de datos, calendarios, formularios, roles, permisos,
automatizaciones, motor de fórmulas, tablas, imágenes, listas, botones, ni ningún bloque
que no sea `ParagraphBlock`.

**Alcance del Sprint 1**:
- Ventana principal con layout de tres zonas.
- Sidebar con lista de páginas, búsqueda y botón "Nueva página".
- Área central del documento con página centrada.
- Barra superior mínima (breadcrumbs + selector de tema).
- Sistema de temas funcional (4 temas base).
- Sistema de bloques con únicamente `ParagraphBlock`.
- Scroll, selección, foco y transiciones funcionales.

---

### 4.2. Análisis funcional por componente

#### 4.2.1. Ventana principal

**Comportamiento esperado**:
- Layout de tres zonas horizontales: sidebar izquierdo, área central (documento), panel
  derecho oculto por defecto.
- Sin bordes entre zonas en modo oscuro; separación por fondo y sombra sutil en modo
  claro.
- Barra superior fina, sin menú tipo IDE. Solo breadcrumbs + acciones mínimas.

**Implementar**:
- Layout de 3 zonas, sidebar abierto por defecto, colapsable.
- Barra superior mínima con breadcrumbs del documento actual y selector de tema.
- Sin barra de estado en Sprint 1.

**No implementar ahora**:
- Panel derecho, pestañas múltiples, barra de estado.

---

#### 4.2.2. Sidebar

**Comportamiento esperado**:
- Cabecera con nombre del workspace/notebook activo.
- Campo de búsqueda + botón "Nueva página" en la misma línea.
- Lista de páginas con indentación jerárquica (profundidad visual mediante padding).
- Cada ítem muestra el nombre del documento. Sin fecha, sin metadatos.
- Al hacer clic en un documento se abre en el área central.
- El documento activo tiene fondo de resalte y una barra lateral izquierda de color
  acento.
- El sidebar mantiene un ancho cómodo para navegar el árbol. Debe ser redimensionable
  por el usuario y recordar su último tamaño.
- Scroll suave, scrollbar discreta.

**Implementar**:
- Cabecera del workspace/notebook.
- Búsqueda + botón "Nueva página".
- Lista de páginas con profundidad por indentación.
- Página activa con indicador visual (barra acento lateral).
- Scroll suave, scrollbar discreta.
- Ancho redimensionable.

**No implementar ahora**:
- Menú contextual (⋮) en hover.
- Drag & drop para reordenar.
- Emoji/bullet de tipo de bloque.

---

#### 4.2.3. Barra superior

**Comportamiento esperado**:
- Altura reducida, sin ocupar espacio innecesario.
- Breadcrumbs con navegación jerárquica: `Notebook > Carpeta > Documento`.
- Selector de tema en el extremo derecho.
- Sin botones especulativos.

**Implementar**:
- Barra de altura reducida.
- Breadcrumbs del documento actual.
- Selector de tema.

**No implementar ahora**:
- Configuración, ayuda, cuenta de usuario.

---

#### 4.2.4. Área de documento

**Comportamiento esperado**:
- Ocupa todo el espacio restante tras la sidebar y la barra superior.
- Fondo del área diferente del fondo de la página (contraste sutil que define los
  límites del documento).
- La página tiene un ancho que permite una lectura cómoda. En pantallas grandes se
  mantiene centrada con márgenes amplios.
- El ancho de la página debe responder al tamaño de ventana (ancho fijo vs. completo).
- Scroll vertical de todo el contenido.

**Implementar**:
- Área con fondo propio, distinto del de la página.
- Página centrada con ancho cómodo y márgenes amplios.
- Scroll vertical del documento completo.

**No implementar ahora**:
- Alternancia dinámica full-width/fixed-width.

---

#### 4.2.5. Página

**Comportamiento esperado**:
- Contenedor vertical de bloques.
- Padding interior amplio que separa el contenido del borde del documento.
- Sin bordes de bloque visibles en reposo.
- El primer bloque está siempre presente y listo para escribir.
- Al hacer clic en espacio vacío, el foco va al bloque más cercano.

**Implementar**:
- Contenedor de página con padding generoso.
- Primer bloque: `ParagraphBlock` vacío con foco inicial.
- Sin bordes de bloque visibles en reposo.

---

#### 4.2.6. ParagraphBlock

**Comportamiento esperado**:
- Bloque de texto multilínea sin restricción de altura.
- Sin borde visible, sin fondo diferenciado.
- Cursor de texto nativo parpadeante.
- Line-height amplio (~1.6).
- El texto ocupa todo el ancho disponible del bloque.
- Enter → nuevo ParagraphBlock vacío debajo.
- Backspace en bloque vacío no-primero → elimina el bloque y sube el cursor al
  anterior.
- Backspace en el primer bloque vacío → no ocurre nada.

**Implementar**:
- TextArea multilínea sin bordes, sin fondo.
- Line-height amplio.
- Enter → nuevo bloque debajo.
- Backspace en bloque vacío no-primero → eliminar bloque.
- Sin indicadores de tipo ni iconos.

**No implementar ahora**:
- Formato inline (negrita, cursiva, código, enlaces).
- Menú "/", menú contextual.
- Indicador de bloque al hover.

---

#### 4.2.7. Sistema de temas

**Comportamiento esperado**:
- Sistema basado en variables/tokens que controlan toda la apariencia.
- El usuario cambia entre temas al instante, sin recargar.
- 4 temas base: BlackBook, Dark, Dracula, Light.
- Cero colores hardcodeados en los componentes.

**Paleta semántica mínima**:

| Token | Propósito |
|---|---|
| `bg-workspace` | Fondo del área general |
| `bg-page` | Fondo de la página |
| `fg-primary` | Texto principal |
| `fg-muted` | Texto secundario |
| `accent` | Color de acento |
| `border` | Bordes sutiles |
| `hover` | Fondo al pasar el ratón |
| `selection-bg` | Fondo de selección de texto |
| `selection-fg` | Texto de selección |
| `scrollbar` | Scrollbar |
| `scrollbar-hover` | Scrollbar en hover |
| `radius` | Border-radius global |
| `font-family` | Tipografía del cuerpo |
| `font-size` | Tamaño de letra base |
| `line-height` | Altura de línea base |

**Paletas por tema**:

**BlackBook**: `#0a0a0b` / `#0d0d0e` / `#c8c8c8` / `#7c3aed` / `#1a1a1c`
**Dark**: `#1e1e1e` / `#252526` / `#cccccc` / `#0e7c7b` / `#333333`
**Dracula**: `#1e1f29` / `#282a36` / `#f8f8f2` / `#bd93f9` / `#44475a`
**Light**: `#f5f5f5` / `#ffffff` / `#1a1a1a` / `#2563eb` / `#e0e0e0`

---

#### 4.2.8. Scroll

**Comportamiento esperado**:
- Scroll nativo sobre el contenedor completo del documento.
- Movimiento suave, sin aceleración artificial.
- Barra de scroll visible al interactuar, se desvanece tras inactividad.
- Grosor fino, no invasivo.

**Implementar**:
- Scroll nativo del sistema.
- Scrollbar oculta por defecto, visible al hacer scroll/hover.
- Grosor fino.

---

#### 4.2.9. Selección y foco

**Comportamiento esperado**:
- Selección de texto nativa.
- Foco de bloque indicado con borde sutil del color de acento semitransparente.
- Sin glow, sin sombra.
- Cursor de texto estándar.

**Implementar**:
- Selección de texto nativa.
- Foco de bloque: borde fino con acento semitransparente.
- Cursor de texto estándar.

---

#### 4.2.10. Animaciones y transiciones

**Comportamiento esperado**:
- Transiciones <150 ms.
- Hover: 80–120 ms.
- Cambio de tema: instantáneo.
- Sin animaciones decorativas, rebotes ni easing elástico.

**Implementar**:
- Transiciones rápidas solo en hover/active.
- Sin animaciones decorativas.
- Cambio de tema instantáneo.

---

### 4.3. Comportamientos para sprints futuros

| Comportamiento | Sprint |
|---|---|
| Menú "/" para inserción de bloques | 2 |
| Bloques: Heading, List, CodeBlock, ThematicBreak, Blockquote | 2 |
| Formato inline (bold, italic, code, link, strike) | 2 |
| Inserción/eliminación de bloques con teclado | 2 |
| Navegación con teclado (↑↓, Tab) entre bloques | 2 |
| Drag & drop de bloques | 3 |
| Tablas simples (TableBlock) | 3 |
| Menú contextual de bloque (⋮) | 3 |
| DatabaseBlock (tablas con motor tipo Excel) | 4 |
| Edición inline de DatabaseBlock | 4 |
| Relaciones entre tablas y vistas | 5 |
| Selección múltiple de bloques | 5 |
| Bloques embebidos (referencias) | 5 |
| Pestañas múltiples de documentos | 5+ |
| Panel derecho (outline, backlinks, graph) | 6 |
| Sidebar: menú contextual en hover | 6 |
| Drag & drop de documentos en sidebar | 6 |
| Búsqueda global | 6+ |
| Historial de versiones | 6+ |
| Barra de estado | 7+ |
| Motor de fórmulas / automatizaciones | 8+ |
| Calendarios, formularios avanzados | 10+ |

Los permisos pertenecen al backend y no aparecen en este roadmap porque
no condicionan la UX del editor.

---

## 5. Roadmap

| Sprint | Componente | Estado |
|---|---|---|
| 1 | Lienzo del editor | Pendiente de implementar |
| 2 | Bloques básicos e inline format | Pendiente |
| 3 | Tablas simples, drag & drop, menú contextual | Pendiente |
| 4 | DatabaseBlock + edición inline de celdas | Pendiente |
| 5 | Relaciones, vistas, selección múltiple, referencias | Pendiente |
| 6 | Panel derecho, pestañas, búsqueda global | Pendiente |
| 7+ | Barra de estado, refinamiento UX, rendimiento | Pendiente |
| 8+ | Motor de fórmulas, automatizaciones | Pendiente |
| 10+ | Calendarios, formularios avanzados | Pendiente |

---

## 6. Decisiones de diseño

| ID | Decisión |
|---|---|
| D001 | Un solo producto. Sin modos. Los permisos diferencian. |
| D002 | SiYuan es la referencia de edición; RØHDINN tiene identidad propia. |
| D003 | Sistema de temas desde el día 1. Cero colores hardcodeados. |
| D004 | Página centrada con ancho cómodo y márgenes amplios. |
| D005 | Sidebar redimensionable. |
| D006 | Barra superior mínima: breadcrumbs + selector de tema. |
| D007 | Animaciones <150 ms, solo funcionales. |
| D008 | Scroll nativo del sistema. |
| D009 | Todo se edita inline. Nunca diálogos para editar contenido. |
| D010 | Nunca mostrar propiedades técnicas al usuario. |
| D011 | El usuario construye documentos, no bases de datos. |
| D012 | Cada nueva función debe sentirse como si siempre hubiera estado ahí. |

---

## 7. Componentes aprobados

*Ninguno aún.*

---

## 8. Componentes congelados

*Ninguno aún.*

---

## 9. Decisiones descartadas

| Decisión | Motivo |
|---|---|
| Usar bases de datos desde el día 1 | Prioridad: experiencia del editor, no persistencia. |
| Implementar todos los tipos de bloque en paralelo | Priorizamos calidad sobre cantidad. |
| Separar "modo editor" y "modo usuario" como productos distintos | D001: la diferencia son permisos. |
| Poner permisos en el roadmap del editor | Los permisos pertenecen al backend. |
| Incluir stack tecnológico en el documento maestro | Pertenece a ARCHITECTURE.md. |

---

## 10. Pendientes

- [ ] Aprobar este documento como constitución del proyecto.
- [ ] Iniciar implementación del Sprint 1.
