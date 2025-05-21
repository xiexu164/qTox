#include "productsearchresultswidget.h"
#include "src/core/core.h" // For sending P2P messages
#include "src/model/product.h"
#include "src/widget/contentdialog.h" // For show(ContentDialog*)

#include <QTableView>
#include <QPushButton>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QLabel>
#include <QStandardItemModel>
#include <QHeaderView>
#include <QInputDialog>
#include <QMessageBox>
#include <QDebug>     // For qDebug statements
#include <QGroupBox>  // For detailsGroup
#include <QFormLayout> // For detailsLayout
#include <QLayout>     // For show(QLayout*)


ProductSearchResultsWidget::ProductSearchResultsWidget(Core* coreInstance, QWidget *parent)
    : QWidget(parent), m_core(coreInstance)
{
    setupUi(); // Programmatic UI setup

    connect(m_buyButton, &QPushButton::clicked, this, &ProductSearchResultsWidget::onBuyButtonClicked);
    connect(m_resultsView->selectionModel(), &QItemSelectionModel::currentChanged, this, &ProductSearchResultsWidget::onProductSelected);
}

ProductSearchResultsWidget::~ProductSearchResultsWidget()
{
    // m_resultsModel is parented to this, so it will be deleted automatically.
}

void ProductSearchResultsWidget::setupUi()
{
    QVBoxLayout* mainLayout = new QVBoxLayout(this);

    // Product Details Area
    QGroupBox* detailsGroup = new QGroupBox(tr("Selected Product"), this);
    QFormLayout* detailsLayout = new QFormLayout(detailsGroup);
    m_selectedProductNameLabel = new QLabel(tr("Name: N/A"), this);
    m_selectedProductDescriptionLabel = new QLabel(tr("Description: N/A"), this);
    m_selectedProductPriceLabel = new QLabel(tr("Price: N/A"), this);
    m_selectedProductOwnerLabel = new QLabel(tr("Seller: N/A"), this); // Added seller label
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
    m_buyButton->setEnabled(false); // Disabled until a product is selected
    mainLayout->addWidget(m_buyButton);

    setLayout(mainLayout);

    // Setup model headers
    QStringList headers = {tr("Name"), tr("Description"), tr("Price"), tr("Currency"), tr("Seller (Tox ID)"), tr("Product ID")};
    m_resultsModel->setHorizontalHeaderLabels(headers);
    m_resultsView->setColumnHidden(headers.indexOf(tr("Product ID")), true); // Hide Product ID column
    // m_resultsView->setColumnHidden(headers.indexOf(tr("Seller (Tox ID)")), true); // Optionally hide Seller Tox ID if too noisy
}

void ProductSearchResultsWidget::displayResults(const QList<Product>& products)
{
    m_currentResults = products;
    m_resultsModel->removeRows(0, m_resultsModel->rowCount());

    for (const Product& product : products) {
        QList<QStandardItem*> rowItems;
        rowItems.append(new QStandardItem(product.name));
        rowItems.append(new QStandardItem(product.description));
        rowItems.append(new QStandardItem(QString::number(product.price)));
        rowItems.append(new QStandardItem(product.currency));
        rowItems.append(new QStandardItem(product.ownerToxId.toString())); // Display owner Tox ID
        rowItems.append(new QStandardItem(product.productId));       // For internal use

        QVariant productData;
        productData.setValue(product);
        rowItems.first()->setData(productData, Qt::UserRole + 1); // Store full product in first item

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
    QModelIndex nameIndex = m_resultsModel->index(index.row(), 0); // Product data stored in the 'Name' item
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
    
    // Check if buying own product
    if (m_core && m_core->getSelfPublicKey() == selectedProduct.ownerToxId) {
        QMessageBox::information(this, tr("Cannot Buy Own Product"), tr("You cannot purchase a product you own."));
        return;
    }

    bool ok;
    QString shippingAddress = QInputDialog::getText(this, tr("Enter Shipping Address"),
                                                  tr("Shipping Address:"), QLineEdit::Normal,
                                                  "", &ok);

    if (ok && !shippingAddress.isEmpty()) {
        if (m_core) {
            m_core->sendProductPurchaseRequest(selectedProduct.ownerToxId, selectedProduct.productId, shippingAddress);
            QMessageBox::information(this, tr("Purchase Request Sent"),
                                     tr("Your request to buy '%1' has been sent to the seller.")
                                     .arg(selectedProduct.name));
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

// Required for Q_OBJECT
#include "moc_productsearchresultswidget.cpp"
```

**2. Modify `MainWindow` (Widget class and UI)**

*   **`src/mainwindow.ui` (Conceptual Changes):**
    I'll describe the changes needed. These would typically be done using Qt Designer.
    1.  In the main `Widget` or a suitable toolbar (e.g., `tooliconsZone` or a new one):
        *   Add a `QLineEdit` named `productSearchEdit`.
        *   Add a `QPushButton` named `productSearchButton` with text "Search Products" or an icon.
    *Example structure (simplified, actual placement depends on desired layout):*
    ```xml
    <!-- Possibly within a new QHBoxLayout or QToolBar in mainwindow.ui -->
    <widget class="QLineEdit" name="productSearchEdit">
        <property name="placeholderText">
            <string>Search for products...</string>
        </property>
    </widget>
    <widget class="QPushButton" name="productSearchButton">
        <property name="text">
            <string>Search</string>
        </property>
        <!-- <property name="icon"> -->
            <!-- <iconset resource="../../res.qrc"> -->
                <!-- <normaloff>:/img/search.svg</normaloff>:/img/search.svg</iconset> -->
        <!-- </property> -->
    </widget>
    ```
    For this task, I will proceed by adding these UI elements programmatically in `Widget::init()` if direct UI file modification is not possible, and place them within `tooliconsZone` for simplicity.

*   **`src/widget/widget.h` Modifications:**
    (Will do this in the next step with a `replace_with_git_merge_diff`)

*   **`src/widget/widget.cpp` Modifications:**
    (Will do this in the next step with a `replace_with_git_merge_diff`)

Now, I'll proceed to modify `widget.h` and `widget.cpp`.
