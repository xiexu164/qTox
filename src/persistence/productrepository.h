#ifndef PRODUCTREPOSITORY_H
#define PRODUCTREPOSITORY_H

#include "src/model/product.h" // Needs Product struct
#include "src/core/toxpk.h"   // Needs ToxPk for ownerToxId
#include <QList>
#include <QString>

class RawDatabase; // Forward declaration

class ProductRepository
{
public:
    explicit ProductRepository(RawDatabase* db);

    bool initSchema(); // To create the Products table

    bool addProduct(const Product& product);
    Product getProduct(const QString& productId) const;
    QList<Product> getProductsByOwner(const ToxPk& ownerToxId) const;
    QList<Product> getAllProducts() const; // Might be useful for caching or admin tasks
    QList<Product> searchProducts(const QString& searchTerm, const ToxPk& ownerToxId = ToxPk()) const; // ownerToxId optional
    
    bool updateProduct(const Product& product);
    bool deleteProduct(const QString& productId);
    bool deleteProductsByOwner(const ToxPk& ownerToxId); // For when a user clears their store or profile is deleted

private:
    RawDatabase* m_db; // Pointer to the raw database wrapper

    Product productFromQuery(class QSqlQuery& query) const; // Helper to map query result to Product
};

#endif // PRODUCTREPOSITORY_H
