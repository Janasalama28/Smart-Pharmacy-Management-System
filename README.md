# Smart Pharmacy Management System

## Project Overview
Smart Pharmacy Management System is a desktop application developed using C++ to manage pharmacy operations and medicine inventory.

The system allows users to manage medicines, monitor stock levels, process sales, apply discounts, and view sales history.

## Main Features
- Dashboard displaying pharmacy statistics.
- Add, edit, delete, and search medicines.
- Inventory and stock monitoring.
- Low-stock and expired-medicine notifications.
- Sales processing with automatic quantity updates.
- Student and Senior discounts.
- Optional Gift Wrapping and Express Delivery.
- Sales History.
- SQLite database for persistent data storage.

## Technologies Used
- C++
- wxWidgets
- SQLite
- CMake
- Visual Studio Code
- MinGW-w64

## Design Patterns Used

### 1. Singleton
Used in DatabaseManager to ensure a single shared database manager instance.

### 2. Factory
Used in MedicineFactory to create medicine objects.

### 3. Observer
Used to notify the application about inventory-related changes.

### 4. Strategy
Used to support different discount strategies, including No Discount, Student Discount, and Senior Discount.

### 5. Decorator
Used to add optional order services such as Gift Wrapping and Express Delivery.

## Database
The application uses SQLite to store medicine information and sales records.

## How to Build and Run

1. Open the project folder.
2. Configure the project using CMake.
3. Build the project.
4. Run the generated executable.

```bash
cmake --build build
```

Run the application on Windows:

```bash
.\build\SmartPharmacy.exe
```

## Project Purpose
The project demonstrates how Design Patterns can improve software organization, flexibility, maintainability, and code reuse in a real-world pharmacy management application.