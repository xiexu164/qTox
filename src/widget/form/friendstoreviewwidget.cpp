#include "friendstoreviewwidget.h"
#include "src/core/core.h" // For sending P2P messages
#include "src/model/product.h"

#include <QTableView>
#include <QPushButton>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QLabel>
#include <QStandardItemModel>
#include <QHeaderView>
#include <QInputDialog>
#include <QMessageBox>
#include <QDebug> // For qDebug statements

FriendStoreViewWidget::FriendStoreViewWidget(Core* coreInstance, QWidget *parent)
    : QWidget(parent), m_core(coreInstance)
{
    setupUi(); // Programmatic UI setup

    connect(m_buyButton, &QPushButton::clicked, this, &FriendStoreViewWidget::onBuyButtonClicked);
    connect(m_productsView->selectionModel(), &QItemSelectionModel::currentChanged, this, &FriendStoreViewWidget::onProductSelected);
}

FriendStoreViewWidget::~FriendStoreViewWidget()
{
    // No manual deletion for m_productsView, m_buyButton, etc. if they are children of this widget
    // and added to its layout. Qt handles their deletion.
    // delete m_productsModel; // This is owned by the widget, so it should be deleted.
}

void FriendStoreViewWidget::setupUi()
{
    QVBoxLayout* mainLayout = new QVBoxLayout(this);

    // Product Details Area (Optional, but good for user experience)
    QGroupBox* detailsGroup = new QGroupBox(tr("Selected Product"), this);
    QFormLayout* detailsLayout = new QFormLayout(detailsGroup);
    m_selectedProductNameLabel = new QLabel(tr("Name: N/A"), this);
    m_selectedProductDescriptionLabel = new QLabel(tr("Description: N/A"), this);
    m_selectedProductPriceLabel = new QLabel(tr("Price: N/A"), this);
    detailsLayout->addRow(m_selectedProductNameLabel);
    detailsLayout->addRow(m_selectedProductDescriptionLabel);
    detailsLayout->addRow(m_selectedProductPriceLabel);
    mainLayout->addWidget(detailsGroup);

    m_productsView = new QTableView(this);
    m_productsModel = new QStandardItemModel(this); // Parent 'this' ensures it's deleted with the widget
    m_productsView->setModel(m_productsModel);
    m_productsView->setSelectionBehavior(QAbstractItemView::SelectRows);
    m_productsView->setEditTriggers(QAbstractItemView::NoEditTriggers);
    m_productsView->setSelectionMode(QAbstractItemView::SingleSelection);
    m_productsView->horizontalHeader()->setStretchLastSection(true);
    mainLayout->addWidget(m_productsView);

    m_buyButton = new QPushButton(tr("Buy Selected Product"), this);
    m_buyButton->setEnabled(false); // Disabled until a product is selected
    mainLayout->addWidget(m_buyButton);

    setLayout(mainLayout);

    // Setup model headers
    QStringList headers = {tr("Name"), tr("Description"), tr("Price"), tr("Currency"), tr("ID")};
    m_productsModel->setHorizontalHeaderLabels(headers);
    m_productsView->setColumnHidden(headers.indexOf(tr("ID")), true); // Hide ID column
}

void FriendStoreViewWidget::displayProducts(const QList<Product>& products)
{
    m_currentProducts = products;
    m_productsModel->removeRows(0, m_productsModel->rowCount()); // Clear existing items

    for (const Product& product : products) {
        QList<QStandardItem*> rowItems;
        rowItems.append(new QStandardItem(product.name));
        rowItems.append(new QStandardItem(product.description));
        rowItems.append(new QStandardItem(QString::number(product.price)));
        rowItems.append(new QStandardItem(product.currency));
        rowItems.append(new QStandardItem(product.productId)); // For internal use

        // Store the full product data in the first item (Name) for easy retrieval
        QVariant productData;
        productData.setValue(product);
        rowItems.first()->setData(productData, Qt::UserRole + 1);

        m_productsModel->appendRow(rowItems);
    }
    m_productsView->resizeColumnsToContents();
    m_buyButton->setEnabled(false); // Reset button state
    m_selectedProductNameLabel->setText(tr("Name: N/A"));
    m_selectedProductDescriptionLabel->setText(tr("Description: N/A"));
    m_selectedProductPriceLabel->setText(tr("Price: N/A"));
}

void FriendStoreViewWidget::setFriend(const ToxPk& friendKey)
{
    m_currentFriendKey = friendKey;
}

Product FriendStoreViewWidget::getProductFromModel(const QModelIndex& index) const
{
    if (!index.isValid()) {
        return Product();
    }
    // Retrieve the product data stored in the first column (Name) of the selected row
    QModelIndex nameIndex = m_productsModel->index(index.row(), 0);
    return nameIndex.data(Qt::UserRole + 1).value<Product>();
}

void FriendStoreViewWidget::onProductSelected(const QModelIndex& current, const QModelIndex& previous)
{
    Q_UNUSED(previous);
    bool isValidSelection = current.isValid();
    m_buyButton->setEnabled(isValidSelection);

    if (isValidSelection) {
        Product selectedProduct = getProductFromModel(current);
        m_selectedProductNameLabel->setText(tr("Name: %1").arg(selectedProduct.name));
        m_selectedProductDescriptionLabel->setText(tr("Description: %1").arg(selectedProduct.description));
        m_selectedProductPriceLabel->setText(tr("Price: %1 %2").arg(selectedProduct.price).arg(selectedProduct.currency));
    } else {
        m_selectedProductNameLabel->setText(tr("Name: N/A"));
        m_selectedProductDescriptionLabel->setText(tr("Description: N/A"));
        m_selectedProductPriceLabel->setText(tr("Price: N/A"));
    }
}

void FriendStoreViewWidget::onBuyButtonClicked()
{
    QModelIndexList selectedIndexes = m_productsView->selectionModel()->selectedIndexes();
    if (selectedIndexes.isEmpty()) {
        QMessageBox::warning(this, tr("No Product Selected"), tr("Please select a product to buy."));
        return;
    }

    Product selectedProduct = getProductFromModel(selectedIndexes.first());
    if (selectedProduct.productId.isEmpty()) {
        QMessageBox::critical(this, tr("Error"), tr("Could not retrieve product details."));
        return;
    }

    // For now, always prompt. Later, try to get from profile.
    bool ok;
    QString shippingAddress = QInputDialog::getText(this, tr("Enter Shipping Address"),
                                                  tr("Shipping Address:"), QLineEdit::Normal,
                                                  "", &ok);

    if (ok && !shippingAddress.isEmpty()) {
        if (m_core && m_currentFriendKey.isValid()) {
            m_core->sendProductPurchaseRequest(m_currentFriendKey, selectedProduct.productId, shippingAddress);
            QMessageBox::information(this, tr("Purchase Request Sent"),
                                     tr("Your request to buy '%1' has been sent to %2.")
                                     .arg(selectedProduct.name)
                                     .arg(m_currentFriendKey.toString().left(12) + "..."));
        } else {
            QMessageBox::critical(this, tr("Error"), tr("Unable to send purchase request. Core or friend key is invalid."));
        }
    } else if (ok && shippingAddress.isEmpty()) {
        QMessageBox::warning(this, tr("Address Required"), tr("Shipping address cannot be empty."));
    }
}

// Required for Q_OBJECT
#include "moc_friendstoreviewwidget.cpp"
#include <QGroupBox> // For detailsGroup
#include <QFormLayout> // For detailsLayout
```

Next, I'll modify `ChatForm`.
