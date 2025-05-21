#ifndef FRIENDSTOREVIEWWIDGET_H
#define FRIENDSTOREVIEWWIDGET_H

#include <QWidget>
#include <QList>
#include "src/model/product.h"
#include "src/core/toxpk.h"

// Forward declarations
namespace Ui {
class FriendStoreViewWidget; // If using a .ui file
}
class Core;
class QTableView;
class QPushButton;
class QStandardItemModel;
class QLabel;
class QModelIndex;
// class ProductRepository; // For later caching

class FriendStoreViewWidget : public QWidget
{
    Q_OBJECT

public:
    explicit FriendStoreViewWidget(Core* coreInstance, QWidget *parent = nullptr);
    ~FriendStoreViewWidget();

    void displayProducts(const QList<Product>& products);
    void setFriend(const ToxPk& friendKey);

private slots:
    void onBuyButtonClicked();
    void onProductSelected(const QModelIndex& current, const QModelIndex& previous);

private:
    // Ui::FriendStoreViewWidget *ui; // If using a .ui file
    QTableView* m_productsView;
    QPushButton* m_buyButton;
    QLabel* m_selectedProductNameLabel;
    QLabel* m_selectedProductDescriptionLabel;
    QLabel* m_selectedProductPriceLabel;
    
    Core* m_core;
    ToxPk m_currentFriendKey;
    QList<Product> m_currentProducts; // Cache of products currently displayed
    QStandardItemModel* m_productsModel;

    void setupUi(); // Call this in constructor if not using .ui file
    Product getProductFromModel(const QModelIndex& index) const;
};

#endif // FRIENDSTOREVIEWWIDGET_H
