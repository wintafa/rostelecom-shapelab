#include "filters.h"
#include <QRegularExpression>
#include <QStringList>
#include <stdexcept>
QString makeFilter(const QString &ids, int type, int minimumCount, int maximumCount) {
    auto invalid=[](const QString &s) { throw std::invalid_argument(s.toStdString()); };
    if (type < -1 || type > 2 || minimumCount < 0 || maximumCount < 0)
        invalid(QStringLiteral("Недопустимые параметры фильтра."));
    if (maximumCount && minimumCount > maximumCount)
        invalid(QStringLiteral("Минимум количества больше максимума."));
    QStringList clauses;
    if (!ids.trimmed().isEmpty()) {
        const auto parts=ids.split(',');
        if (parts.size() > 100) invalid(QStringLiteral("Не более 100 номеров или диапазонов."));
        QStringList ranges;
        const QRegularExpression pattern("^\\s*([0-9]+)\\s*(?:-\\s*([0-9]+)\\s*)?$");
        for (const auto &part : parts) {
            const auto m=pattern.match(part);
            bool ok1=false, ok2=false;
            auto first=m.captured(1).toLongLong(&ok1);
            auto last=m.captured(2).isEmpty()?first:m.captured(2).toLongLong(&ok2);
            if (m.captured(2).isEmpty()) ok2=ok1;
            if (!m.hasMatch() || !ok1 || !ok2 || first < 1 || last < first)
                invalid(QStringLiteral("Номера: например 1, 3, 5-8. Используйте положительные числа и возрастающие диапазоны."));
            ranges << QString("id BETWEEN %1 AND %2").arg(first).arg(last);
        }
        clauses << "(" + ranges.join(" OR ") + ")";
    }
    if (type != -1) clauses << QString("type=%1").arg(type);
    if (minimumCount) clauses << QString("type_count>=%1").arg(minimumCount);
    if (maximumCount) clauses << QString("type_count<=%1").arg(maximumCount);
    return clauses.join(" AND ");
}
