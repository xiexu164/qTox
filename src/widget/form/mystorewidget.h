#ifndef MYSTOREWIDGET_H
#define MYSTOREWIDGET_H

#include <QWidget>
#include "src/model/product.h" // Assuming Product is defined here

// Forward declarations
namespace Ui {
class MyStoreWidget;
}
class ProductRepository;
class QItemSelection;

class MyStoreWidget : public QWidget
{
    Q_OBJECT

public:
    explicit MyStoreWidget(QWidget *parent = nullptr);
    ~MyStoreWidget();

    void loadUserProducts(const QList<Product>& products);
    void setProductRepository(ProductRepository* repository);

    // Method to show the widget, potentially in a dialog or a layout
    void show(class ContentDialog* dialog); // If using ContentDialog
    void show(class QLayout* layout);    // If using a direct layout

private slots:
    void onAddProductClicked();
    void onSelectImageClicked();
    void onEditProductClicked();
    void onDeleteProductClicked();
    void onUserProductsViewSelectionChanged(const QItemSelection &selected, const QItemSelection &deselected);

private:
    Ui::MyStoreWidget *ui;
    ProductRepository* m_productRepository;
    QString m_selectedImagePath;
    // Add a model for the QTableView, e.g., QStandardItemModel or a custom model
    // QStandardItemModel* m_productsModel; 

    void clearInputFields();
    void populateProductView(const Product& product); // Helper to add/update product in view
    void setupProductView();
};

#endif // MYSTOREWIDGET_H
