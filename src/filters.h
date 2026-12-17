#pragma once
#include <QString>
// В SQL попадают только проверенные числа, а не исходный пользовательский ввод.
QString makeFilter(const QString &ids, int type, int minimumCount, int maximumCount);
