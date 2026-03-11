#include <windows.h>
#include <iostream>
#include <vector>
#include <string>
#include <fstream>
#include <iomanip>
#include <sstream>

using namespace std;

// ==========================================
// [1. DATA & VARIABLES]
// ==========================================
struct Product {
    string name;
    string condition;
    int quantity;
    double cost;
};

vector<Product> inventory;
double monthlyProfit[12] = {0}; 
double monthlyShipping[12] = {0};
string currentYearFile = "";

// UI Handles 
HWND lblYear, lblName, lblType, lblQty, lblCost;
HWND lblSale, lblMonth, lblShip;
HWND hYear, hName, hType, hQty, hCost, hSalePrice, hMonth, hShip;
HWND btnLoad, btnAdd, btnSell, btnReport, btnDelete;
HWND hOutput;  

// ==========================================
// [2. DATABASE LOGIC]
// ==========================================
void saveData() {
    if(currentYearFile == "") return;
    ofstream outFile(currentYearFile);
    if (outFile.is_open()) {
        outFile << fixed << setprecision(2);
        for (int i = 0; i < 12; i++) outFile << monthlyProfit[i] << " " << monthlyShipping[i] << endl;
        for (const auto& p : inventory) {
            outFile << p.name << " " << p.condition << " " << p.quantity << " " << p.cost << endl;
        }
        outFile.close();
    }
}

void loadData(string year) {
    currentYearFile = year + ".txt";
    ifstream inFile(currentYearFile);
    
    inventory.clear();
    for(int i=0; i<12; i++) { monthlyProfit[i] = 0; monthlyShipping[i] = 0; }

    if (!inFile) return; 
    
    string line;
    for (int i = 0; i < 12; i++) {
        if (getline(inFile, line) && !line.empty()) {
            stringstream ss(line);
            ss >> monthlyProfit[i] >> monthlyShipping[i];
        }
    }
    while (getline(inFile, line)) {
        if (line.empty()) continue;
        stringstream ss(line);
        Product p;
        if (ss >> p.name >> p.condition >> p.quantity >> p.cost) {
            inventory.push_back(p);
        }
    }
    inFile.close();
}

// ==========================================
// [3. HELPER FUNCTIONS FOR GUI]
// ==========================================
string GetStr(HWND hwnd) {
    char buf[256];
    GetWindowTextA(hwnd, buf, 256);
    return string(buf);
}

double GetNum(HWND hwnd) {
    string s = GetStr(hwnd);
    if(s.empty()) return 0.0;
    try { return stod(s); } catch(...) { return 0.0; }
}

void PrintToScreen(string msg) {
    string rn_msg = "";
    for(char c : msg) {
        if(c == '\n') rn_msg += "\r\n";
        else rn_msg += c;
    }
    SetWindowTextA(hOutput, rn_msg.c_str());
}

// ==========================================
// [4. CORE OPERATIONS]
// ==========================================
void doReport() {
    if(currentYearFile == "") { PrintToScreen("!! Please Load Year first!"); return; }
    
    stringstream ss;
    ss << "================== CMU STOCK REPORT (" << currentYearFile << ") ================\n";
    double maxProfit = 0, yearlyNet = 0;
    
    for (int i = 0; i < 12; i++) {
        double net = monthlyProfit[i] - monthlyShipping[i];
        if (net > maxProfit) maxProfit = net;
        yearlyNet += net;
    }

    ss << "--- MONTHLY PROFIT GRAPH ---\n";
    for (int i = 0; i < 12; i++) {
        double net = monthlyProfit[i] - monthlyShipping[i];
        ss << "Month " << left << setw(2) << i + 1 << " | ";
        int barLength = (maxProfit > 0 && net > 0) ? (int)((net / maxProfit) * 20) : 0;
        for (int j = 0; j < barLength; j++) ss << "*";
        ss << " " << fixed << setprecision(2) << net << " THB" << (net < 0 ? " (LOSS)" : "") << "\n";
    }
    
    ss << "\n--- CURRENT INVENTORY ---\n";
    for (const auto& p : inventory) {
        ss << "- " << p.name << " (" << p.condition << "): " << p.quantity << " pcs (Cost: " << p.cost << ")\n";
    }
    ss << "--------------------------------------------------\n";
    ss << "TOTAL ANNUAL NET PROFIT: " << yearlyNet << " THB\n";
    ss << "==================================================\n";
    
    PrintToScreen(ss.str());
}

void doAddProduct() {
    if(currentYearFile == "") { PrintToScreen("!! Error: Set Year First."); return; }
    
    Product p;
    p.name = GetStr(hName); //เอาชื่อจากช่องกรอก
    int type = (int)GetNum(hType); //1=New, 2=Used
    if(p.name == "" || (type != 1 && type != 2)) { PrintToScreen("!! Invalid Name or Type(1=New, 2=Used)"); return; } //ตรวจชื่อว่างหรือประเภทผิด
    
    p.condition = (type == 1) ? "New" : "Used";
    p.quantity = (int)GetNum(hQty); 
    p.cost = GetNum(hCost);
    
    bool isDuplicate = false;
    
    // วนเช็คว่ามีชื่อและสภาพตรงกันไหม
    for (auto& item : inventory) {
        if (item.name == p.name && item.condition == p.condition) {
            item.quantity += p.quantity; // บวกของเก่าเข้ากับของใหม่
            item.cost = p.cost;          // อัปเดตทุนเป็นล็อตล่าสุด
            isDuplicate = true;
            break;
        }
    }
    
    // ถ้าไม่ซ้ำค่อยสร้างบรรทัดใหม่
    if (!isDuplicate) {
        inventory.push_back(p);
    }
    
    saveData();
    if (isDuplicate) {
        PrintToScreen(">> Product [" + p.name + "] was UPDATED.\nQuantity added. Click 'SHOW REPORT' to view.");
    } else {
        PrintToScreen(">> New Product [" + p.name + "] Added Successfully!\nClick 'SHOW REPORT' to view.");
    }
}

void doSellProduct() {
    if(currentYearFile == "") { PrintToScreen("!! Error: Set Year First."); return; }
    
    string name = GetStr(hName);
    int type = (int)GetNum(hType);
    string target = (type == 1) ? "New" : "Used";
    int qty = (int)GetNum(hQty);
    double actualPrice = GetNum(hSalePrice);
    int month = (int)GetNum(hMonth);
    double ship = GetNum(hShip);
    
    if(month < 1 || month > 12 || qty <= 0) { PrintToScreen("!! Error: Invalid Month or Quantity."); return; }

    for (auto& p : inventory) {
        if (p.name == name && p.condition == target) {
            if (qty <= p.quantity) {
                p.quantity -= qty;
                double profit = (actualPrice - p.cost) * qty;
                monthlyProfit[month-1] += profit;
                monthlyShipping[month-1] += ship;
                saveData();
                
                stringstream ss;
                ss << ">> Sale Success!\nItem: " << p.name << "\nProfit from deal: " << profit << " THB";
                PrintToScreen(ss.str());
            } else {
                PrintToScreen("!! Error: Not enough stock.");
            }
            return;
        }
    }
    PrintToScreen("!! Error: Product not found in stock.");
}

void doDelete(HWND hwnd) {
    if(currentYearFile == "") { PrintToScreen("!! Error: Set Year First."); return; }
    string name = GetStr(hName);
    int type = (int)GetNum(hType);
    string target = (type == 1) ? "New" : "Used";

    for (int i = 0; i < inventory.size(); i++) {
        if (inventory[i].name == name && inventory[i].condition == target) {
            int msgboxID = MessageBoxA(hwnd, ("Delete " + name + " ?").c_str(), "Confirm Delete", MB_ICONWARNING | MB_YESNO);
            if (msgboxID == IDYES) {
                inventory.erase(inventory.begin() + i);
                saveData();
                PrintToScreen(">> Product deleted.");
            }
            return;
        }
    }
    PrintToScreen("!! Error: Product not found to delete.");
}

// ==========================================
// [5. WINDOWS GUI PROCEDURE]
// ==========================================
LRESULT CALLBACK WndProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam) {
    switch(msg) {
        case WM_CREATE: {
            lblYear = CreateWindowA("STATIC", "Working Year (e.g., 2026):", WS_VISIBLE | WS_CHILD, 20, 20, 180, 20, hwnd, NULL, NULL, NULL);   //ป้ายบอกให้กรอกปี
            hYear = CreateWindowA("EDIT", "", WS_VISIBLE | WS_CHILD | WS_BORDER, 200, 20, 100, 20, hwnd, NULL, NULL, NULL); //ช่องกรอกปี
            btnLoad = CreateWindowA("BUTTON", "LOAD DATABASE", WS_VISIBLE | WS_CHILD, 320, 15, 150, 30, hwnd, (HMENU)1, NULL, NULL); //ปุ่มโหลดข้อมูลปีที่กรอก
            
            lblName  = CreateWindowA("STATIC", "Name:", WS_VISIBLE | WS_CHILD, 20, 70, 50, 20, hwnd, NULL, NULL, NULL);
            hName = CreateWindowA("EDIT", "", WS_VISIBLE | WS_CHILD | WS_BORDER, 70, 70, 100, 20, hwnd, NULL, NULL, NULL);

            lblType  = CreateWindowA("STATIC", "Type(1/2):", WS_VISIBLE | WS_CHILD, 180, 70, 70, 20, hwnd, NULL, NULL, NULL);
            hType = CreateWindowA("EDIT", "", WS_VISIBLE | WS_CHILD | WS_BORDER, 260, 70, 50, 20, hwnd, NULL, NULL, NULL);
            
            lblQty   = CreateWindowA("STATIC", "Qty:", WS_VISIBLE | WS_CHILD, 320, 70, 40, 20, hwnd, NULL, NULL, NULL);
            hQty = CreateWindowA("EDIT", "", WS_VISIBLE | WS_CHILD | WS_BORDER, 360, 70, 50, 20, hwnd, NULL, NULL, NULL);

            lblCost  = CreateWindowA("STATIC", "Cost:", WS_VISIBLE | WS_CHILD, 420, 70, 40, 20, hwnd, NULL, NULL, NULL);
            hCost = CreateWindowA("EDIT", "", WS_VISIBLE | WS_CHILD | WS_BORDER, 460, 70, 80, 20, hwnd, NULL, NULL, NULL);

            lblSale  = CreateWindowA("STATIC", "Sale Price:", WS_VISIBLE | WS_CHILD, 20, 110, 100, 20, hwnd, NULL, NULL, NULL);
            hSalePrice = CreateWindowA("EDIT", "", WS_VISIBLE | WS_CHILD | WS_BORDER, 130, 110, 80, 20, hwnd, NULL, NULL, NULL);
            
            lblMonth = CreateWindowA("STATIC", "Month(1-12):", WS_VISIBLE | WS_CHILD, 220, 110, 80, 20, hwnd, NULL, NULL, NULL);
            hMonth = CreateWindowA("EDIT", "", WS_VISIBLE | WS_CHILD | WS_BORDER, 310, 110, 50, 20, hwnd, NULL, NULL, NULL);

            lblShip  = CreateWindowA("STATIC", "Ship Cost:", WS_VISIBLE | WS_CHILD, 380, 110, 70, 20, hwnd, NULL, NULL, NULL);  
            hShip = CreateWindowA("EDIT", "", WS_VISIBLE | WS_CHILD | WS_BORDER, 460, 110, 80, 20, hwnd, NULL, NULL, NULL);
            

            btnAdd = CreateWindowA("BUTTON", "ADD PRODUCT", WS_VISIBLE | WS_CHILD, 20, 160, 120, 40, hwnd, (HMENU)2, NULL, NULL);
            btnSell = CreateWindowA("BUTTON", "SELL PRODUCT", WS_VISIBLE | WS_CHILD, 150, 160, 120, 40, hwnd, (HMENU)3, NULL, NULL);
            btnReport = CreateWindowA("BUTTON", "SHOW REPORT", WS_VISIBLE | WS_CHILD, 280, 160, 120, 40, hwnd, (HMENU)4, NULL, NULL);
            btnDelete = CreateWindowA("BUTTON", "DELETE ITEM", WS_VISIBLE | WS_CHILD, 410, 160, 130, 40, hwnd, (HMENU)5, NULL, NULL);

            hOutput = CreateWindowA("EDIT", "System Ready. Please Load Year Database first.", 
                WS_VISIBLE | WS_CHILD | WS_BORDER | WS_VSCROLL | ES_MULTILINE | ES_READONLY | ES_AUTOVSCROLL, 
                20, 220, 520, 250, hwnd, NULL, NULL, NULL);
            break;
        }
        case WM_SIZE:{
            int width = LOWORD(lParam);
            int height = HIWORD(lParam);

            int centerX = width / 2;

            // row width
            int rowWidth = 520;
            int startX = centerX - rowWidth/2;

            // ===== Row 1 =====
            MoveWindow(lblYear, startX, 20, 180, 20, TRUE); //ย้ายป้ายและช่องกรอกปีให้อยู่ตรงกลาง
            MoveWindow(hYear, startX + 190, 20, 100, 22, TRUE);
            MoveWindow(btnLoad, startX + 310, 15, 150, 30, TRUE);

            // ===== Row 2 =====
            MoveWindow(lblName, startX, 70, 50, 20, TRUE);
            MoveWindow(hName, startX + 55, 70, 100, 22, TRUE);

            MoveWindow(lblType, startX + 170, 70, 70, 20, TRUE);
            MoveWindow(hType, startX + 245, 70, 50, 22, TRUE);

            MoveWindow(lblQty, startX + 305, 70, 40, 20, TRUE);
            MoveWindow(hQty, startX + 345, 70, 50, 22, TRUE);

            MoveWindow(lblCost, startX + 405, 70, 40, 20, TRUE);
            MoveWindow(hCost, startX + 445, 70, 80, 22, TRUE);

            // ===== Row 3 =====
            MoveWindow(lblSale, startX, 110, 100, 20, TRUE);
            MoveWindow(hSalePrice, startX + 100, 110, 80, 22, TRUE);

            MoveWindow(lblMonth, startX + 200, 110, 80, 20, TRUE);
            MoveWindow(hMonth, startX + 280, 110, 50, 22, TRUE);

            MoveWindow(lblShip, startX + 350, 110, 70, 20, TRUE);
            MoveWindow(hShip, startX + 420, 110, 80, 22, TRUE);

            // Buttons
            MoveWindow(btnAdd, centerX - 260, 160, 120, 40, TRUE);
            MoveWindow(btnSell, centerX - 130, 160, 120, 40, TRUE);
            MoveWindow(btnReport, centerX, 160, 120, 40, TRUE);
            MoveWindow(btnDelete, centerX + 130, 160, 130, 40, TRUE);

            // Output
            MoveWindow(hOutput, 20, 220, width - 40, height - 240, TRUE);

            break;
        }
        case WM_COMMAND: {
            int wmId = LOWORD(wParam); 
            switch (wmId) {
                case 1: loadData(GetStr(hYear)); PrintToScreen(">> Database " + currentYearFile + " Loaded.\nReady for operations."); break;
                case 2: doAddProduct(); break; 
                case 3: doSellProduct(); break; 
                case 4: doReport(); break; 
                case 5: doDelete(hwnd); break; 
            }
            break;
        }
        
        case WM_DESTROY: PostQuitMessage(0); break;
        default: return DefWindowProcA(hwnd, msg, wParam, lParam);
    }
    return 0;
}

// ==========================================
// [6. MAIN ENTRY POINT (WinMain)]
// ==========================================
int WINAPI WinMain(HINSTANCE hInstance, HINSTANCE hPrevInstance, LPSTR lpCmdLine, int nCmdShow) {
    WNDCLASSA wc = {0}; //โครงสร้างสำหรับหน้าต่าง
    wc.lpfnWndProc = WndProc; //ฟังก์ชันจัดการข้อความของหน้าต่าง
    wc.hInstance = hInstance; //ตัวแปรอินสแตนซ์ของแอป
    wc.lpszClassName = "CMUStockApp"; //ชื่อคลาสหน้าต่าง    
    wc.hbrBackground = (HBRUSH)(COLOR_WINDOW); //สีพื้นหลังของหน้าต่าง

    if (!RegisterClassA(&wc)) return 0; //ลงทะเบียนคลาสหน้าต่าง

    HWND hwnd = CreateWindowA("CMUStockApp", "CMU STOCK SYSTEM (GUI VERSION)", 
        WS_OVERLAPPEDWINDOW | WS_VISIBLE, 
        100, 100, 580, 530, 
        NULL, NULL, hInstance, NULL); //   สร้างหน้าต่างหลักของแอป

    MSG msg; //โครงสร้างสำหรับข้อความของหน้าต่าง
    while (GetMessage(&msg, NULL, 0, 0)) { //ลูปรับข้อความของหน้าต่าง
        TranslateMessage(&msg); //แปลงข้อความสำหรับการจัดการคีย์บอร์ด
        DispatchMessage(&msg); //ส่งข้อความไปยังฟังก์ชัน WndProc เพื่อจัดการ
    }
    return msg.wParam; //ส่งค่ากลับเมื่อแอปปิด
}