#include "FormulaEngine.h"
#include <QRegularExpression>
#include <QDate>
#include <QDateTime>

QStringList FormulaEngine::tokenize(const QString &expression) {
    static const QRegularExpression re(
        QStringLiteral(R"(\s*(==|!=|<=|>=|[()+\-*/%,<>]|"[^"]*"|\[[^\]]+\]|[A-Za-zÁÉÍÓÚÑáéíóúñ_][A-Za-z0-9ÁÉÍÓÚÑáéíóúñ_]*|-?\d+\.?\d*)\s*)"));

    QStringList tokens;
    int pos = 0;
    while (pos < expression.length()) {
        QRegularExpressionMatch m = re.match(expression, pos, QRegularExpression::NormalMatch,
                                              QRegularExpression::AnchorAtOffsetMatchOption);
        if (!m.hasMatch() || m.captured(1).isEmpty()) { ++pos; continue; }
        tokens.append(m.captured(1));
        pos = m.capturedEnd(0);
    }
    return tokens;
}

double FormulaEngine::toNumber(const QVariant &v) {
    bool ok = false;
    double n = v.toString().toDouble(&ok);
    return ok ? n : 0.0;
}

bool FormulaEngine::toBool(const QVariant &v) {
    if (v.typeId() == QMetaType::Bool) return v.toBool();
    const QString s = v.toString();
    if (s == QStringLiteral("true") || s == QStringLiteral("1")) return true;
    if (s == QStringLiteral("false") || s == QStringLiteral("0") || s.isEmpty()) return false;
    return true; // string no vacía cuenta como verdadera, igual que en JS
}

QVariant FormulaEngine::evaluate(const QString &expression,
                                  const QHash<QString, QVariant> &rowValuesByName) {
    if (expression.trimmed().isEmpty()) return {};
    Parser p(tokenize(expression), rowValuesByName);
    QVariant result = p.parseOr();
    if (p.pos < p.tokens.size()) return errorValue(); // tokens sobrantes = sintaxis inválida
    return result;
}

// ---- Gramática (de menor a mayor precedencia) ----
// Or -> And ('O' And)*
// And -> Cmp ('Y' Cmp)*
// Cmp -> Add (('=='|'!='|'>'|'<'|'>='|'<=') Add)*
// Add -> Mul (('+'|'-') Mul)*
// Mul -> Unary (('*'|'/'|'%') Unary)*
// Unary -> 'NO' Unary | '-' Unary | Primary
// Primary -> '(' Or ')' | '[col]' | "string" | number | FUNC(args...)

QVariant FormulaEngine::Parser::parseOr() {
    QVariant left = parseAnd();
    while (peek() == QStringLiteral("O")) {
        next();
        bool r = toBool(parseAnd());
        left = toBool(left) || r;
    }
    return left;
}

QVariant FormulaEngine::Parser::parseAnd() {
    QVariant left = parseCmp();
    while (peek() == QStringLiteral("Y")) {
        next();
        bool r = toBool(parseCmp());
        left = toBool(left) && r;
    }
    return left;
}

QVariant FormulaEngine::Parser::parseCmp() {
    QVariant left = parseAdd();
    static const QStringList ops = {"==", "!=", ">", "<", ">=", "<="};
    while (ops.contains(peek())) {
        QString op = next();
        QVariant right = parseAdd();
        bool leftIsNum = left.canConvert<double>() && QString(left.typeName()) != "QString";
        // Comparamos numéricamente si ambos parecen números; si no, como texto.
        bool bothNumeric = false;
        double ln = 0, rn = 0;
        {
            bool ok1 = false, ok2 = false;
            ln = left.toString().toDouble(&ok1);
            rn = right.toString().toDouble(&ok2);
            bothNumeric = ok1 && ok2;
        }
        Q_UNUSED(leftIsNum);
        bool cmp = false;
        if (op == "==") cmp = bothNumeric ? (ln == rn) : (left.toString() == right.toString());
        else if (op == "!=") cmp = bothNumeric ? (ln != rn) : (left.toString() != right.toString());
        else if (op == ">") cmp = bothNumeric ? (ln > rn) : (left.toString() > right.toString());
        else if (op == "<") cmp = bothNumeric ? (ln < rn) : (left.toString() < right.toString());
        else if (op == ">=") cmp = bothNumeric ? (ln >= rn) : (left.toString() >= right.toString());
        else if (op == "<=") cmp = bothNumeric ? (ln <= rn) : (left.toString() <= right.toString());
        left = cmp;
    }
    return left;
}

QVariant FormulaEngine::Parser::parseAdd() {
    QVariant left = parseMul();
    while (peek() == QStringLiteral("+") || peek() == QStringLiteral("-")) {
        QString op = next();
        QVariant right = parseMul();
        if (op == "+") {
            bool ok1 = false, ok2 = false;
            double ln = left.toString().toDouble(&ok1);
            double rn = right.toString().toDouble(&ok2);
            left = (ok1 && ok2) ? QVariant(ln + rn) : QVariant(left.toString() + right.toString());
        } else {
            left = toNumber(left) - toNumber(right);
        }
    }
    return left;
}

QVariant FormulaEngine::Parser::parseMul() {
    QVariant left = parseUnary();
    while (peek() == QStringLiteral("*") || peek() == QStringLiteral("/") || peek() == QStringLiteral("%")) {
        QString op = next();
        QVariant right = parseUnary();
        double rn = toNumber(right);
        if (op == "*") left = toNumber(left) * rn;
        else if (op == "/") left = (rn == 0.0) ? FormulaEngine::errorValue() : QVariant(toNumber(left) / rn);
        else left = (rn == 0.0) ? FormulaEngine::errorValue() : QVariant(std::fmod(toNumber(left), rn));
    }
    return left;
}

QVariant FormulaEngine::Parser::parseUnary() {
    if (peek() == QStringLiteral("NO")) { next(); return !toBool(parseUnary()); }
    if (peek() == QStringLiteral("-")) { next(); return -toNumber(parsePrimary()); }
    return parsePrimary();
}

QVariant FormulaEngine::Parser::parseFunctionCall(const QString &name) {
    next(); // consume '('
    QList<QVariant> args;
    if (peek() != QStringLiteral(")")) {
        args.append(parseOr());
        while (peek() == QStringLiteral(",")) { next(); args.append(parseOr()); }
    }
    if (peek() == QStringLiteral(")")) next();

    if (name == QStringLiteral("SI"))
        return args.size() >= 3 ? (toBool(args[0]) ? args[1] : args[2]) : FormulaEngine::errorValue();
    if (name == QStringLiteral("CONCAT")) {
        QString out;
        for (const auto &a : args) out += a.toString();
        return out;
    }
    if (name == QStringLiteral("MAYUSCULAS"))
        return args.isEmpty() ? FormulaEngine::errorValue() : QVariant(args[0].toString().toUpper());
    if (name == QStringLiteral("MINUSCULAS"))
        return args.isEmpty() ? FormulaEngine::errorValue() : QVariant(args[0].toString().toLower());
    if (name == QStringLiteral("LONGITUD"))
        return args.isEmpty() ? FormulaEngine::errorValue() : QVariant(args[0].toString().length());
    if (name == QStringLiteral("HOY"))
        return QDate::currentDate().toString(Qt::ISODate);
    if (name == QStringLiteral("AHORA"))
        return QDateTime::currentDateTime().toString(Qt::ISODate);

    return FormulaEngine::errorValue(); // función desconocida
}

QVariant FormulaEngine::Parser::parsePrimary() {
    QString t = next();

    if (t == QStringLiteral("(")) {
        QVariant v = parseOr();
        if (peek() == QStringLiteral(")")) next();
        return v;
    }
    if (t.startsWith(QLatin1Char('['))) {
        QString colName = t.mid(1, t.length() - 2);
        return values.value(colName, FormulaEngine::errorValue());
    }
    if (t.startsWith(QLatin1Char('"'))) {
        return t.mid(1, t.length() - 2);
    }
    // Funciones: el siguiente token debe ser '('
    static const QStringList funcs = {"SI", "CONCAT", "MAYUSCULAS", "MINUSCULAS", "LONGITUD", "HOY", "AHORA"};
    if (funcs.contains(t) && peek() == QStringLiteral("(")) {
        return parseFunctionCall(t);
    }
    bool isNum = false;
    double n = t.toDouble(&isNum);
    if (isNum) return n;

    return t; // identificador suelto: se devuelve como string literal
}
