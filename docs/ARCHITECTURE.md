# RØHDINN — Arquitectura técnica

> Este documento describe las decisiones técnicas del proyecto.
> Independiente del documento maestro (MASTER.md).
> Si el stack cambia, se actualiza este archivo, no el funcional.

---

## Stack tecnológico

**Decisión**: Qt Quick (QML) + C++.

**Motivación**: reproducir una experiencia tipo SiYuan con edición inline, bloques
dinámicos, tablas con miles de celdas, temas completos, animaciones fluidas, drag & drop,
virtualización y vistas complejas futuras. Qt Widgets obligaría a pelear contra el
framework para conseguir esa UX. Electron queda descartado por consumo de memoria.

---

## Arquitectura

### Backend (C++)

Toda la lógica del editor:
- Motor de documentos
- Motor de bloques
- Motor de tablas / DatabaseBlock
- Persistencia
- Undo/Redo
- Permisos (backend, no condiciona UX)

### Frontend (QML)

Exclusivamente presentación e interacción:
- Sin lógica de negocio
- Sin estado del documento

### Comunicación

- Modelos Qt (`QAbstractItemModel`, `Q_PROPERTY`)
- No se usa JSON entre frontend y backend
- No hay lógica duplicada en QML

### Principio arquitectónico

> **El modelo es la fuente única de verdad. QML nunca almacena estado del documento;
> únicamente lo representa.**

Esto previene problemas futuros con sincronización, colaboración, roles y
automatizaciones.

---

## Estructura de carpetas

*Pendiente de definir durante la implementación del Sprint 1.*

---

## Patrones

*Pendiente de documentar.*

---

## Decisiones técnicas

| ID | Decisión |
|---|---|
| T001 | Stack: Qt Quick (QML) + C++ |
| T002 | Comunicación: QAbstractItemModel / Q_PROPERTY. Sin JSON ni lógica en QML. |
| T003 | El modelo C++ es la fuente única de verdad del documento. |

---

## Dependencias

*Pendiente de listar.*

---

## Motor de persistencia

*Pendiente de definir.*
