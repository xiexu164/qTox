#ifndef PRODUCTSEARCHRESULTSWIDGET_H
#define PRODUCTSEARCHRESULTSWIDGET_H

#include <QWidget>
#include <QList>
#include "src/model/product.h" // Needs Product struct
#include "src/core/toxpk.h"   // Needs ToxPk

// Forward declarations
namespace Ui {
class ProductSearchResultsWidget; // If using a .ui file
}
class Core;
class QTableView;
class QPushButton;
class QStandardItemModel;
class QLabel;
class QModelIndex;
// class ProductRepository; // For later actual searching

class ProductSearchResultsWidget : public QWidget
{
    Q_OBJECT

public:
    explicit ProductSearchResultsWidget(Core* coreInstance, QWidget *parent = nullptr);
    ~ProductSearchResultsWidget();

    void displayResults(const QList<Product>& products);
    void show(class QLayout* layout); // For embedding in MainWindow's contentLayout
    void show(class ContentDialog* dialog); // For showing in a separate dialog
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
    QLabel* m_selectedProductOwnerLabel; // To show who is selling

    Core* m_core;
    // ProductRepository* m_productRepository; // For future use
    QStandardItemModel* m_resultsModel;
    QList<Product> m_currentResults; // Cache of products currently displayed

    void setupUi(); // Call this in constructor if not using .ui file
    Product getProductFromModel(const QModelIndex& index) const;
};

#endif // PRODUCTSEARCHRESULTSWIDGET_H
