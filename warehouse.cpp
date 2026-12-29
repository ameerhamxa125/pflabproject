// Warehouse Management System - PF Lab
// Ubuntu / WSL: g++ warehouse.cpp -o warehouse -lglut -lGL
// MSYS2: g++ warehouse.cpp -o warehouse.exe -lfreeglut -lopengl32
#include <GL/freeglut.h>
#include <fstream>
#include <string>
#include <cstdio>
#include <cstdlib>
#include <cerrno>
#include <cmath>
using namespace std;

// 1. Each index stores one product across four arrays.
const int MAX_PRODUCTS = 100, LOW = 5, ROWS = 7;
int productId[MAX_PRODUCTS], quantity[MAX_PRODUCTS];
string productName[MAX_PRODUCTS];
double price[MAX_PRODUCTS];
int productCount = 0;

// The five boxes hold ID, name, price, quantity and search text.
string field[5], message = "Enter a product or click a row to edit it.";
int focus = 0, page = 0, visible[MAX_PRODUCTS], results = 0;
string viewMode = "All";
bool fileOK = true;

int findById(int id) {
    for (int i = 0; i < productCount; i++)
        if (productId[i] == id) return i;
    return -1;
}

string lowerCase(string word) {
    for (int i = 0; i < (int)word.size(); i++)
        if (word[i] >= 'A' && word[i] <= 'Z') word[i] += 'a' - 'A';
    return word;
}

// Pointers let this function return three dashboard totals.
void calculateTotals(long long *units, double *value, int *lowCount) {
    *units = 0;
    *value = 0;
    *lowCount = 0;
    for (int i = 0; i < productCount; i++) {
        *units += quantity[i];
        *value += price[i] * quantity[i];
        if (quantity[i] < LOW) (*lowCount)++;
    }
}

// 2. Same products.txt format as the original program.
bool loadFromFile() {
    productCount = 0;
    errno = 0;
    ifstream file("products.txt");
    if (!file) {
        if (errno != ENOENT) return false;
        // A new folder has no file until the first Add.
        ifstream backup("products.bak");
        return !backup;
    }
    int count;
    if (!(file >> count) || count < 0 || count > MAX_PRODUCTS) return false;
    for (int i = 0; i < count; i++) {
        if (!(file >> productId[i] >> productName[i] >> price[i] >> quantity[i]))
            return false;
        if (productId[i] <= 0 || price[i] <= 0 || quantity[i] < 0 ||
            findById(productId[i]) != -1) return false;
        productCount++;
    }
    string extra;
    if (file >> extra) return false;
    return file.eof();
}

bool saveToFile() {
    // Finish writing the new data before replacing the old file.
    ofstream file("products.tmp");
    if (!file) return false;
    file.precision(15);
    file << productCount << "\n";
    for (int i = 0; i < productCount; i++)
        file << productId[i] << " " << productName[i] << " "
             << price[i] << " " << quantity[i] << "\n";
    file.close();
    if (!file) return false;

    errno = 0;
    ifstream old("products.txt");
    if (!old && errno != ENOENT) return false;
    if (old) {
        old.close();
        remove("products.bak");
        if (rename("products.txt", "products.bak") != 0) return false;
    }
    if (rename("products.tmp", "products.txt") == 0) return true;
    rename("products.bak", "products.txt");
    return false;
}

// 3. Only store matching array indexes in the table.
void showRows(string mode) {
    viewMode = mode;
    page = 0;
    results = 0;
    for (int i = 0; i < productCount; i++) {
        if (mode == "All" || quantity[i] < LOW) {
            visible[results] = i;
            results++;
        }
    }
}

// ID and quantity need whole numbers. Return -1 for invalid input.
int readInteger(string text) {
    if (text.empty()) return -1;
    long long number = 0;
    for (int i = 0; i < (int)text.size(); i++) {
        if (text[i] < '0' || text[i] > '9') return -1;
        number = number * 10 + (text[i] - '0');
        if (number > 2147483647) return -1;
    }
    return number;
}

// end points to the first character that was not part of the price.
double readPrice(string text) {
    if (text.empty() || text.find(' ') != string::npos) return -1;
    char *end;
    double cost = strtod(text.c_str(), &end);
    if (*end != 0 || !isfinite(cost) || text.find_first_of("xX") != string::npos)
        return -1;
    return cost;
}

void searchProduct() {
    string query = field[4];
    if (query == "") {
        message = "Enter a product ID or name in the search box.";
        focus = 4;
        return;
    }
    int index = findById(readInteger(query));
    if (index == -1) {
        for (int i = 0; i < productCount; i++) {
            if (lowerCase(productName[i]) == lowerCase(query)) {
                index = i;
                break;
            }
        }
    }
    viewMode = "Search";
    page = 0;
    results = 0;
    message = "Product not found.";
    if (index != -1) {
        visible[0] = index;
        results = 1;
        message = "Product found. Click the row to load its details.";
    }
}

void clearInputs() {
    for (int i = 0; i < 5; i++) field[i] = "";
    focus = 0;
}

void finishChange(string success) {
    if (saveToFile()) {
        clearInputs();
        message = success;
    } else {
        fileOK = loadFromFile();
        message = "Could not save. Check the folder permissions and products.txt.";
    }
    showRows("All");
}

// 4. Add and Update use the same number checks.
void saveProduct(bool adding) {
    int id = readInteger(field[0]);
    double cost = readPrice(field[2]);
    int qty = readInteger(field[3]);
    int i = findById(id);
    if (id <= 0 || cost <= 0 || qty < 0) {
        message = "Use a positive ID and price. Quantity must be a whole number, zero or more.";
        return;
    }
    if (adding) {
        if (productCount == MAX_PRODUCTS) message = "Storage full. Maximum 100 products.";
        else if (i != -1) message = "This product ID already exists.";
        else if (field[1] == "" || field[1].find(' ') != string::npos)
            message = "Enter a one-word product name, for example USB_Cable.";
        else {
            i = productCount;
            productId[i] = id;
            productName[i] = field[1];
            price[i] = cost;
            quantity[i] = qty;
            productCount++;
            finishChange("Product added and saved.");
        }
    } else {
        if (i == -1) message = "Product ID not found.";
        else {
            price[i] = cost;
            quantity[i] = qty;
            finishChange("Price and quantity updated. The name stays the same.");
        }
    }
}

void deleteProduct() {
    int index = findById(readInteger(field[0]));
    if (index == -1) {
        message = "Enter an existing product ID to delete.";
        return;
    }
    // Shift each following product one position to the left.
    for (int i = index; i < productCount - 1; i++) {
        productId[i] = productId[i + 1];
        productName[i] = productName[i + 1];
        price[i] = price[i + 1];
        quantity[i] = quantity[i + 1];
    }
    productCount--;
    finishChange("Product deleted and saved.");
}

void selectRow(int i) {
    field[0] = to_string(productId[i]);
    field[1] = productName[i];
    char number[64];
    snprintf(number, sizeof(number), "%.15g", price[i]);
    field[2] = number;
    field[3] = to_string(quantity[i]);
    focus = 2;
    message = "Update changes price and quantity. Delete removes the product by ID.";
}

// 5. Drawing helpers, like the drawing functions in the PF game.
// x goes right and y goes down, starting at the top left.
const int WIDTH = 1000, HEIGHT = 640;
const int NAVY = 0x152E40, TEAL = 0x006E65, WHITE = 0xFFFFFF;
const int LIGHT = 0xEFF4F6, BORDER = 0xD4E0E4, GREY = 0x506877;
const int RED = 0xAF392F, MINT = 0xDCF5EC, PEACH = 0xFFE8DE;
int windowW = WIDTH, windowH = HEIGHT;

void color(int rgb) {
    glColor3ub(rgb / 65536, (rgb / 256) % 256, rgb % 256);
}

void box(int x, int y, int w, int h, int fill) {
    color(fill);
    glRecti(x, y, x + w, y + h);
}

void label(int x, int y, string text, int ink, bool large = false) {
    void *font = GLUT_BITMAP_HELVETICA_12;
    if (large) font = GLUT_BITMAP_HELVETICA_18;
    color(ink);
    glRasterPos2i(x, y);
    for (int i = 0; i < (int)text.size(); i++)
        glutBitmapCharacter(font, (unsigned char)text[i]);
}

int textWidth(string text) {
    int width = 0;
    for (int i = 0; i < (int)text.size(); i++)
        width += glutBitmapWidth(GLUT_BITMAP_HELVETICA_12, (unsigned char)text[i]);
    return width;
}

string money(double n) {
    char text[64];
    snprintf(text, sizeof(text), "%.2f", n);
    if (textWidth(text) > 116 || (n > 0 && n < 0.005)) snprintf(text, sizeof(text), "%.5e", n);
    return text;
}

// The same coordinates are used for drawing and mouse clicks.
int fieldX[] = {40, 40, 40, 170, 338};
int fieldY[] = {245, 319, 393, 393, 188};
int fieldW[] = {244, 244, 118, 114, 285};
string hint[] = {"e.g. 101", "One word", "0.00", "0", "Search by ID or name"};
string button[] = {"Add", "Update", "Delete", "Clear", "Search", "View All", "Low Stock", "Previous", "Next"};
int buttonX[] = {40, 170, 40, 170, 631, 764, 862, 793, 886};
int buttonY[] = {463, 463, 511, 511, 188, 188, 188, 544, 544};
int buttonW[] = {118, 114, 118, 114, 86, 90, 100, 85, 76};

void drawControls() {
    label(40, 205, "Product details", NAVY, true);
    label(40, 237, "Product ID", GREY);
    label(40, 311, "Product name", GREY);
    label(40, 385, "Unit price", GREY);
    label(170, 385, "Quantity", GREY);
    for (int i = 0; i < 5; i++) {
        int x = fieldX[i], y = fieldY[i];
        int outline = BORDER;
        if (focus == i) outline = TEAL;
        box(x, y, fieldW[i], 36, outline);
        box(x + 1, y + 1, fieldW[i] - 2, 34, WHITE);
        string text = field[i];
        while (textWidth(text) > fieldW[i] - 24) text.erase(0, 1);
        if (text == "" && focus != i) label(x + 11, y + 23, hint[i], GREY);
        else label(x + 11, y + 23, text, NAVY);
        if (focus == i) box(x + 12 + textWidth(text), y + 10, 1, 17, TEAL);
    }
    for (int i = 0; i < 9; i++) {
        int fill = LIGHT, ink = NAVY;
        if (i == 0 || i == 4) { fill = TEAL; ink = WHITE; }
        if (i == 1) { fill = NAVY; ink = WHITE; }
        if (i == 2) { fill = PEACH; ink = RED; }
        if ((i == 5 && viewMode == "All") || (i == 6 && viewMode == "Low"))
            { fill = MINT; ink = TEAL; }
        if ((i == 7 && page == 0) || (i == 8 && (page + 1) * ROWS >= results))
            ink = 0x8799A3;
        box(buttonX[i], buttonY[i], buttonW[i], 36, fill);
        int middle = (buttonW[i] - textWidth(button[i])) / 2;
        label(buttonX[i] + middle, buttonY[i] + 23, button[i], ink);
    }
}

void drawDashboard() {
    long long units;
    double value;
    int lowCount;
    calculateTotals(&units, &value, &lowCount);
    box(0, 0, WIDTH, 64, NAVY);
    // Three stacked cartons.
    box(24, 33, 14, 12, 0x6DE1BF);
    box(41, 33, 14, 12, 0x6DE1BF);
    box(32, 18, 14, 12, 0x6DE1BF);
    label(71, 39, "Warehouse Management System", WHITE, true);
    label(813, 38, to_string(productCount) + " / 100 product slots used", MINT);
    box(20, 80, 960, 76, WHITE);
    string titles[] = {"TOTAL PRODUCTS", "TOTAL QUANTITY", "TOTAL STOCK VALUE", "LOW STOCK  (QTY < 5)"};
    string totals[] = {to_string(productCount), to_string(units), money(value), to_string(lowCount)};
    for (int i = 0; i < 4; i++) {
        int x = 40 + 240 * i;
        if (i > 0) box(x - 20, 96, 1, 44, BORDER);
        label(x, 107, titles[i], GREY);
        int ink = NAVY;
        if (i == 2) ink = TEAL;
        if (i == 3 && lowCount > 0) ink = RED;
        label(x, 135, totals[i], ink, true);
    }
}

void drawTable() {
    box(320, 240, 660, 34, LIGHT);
    label(338, 262, "ID", GREY);
    label(434, 262, "PRODUCT NAME", GREY);
    label(633, 262, "UNIT PRICE", GREY);
    label(775, 262, "QTY", GREY);
    label(875, 262, "STATUS", GREY);
    int start = page * ROWS;
    for (int row = 0; row < ROWS && start + row < results; row++) {
        int i = visible[start + row];
        int y = 274 + 37 * row;
        if (field[0] == to_string(productId[i])) box(320, y, 660, 37, 0xEFFBF7);
        box(338, y + 36, 624, 1, LIGHT);
        label(338, y + 23, to_string(productId[i]), NAVY);
        string name = productName[i];
        if (textWidth(name) > 178) {
            while (textWidth(name) > 164) name.pop_back();
            name += "...";
        }
        label(434, y + 23, name, NAVY);
        label(633, y + 23, money(price[i]), NAVY);
        label(775, y + 23, to_string(quantity[i]), NAVY);
        if (quantity[i] < LOW) {
            box(868, y + 7, 94, 23, PEACH);
            label(885, y + 23, "Low Stock", RED);
        } else {
            box(868, y + 7, 94, 23, MINT);
            label(906, y + 23, "OK", TEAL);
        }
    }
    if (results == 0) {
        string empty = "Add your first product using the form on the left.";
        if (viewMode == "Low") empty = "No products have fewer than 5 units.";
        if (viewMode == "Search") empty = "No match. Try another ID or product name.";
        label(485, 406, empty, GREY);
    }
    int pages = (results + ROWS - 1) / ROWS;
    if (pages == 0) pages = 1;
    string countText = to_string(results) + " products";
    if (results == 1) countText = "1 product";
    label(338, 567, countText + "    /    Page " +
          to_string(page + 1) + " of " + to_string(pages), GREY);
}

void GameDisplay() {
    glClear(GL_COLOR_BUFFER_BIT);
    drawDashboard();
    box(20, 172, 284, 418, WHITE);
    box(320, 172, 660, 418, WHITE);
    drawControls();
    drawTable();
    box(20, 606, 4, 18, TEAL);
    if (fileOK) label(34, 620, message, NAVY);
    else label(34, 620, "File error. Check products.txt or restore products.bak, then restart. Editing is disabled.", RED);
    label(756, 620, "Tab   Next field      Backspace   Erase", GREY);
    glutSwapBuffers();
}

// 6. Mouse and keyboard callbacks, just like the game.
void handleButton(int i) {
    if (i <= 2 && !fileOK) return;
    if (i == 0) saveProduct(true);
    else if (i == 1) saveProduct(false);
    else if (i == 2) deleteProduct();
    else if (i == 3) { clearInputs(); message = "Fields cleared."; }
    else if (i == 4) searchProduct();
    else if (i == 5) { showRows("All"); message = "Showing all products."; }
    else if (i == 6) { showRows("Low"); message = "Showing products with fewer than 5 units."; }
    else if (i == 7 && page > 0) page--;
    else if (i == 8 && (page + 1) * ROWS < results) page++;
}

void MouseClicked(int key, int state, int x, int y) {
    if (state != GLUT_DOWN || key != GLUT_LEFT_BUTTON) return;
    x = x * WIDTH / windowW;
    y = y * HEIGHT / windowH;
    for (int i = 0; i < 5; i++)
        if (x >= fieldX[i] && x < fieldX[i] + fieldW[i] &&
            y >= fieldY[i] && y < fieldY[i] + 36) focus = i;
    for (int i = 0; i < 9; i++)
        if (x >= buttonX[i] && x < buttonX[i] + buttonW[i] &&
            y >= buttonY[i] && y < buttonY[i] + 36) handleButton(i);
    if (x >= 320 && x < 980 && y >= 274 && y < 274 + ROWS * 37) {
        int row = page * ROWS + (y - 274) / 37;
        if (row < results) selectRow(visible[row]);
    }
    glutPostRedisplay();
}

void PrintableKeys(unsigned char key, int, int) {
    if (key == 9) focus = (focus + 1) % 5;  // Tab
    else if (key == 13 && focus == 4) searchProduct();
    else if (key == 8 && !field[focus].empty()) field[focus].pop_back();
    else if (key == 27) clearInputs();       // Escape
    else if (key >= 32 && key <= 126) {
        if (field[focus].size() < 64) field[focus] += key;
        else message = "Input limit reached (64 characters).";
    }
    glutPostRedisplay();
}

void setCanvasSize(int w, int h) {
    if (w < 1 || h < 1) return;
    windowW = w;
    windowH = h;
    glViewport(0, 0, w, h);
    glMatrixMode(GL_PROJECTION);
    glLoadIdentity();
    glOrtho(0, WIDTH, HEIGHT, 0, -1, 1);
    glMatrixMode(GL_MODELVIEW);
    glLoadIdentity();
}

int main(int argc, char **argv) {
    fileOK = loadFromFile();
    showRows("All");
    glutInit(&argc, argv);
    glutInitDisplayMode(GLUT_DOUBLE | GLUT_RGB);
    glutInitWindowSize(WIDTH, HEIGHT);
    glutCreateWindow("Warehouse Management System");
    glClearColor(0.93f, 0.95f, 0.96f, 1);
    glutReshapeFunc(setCanvasSize);
    glutDisplayFunc(GameDisplay);
    glutKeyboardFunc(PrintableKeys);
    glutMouseFunc(MouseClicked);
    glutMainLoop();
    return 0;
}
