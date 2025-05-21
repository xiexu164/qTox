#ifndef MYSTOREWIDGET_H
#define MYSTOREWIDGET_H

#include <QWidget>
#include "src/model/product.h"
#include "src/persistence/productrepository.h" // Added include
#include <QList> // For QList<Product>

// Forward declarations
namespace Ui {
class MyStoreWidget;
}
class Core; // Forward declare Core
class QItemSelection;
class ContentDialog; 
class QLayout; 
class QStandardItemModel; // Added for m_productsModel

class MyStoreWidget : public QWidget
{
    Q_OBJECT

public:
    explicit MyStoreWidget(Core* coreInstance, QWidget *parent = nullptr); // Added Core*
    ~MyStoreWidget();

    void setProductRepository(ProductRepository* repository);
    void loadUserProducts(); // To load/refresh products for the current user

    void show(ContentDialog* dialog);
    void show(QLayout* layout);
    bool isShown() const; 

private slots:
    void onAddOrUpdateProductClicked(); // Renamed from onAddProductClicked
    void onSelectImageClicked();
    void onEditProductClicked();
    void onDeleteProductClicked();
    void onUserProductsViewSelectionChanged(const QItemSelection &selected, const QItemSelection &deselected);

private:
    Ui::MyStoreWidget *ui;
    Core* m_core; // Added Core member
    ProductRepository* m_productRepository = nullptr;
    QString m_selectedImagePath;
    QStandardItemModel* m_productsModel; 
    QString m_editingProductId; // To store ID of product being edited

    void clearInputFields();
    void setupProductView();
    void populateProductInView(const Product& product, int row = -1); // Helper to add/update product in view
    Product getProductFromInputFields() const;
    void setInputFieldsFromProduct(const Product& product);
};

#endif // MYSTOREWIDGET_H
