/*
 * ============================================================
 *  MOBILE SHOP MANAGEMENT SYSTEM
 *  + VOICE ASSISTANT (reads the output aloud)
 *  Dev C++ - Console Based
 *  PF Project - UET Lahore, Narowal Campus
 *
 *  Group: Abdullah Khalid, Zulqarnain, Ayesha,
 *         Tuba Shehzadi, Sajal Zahid
 * ============================================================
 *  Customer part : choose category -> specific product (company
 *                  -> model) or budget -> details -> cart -> order
 *  Management    : add / edit / delete products, view orders,
 *                  low stock, sales report (password protected)
 *  Voice         : uses Windows PowerShell speech (Windows only)
 *  Files         : products.txt and orders.txt (saved automatically)
 * ============================================================
 */

#include <iostream>
#include <fstream>
#include <sstream>
#include <string>
#include <cstdlib>
#include <ctime>
#include <cctype>
#include <iomanip>
using namespace std;

// ---------- constants ----------
const string PRODUCT_FILE   = "products.txt";
const string ORDER_FILE     = "orders.txt";
const string ADMIN_PASSWORD = "admin123";      // change this if you like
const int MAX_PRODUCTS   = 200;
const int MAX_CART       = 20;
const int LOW_STOCK      = 3;                  // stock at or below this = low
const int NUM_CATEGORIES = 6;
const int NUM_COUNTERS   = 3;

const char *categoryNames[NUM_CATEGORIES] = {
    "Mobile", "Earbuds", "Headphones", "Hand Frees", "Data Cables", "Adapter"
};

// ---------- data ----------
struct Product {
    int    category;      // 0 to 5
    string company;
    string model;
    string details;
    int    price;
    int    qty;
};

struct CartItem {
    string company;
    string model;
    int    price;
    int    qty;
};

Product  products[MAX_PRODUCTS];
int      productCount = 0;

CartItem cart[MAX_CART];
int      cartCount = 0;

bool voiceOn = true;

// ============================================================
//  VOICE ASSISTANT
// ============================================================
void speak(string text) {
    if (!voiceOn) return;
    for (size_t i = 0; i < text.size(); i++) {
        if (text[i] == '"' || text[i] == '\'' || text[i] == '|' || text[i] == '&') text[i] = ' ';
        if (text[i] == '\n' || text[i] == '\r' || text[i] == '%') text[i] = ' ';
    }
    if (text.size() > 600) text = text.substr(0, 600);
    string command = "powershell -Command \"Add-Type -AssemblyName System.Speech; "
                     "$s = New-Object System.Speech.Synthesis.SpeechSynthesizer; "
                     "$s.Rate = 0; $s.Speak('" + text + "')\"";
    system(command.c_str());
}

// ============================================================
//  HELPER FUNCTIONS
// ============================================================
string toLower(string s) {
    for (size_t i = 0; i < s.size(); i++) s[i] = (char)tolower((unsigned char)s[i]);
    return s;
}

string toText(int number) {
    ostringstream out; out << number; return out.str();
}

string cleanText(string s) {
    for (size_t i = 0; i < s.size(); i++) if (s[i] == '|') s[i] = '/';
    return s;
}

string rs(int amount) { return "Rs. " + toText(amount); }

string currentTime() {
    time_t now = time(0); char buffer[40];
    strftime(buffer, sizeof(buffer), "%d-%m-%Y %H:%M", localtime(&now));
    return string(buffer);
}

int splitLine(string line, string parts[], int maxParts) {
    int index = 0; parts[0] = "";
    for (size_t i = 0; i < line.size(); i++) {
        if (line[i] == '|' && index < maxParts - 1) { index++; parts[index] = ""; }
        else parts[index] += line[i];
    }
    return index + 1;
}

string getText(string message) {
    string text;
    while (true) {
        cout << message;
        if (!getline(cin, text)) exit(0);
        if (text != "") return text;
        cout << "  Please do not leave this empty.\n";
    }
}

int getNumber(string message, int low, int high) {
    string text;
    while (true) {
        cout << message;
        if (!getline(cin, text)) exit(0);
        bool ok = !text.empty();
        for (size_t i = 0; i < text.size(); i++) if (!isdigit((unsigned char)text[i])) ok = false;
        if (ok) {
            int number = atoi(text.c_str());
            if (number >= low && number <= high) return number;
        }
        cout << "  Wrong input. Enter a number from " << low << " to " << high << ".\n";
    }
}

bool getYesNo(string message) {
    while (true) {
        string answer = getText(message + " (y/n): ");
        if (answer == "y" || answer == "Y") return true;
        if (answer == "n" || answer == "N") return false;
        cout << "  Please type y or n.\n";
    }
}

// print a line AND read it aloud
void say(string text) {
    cout << text << endl;
    speak(text);
}

// ============================================================
//  PRODUCT FILE HANDLING
// ============================================================
void addProductData(int cat, string company, string model, int price, int qty, string details) {
    if (productCount >= MAX_PRODUCTS) return;
    products[productCount].category = cat;
    products[productCount].company  = cleanText(company);
    products[productCount].model    = cleanText(model);
    products[productCount].price    = price;
    products[productCount].qty      = qty;
    products[productCount].details  = cleanText(details);
    productCount++;
}

void saveProducts() {
    ofstream file(PRODUCT_FILE.c_str());
    for (int i = 0; i < productCount; i++) {
        file << products[i].category << "|" << products[i].company << "|"
             << products[i].model << "|" << products[i].price << "|"
             << products[i].qty << "|" << products[i].details << endl;
    }
}

void loadDefaultProducts() {
    // category: 0 Mobile, 1 Earbuds, 2 Headphones, 3 Hand Frees, 4 Data Cables, 5 Adapter
    addProductData(0, "Samsung", "Galaxy A15",      42000, 5, "6.5 inch AMOLED, 4GB RAM, 128GB, 5000mAh battery");
    addProductData(0, "Samsung", "Galaxy A35",      78000, 3, "6.6 inch AMOLED, 8GB RAM, 128GB, 50MP camera");
    addProductData(0, "Infinix", "Hot 40",          32000, 6, "6.78 inch 90Hz, 8GB RAM, 256GB, 5000mAh battery");
    addProductData(0, "Infinix", "Note 40",         48000, 0, "6.78 inch AMOLED, 8GB RAM, 256GB, fast charging");
    addProductData(0, "Tecno",   "Spark 20",        30000, 4, "6.56 inch 90Hz, 8GB RAM, 128GB, 50MP camera");
    addProductData(0, "Xiaomi",  "Redmi 13C",       28000, 7, "6.74 inch, 4GB RAM, 128GB, 5000mAh battery");
    addProductData(0, "Xiaomi",  "Redmi Note 13",   55000, 2, "6.67 inch AMOLED, 8GB RAM, 256GB, 108MP camera");
    addProductData(1, "Realme",  "Buds T100",        4500, 10, "Bluetooth 5.3, 28 hours total playtime, noise cancelling calls");
    addProductData(1, "Xiaomi",  "Redmi Buds 5",     5500, 6,  "Bluetooth 5.3, active noise cancellation, 40 hours playtime");
    addProductData(1, "Soundpeats", "Air3",          6500, 0,  "Bluetooth 5.2, low latency gaming mode, 25 hours playtime");
    addProductData(2, "Sony",    "WH-CH520",        12000, 4, "Wireless over-ear, 50 hours battery, built-in mic");
    addProductData(2, "JBL",     "Tune 510BT",       9500, 5, "Wireless on-ear, 40 hours battery, deep bass");
    addProductData(2, "Oraimo",  "BoomPop 2",        6000, 8, "Wireless over-ear, 70 hours battery, foldable");
    addProductData(3, "Samsung", "Wired Hands Free",  900, 15, "3.5mm jack, in-ear, clear mic with volume buttons");
    addProductData(3, "Realme",  "Buds Classic",     1200, 12, "Type-C wired, in-ear, in-line remote");
    addProductData(3, "Oraimo",  "Free Hands",        800, 20, "3.5mm jack, tangle-free cable, deep bass");
    addProductData(4, "Anker",   "USB-C Cable 1m",   1500, 10, "Fast charging, 1 metre, nylon braided, 480Mbps data");
    addProductData(4, "Oraimo",  "Type-C Cable",      700, 25, "Fast charging, 1 metre, strong flexible cable");
    addProductData(4, "Samsung", "Type-C Cable",     1100, 14, "Original 1 metre cable, supports 25W charging");
    addProductData(4, "Ugreen",  "Lightning Cable",  1800, 0,  "MFi certified, 1 metre, for iPhone");
    addProductData(5, "Samsung", "25W Adapter",      3200, 8,  "Super fast charging, Type-C port, original");
    addProductData(5, "Oraimo",  "20W Adapter",      1800, 12, "Fast charging, Type-C port, over-heat protection");
    addProductData(5, "Anker",   "20W Nano",         3500, 5,  "Compact fast charger, Type-C port");
}

void loadProducts() {
    ifstream file(PRODUCT_FILE.c_str());
    productCount = 0;
    if (!file) {
        loadDefaultProducts();
        saveProducts();
        return;
    }
    string line;
    while (getline(file, line) && productCount < MAX_PRODUCTS) {
        string p[6];
        if (splitLine(line, p, 6) == 6) {
            int cat = atoi(p[0].c_str());
            if (cat < 0 || cat >= NUM_CATEGORIES) continue;
            addProductData(cat, p[1], p[2], atoi(p[3].c_str()), atoi(p[4].c_str()), p[5]);
        }
    }
    if (productCount == 0) { loadDefaultProducts(); saveProducts(); }
}

int findProduct(string company, string model) {
    for (int i = 0; i < productCount; i++)
        if (toLower(products[i].company) == toLower(company) && toLower(products[i].model) == toLower(model))
            return i;
    return -1;
}

int countOrders() {
    ifstream file(ORDER_FILE.c_str()); string line; int n = 0;
    while (getline(file, line)) if (line != "") n++;
    return n;
}

// ============================================================
//  SHOWING PRODUCTS
// ============================================================
void showDetails(int idx) {
    Product &p = products[idx];
    cout << "\n------------- PRODUCT DETAILS -------------\n";
    cout << " Category : " << categoryNames[p.category] << "\n";
    cout << " Company  : " << p.company << "\n";
    cout << " Model    : " << p.model << "\n";
    cout << " Details  : " << p.details << "\n";
    cout << " Price    : " << rs(p.price) << "\n";
    cout << " In stock : " << p.qty << "\n";
    cout << "-------------------------------------------\n";
    speak("Product details. Company " + p.company + ". Model " + p.model + ". " + p.details +
          ". The price is " + toText(p.price) + " rupees.");
}

void showProductRow(int number, int idx) {
    Product &p = products[idx];
    cout << " " << right << setw(2) << number << ". " << left << setw(12) << p.company
         << setw(20) << p.model << right << setw(9) << p.price << "  ";
    if (p.qty == 0) cout << "(Out of stock)";
    else if (p.qty <= LOW_STOCK) cout << "(Only " << p.qty << " left)";
    cout << "\n";
}

// ============================================================
//  CUSTOMER PART
// ============================================================
void sortByPriceDesc(int idx[], int n) {
    for (int i = 0; i < n - 1; i++)
        for (int j = 0; j < n - 1 - i; j++)
            if (products[idx[j]].price < products[idx[j + 1]].price) {
                int t = idx[j]; idx[j] = idx[j + 1]; idx[j + 1] = t;
            }
}

// Option 2: suitable device near the user's budget. Returns product index or -1
int budgetSearch(int cat) {
    cout << "\n--- Choose according to your budget ---\n";
    int budget = getNumber("Enter your budget in Rs. (0 = back): ", 0, 1000000);
    if (budget == 0) return -1;

    int found[MAX_PRODUCTS]; int n = 0;
    int limit = budget + budget / 10;                 // allow 10% above budget
    for (int i = 0; i < productCount; i++)
        if (products[i].category == cat && products[i].qty > 0 && products[i].price <= limit)
            found[n++] = i;

    if (n == 0) {
        int cheapest = -1;
        for (int i = 0; i < productCount; i++)
            if (products[i].category == cat && products[i].qty > 0)
                if (cheapest == -1 || products[i].price < products[cheapest].price) cheapest = i;
        say("Sorry, no " + string(categoryNames[cat]) + " is available near your budget.");
        if (cheapest != -1)
            say("The cheapest available one is " + products[cheapest].company + " " +
                products[cheapest].model + " at " + rs(products[cheapest].price) + ".");
        return -1;
    }

    sortByPriceDesc(found, n);                         // closest to budget first
    if (n > 5) n = 5;
    cout << "\nAvailable devices near your budget of " << rs(budget) << ":\n";
    for (int i = 0; i < n; i++) showProductRow(i + 1, found[i]);
    speak("I found " + toText(n) + " devices near your budget. Please pick one.");
    int pick = getNumber("Pick one (0 = back): ", 0, n);
    if (pick == 0) return -1;
    return found[pick - 1];
}

// Option 1: specific product (company -> models). Returns product index or -1
int specificSearch(int cat) {
    string companies[50]; int nc = 0;
    for (int i = 0; i < productCount; i++) {
        if (products[i].category != cat) continue;
        bool known = false;
        for (int k = 0; k < nc; k++) if (toLower(companies[k]) == toLower(products[i].company)) known = true;
        if (!known && nc < 50) companies[nc++] = products[i].company;
    }
    if (nc == 0) { say("Sorry, there are no products in this category yet."); return -1; }

    cout << "\nAvailable companies:\n";
    for (int i = 0; i < nc; i++) cout << " " << (i + 1) << ". " << companies[i] << "\n";
    speak("Please choose a company.");
    int c = getNumber("Choose company (0 = back): ", 0, nc);
    if (c == 0) return -1;

    int models[MAX_PRODUCTS]; int nm = 0;
    for (int i = 0; i < productCount; i++)
        if (products[i].category == cat && toLower(products[i].company) == toLower(companies[c - 1]))
            models[nm++] = i;

    cout << "\nModels of " << companies[c - 1] << ":\n";
    for (int i = 0; i < nm; i++) showProductRow(i + 1, models[i]);
    speak("Here are the models of " + companies[c - 1] + ". Please pick one.");
    int m = getNumber("Pick one (0 = back): ", 0, nm);
    if (m == 0) return -1;

    int idx = models[m - 1];
    if (products[idx].qty == 0) {
        say("Sorry, this product is not available right now. Let me show you what is available near your budget.");
        return budgetSearch(cat);                      // flowchart: if not available -> budget
    }
    return idx;
}

int cartTotal() {
    int total = 0;
    for (int i = 0; i < cartCount; i++) total += cart[i].price * cart[i].qty;
    return total;
}

void addToCart(int idx) {
    Product &p = products[idx];
    int inCart = -1;
    for (int i = 0; i < cartCount; i++)
        if (cart[i].company == p.company && cart[i].model == p.model) inCart = i;
    if (inCart == -1 && cartCount >= MAX_CART) { say("Your cart is full."); return; }

    int already   = (inCart == -1) ? 0 : cart[inCart].qty;
    int available = p.qty - already;
    if (available <= 0) { say("You already have all the available stock of this item in your cart."); return; }

    int q = getNumber("How many do you want? (1-" + toText(available) + "): ", 1, available);
    if (inCart == -1) {
        cart[cartCount].company = p.company; cart[cartCount].model = p.model;
        cart[cartCount].price = p.price;     cart[cartCount].qty = q;
        cartCount++;
    } else cart[inCart].qty += q;
    say(p.company + " " + p.model + " added to your cart.");
}

void showCart() {
    cout << "\n=============== YOUR CART ===============\n";
    if (cartCount == 0) { cout << " Your cart is empty.\n"; cout << "=========================================\n"; return; }
    for (int i = 0; i < cartCount; i++)
        cout << " " << (i + 1) << ". " << cart[i].company << " " << cart[i].model
             << "  x" << cart[i].qty << "  = " << rs(cart[i].price * cart[i].qty) << "\n";
    cout << "-----------------------------------------\n";
    cout << " TOTAL: " << rs(cartTotal()) << "\n";
    cout << "=========================================\n";
}

void confirmOrder() {
    // check stock again (management may have changed it)
    for (int i = 0; i < cartCount; i++) {
        int idx = findProduct(cart[i].company, cart[i].model);
        if (idx == -1 || products[idx].qty < cart[i].qty) {
            say("Sorry, " + cart[i].company + " " + cart[i].model + " is no longer available in that quantity. Please remove it from the cart.");
            return;
        }
    }
    string name = cleanText(getText("Enter your name for the order: "));
    int orderNo = countOrders() + 1;
    int counter = (orderNo % NUM_COUNTERS) + 1;
    int total = cartTotal();
    string items = "";

    for (int i = 0; i < cartCount; i++) {
        int idx = findProduct(cart[i].company, cart[i].model);
        products[idx].qty -= cart[i].qty;
        items += cart[i].company + " " + cart[i].model + " x" + toText(cart[i].qty);
        if (i < cartCount - 1) items += "; ";
    }
    saveProducts();
    ofstream file(ORDER_FILE.c_str(), ios::app);
    file << orderNo << "|" << name << "|" << currentTime() << "|" << total << "|" << cleanText(items) << endl;

    cout << "\n=========================================\n";
    cout << "            ORDER CONFIRMED\n";
    cout << "=========================================\n";
    cout << " Order No : " << orderNo << "\n Name     : " << name << "\n Date     : " << currentTime() << "\n";
    cout << "-----------------------------------------\n";
    for (int i = 0; i < cartCount; i++)
        cout << " " << cart[i].company << " " << cart[i].model << " x" << cart[i].qty
             << "  " << rs(cart[i].price * cart[i].qty) << "\n";
    cout << "-----------------------------------------\n";
    cout << " TOTAL    : " << rs(total) << "\n";
    cout << " Please pick your order from COUNTER No. " << counter << "\n";
    cout << "=========================================\n";
    speak("Thank you " + name + ". Your order is confirmed. Your order number is " + toText(orderNo) +
          ". The total is " + toText(total) + " rupees. Please pick your order from counter number " + toText(counter) + ".");
    cartCount = 0;
}

void cartMenu() {
    int choice;
    do {
        showCart();
        if (cartCount == 0) {
            speak("Your cart is empty.");
            return;
        }
        speak("You have " + toText(cartCount) + " items in your cart. The total is " + toText(cartTotal()) + " rupees.");
        cout << "1. Add more items (back to What you need)\n2. Delete an item\n3. Confirm order\n0. Back\n";
        choice = getNumber("Enter your choice: ", 0, 3);
        if (choice == 2) {
            int n = getNumber("Item number to delete (0 = cancel): ", 0, cartCount);
            if (n != 0) {
                for (int i = n - 1; i < cartCount - 1; i++) cart[i] = cart[i + 1];
                cartCount--;
                say("Item removed from your cart.");
            }
        } else if (choice == 3) {
            confirmOrder();
            return;
        } else if (choice == 1) return;
    } while (choice != 0);
}

void customerMenu() {
    int choice;
    do {
        cout << "\n=====================================================\n";
        cout << "            HOW CAN I HELP YOU? WHAT YOU NEED?\n";
        cout << "=====================================================\n";
        for (int i = 0; i < NUM_CATEGORIES; i++) cout << (i + 1) << ". " << categoryNames[i] << "\n";
        cout << "7. Your Cart (" << cartCount << " items)\n";
        cout << "0. Back to main menu\n";
        speak("How can I help you? What do you need? Mobile, earbuds, headphones, hand frees, data cables, or adapter.");
        choice = getNumber("Enter your choice: ", 0, 7);

        if (choice >= 1 && choice <= 6) {
            int cat = choice - 1;
            cout << "\n--- " << categoryNames[cat] << " ---\n";
            cout << "1. I want a specific product (choose company and model)\n";
            cout << "2. Show me anything suitable for my budget\n";
            cout << "0. Back\n";
            speak("Do you want to buy a specific product, or anything suitable for your budget?");
            int mode = getNumber("Enter your choice: ", 0, 2);
            if (mode == 0) continue;
            int idx = (mode == 1) ? specificSearch(cat) : budgetSearch(cat);
            if (idx == -1) continue;
            showDetails(idx);
            cout << "1. Add to cart\n2. Back to What you need?\n";
            speak("Do you want to add it to your cart, or go back?");
            if (getNumber("Enter your choice: ", 1, 2) == 1) addToCart(idx);
        } else if (choice == 7) {
            cartMenu();
        }
    } while (choice != 0);
}

// ============================================================
//  MANAGEMENT (ADMIN) PART
// ============================================================
void showAllProducts() {
    cout << "\n================ ALL PRODUCTS ================\n";
    int number = 0;
    for (int c = 0; c < NUM_CATEGORIES; c++) {
        cout << "\n[" << categoryNames[c] << "]\n";
        for (int i = 0; i < productCount; i++)
            if (products[i].category == c) { showProductRow(i + 1, i); number++; }
    }
    cout << "\nTotal products: " << number << "\n";
    speak("There are " + toText(number) + " products in the shop.");
}

// compact list: number. category company model price qty
void showProductList() {
    for (int i = 0; i < productCount; i++)
        cout << " " << setw(3) << (i + 1) << ". " << left << setw(12) << categoryNames[products[i].category]
             << setw(12) << products[i].company << setw(20) << products[i].model << right
             << setw(8) << products[i].price << "  qty " << products[i].qty << "\n" << left;
}

void addProduct() {
    if (productCount >= MAX_PRODUCTS) { say("The product list is full."); return; }
    cout << "\n--- ADD A PRODUCT ---\n";
    for (int i = 0; i < NUM_CATEGORIES; i++) cout << (i + 1) << ". " << categoryNames[i] << "\n";
    int cat = getNumber("Category: ", 1, 6) - 1;
    string company = getText("Company: ");
    string model   = getText("Model: ");
    if (findProduct(company, model) != -1) { say("This product already exists. Use Edit to change price or stock."); return; }
    string details = getText("Details: ");
    int price = getNumber("Price in Rs.: ", 1, 10000000);
    int qty   = getNumber("Quantity in stock: ", 0, 100000);
    addProductData(cat, company, model, price, qty, details);
    saveProducts();
    say("Product added successfully.");
}

void editProduct() {
    cout << "\n--- EDIT PRICE / STOCK ---\n";
    showProductList();
    int n = getNumber("Product number (0 = cancel): ", 0, productCount);
    if (n == 0) return;
    Product &p = products[n - 1];
    cout << "Selected: " << p.company << " " << p.model << " | Price " << p.price << " | Stock " << p.qty << "\n";
    cout << "1. Change price\n2. Change stock quantity\n0. Cancel\n";
    int c = getNumber("Enter your choice: ", 0, 2);
    if (c == 1) { p.price = getNumber("New price in Rs.: ", 1, 10000000); saveProducts(); say("Price updated."); }
    else if (c == 2) { p.qty = getNumber("New stock quantity: ", 0, 100000); saveProducts(); say("Stock updated."); }
}

void deleteProduct() {
    cout << "\n--- DELETE A PRODUCT ---\n";
    showProductList();
    int n = getNumber("Product number to delete (0 = cancel): ", 0, productCount);
    if (n == 0) return;
    if (!getYesNo("Delete " + products[n - 1].company + " " + products[n - 1].model + "?")) return;
    for (int i = n - 1; i < productCount - 1; i++) products[i] = products[i + 1];
    productCount--;
    saveProducts();
    say("Product deleted.");
}

void viewOrders() {
    ifstream file(ORDER_FILE.c_str());
    cout << "\n================ ALL ORDERS ================\n";
    string line; int count = 0;
    while (getline(file, line)) {
        string p[5];
        if (splitLine(line, p, 5) == 5) {
            count++;
            cout << " Order #" << p[0] << " | " << p[2] << " | " << p[1] << " | Total " << rs(atoi(p[3].c_str())) << "\n";
            cout << "    Items: " << p[4] << "\n";
        }
    }
    if (count == 0) say("No orders yet.");
    else speak("There are " + toText(count) + " orders in the record.");
}

void lowStockReport() {
    cout << "\n=========== LOW STOCK REPORT ===========\n";
    int count = 0;
    for (int i = 0; i < productCount; i++) {
        if (products[i].qty <= LOW_STOCK) {
            count++;
            cout << " " << setw(12) << left << categoryNames[products[i].category] << products[i].company << " " << products[i].model
                 << "  -> " << (products[i].qty == 0 ? string("OUT OF STOCK") : toText(products[i].qty) + " left") << "\n" << right;
        }
    }
    if (count == 0) say("All products have enough stock.");
    else say(toText(count) + " products are low or out of stock. Please restock them.");
}

void salesReport() {
    ifstream file(ORDER_FILE.c_str());
    string line; int orders = 0, revenue = 0, biggest = 0;
    while (getline(file, line)) {
        string p[5];
        if (splitLine(line, p, 5) == 5) {
            orders++; int t = atoi(p[3].c_str()); revenue += t; if (t > biggest) biggest = t;
        }
    }
    int stockValue = 0, units = 0;
    for (int i = 0; i < productCount; i++) { stockValue += products[i].price * products[i].qty; units += products[i].qty; }

    cout << "\n============== SALES REPORT ==============\n";
    cout << " Total orders        : " << orders << "\n";
    cout << " Total sales         : " << rs(revenue) << "\n";
    if (orders > 0) cout << " Average order       : " << rs(revenue / orders) << "\n";
    cout << " Biggest order       : " << rs(biggest) << "\n";
    cout << " Products in shop    : " << productCount << "\n";
    cout << " Units in stock      : " << units << "\n";
    cout << " Value of stock      : " << rs(stockValue) << "\n";
    cout << "==========================================\n";
    speak("Sales report. Total orders " + toText(orders) + ". Total sales " + toText(revenue) + " rupees. Units in stock " +
          toText(units) + ". Value of stock " + toText(stockValue) + " rupees.");
}

void adminMenu() {
    cout << "\n--- MANAGEMENT LOGIN ---\n";
    bool ok = false;
    for (int tries = 0; tries < 3 && !ok; tries++) {
        string pass = getText("Enter admin password: ");
        if (pass == ADMIN_PASSWORD) ok = true;
        else cout << "  Wrong password.\n";
    }
    if (!ok) { say("Access denied."); return; }
    speak("Welcome to the management section.");

    int choice;
    do {
        cout << "\n=============== MANAGEMENT WORK ===============\n";
        cout << "1. View all products\n2. Add a product\n3. Edit price / stock\n4. Delete a product\n";
        cout << "5. View all orders\n6. Low stock report\n7. Sales report\n8. Clear order history\n0. Back\n";
        choice = getNumber("Enter your choice: ", 0, 8);
        switch (choice) {
            case 1: showAllProducts(); break;
            case 2: addProduct(); break;
            case 3: editProduct(); break;
            case 4: deleteProduct(); break;
            case 5: viewOrders(); break;
            case 6: lowStockReport(); break;
            case 7: salesReport(); break;
            case 8:
                if (getYesNo("Clear ALL orders? This cannot be undone")) {
                    ofstream clearFile(ORDER_FILE.c_str());
                    say("Order history cleared.");
                }
                break;
        }
    } while (choice != 0);
}

// ============================================================
//  MAIN
// ============================================================
void showMainMenu() {
    cout << "\n=====================================================\n";
    cout << "        MOBILE SHOP MANAGEMENT SYSTEM\n";
    cout << "        + VOICE ASSISTANT\n";
    cout << "=====================================================\n";
    cout << "1. Customer - Shop now\n";
    cout << "2. Management work (Admin)\n";
    cout << "3. Turn Voice ON / OFF (Now: " << (voiceOn ? "ON" : "OFF") << ")\n";
    cout << "0. Exit\n";
}

int main() {
    loadProducts();
    cout << "Voice Assistant is ON. I will read the output for you.\n";
    speak("Hello! Welcome to our Mobile Shop. I am your voice assistant. I will read the output for you. Please choose an option.");
    int choice;
    do {
        showMainMenu();
        choice = getNumber("Enter your choice: ", 0, 3);
        switch (choice) {
            case 1: customerMenu(); break;
            case 2: adminMenu(); break;
            case 3:
                voiceOn = !voiceOn;
                cout << "\nVoice is now " << (voiceOn ? "ON" : "OFF") << ".\n";
                if (voiceOn) speak("Voice is now on.");
                break;
            case 0:
                cout << "\nThank you for visiting. Goodbye!\n";
                speak("Thank you for visiting. Goodbye!");
                break;
        }
    } while (choice != 0);
    return 0;
}
