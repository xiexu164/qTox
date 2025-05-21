#include "mystorewidget.h"
#include "ui_mystorewidget.h" // Assuming this is generated from mystorewidget.ui
#include "src/core/core.h"   // For m_core->getSelfPublicKey()
#include "src/widget/contentdialog.h" 
#include "src/model/product.h" // For Product struct

#include <QFileDialog>
#include <QPixmap>
#include <QMessageBox>
#include <QStandardItemModel>
#include <QItemSelectionModel>
#include <QUuid>      // For generating product IDs
#include <QDateTime>  // For timestamps
#include <QDebug>     // For qDebug statements

MyStoreWidget::MyStoreWidget(Core* coreInstance, QWidget *parent) :
    QWidget(parent),
    ui(new Ui::MyStoreWidget),
    m_core(coreInstance),
    m_productRepository(nullptr),
    m_productsModel(new QStandardItemModel(this)) // Initialize model
{
    Q_ASSERT(m_core != nullptr);
    ui->setupUi(this);

    setupProductView();

    // Connections
    connect(ui->addProductButton, &QPushButton::clicked, this, &MyStoreWidget::onAddOrUpdateProductClicked);
    connect(ui->selectImageButton, &QPushButton::clicked, this, &MyStoreWidget::onSelectImageClicked);
    connect(ui->editProductButton, &QPushButton::clicked, this, &MyStoreWidget::onEditProductClicked);
    connect(ui->deleteProductButton, &QPushButton::clicked, this, &MyStoreWidget::onDeleteProductClicked);
    
    // Connect selection model to slot
    QItemSelectionModel *selectionModel = ui->userProductsView->selectionModel();
    if (selectionModel) { // Ensure selectionModel is valid before connecting
        connect(selectionModel, &QItemSelectionModel::selectionChanged, 
                this, &MyStoreWidget::onUserProductsViewSelectionChanged);
    } else {
        qWarning() << "MyStoreWidget: QTableView selection model is null, cannot connect selectionChanged.";
    }


    // Default state for buttons
    ui->editProductButton->setEnabled(false);
    ui->deleteProductButton->setEnabled(false);
    ui->addProductButton->setText(tr("Add Product")); // Default button text
}

MyStoreWidget::~MyStoreWidget()
{
    delete ui;
    // m_productsModel is child of this, automatically deleted
}

void MyStoreWidget::setProductRepository(ProductRepository* repository)
{
    m_productRepository = repository;
}

void MyStoreWidget::loadUserProducts()
{
    if (!m_productRepository) {
        qWarning() << "MyStoreWidget::loadUserProducts: ProductRepository is not set.";
        m_productsModel->clear(); // Clear view if repo not available
        setupProductView(); // Reset headers
        return;
    }
    if (!m_core) {
        qWarning() << "MyStoreWidget::loadUserProducts: Core instance is not set.";
        m_productsModel->clear();
        setupProductView();
        return;
    }

    ToxPk selfKey = m_core->getSelfPublicKey();
    QList<Product> products = m_productRepository->getProductsByOwner(selfKey);

    m_productsModel->clear();
    setupProductView(); // Re-apply headers after clearing

    for (const Product& product : products) {
        populateProductInView(product);
    }
    ui->userProductsView->resizeColumnsToContents();
}


void MyStoreWidget::onAddOrUpdateProductClicked()
{
    if (!m_productRepository || !m_core) {
        QMessageBox::critical(this, tr("Error"), tr("Repository or Core not available. Cannot save product."));
        return;
    }

    if (ui->productNameEdit->text().isEmpty() || ui->productPriceEdit->text().toDouble() <= 0) {
        QMessageBox::warning(this, tr("Missing Information"), tr("Product Name and a valid Price are required."));
        return;
    }

    Product product = getProductFromInputFields();

    bool success = false;
    if (m_editingProductId.isEmpty()) { // Adding new product
        product.productId = QUuid::createUuid().toString();
        product.ownerToxId = m_core->getSelfPublicKey();
        product.timestamp = QDateTime::currentSecsSinceEpoch();
        success = m_productRepository->addProduct(product);
        if (success) {
            QMessageBox::information(this, tr("Product Added"), tr("Product successfully added."));
        }
    } else { // Updating existing product
        product.productId = m_editingProductId;
        // ownerToxId and timestamp should ideally be preserved from the original loaded product
        // For simplicity, we re-set ownerToxId. Timestamp could be updated or kept.
        product.ownerToxId = m_core->getSelfPublicKey(); 
        Product originalProduct = m_productRepository->getProduct(m_editingProductId);
        product.timestamp = originalProduct.timestamp; // Keep original timestamp or update? For now, keep.
                                                       // If you want to update timestamp: product.timestamp = QDateTime::currentSecsSinceEpoch();


        success = m_productRepository->updateProduct(product);
        if (success) {
            QMessageBox::information(this, tr("Product Updated"), tr("Product successfully updated."));
        }
    }

    if (success) {
        loadUserProducts(); // Refresh the list/view
        clearInputFields(); // Clear fields and reset button
    } else {
        QMessageBox::critical(this, tr("Error"), tr("Failed to save product to database."));
    }
}

void MyStoreWidget::onSelectImageClicked()
{
    QString filePath = QFileDialog::getOpenFileName(this, tr("Select Product Image"), "", tr("Images (*.png *.jpg *.jpeg)"));
    if (!filePath.isEmpty()) {
        m_selectedImagePath = filePath;
        QPixmap pixmap(filePath);
        ui->imagePreviewLabel->setPixmap(pixmap.scaled(ui->imagePreviewLabel->size(), Qt::KeepAspectRatio, Qt::SmoothTransformation));
        ui->imagePreviewLabel->setText(""); 
    }
}

void MyStoreWidget::onEditProductClicked()
{
    QModelIndexList selectedIndexes = ui->userProductsView->selectionModel()->selectedIndexes();
    if (selectedIndexes.isEmpty()) {
        QMessageBox::warning(this, tr("No Product Selected"), tr("Please select a product to edit."));
        return;
    }

    // Retrieve product ID from the hidden ID column of the selected row
    QModelIndex idIndex = m_productsModel->index(selectedIndexes.first().row(), m_productsModel->columnCount() -1 ); // ID is last column
    QString productId = m_productsModel->data(idIndex).toString();

    if (!m_productRepository) {
        QMessageBox::critical(this, tr("Error"), tr("Product repository not available."));
        return;
    }
    Product productToEdit = m_productRepository->getProduct(productId);

    if (productToEdit.productId.isEmpty()) {
        QMessageBox::critical(this, tr("Error"), tr("Could not retrieve product details for editing."));
        return;
    }

    setInputFieldsFromProduct(productToEdit);
    m_editingProductId = productToEdit.productId; // Store ID for update
    ui->addProductButton->setText(tr("Save Changes"));
}

void MyStoreWidget::onDeleteProductClicked()
{
    QModelIndexList selectedIndexes = ui->userProductsView->selectionModel()->selectedIndexes();
    if (selectedIndexes.isEmpty()) {
        QMessageBox::warning(this, tr("No Product Selected"), tr("Please select a product to delete."));
        return;
    }
    
    QModelIndex idIndex = m_productsModel->index(selectedIndexes.first().row(), m_productsModel->columnCount() - 1);
    QString productId = m_productsModel->data(idIndex).toString();

    if (QMessageBox::question(this, tr("Confirm Delete"), tr("Are you sure you want to delete this product? This cannot be undone."), QMessageBox::Yes | QMessageBox::No) == QMessageBox::Yes) {
        if (!m_productRepository) {
             QMessageBox::critical(this, tr("Error"), tr("Product repository not available."));
             return;
        }
        if (m_productRepository->deleteProduct(productId)) {
            QMessageBox::information(this, tr("Product Deleted"), tr("Product successfully deleted."));
            loadUserProducts(); // Refresh list
        } else {
            QMessageBox::critical(this, tr("Error"), tr("Failed to delete product from database."));
        }
    }
}

void MyStoreWidget::onUserProductsViewSelectionChanged(const QItemSelection &selected, const QItemSelection &deselected)
{
    Q_UNUSED(deselected);
    bool hasSelection = !selected.isEmpty() && !selected.indexes().isEmpty();
    ui->editProductButton->setEnabled(hasSelection);
    ui->deleteProductButton->setEnabled(hasSelection);

    // If selection is cleared, and we were in "Save Changes" mode, reset.
    if (!hasSelection && !m_editingProductId.isEmpty()) {
        clearInputFields(); // This also resets m_editingProductId and button text
    }
}

void MyStoreWidget::clearInputFields()
{
    ui->productNameEdit->clear();
    ui->productDescriptionEdit->clear();
    ui->productPriceEdit->clear();
    ui->productCurrencyEdit->setText("USD"); // Reset to default or last used
    ui->imagePreviewLabel->setText(tr("No image selected"));
    ui->imagePreviewLabel->setPixmap(QPixmap()); 
    m_selectedImagePath.clear();
    m_editingProductId.clear(); // Clear editing state
    ui->addProductButton->setText(tr("Add Product")); // Reset button text
}

void MyStoreWidget::setupProductView()
{
    QStringList headers = {tr("Name"), tr("Description"), tr("Price"), tr("Currency"), tr("Image Path"), tr("Timestamp"), tr("ID")};
    m_productsModel->setHorizontalHeaderLabels(headers);
    ui->userProductsView->setModel(m_productsModel);
    ui->userProductsView->setEditTriggers(QAbstractItemView::NoEditTriggers); 
    ui->userProductsView->setSelectionBehavior(QAbstractItemView::SelectRows);
    ui->userProductsView->setSelectionMode(QAbstractItemView::SingleSelection);
    
    ui->userProductsView->setColumnHidden(headers.indexOf(tr("Image Path")), true);
    ui->userProductsView->setColumnHidden(headers.indexOf(tr("Timestamp")), true);
    ui->userProductsView->setColumnHidden(headers.indexOf(tr("ID")), true); // Hide ID column
    ui->userProductsView->resizeColumnsToContents();
}

void MyStoreWidget::populateProductInView(const Product& product, int row)
{
    QList<QStandardItem *> rowItems;
    rowItems.append(new QStandardItem(product.name));
    rowItems.append(new QStandardItem(product.description));
    rowItems.append(new QStandardItem(QString::number(product.price)));
    rowItems.append(new QStandardItem(product.currency));
    rowItems.append(new QStandardItem(product.imagePathOrData));
    rowItems.append(new QStandardItem(QDateTime::fromSecsSinceEpoch(product.timestamp).toString(Qt::ISODate)));
    rowItems.append(new QStandardItem(product.productId)); // Store ID for later retrieval

    // Store the full product data in the first item for easy retrieval if needed,
    // but using the ID column is more robust for edit/delete.
    // QVariant productData;
    // productData.setValue(product);
    // rowItems.first()->setData(productData, Qt::UserRole + 1);

    if (row >= 0 && row < m_productsModel->rowCount()) {
        for (int col = 0; col < rowItems.count(); ++col) {
            m_productsModel->setItem(row, col, rowItems.at(col));
        }
    } else {
        m_productsModel->appendRow(rowItems);
    }
}

Product MyStoreWidget::getProductFromInputFields() const
{
    Product product;
    // productId, ownerToxId, timestamp are set contextually
    product.name = ui->productNameEdit->text();
    product.description = ui->productDescriptionEdit->toPlainText();
    product.price = ui->productPriceEdit->text().toDouble(); 
    product.currency = ui->productCurrencyEdit->text();
    product.imagePathOrData = m_selectedImagePath; // This should be path or base64 data
    product.isShared = true; // Default, can add a checkbox for this
    return product;
}

void MyStoreWidget::setInputFieldsFromProduct(const Product& product)
{
    ui->productNameEdit->setText(product.name);
    ui->productDescriptionEdit->setPlainText(product.description);
    ui->productPriceEdit->setText(QString::number(product.price));
    ui->productCurrencyEdit->setText(product.currency);
    m_selectedImagePath = product.imagePathOrData;

    if (!m_selectedImagePath.isEmpty()) {
        // Assuming imagePathOrData stores a path for now.
        // If it's base64, this needs to be handled differently.
        QPixmap pixmap(m_selectedImagePath);
        if (!pixmap.isNull()) {
            ui->imagePreviewLabel->setPixmap(pixmap.scaled(ui->imagePreviewLabel->size(), Qt::KeepAspectRatio, Qt::SmoothTransformation));
            ui->imagePreviewLabel->setText("");
        } else {
            ui->imagePreviewLabel->setText(tr("Image not found or invalid"));
            ui->imagePreviewLabel->setPixmap(QPixmap());
        }
    } else {
        ui->imagePreviewLabel->setText(tr("No image selected"));
        ui->imagePreviewLabel->setPixmap(QPixmap());
    }
}


void MyStoreWidget::show(ContentDialog* dialog)
{
    if (dialog) {
        dialog->setCentralWidget(this);
        // loadUserProducts(); // Load products when shown
        dialog->show();
    }
}

void MyStoreWidget::show(QLayout* layout)
{
    if (layout) {
        layout->addWidget(this);
        // loadUserProducts(); // Load products when shown
        QWidget::show();
    }
}

bool MyStoreWidget::isShown() const
{
    return isVisible();
}

// #include "moc_mystorewidget.cpp" // Typically not needed if using CMake/qmake correctly configured for MOC
```

**Key changes in `mystorewidget.cpp`:**
*   Constructor now takes `Core* coreInstance`.
*   `m_core` member initialized.
*   `m_productsModel` initialized.
*   `setProductRepository` implemented.
*   `loadUserProducts`:
    *   Checks for `m_productRepository` and `m_core`.
    *   Gets `selfKey` using `m_core->getSelfPublicKey()`.
    *   Fetches products using `m_productRepository->getProductsByOwner(selfKey)`.
    *   Clears and populates `m_productsModel`. Hidden columns for ID, timestamp, image path.
*   `onAddOrUpdateProductClicked` (renamed from `onAddProductClicked`):
    *   Handles both adding a new product and updating an existing one based on `m_editingProductId`.
    *   Generates `productId` using `QUuid` for new products.
    *   Sets `ownerToxId` from `m_core->getSelfPublicKey()`.
    *   Sets `timestamp`.
    *   Calls `m_productRepository->addProduct()` or `m_productRepository->updateProduct()`.
    *   Refreshes view using `loadUserProducts()` and clears fields.
*   `onEditProductClicked`:
    *   Retrieves the selected product's ID from the hidden ID column in the model.
    *   Fetches the full product from `m_productRepository`.
    *   Populates input fields using `setInputFieldsFromProduct`.
    *   Sets `m_editingProductId` and changes "Add Product" button text to "Save Changes".
*   `onDeleteProductClicked`:
    *   Retrieves product ID from the model.
    *   Shows confirmation.
    *   Calls `m_productRepository->deleteProduct()`.
    *   Refreshes view.
*   `onUserProductsViewSelectionChanged`: Enables/disables edit/delete buttons. If selection is cleared while in edit mode, it resets the input fields.
*   `clearInputFields`: Also clears `m_editingProductId` and resets the main button text.
*   `setupProductView`: Configures model headers and hides certain columns.
*   `populateProductInView`: Helper to add/update a product row in the model.
*   `getProductFromInputFields`: Helper to create a `Product` from UI fields.
*   `setInputFieldsFromProduct`: Helper to populate UI fields from a `Product`.
*   `show(ContentDialog* dialog)` and `show(QLayout* layout)`: Commented out `loadUserProducts()` call for now, as it will be called from `Widget::onMyStoreButtonClicked`.

Now, I will provide the complete content for `src/widget/form/productsearchresultswidget.h`.Okay, I have updated `src/widget/form/mystorewidget.cpp`.

Now, I will provide the complete content for `src/widget/form/productsearchresultswidget.h`.
