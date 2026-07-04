#pragma once
#include <QString>
#include <QVariant>
#include <QHash>
#include <QStringList>

/**
 * FormulaEngine — evaluador de expresiones tipo Excel para columnas `formula`
 * de DatabaseBlock (DATABASE_SPEC.md §8).
 *
 * Cubre: aritméticas (+ - * / %), comparación (== != > < >= <=),
 * lógicas (Y / O / NO), texto (CONCAT, MAYUSCULAS, MINUSCULAS, LONGITUD),
 * fecha (HOY, AHORA), condicional (SI).
 *
 * NO cubre agregación sobre relaciones (SUMA/PROMEDIO/CONTAR/MAX/MIN sobre
 * [relacion].[columna]) — eso requiere que el motor resuelva referencias
 * entre DatabaseBlocks distintos (ver DATA_SYNC_SPEC.md / DATABASE_SPEC.md §4).
 * Implementar como fase 2 cuando existan relaciones resueltas por UUID.
 *
 * Uso:
 *   QHash<QString, QVariant> valoresPorNombreColumna = {...};
 *   QVariant resultado = FormulaEngine::evaluate("([Nota1]+[Nota2])/2", valoresPorNombreColumna);
 *
 * El motor NO tiene estado propio — es una función pura, coherente con
 * BLOCKENGINE_SPEC.md §6.2.3 (IBlockData es un contenedor pasivo).
 * DatabaseBlock::manejarEvento y BlockEngine::dispatchEvent son responsables
 * de resolver los valores de fila (columnaId → nombre) antes de llamar aquí.
 */
class FormulaEngine {
public:
    // Evalúa una expresión. rowValuesByName mapea NOMBRE de columna → valor actual
    // de esa columna en la fila. Las columnas `formula` ya evaluadas en esta misma
    // fila deben incluirse también, para permitir que una fórmula referencie a otra
    // (ver DatabaseData::recomputeFormulas más abajo, que resuelve el orden).
    static QVariant evaluate(const QString &expression,
                              const QHash<QString, QVariant> &rowValuesByName);

    // Devuelve "#ERROR" como QVariant si la expresión no pudo evaluarse
    // (referencia a columna inexistente, división por cero, sintaxis inválida).
    static QVariant errorValue() { return QStringLiteral("#ERROR"); }

private:
    struct Parser {
        QStringList tokens;
        int pos = 0;
        const QHash<QString, QVariant> &values;

        explicit Parser(const QStringList &t, const QHash<QString, QVariant> &v)
            : tokens(t), values(v) {}

        QString peek() const { return pos < tokens.size() ? tokens[pos] : QString(); }
        QString next() { return pos < tokens.size() ? tokens[pos++] : QString(); }

        QVariant parseOr();
        QVariant parseAnd();
        QVariant parseCmp();
        QVariant parseAdd();
        QVariant parseMul();
        QVariant parseUnary();
        QVariant parsePrimary();

        // Llama a una función tipo SI/CONCAT/MAYUSCULAS/etc. `name` ya fue consumido.
        QVariant parseFunctionCall(const QString &name);
    };

    static QStringList tokenize(const QString &expression);
    static bool toBool(const QVariant &v);
    static double toNumber(const QVariant &v);
};
