#ifndef PRODUCT_H
#define PRODUCT_H

#include <QString>
#include <QList>
#include "src/core/toxpk.h" // Assuming ToxPk is in this path

struct Product {
    QString productId;
    ToxPk ownerToxId;
    QString name;
    QString description;
    double price;
    QString currency;
    QString imagePathOrData;
    qint64 timestamp;
    bool isShared;
};

#endif // PRODUCT_H
