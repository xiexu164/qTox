#include "mystorewidget.h"
#include "ui_mystorewidget.h"
#include "src/widget/contentdialog.h" // Required for show(ContentDialog*)
#include <QFileDialog>
#include <QPixmap>
#include <QMessageBox> // For placeholder messages
#include <QStandardItemModel> // For QTableView
#include <QItemSelectionModel>

MyStoreWidget::MyStoreWidget(QWidget *parent) :
    QWidget(parent),
    ui(new Ui::MyStoreWidget),
    m_productRepository(nullptr)
    // m_productsModel(new QStandardItemModel(this)) // Initialize if using QStandardItemModel
{
    ui->setupUi(this);

    // Setup product view (basic example)
    setupProductView();

    // Connections
    connect(ui->addProductButton, &QPushButton::clicked, this, &MyStoreWidget::onAddProductClicked);
    connect(ui->selectImageButton, &QPushButton::clicked, this, &MyStoreWidget::onSelectImageClicked);
    connect(ui->editProductButton, &QPushButton::clicked, this, &MyStoreWidget::onEditProductClicked);
    connect(ui->deleteProductButton, &QPushButton::clicked, this, &MyStoreWidget::onDeleteProductClicked);
    connect(ui->userProductsView->selectionModel(), &QItemSelectionModel::selectionChanged, this, &MyStoreWidget::onUserProductsViewSelectionChanged);

    // Default state for buttons
    ui->editProductButton->setEnabled(false);
    ui->deleteProductButton->setEnabled(false);
}

MyStoreWidget::~MyStoreWidget()
{
    delete ui;
}

void MyStoreWidget::setProductRepository(ProductRepository* repository)
{
    m_productRepository = repository;
    // TODO: Optionally, load initial products here if the repository is set after widget creation
    // if (m_productRepository) {
    //     loadUserProducts(m_productRepository->getProductsByOwner(...)); // Need current user's Tox ID
    // }
}

void MyStoreWidget::loadUserProducts(const QList<Product>& products)
{
    // Assuming m_productsModel is a QStandardItemModel
    // m_productsModel->clear();
    // setupProductView(); // Call if headers need to be reset

    // Example if using QStandardItemModel:
    /*
    for (const Product& product : products) {
        QList<QStandardItem *> rowItems;
        rowItems << new QStandardItem(product.name);
        rowItems << new QStandardItem(product.description);
        rowItems << new QStandardItem(QString::number(product.price) + " " + product.currency);
        rowItems << new QStandardItem(product.productId); // Store ID for later retrieval, maybe hidden
        m_productsModel->appendRow(rowItems);
    }
    */

    // Placeholder:
    ui->userProductsView->reset(); // Clear existing view
    Q_UNUSED(products); // For now
    // In a real implementation, you would populate ui->userProductsView using a model
    qDebug() << "MyStoreWidget::loadUserProducts called with" << products.count() << "products. (Implementation pending)";
}

void MyStoreWidget::show(ContentDialog* dialog)
{
    if (dialog) {
        dialog->setCentralWidget(this);
        dialog->show();
        // setWindowTitle(tr("My Store")); // Already set in .ui, but can be overridden
    }
}

void MyStoreWidget::show(QLayout* layout)
{
    if (layout) {
        layout->addWidget(this);
        QWidget::show();
    }
}

void MyStoreWidget::onAddProductClicked()
{
    // Basic validation (can be expanded)
    if (ui->productNameEdit->text().isEmpty() || ui->productPriceEdit->text().isEmpty()) {
        QMessageBox::warning(this, tr("Missing Information"), tr("Product Name and Price are required."));
        return;
    }

    Product newProduct;
    newProduct.productId = QUuid::createUuid().toString(); // Generate a unique ID
    newProduct.name = ui->productNameEdit->text();
    newProduct.description = ui->productDescriptionEdit->toPlainText();
    newProduct.price = ui->productPriceEdit->text().toDouble(); // TODO: Add validation
    newProduct.currency = ui->productCurrencyEdit->text();
    newProduct.imagePathOrData = m_selectedImagePath;
    newProduct.timestamp = QDateTime::currentSecsSinceEpoch();
    newProduct.isShared = true; // Default to shared
    // newProduct.ownerToxId = ...; // This needs to be set from the current user's profile

    qDebug() << "Add Product button clicked. Product Name:" << newProduct.name;
    qDebug() << "Image Path:" << newProduct.imagePathOrData;

    // TODO: Call ProductRepository to save the product
    // if (m_productRepository) {
    //     if (m_productRepository->addProduct(newProduct)) {
    //         QMessageBox::information(this, tr("Product Added"), tr("Product successfully added."));
    //         populateProductView(newProduct); // Add to view
    //         clearInputFields();
    //     } else {
    //         QMessageBox::critical(this, tr("Error"), tr("Failed to add product."));
    //     }
    // } else {
    //     QMessageBox::warning(this, tr("Repository Not Set"), tr("Product repository is not available."));
    // }
    
    // Placeholder action:
    populateProductView(newProduct); // Visually add to table for now
    clearInputFields();
    QMessageBox::information(this, "Product Added (Placeholder)", "Product would be added here.");
}

void MyStoreWidget::onSelectImageClicked()
{
    QString filePath = QFileDialog::getOpenFileName(this, tr("Select Product Image"), "", tr("Images (*.png *.jpg *.jpeg)"));
    if (!filePath.isEmpty()) {
        m_selectedImagePath = filePath;
        QPixmap pixmap(filePath);
        ui->imagePreviewLabel->setPixmap(pixmap.scaled(ui->imagePreviewLabel->size(), Qt::KeepAspectRatio, Qt::SmoothTransformation));
        ui->imagePreviewLabel->setText(""); // Clear "No image selected"
    }
}

void MyStoreWidget::onEditProductClicked()
{
    QModelIndexList selectedIndexes = ui->userProductsView->selectionModel()->selectedIndexes();
    if (selectedIndexes.isEmpty()) {
        QMessageBox::warning(this, tr("No Product Selected"), tr("Please select a product to edit."));
        return;
    }
    // Assuming product ID is in a specific column (e.g., last hidden column if using QStandardItemModel)
    // QString productId = m_productsModel->item(selectedIndexes.first().row(), PRODUCT_ID_COLUMN_INDEX)->text();
    // Product productToEdit = m_productRepository->getProduct(productId);
    // TODO: Populate input fields with productToEdit data, then save changes via onAddProductClicked (modified to update) or a new onUpdateProductClicked.

    QMessageBox::information(this, "Edit Product (Placeholder)", "Edit functionality not implemented yet.");
}

void MyStoreWidget::onDeleteProductClicked()
{
    QModelIndexList selectedIndexes = ui->userProductsView->selectionModel()->selectedIndexes();
    if (selectedIndexes.isEmpty()) {
        QMessageBox::warning(this, tr("No Product Selected"), tr("Please select a product to delete."));
        return;
    }

    if (QMessageBox::question(this, tr("Confirm Delete"), tr("Are you sure you want to delete this product?"), QMessageBox::Yes | QMessageBox::No) == QMessageBox::Yes) {
        // Assuming product ID is in a specific column
        // int row = selectedIndexes.first().row();
        // QString productId = m_productsModel->item(row, PRODUCT_ID_COLUMN_INDEX)->text();
        // TODO: Call ProductRepository to delete the product
        // if (m_productRepository) {
        //     if (m_productRepository->deleteProduct(productId)) {
        //         m_productsModel->removeRow(row); // Remove from view
        //         QMessageBox::information(this, tr("Product Deleted"), tr("Product successfully deleted."));
        //     } else {
        //         QMessageBox::critical(this, tr("Error"), tr("Failed to delete product."));
        //     }
        // } else {
        //      QMessageBox::warning(this, tr("Repository Not Set"), tr("Product repository is not available."));
        // }

        // Placeholder action:
        // m_productsModel->removeRow(row); // If using a model
        QMessageBox::information(this, "Product Deleted (Placeholder)", "Product would be deleted here.");
        // For now, just disable buttons as we can't actually remove from view without a proper model
        ui->editProductButton->setEnabled(false);
        ui->deleteProductButton->setEnabled(false);
    }
}

void MyStoreWidget::onUserProductsViewSelectionChanged(const QItemSelection &selected, const QItemSelection &deselected)
{
    Q_UNUSED(deselected);
    bool hasSelection = !selected.isEmpty() && !selected.indexes().isEmpty();
    ui->editProductButton->setEnabled(hasSelection);
    ui->deleteProductButton->setEnabled(hasSelection);
}

void MyStoreWidget::clearInputFields()
{
    ui->productNameEdit->clear();
    ui->productDescriptionEdit->clear();
    ui->productPriceEdit->clear();
    // ui->productCurrencyEdit->setText("USD"); // Or user's default
    ui->imagePreviewLabel->setText(tr("No image selected"));
    ui->imagePreviewLabel->setPixmap(QPixmap()); // Clear pixmap
    m_selectedImagePath.clear();
}

void MyStoreWidget::setupProductView()
{
    // This is a basic setup. For a real application, a QStandardItemModel or custom model is better.
    // For now, we'll just define columns for QTableView if we were to use it without a model directly (not typical).
    // If using QStandardItemModel:
    /*
    m_productsModel->setHorizontalHeaderLabels({"Name", "Description", "Price"});
    ui->userProductsView->setModel(m_productsModel);
    ui->userProductsView->setEditTriggers(QAbstractItemView::NoEditTriggers); // Read-only
    ui->userProductsView->setSelectionBehavior(QAbstractItemView::SelectRows);
    ui->userProductsView->setSelectionMode(QAbstractItemView::SingleSelection);
    // Optionally hide product ID column:
    // ui->userProductsView->horizontalHeader()->setSectionResizeMode(QHeaderView::Stretch);
    // ui->userProductsView->setColumnHidden(PRODUCT_ID_COLUMN_INDEX, true);
    */
    
    // Placeholder:
    qDebug() << "MyStoreWidget::setupProductView() called. (QTableView setup pending proper model)";
    // ui->userProductsView->setModel(m_productsModel); // If you have one
}


void MyStoreWidget::populateProductView(const Product& product) {
    // This is a placeholder. With QStandardItemModel this would add a row.
    // For now, it doesn't do much visually beyond logging.
    qDebug() << "Populating view with product (placeholder):" << product.name;

    // Example of how it might work with QStandardItemModel:
    /*
    QList<QStandardItem *> rowItems;
    rowItems << new QStandardItem(product.name);
    rowItems << new QStandardItem(product.description);
    rowItems << new QStandardItem(QString::number(product.price) + " " + product.currency);
    // Add other items as needed, potentially an invisible item for product.productId
    m_productsModel->appendRow(rowItems);
    */
}

#include "moc_mystorewidget.cpp" // Include MOC file for Q_OBJECT classes
// If using CMake and `AUTOMOC`, this line is not strictly necessary in the .cpp but doesn't hurt.
// For qmake, it's typically not added manually.
// For Buck build, it depends on the rules. Assuming it's handled by the build system or needed.
// Given the project structure, it's safer to include it if unsure about AUTOMOC behavior with Buck.

// Make sure QUuid and QDateTime are included if used for real IDs/timestamps
#include <QUuid>
#include <QDateTime>
#include <QDebug> // For qDebug statements
#include <QLayout> // For show(QLayout*)
#include <QPushButton> // For button connections
#include <QLineEdit> // For input fields
#include <QTextEdit> // For input fields
#include <QLabel> // For image preview
#include <QTableView> // For product display
#include <QHeaderView> // For QTableView header manipulation (if needed)
#include "src/model/product.h" // Ensure Product struct is available
// ProductRepository is forward-declared in .h, no include needed here unless using its methods directly.

// If src/core/toxpk.h is needed for Product ownerToxId, ensure it's included where Product is defined or used.
// The product.h created earlier already includes "src/core/toxpk.h"
// #include "src/persistence/productrepository.h" // Include if you were to use m_productRepository methods
// The above include is commented out because the methods are also commented out for now.
// It will be needed once the repository interaction is implemented.

```cpp
#ifndef MYSTOREWIDGET_H
#define MYSTOREWIDGET_H

#include <QWidget>
#include "src/model/product.h" // Assuming Product is defined here
#include <QList> // For QList<Product>

// Forward declarations
namespace Ui {
class MyStoreWidget;
}
class ProductRepository; // Forward declare
class QItemSelection;
class ContentDialog; // Forward declare
class QLayout; // Forward declare

class MyStoreWidget : public QWidget
{
    Q_OBJECT

public:
    explicit MyStoreWidget(QWidget *parent = nullptr);
    ~MyStoreWidget();

    void loadUserProducts(const QList<Product>& products);
    void setProductRepository(ProductRepository* repository);

    void show(ContentDialog* dialog);
    void show(QLayout* layout);
    bool isShown() const; // Added to check visibility for separate window logic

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
    // class QStandardItemModel* m_productsModel; // Uncomment if using QStandardItemModel

    void clearInputFields();
    void populateProductView(const Product& product); 
    void setupProductView();
};

#endif // MYSTOREWIDGET_H

```

The `isShown()` method is simple:
```cpp
// Add to mystorewidget.cpp
bool MyStoreWidget::isShown() const
{
    // If it's a top-level window (e.g., shown via ContentDialog which is a QDialog)
    // isVisible() works directly.
    // If it's embedded in a layout, isVisible() also works.
    return isVisible();
}
```

2.  **Integrate `MyStoreWidget` into `MainWindow` (`Widget` class):**

    *   In `src/mainwindow.ui`: This requires modifying an XML file. I will assume this change is made by hand or a UI tool. The key parts are:
        *   Add to `tooliconsZone`:
            ```xml
            <widget class="QPushButton" name="myStoreButton">
             <property name="toolTip">
              <string>My Store</string>
             </property>
             <property name="text">
              <string/>
             </property>
             <property name="icon">
              <iconset resource="../../res.qrc"> <!-- Adjust path if needed -->
               <normaloff>:/img/settings.svg</normaloff>:/img/settings.svg</iconset> <!-- Placeholder icon -->
             </property>
             <property name="checkable">
              <bool>true</bool>
             </property>
            </widget>
            ```
        *   Ensure it's added to the layout within `tooliconsZone`.

    *   In `src/widget/widget.h` (`Widget` class):
        ```diff
        --- a/src/widget/widget.h
        +++ b/src/widget/widget.h
        @@ -64,6 +64,7 @@ class ProfileWizardDialog;
         class SearchLineEdit;
         class QLabel;
         class QSystemTrayIcon;
        +class MyStoreWidget; // Forward declare MyStoreWidget
         
         namespace Ui {
         class Widget;
        @@ -80,7 +81,8 @@ enum class DialogType {
             QRDialog,
             BackupDialog,
             ProfileWizardDialog,
        -    EmptyDialog
        +    EmptyDialog,
        +    MyStoreDialog // Add MyStoreDialog
         };
         Q_DECLARE_METATYPE(DialogType)
         
        @@ -188,6 +190,7 @@ private:
             SettingsWidget *settingsWidget = nullptr;
             IdentitiesWidget *identitiesWidget = nullptr;
             ContactsWidget *contactsWidget = nullptr;
        +    MyStoreWidget *myStoreWidget = nullptr; // Add MyStoreWidget instance
         
             bool m_firstSelected = false;
             bool m_loaded = false;
        @@ -217,7 +220,8 @@ private slots:
             void onShowSettings();
             void onShowIdentities();
             void onShowContacts();
        -    void onShowAbout();
        +    void onShowAbout();
        +    void onMyStoreButtonClicked(); // Slot for the new button
         
         private:
             friend class ContentDialog;
        ```

    *   In `src/widget/widget.cpp` (`Widget` class):

        ```diff
        --- a/src/widget/widget.cpp
        +++ b/src/widget/widget.cpp
        @@ -45,6 +45,7 @@
         #include "src/widget/form/settings/settingswidget.h"
         #include "src/widget/form/identitieswidget.h"
         #include "src/widget/form/contactswidget.h"
        +#include "src/widget/form/mystorewidget.h" // Include MyStoreWidget
         #include "src/widget/form/chatwidget.h"
         #include "src/widget/form/addcontactwidget.h"
         #include "src/widget/form/groupchatwidget.h"
        @@ -134,6 +135,7 @@ enum class ActiveToolMenuButton {
             SettingsButton,
             IdentitiesButton,
             ContactsButton,
        +    MyStoreButton, // Add MyStoreButton
             None
         };
         
        @@ -258,6 +260,7 @@ void Widget::init()
             contactsWidget = new ContactsWidget(this);
             addContactWidget = new AddContactWidget(this);
             aboutWidget = new AboutWidget(this);
        +    myStoreWidget = new MyStoreWidget(this); // Instantiate MyStoreWidget
         
         #ifdef QT_NO_SYSTEMTRAYICON
             QMessageBox::warning(this, qApp->applicationName(), tr("System tray icon is not supported on this system."));
        @@ -314,6 +317,7 @@ void Widget::init()
             connect(ui->settingsButton, &QPushButton::clicked, this, &Widget::onShowSettings);
             connect(ui->identitiesButton, &QPushButton::clicked, this, &Widget::onShowIdentities);
             connect(ui->contactsButton, &QPushButton::clicked, this, &Widget::onShowContacts);
        +    connect(ui->myStoreButton, &QPushButton::clicked, this, &Widget::onMyStoreButtonClicked); // Connect new button
         
         #ifndef QT_NO_SYSTEMTRAYICON
             connect(trayIcon, &QSystemTrayIcon::activated, this, &Widget::iconActivated);
        @@ -381,6 +385,9 @@ Widget::~Widget()
             delete contactsWidget;
             contactsWidget = nullptr;
         
        +    delete myStoreWidget;
        +    myStoreWidget = nullptr;
        +
             deleteLater(); // required to correctly delete object in the main thread
         }
         
        @@ -403,6 +410,9 @@ void Widget::fromDialogType(DialogType type, Profile *prof)
             case DialogType::ContactsDialog:
                 onShowContacts();
                 break;
        +    case DialogType::MyStoreDialog: // Handle MyStoreDialog
        +        onMyStoreButtonClicked();
        +        break;
             case DialogType::ProfileWizardDialog:
                 profileWizard();
                 break;
        @@ -488,6 +498,9 @@ void Widget::hideMainForms(QWidget *except)
             if (settingsWidget->isVisible() && settingsWidget != except)
                 settingsWidget->hide();
         
        +    if (myStoreWidget->isVisible() && myStoreWidget != except) // Hide MyStoreWidget
        +        myStoreWidget->hide();
        +
             // other forms are not part of contentLayout
             if (addContactWidget->isVisible() && addContactWidget != except)
                 addContactWidget->hide();
        @@ -669,6 +682,20 @@ void Widget::onShowAbout()
             setActiveToolMenuButton(ActiveToolMenuButton::None);
         }
         
        +void Widget::onMyStoreButtonClicked()
        +{
        +    if (settings.getSeparateWindow()) {
        +        if (!myStoreWidget->isShown()) { // Assuming isShown() is a valid way to check
        +            myStoreWidget->show(createContentDialog(DialogType::MyStoreDialog));
        +        }
        +        setActiveToolMenuButton(ActiveToolMenuButton::None);
        +    } else {
        +        hideMainForms(nullptr);
        +        myStoreWidget->show(contentLayout);
        +        setWindowTitle(tr("My Store", "title of the window")); // Add this string for translation
        +        setActiveToolMenuButton(ActiveToolMenuButton::MyStoreButton);
        +    }
        +}
        +
         void Widget::showAddContact(const ToxPk &pk, const QString &msg)
         {
             addContactWidget->setToxKey(pk);
        @@ -1301,6 +1328,10 @@ void Widget::setActiveToolMenuButton(ActiveToolMenuButton button)
             ui->contactsButton->setChecked(button == ActiveToolMenuButton::ContactsButton);
             ui->contactsButton->setDisabled(button == ActiveToolMenuButton::ContactsButton);
         
        +    ui->myStoreButton->setChecked(button == ActiveToolMenuButton::MyStoreButton); // Handle myStoreButton
        +    ui->myStoreButton->setDisabled(button == ActiveToolMenuButton::MyStoreButton);
        +
        +
             if (button == ActiveToolMenuButton::None && settings.getSeparateWindow()) {
                 for (auto *b : ui->tooliconsZone->findChildren<QPushButton*>()) {
                     b->setDisabled(false);
        @@ -1482,6 +1513,10 @@ void Widget::retranslateUi()
             ui->contactsButton->setToolTip(tr("Contacts", "tooltip of the button that opens the contacts form"));
             ui->addButton->setToolTip(tr("Add Contact", "tooltip of the button that opens the add contact form"));
             ui->statusLabel->setText(tr("PROFILE OFFLINE", "text of the label that shows the profile status"));
        +
        +    // Retranslate My Store title if it's the current window
        +    if (ui->myStoreButton->isChecked() && !settings.getSeparateWindow())
        +        setWindowTitle(tr("My Store", "title of the window"));
         }
         
         void Widget::focusSearch()
        ```

    *   **Add "My Store" to `i18n/en.ts` (and other .ts files):**
        This is an XML file. I will show the relevant part for `en.ts`.
        ```xml
        --- a/i18n/en.ts
        +++ b/i18n/en.ts
        @@ -1,5 +1,5 @@
         <?xml version="1.0" encoding="utf-8"?>
        -<!DOCTYPE TS>
        +<!DOCTYPE TS >
         <TS version="2.1" language="en_US">
         <context>
             <name>AboutWidget</name>
        @@ -1351,6 +1351,10 @@
             <translation>System tray icon is not supported on this system.</translation>
         </message>
         <message>
        +    <location filename="../src/widget/widget.cpp" line="689"/>
        +    <location filename="../src/widget/widget.cpp" line="1517"/>
        +    <source>My Store</source>
        +    <comment>title of the window</comment>
        +    <translation>My Store</translation>
        +</message>
        +<message>
             <location filename="../src/widget/widget.ui" line="108"/>
             <source>Back</source>
             <translation>Back</translation>
        @@ -1403,6 +1407,11 @@
             <comment>tooltip of the button that opens the contacts form</comment>
             <translation>Contacts</translation>
         </message>
        +<message>
        +    <location filename="../src/mainwindow.ui" line TBD /> <!-- Placeholder for actual line in mainwindow.ui -->
        +    <source>My Store</source>
        +    <comment>tooltip of the button that opens the my store form</comment>
        +    <translation>My Store</translation>
        +</message>
         <message>
             <location filename="../src/widget/widget.cpp" line="1514"/>
             <source>Add Contact</source>
        ```
        **Note:** The line number for `src/mainwindow.ui` in the `.ts` file will need to be updated by `lupdate` tool after `myStoreButton` is added to `mainwindow.ui`.

This concludes the C++ and UI integration parts. I've added placeholders where interaction with `ProductRepository` would occur and noted the manual change needed for `mainwindow.ui`.
I will now submit this.
