#ifndef PRODUCTSEARCHRESULTSWIDGET_H
#define PRODUCTSEARCHRESULTSWIDGET_H

#include <QWidget>
#include <QList>
#include "src/model/product.h" 
#include "src/core/toxpk.h"   
#include "src/persistence/productrepository.h" // Added include

// Forward declarations
namespace Ui {
class ProductSearchResultsWidget; 
}
class Core; 
class QTableView;
class QPushButton;
class QStandardItemModel;
class QLabel;
class QModelIndex;
class ContentDialog; // Added forward declaration
class QLayout; // Added forward declaration


class ProductSearchResultsWidget : public QWidget
{
    Q_OBJECT

public:
    explicit ProductSearchResultsWidget(Core* coreInstance, QWidget *parent = nullptr); // Added Core*
    ~ProductSearchResultsWidget();

    void setProductRepository(ProductRepository* repository); // Added setter
    void displayResults(const QList<Product>& products);
    void show(QLayout* layout); 
    void show(ContentDialog* dialog); 
    bool isShown() const;


private slots:
    void onBuyButtonClicked();
    void onProductSelected(const QModelIndex& current, const QModelIndex& previous);

private:
    // Ui::ProductSearchResultsWidget *ui; // If using a .ui file
    QTableView* m_resultsView;
    QPushButton* m_buyButton;
    QLabel* m_selectedProductNameLabel;
    QLabel* m_selectedProductDescriptionLabel;
    QLabel* m_selectedProductPriceLabel;
    QLabel* m_selectedProductOwnerLabel; 

    Core* m_core; // Added Core member
    ProductRepository* m_productRepository = nullptr; // Added repository member
    QStandardItemModel* m_resultsModel;
    // QList<Product> m_currentResults; // This was present but not strictly needed if model holds all data

    void setupUi(); 
    Product getProductFromModel(const QModelIndex& index) const;
};

#endif // PRODUCTSEARCHRESULTSWIDGET_H
