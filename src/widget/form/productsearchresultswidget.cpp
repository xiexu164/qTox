#include "productsearchresultswidget.h"
#include "src/core/core.h" 
#include "src/model/product.h"
#include "src/widget/contentdialog.h" 

#include <QTableView>
#include <QPushButton>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QLabel>
#include <QStandardItemModel>
#include <QHeaderView>
#include <QInputDialog>
#include <QMessageBox>
#include <QDebug>     
#include <QGroupBox>  
#include <QFormLayout> 
#include <QLayout>     


ProductSearchResultsWidget::ProductSearchResultsWidget(Core* coreInstance, QWidget *parent)
    : QWidget(parent), m_core(coreInstance), m_productRepository(nullptr)
{
    Q_ASSERT(m_core != nullptr);
    setupUi(); 

    connect(m_buyButton, &QPushButton::clicked, this, &ProductSearchResultsWidget::onBuyButtonClicked);
    connect(m_resultsView->selectionModel(), &QItemSelectionModel::currentChanged, this, &ProductSearchResultsWidget::onProductSelected);
}

ProductSearchResultsWidget::~ProductSearchResultsWidget()
{
    // m_resultsModel is parented to this, so it will be deleted automatically.
}

void ProductSearchResultsWidget::setProductRepository(ProductRepository* repository)
{
    m_productRepository = repository;
    // No immediate action needed, repository will be used when search is performed by MainWindow/Widget
}

void ProductSearchResultsWidget::setupUi()
{
    QVBoxLayout* mainLayout = new QVBoxLayout(this);

    QGroupBox* detailsGroup = new QGroupBox(tr("Selected Product"), this);
    QFormLayout* detailsLayout = new QFormLayout(detailsGroup);
    m_selectedProductNameLabel = new QLabel(tr("Name: N/A"), this);
    m_selectedProductDescriptionLabel = new QLabel(tr("Description: N/A"), this);
    m_selectedProductPriceLabel = new QLabel(tr("Price: N/A"), this);
    m_selectedProductOwnerLabel = new QLabel(tr("Seller: N/A"), this); 
    detailsLayout->addRow(m_selectedProductNameLabel);
    detailsLayout->addRow(m_selectedProductDescriptionLabel);
    detailsLayout->addRow(m_selectedProductPriceLabel);
    detailsLayout->addRow(m_selectedProductOwnerLabel);
    mainLayout->addWidget(detailsGroup);

    m_resultsView = new QTableView(this);
    m_resultsModel = new QStandardItemModel(this);
    m_resultsView->setModel(m_resultsModel);
    m_resultsView->setSelectionBehavior(QAbstractItemView::SelectRows);
    m_resultsView->setEditTriggers(QAbstractItemView::NoEditTriggers);
    m_resultsView->setSelectionMode(QAbstractItemView::SingleSelection);
    m_resultsView->horizontalHeader()->setStretchLastSection(true);
    mainLayout->addWidget(m_resultsView);

    m_buyButton = new QPushButton(tr("Buy Selected Product"), this);
    m_buyButton->setEnabled(false); 
    mainLayout->addWidget(m_buyButton);

    setLayout(mainLayout);

    QStringList headers = {tr("Name"), tr("Description"), tr("Price"), tr("Currency"), tr("Seller (Tox ID)"), tr("Product ID")};
    m_resultsModel->setHorizontalHeaderLabels(headers);
    m_resultsView->setColumnHidden(headers.indexOf(tr("Product ID")), true); 
}

void ProductSearchResultsWidget::displayResults(const QList<Product>& products)
{
    // m_currentResults = products; // Not strictly needed if model has all info
    m_resultsModel->removeRows(0, m_resultsModel->rowCount());

    for (const Product& product : products) {
        QList<QStandardItem*> rowItems;
        rowItems.append(new QStandardItem(product.name));
        rowItems.append(new QStandardItem(product.description));
        rowItems.append(new QStandardItem(QString::number(product.price)));
        rowItems.append(new QStandardItem(product.currency));
        rowItems.append(new QStandardItem(product.ownerToxId.toString())); 
        rowItems.append(new QStandardItem(product.productId));       

        QVariant productData;
        productData.setValue(product);
        rowItems.first()->setData(productData, Qt::UserRole + 1); 

        m_resultsModel->appendRow(rowItems);
    }
    m_resultsView->resizeColumnsToContents();
    m_buyButton->setEnabled(false);
    m_selectedProductNameLabel->setText(tr("Name: N/A"));
    m_selectedProductDescriptionLabel->setText(tr("Description: N/A"));
    m_selectedProductPriceLabel->setText(tr("Price: N/A"));
    m_selectedProductOwnerLabel->setText(tr("Seller: N/A"));
}

Product ProductSearchResultsWidget::getProductFromModel(const QModelIndex& index) const
{
    if (!index.isValid()) {
        return Product();
    }
    QModelIndex nameIndex = m_resultsModel->index(index.row(), 0); 
    return nameIndex.data(Qt::UserRole + 1).value<Product>();
}

void ProductSearchResultsWidget::onProductSelected(const QModelIndex& current, const QModelIndex& previous)
{
    Q_UNUSED(previous);
    bool isValidSelection = current.isValid();
    m_buyButton->setEnabled(isValidSelection);

    if (isValidSelection) {
        Product selectedProduct = getProductFromModel(current);
        m_selectedProductNameLabel->setText(tr("Name: %1").arg(selectedProduct.name));
        m_selectedProductDescriptionLabel->setText(tr("Description: %1").arg(selectedProduct.description));
        m_selectedProductPriceLabel->setText(tr("Price: %1 %2").arg(selectedProduct.price).arg(selectedProduct.currency));
        m_selectedProductOwnerLabel->setText(tr("Seller: %1").arg(selectedProduct.ownerToxId.toString().left(12) + "..."));
    } else {
        m_selectedProductNameLabel->setText(tr("Name: N/A"));
        m_selectedProductDescriptionLabel->setText(tr("Description: N/A"));
        m_selectedProductPriceLabel->setText(tr("Price: N/A"));
        m_selectedProductOwnerLabel->setText(tr("Seller: N/A"));
    }
}

void ProductSearchResultsWidget::onBuyButtonClicked()
{
    QModelIndexList selectedIndexes = m_resultsView->selectionModel()->selectedIndexes();
    if (selectedIndexes.isEmpty()) {
        QMessageBox::warning(this, tr("No Product Selected"), tr("Please select a product to buy."));
        return;
    }

    Product selectedProduct = getProductFromModel(selectedIndexes.first());
    if (selectedProduct.productId.isEmpty() || !selectedProduct.ownerToxId.isValid()) {
        QMessageBox::critical(this, tr("Error"), tr("Could not retrieve product or owner details."));
        return;
    }
    
    if (m_core && m_core->getSelfPublicKey() == selectedProduct.ownerToxId) {
        QMessageBox::information(this, tr("Cannot Buy Own Product"), tr("You cannot purchase a product you own."));
        return;
    }

    bool ok;
    // TODO: Later, try to pre-fill with address from Profile settings if available
    QString shippingAddress = QInputDialog::getText(this, tr("Enter Shipping Address"),
                                                  tr("Shipping Address:"), QLineEdit::Normal,
                                                  "", &ok);

    if (ok && !shippingAddress.isEmpty()) {
        if (m_core) {
            m_core->sendProductPurchaseRequest(selectedProduct.ownerToxId, selectedProduct.productId, shippingAddress);
            QMessageBox::information(this, tr("Purchase Request Sent"),
                                     tr("Your request to buy '%1' has been sent to the seller (%2).")
                                     .arg(selectedProduct.name)
                                     .arg(selectedProduct.ownerToxId.toString().left(12) + "..."));
        } else {
            QMessageBox::critical(this, tr("Error"), tr("Unable to send purchase request. Core instance is invalid."));
        }
    } else if (ok && shippingAddress.isEmpty()) {
        QMessageBox::warning(this, tr("Address Required"), tr("Shipping address cannot be empty."));
    }
}

void ProductSearchResultsWidget::show(QLayout* layout)
{
    if (layout) {
        layout->addWidget(this);
        QWidget::show();
    }
}

void ProductSearchResultsWidget::show(ContentDialog* dialog)
{
    if (dialog) {
        dialog->setCentralWidget(this);
        dialog->show();
    }
}

bool ProductSearchResultsWidget::isShown() const
{
    return isVisible();
}

// #include "moc_productsearchresultswidget.cpp" // Typically not needed
```

**Key changes in `productsearchresultswidget.cpp`:**
*   `m_core` member initialized in constructor.
*   `m_productRepository` member added and initialized to `nullptr`.
*   `setProductRepository()` implemented.
*   `onBuyButtonClicked()`:
    *   Added check to prevent buying own product using `m_core->getSelfPublicKey()`.
    *   Shipping address is still prompted via `QInputDialog`.
    *   Calls `m_core->sendProductPurchaseRequest()` to the `selectedProduct.ownerToxId`.

Now, I will provide the complete content for `src/widget/widget.h`.Okay, I have updated `src/widget/form/productsearchresultswidget.h` and `src/widget/form/productsearchresultswidget.cpp`.

Now, I will provide the complete content for `src/widget/widget.h`.
