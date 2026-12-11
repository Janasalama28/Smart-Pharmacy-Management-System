
#include <wx/wx.h>
#include <sqlite3.h>
#include <vector>
#include <memory>

struct Medicine
{
    int id;
    wxString name;
    double price;
    long quantity;
    wxString expiry;
};

struct Sale
{
    int id;
    wxString medicineName;
    long quantity;
    double total;
    wxString date;
};

// Singleton Pattern
class DatabaseManager
{
private:
    sqlite3* db;

    DatabaseManager()
    {
        db = nullptr;

        if (sqlite3_open("pharmacy.db", &db) != SQLITE_OK)
        {
            db = nullptr;
            return;
        }

        const char* medicineSQL =
            "CREATE TABLE IF NOT EXISTS Medicines ("
            "id INTEGER PRIMARY KEY AUTOINCREMENT,"
            "name TEXT NOT NULL,"
            "price REAL NOT NULL,"
            "quantity INTEGER NOT NULL,"
            "expiry TEXT NOT NULL);";

        const char* salesSQL =
            "CREATE TABLE IF NOT EXISTS Sales ("
            "id INTEGER PRIMARY KEY AUTOINCREMENT,"
            "medicine_name TEXT NOT NULL,"
            "quantity INTEGER NOT NULL,"
            "total REAL NOT NULL,"
            "sale_date TEXT DEFAULT CURRENT_TIMESTAMP);";

        sqlite3_exec(db, medicineSQL, nullptr, nullptr, nullptr);
        sqlite3_exec(db, salesSQL, nullptr, nullptr, nullptr);
    }

public:
    DatabaseManager(const DatabaseManager&) = delete;
    DatabaseManager& operator=(const DatabaseManager&) = delete;

    ~DatabaseManager()
    {
        if (db != nullptr)
            sqlite3_close(db);
    }

    static DatabaseManager& GetInstance()
    {
        static DatabaseManager instance;
        return instance;
    }

    bool IsConnected()
    {
        return db != nullptr;
    }

    bool AddMedicine(const Medicine& medicine)
    {
        if (!IsConnected())
            return false;

        const char* sql =
            "INSERT INTO Medicines (name, price, quantity, expiry) "
            "VALUES (?, ?, ?, ?);";

        sqlite3_stmt* stmt = nullptr;

        if (sqlite3_prepare_v2(db, sql, -1, &stmt, nullptr) != SQLITE_OK)
            return false;

        wxScopedCharBuffer name = medicine.name.ToUTF8();
        wxScopedCharBuffer expiry = medicine.expiry.ToUTF8();

        sqlite3_bind_text(stmt, 1, name.data(), -1, SQLITE_TRANSIENT);
        sqlite3_bind_double(stmt, 2, medicine.price);
        sqlite3_bind_int64(stmt, 3, medicine.quantity);
        sqlite3_bind_text(stmt, 4, expiry.data(), -1, SQLITE_TRANSIENT);

        bool success = sqlite3_step(stmt) == SQLITE_DONE;
        sqlite3_finalize(stmt);

        return success;
    }

    bool UpdateMedicine(const Medicine& medicine)
    {
        if (!IsConnected())
            return false;

        const char* sql =
            "UPDATE Medicines SET name=?, price=?, quantity=?, expiry=? "
            "WHERE id=?;";

        sqlite3_stmt* stmt = nullptr;

        if (sqlite3_prepare_v2(db, sql, -1, &stmt, nullptr) != SQLITE_OK)
            return false;

        wxScopedCharBuffer name = medicine.name.ToUTF8();
        wxScopedCharBuffer expiry = medicine.expiry.ToUTF8();

        sqlite3_bind_text(stmt, 1, name.data(), -1, SQLITE_TRANSIENT);
        sqlite3_bind_double(stmt, 2, medicine.price);
        sqlite3_bind_int64(stmt, 3, medicine.quantity);
        sqlite3_bind_text(stmt, 4, expiry.data(), -1, SQLITE_TRANSIENT);
        sqlite3_bind_int(stmt, 5, medicine.id);

        bool success = sqlite3_step(stmt) == SQLITE_DONE;
        sqlite3_finalize(stmt);

        return success;
    }

    bool DeleteMedicine(int id)
    {
        if (!IsConnected())
            return false;

        const char* sql = "DELETE FROM Medicines WHERE id=?;";
        sqlite3_stmt* stmt = nullptr;

        if (sqlite3_prepare_v2(db, sql, -1, &stmt, nullptr) != SQLITE_OK)
            return false;

        sqlite3_bind_int(stmt, 1, id);

        bool success = sqlite3_step(stmt) == SQLITE_DONE;
        sqlite3_finalize(stmt);

        return success;
    }

    std::vector<Medicine> GetMedicines()
    {
        std::vector<Medicine> medicines;

        if (!IsConnected())
            return medicines;

        const char* sql =
            "SELECT id, name, price, quantity, expiry FROM Medicines;";

        sqlite3_stmt* stmt = nullptr;

        if (sqlite3_prepare_v2(db, sql, -1, &stmt, nullptr) != SQLITE_OK)
            return medicines;

        while (sqlite3_step(stmt) == SQLITE_ROW)
        {
            Medicine medicine;

            medicine.id = sqlite3_column_int(stmt, 0);

            const char* name =
                (const char*)sqlite3_column_text(stmt, 1);

            const char* expiry =
                (const char*)sqlite3_column_text(stmt, 4);

            medicine.name = wxString::FromUTF8(name ? name : "");
            medicine.price = sqlite3_column_double(stmt, 2);
            medicine.quantity = sqlite3_column_int64(stmt, 3);
            medicine.expiry = wxString::FromUTF8(expiry ? expiry : "");

            medicines.push_back(medicine);
        }

        sqlite3_finalize(stmt);
        return medicines;
    }

    bool RecordSale(const Medicine& medicine, long quantity, double total)
    {
        if (!IsConnected() || quantity <= 0)
            return false;

        if (sqlite3_exec(db, "BEGIN TRANSACTION;",
                         nullptr, nullptr, nullptr) != SQLITE_OK)
            return false;

        const char* updateSQL =
            "UPDATE Medicines SET quantity=quantity-? "
            "WHERE id=? AND quantity>=?;";

        sqlite3_stmt* updateStmt = nullptr;

        if (sqlite3_prepare_v2(db, updateSQL, -1,
                               &updateStmt, nullptr) != SQLITE_OK)
        {
            sqlite3_exec(db, "ROLLBACK;", nullptr, nullptr, nullptr);
            return false;
        }

        sqlite3_bind_int64(updateStmt, 1, quantity);
        sqlite3_bind_int(updateStmt, 2, medicine.id);
        sqlite3_bind_int64(updateStmt, 3, quantity);

        bool updated = sqlite3_step(updateStmt) == SQLITE_DONE;
        int changedRows = sqlite3_changes(db);

        sqlite3_finalize(updateStmt);

        if (!updated || changedRows == 0)
        {
            sqlite3_exec(db, "ROLLBACK;", nullptr, nullptr, nullptr);
            return false;
        }

        const char* insertSQL =
            "INSERT INTO Sales (medicine_name, quantity, total) "
            "VALUES (?, ?, ?);";

        sqlite3_stmt* insertStmt = nullptr;

        if (sqlite3_prepare_v2(db, insertSQL, -1,
                               &insertStmt, nullptr) != SQLITE_OK)
        {
            sqlite3_exec(db, "ROLLBACK;", nullptr, nullptr, nullptr);
            return false;
        }

        wxScopedCharBuffer name = medicine.name.ToUTF8();

        sqlite3_bind_text(insertStmt, 1, name.data(), -1, SQLITE_TRANSIENT);
        sqlite3_bind_int64(insertStmt, 2, quantity);
        sqlite3_bind_double(insertStmt, 3, total);

        bool inserted = sqlite3_step(insertStmt) == SQLITE_DONE;
        sqlite3_finalize(insertStmt);

        if (!inserted)
        {
            sqlite3_exec(db, "ROLLBACK;", nullptr, nullptr, nullptr);
            return false;
        }

        return sqlite3_exec(db, "COMMIT;",
                            nullptr, nullptr, nullptr) == SQLITE_OK;
    }

    std::vector<Sale> GetSalesHistory()
    {
        std::vector<Sale> sales;

        if (!IsConnected())
            return sales;

        const char* sql =
            "SELECT id, medicine_name, quantity, total, sale_date "
            "FROM Sales ORDER BY id DESC;";

        sqlite3_stmt* stmt = nullptr;

        if (sqlite3_prepare_v2(db, sql, -1, &stmt, nullptr) != SQLITE_OK)
            return sales;

        while (sqlite3_step(stmt) == SQLITE_ROW)
        {
            Sale sale;

            sale.id = sqlite3_column_int(stmt, 0);

            const char* name =
                (const char*)sqlite3_column_text(stmt, 1);

            const char* date =
                (const char*)sqlite3_column_text(stmt, 4);

            sale.medicineName = wxString::FromUTF8(name ? name : "");
            sale.quantity = sqlite3_column_int64(stmt, 2);
            sale.total = sqlite3_column_double(stmt, 3);
            sale.date = wxString::FromUTF8(date ? date : "");

            sales.push_back(sale);
        }

        sqlite3_finalize(stmt);
        return sales;
    }

    double GetTotalSales()
    {
        if (!IsConnected())
            return 0;

        const char* sql = "SELECT SUM(total) FROM Sales;";
        sqlite3_stmt* stmt = nullptr;
        double total = 0;

        if (sqlite3_prepare_v2(db, sql, -1, &stmt, nullptr) == SQLITE_OK)
        {
            if (sqlite3_step(stmt) == SQLITE_ROW)
                total = sqlite3_column_double(stmt, 0);
        }

        sqlite3_finalize(stmt);
        return total;
    }

    int GetSalesCount()
    {
        if (!IsConnected())
            return 0;

        const char* sql = "SELECT COUNT(*) FROM Sales;";
        sqlite3_stmt* stmt = nullptr;
        int count = 0;

        if (sqlite3_prepare_v2(db, sql, -1, &stmt, nullptr) == SQLITE_OK)
        {
            if (sqlite3_step(stmt) == SQLITE_ROW)
                count = sqlite3_column_int(stmt, 0);
        }

        sqlite3_finalize(stmt);
        return count;
    }
};

// Factory Pattern
class MedicineFactory
{
public:
    static Medicine CreateMedicine(
        wxString name, double price, long quantity, wxString expiry)
    {
        return {0, name, price, quantity, expiry};
    }
};

// Observer Pattern
class InventoryObserver
{
public:
    virtual void Update(const wxString& message) = 0;
    virtual ~InventoryObserver() = default;
};

class InventorySubject
{
private:
    std::vector<InventoryObserver*> observers;

public:
    void Attach(InventoryObserver* observer)
    {
        observers.push_back(observer);
    }

    void Notify(const wxString& message)
    {
        for (InventoryObserver* observer : observers)
            observer->Update(message);
    }
};

class NotificationCenter : public InventoryObserver
{
public:
    std::vector<wxString> messages;

    void Update(const wxString& message) override
    {
        messages.push_back(message);
    }
};

// Strategy Pattern
class DiscountStrategy
{
public:
    virtual double Apply(double amount) = 0;
    virtual ~DiscountStrategy() = default;
};

class NoDiscount : public DiscountStrategy
{
public:
    double Apply(double amount) override
    {
        return amount;
    }
};

class StudentDiscount : public DiscountStrategy
{
public:
    double Apply(double amount) override
    {
        return amount * 0.90;
    }
};

class SeniorDiscount : public DiscountStrategy
{
public:
    double Apply(double amount) override
    {
        return amount * 0.85;
    }
};

// Decorator Pattern
class Order
{
public:
    virtual double GetTotal() = 0;
    virtual ~Order() = default;
};

class BasicOrder : public Order
{
private:
    double total;

public:
    BasicOrder(double value) : total(value) {}

    double GetTotal() override
    {
        return total;
    }
};

class OrderDecorator : public Order
{
protected:
    std::unique_ptr<Order> order;

public:
    OrderDecorator(std::unique_ptr<Order> base)
        : order(std::move(base)) {}
};

class GiftWrapDecorator : public OrderDecorator
{
public:
    GiftWrapDecorator(std::unique_ptr<Order> base)
        : OrderDecorator(std::move(base)) {}

    double GetTotal() override
    {
        return order->GetTotal() + 10;
    }
};

class ExpressDeliveryDecorator : public OrderDecorator
{
public:
    ExpressDeliveryDecorator(std::unique_ptr<Order> base)
        : OrderDecorator(std::move(base)) {}

    double GetTotal() override
    {
        return order->GetTotal() + 20;
    }
};

class MyFrame : public wxFrame
{
private:
    DatabaseManager& database;
    InventorySubject inventorySubject;
    NotificationCenter notificationCenter;

    wxPanel* content;
    wxBoxSizer* contentSizer;
    wxListBox* medicineList;

    std::vector<Medicine> displayedMedicines;

public:
    MyFrame()
        : wxFrame(nullptr, wxID_ANY,
                  "Smart Pharmacy Management System",
                  wxDefaultPosition, wxSize(1100, 700)),
          database(DatabaseManager::GetInstance())
    {
        inventorySubject.Attach(&notificationCenter);

        wxPanel* mainPanel = new wxPanel(this);
        mainPanel->SetBackgroundColour(wxColour(245, 247, 250));

        wxBoxSizer* mainSizer = new wxBoxSizer(wxHORIZONTAL);

        wxPanel* sidebar = new wxPanel(mainPanel);
        sidebar->SetBackgroundColour(wxColour(30, 45, 65));

        wxBoxSizer* sideSizer = new wxBoxSizer(wxVERTICAL);

        wxStaticText* logo = new wxStaticText(
            sidebar, wxID_ANY, "SMART PHARMACY"
        );

        logo->SetForegroundColour(*wxWHITE);
        logo->SetFont(wxFont(14, wxFONTFAMILY_DEFAULT,
                             wxFONTSTYLE_NORMAL, wxFONTWEIGHT_BOLD));

        sideSizer->Add(logo, 0, wxALL, 20);

        wxButton* dashboardBtn =
            new wxButton(sidebar, wxID_ANY, "Dashboard");

        wxButton* medicinesBtn =
            new wxButton(sidebar, wxID_ANY, "Medicines");

        wxButton* inventoryBtn =
            new wxButton(sidebar, wxID_ANY, "Inventory");

        wxButton* salesBtn =
            new wxButton(sidebar, wxID_ANY, "Sales");

        wxButton* historyBtn =
            new wxButton(sidebar, wxID_ANY, "Sales History");

        wxButton* notificationsBtn =
            new wxButton(sidebar, wxID_ANY, "Notifications");

        sideSizer->Add(dashboardBtn, 0, wxEXPAND | wxALL, 8);
        sideSizer->Add(medicinesBtn, 0, wxEXPAND | wxALL, 8);
        sideSizer->Add(inventoryBtn, 0, wxEXPAND | wxALL, 8);
        sideSizer->Add(salesBtn, 0, wxEXPAND | wxALL, 8);
        sideSizer->Add(historyBtn, 0, wxEXPAND | wxALL, 8);
        sideSizer->Add(notificationsBtn, 0, wxEXPAND | wxALL, 8);

        sidebar->SetSizer(sideSizer);

        content = new wxPanel(mainPanel);
        content->SetBackgroundColour(wxColour(245, 247, 250));

        contentSizer = new wxBoxSizer(wxVERTICAL);
        content->SetSizer(contentSizer);

        mainSizer->Add(sidebar, 0, wxEXPAND);
        mainSizer->Add(content, 1, wxEXPAND);

        mainPanel->SetSizer(mainSizer);

        dashboardBtn->Bind(wxEVT_BUTTON, [this](wxCommandEvent&) {
            ShowDashboard();
        });

        medicinesBtn->Bind(wxEVT_BUTTON, [this](wxCommandEvent&) {
            ShowMedicines();
        });

        inventoryBtn->Bind(wxEVT_BUTTON, [this](wxCommandEvent&) {
            ShowInventory();
        });

        salesBtn->Bind(wxEVT_BUTTON, [this](wxCommandEvent&) {
            ShowSales();
        });

        historyBtn->Bind(wxEVT_BUTTON, [this](wxCommandEvent&) {
            ShowSalesHistory();
        });

        notificationsBtn->Bind(wxEVT_BUTTON, [this](wxCommandEvent&) {
            ShowNotifications();
        });

        if (!database.IsConnected())
        {
            wxMessageBox("Database connection failed!",
                         "Database Error", wxOK | wxICON_ERROR);
        }

        ShowDashboard();
    }

    void ClearPage()
    {
        contentSizer->Clear(true);
        content->Layout();
    }

    wxStaticText* CreateTitle(const wxString& text)
    {
        wxStaticText* title = new wxStaticText(
            content, wxID_ANY, text
        );

        title->SetFont(wxFont(24, wxFONTFAMILY_DEFAULT,
                              wxFONTSTYLE_NORMAL, wxFONTWEIGHT_BOLD));

        return title;
    }

    wxPanel* CreateCard(wxString title, wxString value)
    {
        wxPanel* card = new wxPanel(content);
        card->SetBackgroundColour(*wxWHITE);

        wxBoxSizer* cardSizer = new wxBoxSizer(wxVERTICAL);

        wxStaticText* cardTitle =
            new wxStaticText(card, wxID_ANY, title);

        wxStaticText* cardValue =
            new wxStaticText(card, wxID_ANY, value);

        cardTitle->SetFont(wxFont(12, wxFONTFAMILY_DEFAULT,
                                  wxFONTSTYLE_NORMAL, wxFONTWEIGHT_NORMAL));

        cardValue->SetFont(wxFont(23, wxFONTFAMILY_DEFAULT,
                                  wxFONTSTYLE_NORMAL, wxFONTWEIGHT_BOLD));

        cardSizer->Add(cardTitle, 0, wxALL, 15);
        cardSizer->Add(cardValue, 0, wxLEFT | wxBOTTOM, 15);

        card->SetSizer(cardSizer);
        return card;
    }

    int CountLowStock()
    {
        int count = 0;

        for (const Medicine& medicine : database.GetMedicines())
        {
            if (medicine.quantity <= 5)
                count++;
        }

        return count;
    }

    int CountExpired()
    {
        int count = 0;
        wxDateTime today = wxDateTime::Today();

        for (const Medicine& medicine : database.GetMedicines())
        {
            wxDateTime expiry;

            if (expiry.ParseISODate(medicine.expiry) &&
                expiry.IsValid() && expiry < today)
            {
                count++;
            }
        }

        return count;
    }

    void ShowDashboard()
    {
        ClearPage();

        std::vector<Medicine> medicines = database.GetMedicines();

        contentSizer->Add(CreateTitle("Dashboard"), 0, wxALL, 20);

        wxStaticText* welcome = new wxStaticText(
            content, wxID_ANY,
            "Welcome to Smart Pharmacy Management System"
        );

        contentSizer->Add(welcome, 0, wxLEFT | wxBOTTOM, 20);

        wxGridSizer* cards = new wxGridSizer(2, 2, 15, 15);

        cards->Add(CreateCard(
            "Total Medicines",
            wxString::Format("%d", (int)medicines.size())
        ), 1, wxEXPAND);

        cards->Add(CreateCard(
            "Total Sales",
            wxString::Format("%.2f", database.GetTotalSales())
        ), 1, wxEXPAND);

        cards->Add(CreateCard(
            "Low Stock",
            wxString::Format("%d", CountLowStock())
        ), 1, wxEXPAND);

        cards->Add(CreateCard(
            "Expired Medicines",
            wxString::Format("%d", CountExpired())
        ), 1, wxEXPAND);

        contentSizer->Add(cards, 1, wxEXPAND | wxALL, 20);
        content->Layout();
    }

    void ShowMedicines()
    {
        ClearPage();

        contentSizer->Add(
            CreateTitle("Medicines Management"), 0, wxALL, 20
        );

        wxTextCtrl* searchInput = new wxTextCtrl(
            content, wxID_ANY, "", wxDefaultPosition,
            wxDefaultSize, wxTE_PROCESS_ENTER
        );

        wxBoxSizer* buttons = new wxBoxSizer(wxHORIZONTAL);

        wxButton* addBtn =
            new wxButton(content, wxID_ANY, "Add Medicine");

        wxButton* editBtn =
            new wxButton(content, wxID_ANY, "Edit Selected");

        wxButton* deleteBtn =
            new wxButton(content, wxID_ANY, "Delete Selected");

        buttons->Add(addBtn, 0, wxALL, 5);
        buttons->Add(editBtn, 0, wxALL, 5);
        buttons->Add(deleteBtn, 0, wxALL, 5);

        medicineList = new wxListBox(content, wxID_ANY);

        contentSizer->Add(searchInput, 0, wxEXPAND | wxALL, 10);
        contentSizer->Add(buttons, 0, wxLEFT | wxBOTTOM, 5);
        contentSizer->Add(medicineList, 1, wxEXPAND | wxALL, 15);

        auto loadMedicines = [this, searchInput]() {
            medicineList->Clear();
            displayedMedicines.clear();

            wxString search = searchInput->GetValue().Lower();

            for (const Medicine& medicine : database.GetMedicines())
            {
                if (medicine.name.Lower().Find(search) != wxNOT_FOUND)
                {
                    displayedMedicines.push_back(medicine);

                    wxString item = wxString::Format(
                        "ID: %d | %s | Price: %.2f | Quantity: %ld | Expiry: %s",
                        medicine.id, medicine.name,
                        medicine.price, medicine.quantity,
                        medicine.expiry
                    );

                    medicineList->Append(item);
                }
            }
        };

        searchInput->Bind(wxEVT_TEXT, [loadMedicines](wxCommandEvent&) {
            loadMedicines();
        });

        addBtn->Bind(wxEVT_BUTTON, [this](wxCommandEvent&) {
            AddMedicine();
        });

        editBtn->Bind(wxEVT_BUTTON, [this](wxCommandEvent&) {
            EditMedicine();
        });

        deleteBtn->Bind(wxEVT_BUTTON, [this](wxCommandEvent&) {
            DeleteMedicine();
        });

        loadMedicines();
        content->Layout();
    }

    void AddMedicine()
    {
        ShowMedicineDialog(nullptr);
    }

    void EditMedicine()
    {
        int selected = medicineList->GetSelection();

        if (selected == wxNOT_FOUND)
        {
            wxMessageBox("Please select a medicine first.");
            return;
        }

        Medicine selectedMedicine = displayedMedicines[selected];
        ShowMedicineDialog(&selectedMedicine);
    }

    void DeleteMedicine()
    {
        int selected = medicineList->GetSelection();

        if (selected == wxNOT_FOUND)
        {
            wxMessageBox("Please select a medicine first.");
            return;
        }

        Medicine medicine = displayedMedicines[selected];

        if (wxMessageBox(
            "Are you sure you want to delete " + medicine.name + "?",
            "Confirm Delete", wxYES_NO | wxICON_QUESTION
        ) != wxYES)
        {
            return;
        }

        if (database.DeleteMedicine(medicine.id))
        {
            inventorySubject.Notify(
                "Medicine deleted: " + medicine.name
            );

            wxMessageBox("Medicine deleted successfully!");
            ShowMedicines();
        }
        else
        {
            wxMessageBox("Could not delete medicine.");
        }
    }

    void ShowMedicineDialog(Medicine* existing)
    {
        wxDialog dialog(
            this, wxID_ANY,
            existing ? "Edit Medicine" : "Add New Medicine",
            wxDefaultPosition, wxSize(400, 430)
        );

        wxBoxSizer* sizer = new wxBoxSizer(wxVERTICAL);

        wxTextCtrl* nameInput = new wxTextCtrl(
            &dialog, wxID_ANY,
            existing ? existing->name : ""
        );

        wxTextCtrl* priceInput = new wxTextCtrl(
            &dialog, wxID_ANY,
            existing ? wxString::Format("%.2f", existing->price) : ""
        );

        wxTextCtrl* quantityInput = new wxTextCtrl(
            &dialog, wxID_ANY,
            existing ? wxString::Format("%ld", existing->quantity) : ""
        );

        wxTextCtrl* expiryInput = new wxTextCtrl(
            &dialog, wxID_ANY,
            existing ? existing->expiry : ""
        );

        sizer->Add(new wxStaticText(&dialog, wxID_ANY, "Medicine Name"),
                   0, wxALL, 5);
        sizer->Add(nameInput, 0, wxEXPAND | wxALL, 5);

        sizer->Add(new wxStaticText(&dialog, wxID_ANY, "Price"),
                   0, wxALL, 5);
        sizer->Add(priceInput, 0, wxEXPAND | wxALL, 5);

        sizer->Add(new wxStaticText(&dialog, wxID_ANY, "Quantity"),
                   0, wxALL, 5);
        sizer->Add(quantityInput, 0, wxEXPAND | wxALL, 5);

        sizer->Add(new wxStaticText(
            &dialog, wxID_ANY, "Expiry Date (YYYY-MM-DD)"
        ), 0, wxALL, 5);

        sizer->Add(expiryInput, 0, wxEXPAND | wxALL, 5);

        wxButton* saveBtn = new wxButton(&dialog, wxID_OK, "Save");
        wxButton* cancelBtn = new wxButton(&dialog, wxID_CANCEL, "Cancel");

        sizer->Add(saveBtn, 0, wxALL | wxALIGN_CENTER, 10);
        sizer->Add(cancelBtn, 0, wxALL | wxALIGN_CENTER, 5);

        dialog.SetSizerAndFit(sizer);

        if (dialog.ShowModal() != wxID_OK)
            return;

        wxString name = nameInput->GetValue().Trim();
        wxString priceText = priceInput->GetValue();
        wxString quantityText = quantityInput->GetValue();
        wxString expiry = expiryInput->GetValue().Trim();

        double price;
        long quantity;
        wxDateTime expiryDate;

        if (name.IsEmpty() ||
            !priceText.ToDouble(&price) ||
            !quantityText.ToLong(&quantity) ||
            price <= 0 || quantity < 0 ||
            !expiryDate.ParseISODate(expiry) ||
            !expiryDate.IsValid())
        {
            wxMessageBox(
                "Enter valid data. Expiry date must be YYYY-MM-DD.",
                "Invalid Data", wxOK | wxICON_ERROR
            );
            return;
        }

        bool success;

        if (existing)
        {
            Medicine updated = {
                existing->id, name, price, quantity, expiry
            };

            success = database.UpdateMedicine(updated);
        }
        else
        {
            Medicine medicine = MedicineFactory::CreateMedicine(
                name, price, quantity, expiry
            );

            success = database.AddMedicine(medicine);
        }

        if (success)
        {
            inventorySubject.Notify(
                "Medicine information changed: " + name
            );

            wxMessageBox("Medicine saved successfully!");
            ShowMedicines();
        }
        else
        {
            wxMessageBox("Could not save medicine.");
        }
    }

    void ShowInventory()
    {
        ClearPage();

        contentSizer->Add(
            CreateTitle("Inventory Management"), 0, wxALL, 20
        );

        wxListBox* list = new wxListBox(content, wxID_ANY);

        for (const Medicine& medicine : database.GetMedicines())
        {
            wxString status = "Available";

            if (medicine.quantity <= 5)
                status = "LOW STOCK";

            if (medicine.quantity == 0)
                status = "OUT OF STOCK";

            wxString item = wxString::Format(
                "%s | Quantity: %ld | %s",
                medicine.name, medicine.quantity, status
            );

            list->Append(item);
        }

        contentSizer->Add(list, 1, wxEXPAND | wxALL, 15);
        content->Layout();
    }

    void ShowSales()
    {
        ClearPage();

        contentSizer->Add(
            CreateTitle("Sales Management"), 0, wxALL, 20
        );

        std::vector<Medicine> medicines = database.GetMedicines();

        wxChoice* medicineChoice = new wxChoice(content, wxID_ANY);

        for (const Medicine& medicine : medicines)
        {
            medicineChoice->Append(wxString::Format(
                "%s | Price: %.2f | Available: %ld",
                medicine.name, medicine.price, medicine.quantity
            ));
        }

        wxTextCtrl* quantityInput = new wxTextCtrl(
            content, wxID_ANY, "1"
        );

        wxChoice* discountChoice = new wxChoice(content, wxID_ANY);
        discountChoice->Append("No Discount");
        discountChoice->Append("Student Discount (10%)");
        discountChoice->Append("Senior Discount (15%)");
        discountChoice->SetSelection(0);

        wxCheckBox* giftWrap = new wxCheckBox(
            content, wxID_ANY, "Gift Wrapping (+10)"
        );

        wxCheckBox* express = new wxCheckBox(
            content, wxID_ANY, "Express Delivery (+20)"
        );

        wxButton* sellBtn = new wxButton(
            content, wxID_ANY, "Complete Sale"
        );

        wxStaticText* salesInfo = new wxStaticText(
            content, wxID_ANY,
            wxString::Format(
                "Total Sales: %.2f | Number of Sales: %d",
                database.GetTotalSales(), database.GetSalesCount()
            )
        );

        contentSizer->Add(new wxStaticText(
            content, wxID_ANY, "Select Medicine"
        ), 0, wxLEFT | wxTOP, 10);

        contentSizer->Add(medicineChoice, 0, wxEXPAND | wxALL, 10);

        contentSizer->Add(new wxStaticText(
            content, wxID_ANY, "Quantity"
        ), 0, wxLEFT, 10);

        contentSizer->Add(quantityInput, 0, wxEXPAND | wxALL, 10);

        contentSizer->Add(new wxStaticText(
            content, wxID_ANY, "Discount Strategy"
        ), 0, wxLEFT, 10);

        contentSizer->Add(discountChoice, 0, wxEXPAND | wxALL, 10);
        contentSizer->Add(giftWrap, 0, wxALL, 10);
        contentSizer->Add(express, 0, wxALL, 10);
        contentSizer->Add(sellBtn, 0, wxALL, 10);
        contentSizer->Add(salesInfo, 0, wxALL, 15);

        sellBtn->Bind(wxEVT_BUTTON,
            [this, medicines, medicineChoice, quantityInput,
             discountChoice, giftWrap, express](wxCommandEvent&)
        {
            int selected = medicineChoice->GetSelection();

            if (selected == wxNOT_FOUND)
            {
                wxMessageBox("Please select a medicine.");
                return;
            }

            long quantity;

            if (!quantityInput->GetValue().ToLong(&quantity) ||
                quantity <= 0)
            {
                wxMessageBox("Enter a valid quantity.");
                return;
            }

            Medicine medicine = medicines[selected];

            if (quantity > medicine.quantity)
            {
                wxMessageBox("Not enough stock available.");
                return;
            }

            double subtotal = medicine.price * quantity;

            std::unique_ptr<DiscountStrategy> strategy;

            if (discountChoice->GetSelection() == 1)
                strategy = std::make_unique<StudentDiscount>();
            else if (discountChoice->GetSelection() == 2)
                strategy = std::make_unique<SeniorDiscount>();
            else
                strategy = std::make_unique<NoDiscount>();

            double discountedTotal = strategy->Apply(subtotal);

            std::unique_ptr<Order> order =
                std::make_unique<BasicOrder>(discountedTotal);

            if (giftWrap->GetValue())
            {
                order = std::make_unique<GiftWrapDecorator>(
                    std::move(order)
                );
            }

            if (express->GetValue())
            {
                order = std::make_unique<ExpressDeliveryDecorator>(
                    std::move(order)
                );
            }

            double total = order->GetTotal();

            if (wxMessageBox(
                wxString::Format("Confirm sale? Total: %.2f", total),
                "Confirm Sale", wxYES_NO | wxICON_QUESTION
            ) != wxYES)
            {
                return;
            }

            if (database.RecordSale(medicine, quantity, total))
            {
                inventorySubject.Notify(
                    "Sale completed: " + medicine.name
                );

                wxMessageBox("Sale completed successfully!");
                ShowSales();
            }
            else
            {
                wxMessageBox(
                    "Could not complete the sale. Check the available stock."
                );
            }
        });

        content->Layout();
    }

    void ShowSalesHistory()
    {
        ClearPage();

        contentSizer->Add(
            CreateTitle("Sales History"), 0, wxALL, 20
        );

        std::vector<Sale> sales = database.GetSalesHistory();

        wxListBox* list = new wxListBox(content, wxID_ANY);

        for (const Sale& sale : sales)
        {
            wxString item = wxString::Format(
                "Sale #%d | %s | Quantity: %ld | Total: %.2f | %s",
                sale.id,
                sale.medicineName,
                sale.quantity,
                sale.total,
                sale.date
            );

            list->Append(item);
        }

        if (sales.empty())
            list->Append("No sales recorded yet.");

        wxStaticText* summary = new wxStaticText(
            content, wxID_ANY,
            wxString::Format(
                "Total Revenue: %.2f | Sales Count: %d",
                database.GetTotalSales(), database.GetSalesCount()
            )
        );

        contentSizer->Add(list, 1, wxEXPAND | wxALL, 15);
        contentSizer->Add(summary, 0, wxALL, 15);

        content->Layout();
    }

    void ShowNotifications()
    {
        ClearPage();

        contentSizer->Add(
            CreateTitle("Notifications"), 0, wxALL, 20
        );

        wxListBox* list = new wxListBox(content, wxID_ANY);

        for (const Medicine& medicine : database.GetMedicines())
        {
            if (medicine.quantity == 0)
            {
                list->Append("OUT OF STOCK: " + medicine.name);
            }
            else if (medicine.quantity <= 5)
            {
                list->Append("LOW STOCK: " + medicine.name);
            }

            wxDateTime expiry;

            if (expiry.ParseISODate(medicine.expiry) &&
                expiry.IsValid() &&
                expiry < wxDateTime::Today())
            {
                list->Append("EXPIRED: " + medicine.name);
            }
        }

        for (const wxString& message : notificationCenter.messages)
            list->Append(message);

        if (list->GetCount() == 0)
            list->Append("No current notifications.");

        contentSizer->Add(list, 1, wxEXPAND | wxALL, 15);
        content->Layout();
    }
};

class MyApp : public wxApp
{
public:
    bool OnInit() override
    {
        MyFrame* frame = new MyFrame();
        frame->Show();
        return true;
    }
};

wxIMPLEMENT_APP(MyApp);
