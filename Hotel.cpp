#include <graphics.h>
#include <conio.h>
#include <string>
#include <vector>
#include <sstream>
#include <ctype.h>
#include <stdlib.h>
#include <time.h>
#include <iomanip>
#include <fstream>

using namespace std;

// Helper to convert string to char* for BGI (requires non-const char*)
inline char* toBGIChar(const string& s) {
    return const_cast<char*>(s.c_str());
}



// ============================================================
// THEME COLORS (New Palette: Charcoal Black, Electric Green, Grays, Off-White)
// ============================================================
#define THEME_BG          COLOR(30, 30, 30)    // Charcoal Black
#define THEME_TEXT        COLOR(240, 240, 240) // Off White
#define THEME_ACCENT      COLOR(0, 255, 0)     // Electric Green
#define THEME_DARK_GRAY   COLOR(80, 80, 80)
#define THEME_LIGHT_GRAY  COLOR(180, 180, 180)
#define THEME_RED         COLOR(200, 50, 50)

// ============================================================
// DATA STRUCTURES AND CONSTANTS
// ============================================================

struct Room {
    int room_number;
    string room_type;
    double price_per_day;
    bool is_available;
    string booked_by_pin;
};

struct Booking {
    string name;
    string address;
    string phone;
    string pin;
    int days;
    vector<string> room_types;
    vector<string> meal_plans;
    string room_type_str;
    string meal_str;
    double total_cost;
    bool has_ac;
    bool has_attached_bathroom;
    bool has_balcony;
    bool has_swimming_pool;
    vector<int> assigned_room_numbers;
};

struct InputField {
    int x, y, w, h;
    string* value_ptr;
    string label;
    bool is_filled;
    int field_id;
};

struct MenuOption {
    int x, y, w, h;
    string text;
    int option_number;
};

struct AmenityOption {
    int x, y, w, h;
    string text;
    bool selected;
    double price;
};

struct RadioOption {
    int x, y, w, h;
    string text;
    string price_info;
    bool selected;
    bool enabled;
    int option_id;
};

// ============================================================
// UI DRAWER HELPERS
// ============================================================

// Forward Declarations for UI Helpers
void drawInputField(const InputField& field, bool is_active);
void drawMenuOption(const MenuOption& opt, bool highlighted);
void waitForMouseRelease();


void handleInputField(InputField& field, int ch) {
    if (field.value_ptr == NULL) return;
    string& s = *(field.value_ptr);
    if (ch == 8) { // Backspace
        if (!s.empty()) s.pop_back();
    } else if (ch >= 32 && ch <= 126 && s.length() < 25) {
        s += (char)ch;
    }
    field.is_filled = !s.empty();
}

// ============================================================
#define FONT_TITLE 4   
#define FONT_BODY  3   
#define FONT_SMALL 2   

// Global Data
vector<Booking> g_bookings;
vector<Room> g_rooms;


// Default Prices (can be changed by admin)
double g_single_price = 1200.0;
double g_double_price = 2000.0;
double g_suite_price = 3500.0;
double g_meal_cost_per_day = 500.0;

// Amenity Prices (can be changed by admin)
double g_ac_price_per_day = 300.0;
double g_bathroom_price_per_day = 200.0;
double g_balcony_price_per_day = 250.0;
double g_swimming_pool_price_per_day = 500.0;

// Room counts (can be changed by admin)
int g_single_room_count = 10;
int g_double_room_count = 8;
int g_suite_room_count = 5;

// Double Buffering and Background
int g_active_page = 0;
void* g_bg_buffer = NULL;

void flip() {
    setvisualpage(g_active_page);
    g_active_page = 1 - g_active_page;
    setactivepage(g_active_page);
}

// ROBUST INPUT FLUSHING HELPER
void flushInput() {
    // Clear keyboard buffer
    while (kbhit()) getch();
    // Drain and clear mouse events
    while (ismouseclick(WM_LBUTTONDOWN)) {
        int mx, my;
        getmouseclick(WM_LBUTTONDOWN, mx, my);
    }
    clearmouseclick(WM_LBUTTONDOWN);
    clearmouseclick(WM_LBUTTONUP);
    clearmouseclick(WM_LBUTTONDBLCLK);
    // Tiny delay to ensure OS events are processed
    delay(50);
}

// Helper to wait until the mouse button is NOT pressed
void waitForMouseRelease() {
    while (ismouseclick(WM_LBUTTONDOWN)) {
        int mx, my;
        getmouseclick(WM_LBUTTONDOWN, mx, my);
    }
    // Also wait for the physical button to be up
    delay(100); 
}


void drawBackground() {
    if (g_bg_buffer != NULL) {
        putimage(0, 0, g_bg_buffer, COPY_PUT);
    } else {
        setbkcolor(THEME_BG);
        cleardevice();
    }
    // Removed stippled pattern overlay to prevent flickering and "rapid switching" artifacts during input.
}

// ============================================================
// PERSISTENCE FUNCTIONS
// ============================================================

void saveConfig() {
    ofstream out("config.txt");
    if (out.is_open()) {
        out << g_single_price << " " << g_double_price << " " << g_suite_price << endl;
        out << g_meal_cost_per_day << endl;
        out << g_ac_price_per_day << " " << g_bathroom_price_per_day << " " 
            << g_balcony_price_per_day << " " << g_swimming_pool_price_per_day << endl;
        out << g_single_room_count << " " << g_double_room_count << " " << g_suite_room_count << endl;
        out.close();
    }
}

void loadConfig() {
    ifstream in("config.txt");
    if (in.is_open()) {
        in >> g_single_price >> g_double_price >> g_suite_price;
        in >> g_meal_cost_per_day;
        in >> g_ac_price_per_day >> g_bathroom_price_per_day 
           >> g_balcony_price_per_day >> g_swimming_pool_price_per_day;
        in >> g_single_room_count >> g_double_room_count >> g_suite_room_count;
        in.close();
    }
}

void saveRooms() {
    ofstream out("rooms.txt");
    if (out.is_open()) {
        out << g_rooms.size() << endl;
        for (const auto& r : g_rooms) {
            out << r.room_number << " " << r.room_type << " " << r.price_per_day << " " 
                << r.is_available << " " << (r.booked_by_pin.empty() ? "NONE" : r.booked_by_pin) << endl;
        }
        out.close();
    }
}

void loadRooms() {
    ifstream in("rooms.txt");
    if (in.is_open()) {
        int count;
        in >> count;
        g_rooms.clear();
        for (int i = 0; i < count; i++) {
            Room r;
            string pin_str;
            in >> r.room_number >> r.room_type >> r.price_per_day >> r.is_available >> pin_str;
            r.booked_by_pin = (pin_str == "NONE") ? "" : pin_str;
            g_rooms.push_back(r);
        }
        in.close();
    }
}

void saveBookings() {
    ofstream out("bookings.txt");
    if (out.is_open()) {
        out << g_bookings.size() << endl;
        for (const auto& b : g_bookings) {
            out << b.pin << endl;
            out << b.name << endl;
            out << b.phone << endl;
            out << b.days << endl;
            out << b.total_cost << endl;
            out << b.assigned_room_numbers.size() << endl;
            for(int rn : b.assigned_room_numbers) out << rn << " ";
            out << endl;
            out << b.room_type_str << endl; // Assuming no newlines in this
            out << b.meal_str << endl; // Assuming no newlines
            out << b.has_ac << " " << b.has_attached_bathroom << " " << b.has_balcony << " " << b.has_swimming_pool << endl;
        }
        out.close();
    }
}

void loadBookings() {
    ifstream in("bookings.txt");
    if (in.is_open()) {
        int count;
        in >> count;
        g_bookings.clear();
        string dummy; 
        getline(in, dummy); // skip newline after count
        
        for (int i = 0; i < count; i++) {
            Booking b;
            getline(in, b.pin);
            getline(in, b.name);
            getline(in, b.phone);
            in >> b.days >> b.total_cost;
            int room_count;
            in >> room_count;
            for(int k=0; k<room_count; k++) {
                int rn; in >> rn; b.assigned_room_numbers.push_back(rn);
            }
            getline(in, dummy); // consume newline
            getline(in, b.room_type_str);
            getline(in, b.meal_str);
            in >> b.has_ac >> b.has_attached_bathroom >> b.has_balcony >> b.has_swimming_pool;
            getline(in, dummy); // consume newline
            
            g_bookings.push_back(b);
        }
        in.close();
    }
}

void saveAll() {
    saveConfig();
    saveRooms();
    saveBookings();
}

void initializeRooms() {
    // Try to load config and rooms first
    ifstream conf("config.txt");
    ifstream rfile("rooms.txt");
    
    if (conf.good() && rfile.good()) {
        conf.close();
        rfile.close();
        loadConfig();
        loadRooms();
        return; 
    }
    
    // If files don't exist, use defaults
    g_rooms.clear();
    int room_num = 101;
    
    // Create Single Rooms
    for (int i = 0; i < g_single_room_count; i++) {
        Room r;
        r.room_number = room_num++;
        r.room_type = "Single";
        r.price_per_day = g_single_price;
        r.is_available = true;
        r.booked_by_pin = "";
        g_rooms.push_back(r);
    }
    
    // Create Double Rooms
    room_num = 201;
    for (int i = 0; i < g_double_room_count; i++) {
        Room r;
        r.room_number = room_num++;
        r.room_type = "Double";
        r.price_per_day = g_double_price;
        r.is_available = true;
        r.booked_by_pin = "";
        g_rooms.push_back(r);
    }
    
    // Create Suite Rooms
    room_num = 301;
    for (int i = 0; i < g_suite_room_count; i++) {
        Room r;
        r.room_number = room_num++;
        r.room_type = "Suite";
        r.price_per_day = g_suite_price;
        r.is_available = true;
        r.booked_by_pin = "";
        g_rooms.push_back(r);
    }
}

void updateRoomPrices() {
    for (size_t i = 0; i < g_rooms.size(); i++) {
        if (g_rooms[i].room_type == "Single") {
            g_rooms[i].price_per_day = g_single_price;
        } else if (g_rooms[i].room_type == "Double") {
            g_rooms[i].price_per_day = g_double_price;
        } else if (g_rooms[i].room_type == "Suite") {
            g_rooms[i].price_per_day = g_suite_price;
        }
    }
    saveAll(); // Save immediately after update
}



void applyThemeSettings() {
    setbkcolor(THEME_BG);
    setcolor(THEME_TEXT);
}

void drawBox(int x, int y, int w, int h) {
    setcolor(THEME_TEXT);
    rectangle(x, y, x + w, y + h);
}

void clearArea(int x1, int y1, int x2, int y2) {
    setfillstyle(SOLID_FILL, THEME_BG);
    bar(x1, y1, x2, y2);
}

double calculateCost(const Booking& b) {
    double cost = 0;
    
    // Sum room prices
    for (const string& rtype : b.room_types) {
        if (rtype == "Single Room") cost += g_single_price;
        else if (rtype == "Double Room") cost += g_double_price;
        else if (rtype == "Suite Room") cost += g_suite_price;
    }
    
    // Sum meal plan prices
    for (const string& mplan : b.meal_plans) {
        if (mplan == "Breakfast Only") cost += g_meal_cost_per_day;
        else if (mplan == "Lunch & Dinner") cost += g_meal_cost_per_day;
        else if (mplan == "Snacks & Light Meals") cost += g_meal_cost_per_day;
        else if (mplan == "Special Packages (Full Board)") cost += g_meal_cost_per_day * 1.5;
        else if (mplan == "Room Service Access") cost += g_meal_cost_per_day;
    }

    cost *= b.days;

    // Amenities (per booking per day)
    if (b.has_ac) cost += g_ac_price_per_day * b.days;
    if (b.has_attached_bathroom) cost += g_bathroom_price_per_day * b.days;
    if (b.has_balcony) cost += g_balcony_price_per_day * b.days;
    if (b.has_swimming_pool) cost += g_swimming_pool_price_per_day * b.days;

    return cost;
}

string generateRandomPIN() {
    srand(time(NULL));
    stringstream ss;
    for (int i = 0; i < 4; i++) {
        ss << (rand() % 10);
    }
    return ss.str();
}

string getAmenitiesString(const Booking& b) {
    string amenities = "";
    if (b.has_ac) {
        amenities += "AC";
    }
    if (b.has_attached_bathroom) {
        if (!amenities.empty()) amenities += ", ";
        amenities += "Attached Bathroom";
    }
    if (b.has_balcony) {
        if (!amenities.empty()) amenities += ", ";
        amenities += "Balcony";
    }
    if (b.has_swimming_pool) {
        if (!amenities.empty()) amenities += ", ";
        amenities += "Swimming Pool";
    }
    if (amenities.empty()) {
        amenities = "None";
    }
    return amenities;
}

int countAvailableRooms(const string& room_type) {
    int count = 0;
    for (size_t i = 0; i < g_rooms.size(); i++) {
        if (g_rooms[i].room_type == room_type && g_rooms[i].is_available) {
            count++;
        }
    }
    return count;
}

int findAvailableRoom(const string& room_type) {
    for (size_t i = 0; i < g_rooms.size(); i++) {
        if (g_rooms[i].room_type == room_type && g_rooms[i].is_available) {
            return i;
        }
    }
    return -1;
}

// ============================================================
// MOUSE UTILITY FUNCTIONS
// ============================================================

bool isMouseInRect(int mx, int my, int x, int y, int w, int h) {
    return (mx >= x && mx <= x + w && my >= y && my <= y + h);
}

void drawButton(int x, int y, int w, int h, const string& text, bool activeOrHovered) {
    if (activeOrHovered) {
        setfillstyle(SOLID_FILL, THEME_ACCENT);
        setcolor(BLACK);
    } else {
        setfillstyle(SOLID_FILL, THEME_DARK_GRAY); // Changed from THEME_RED as requested "red text" issue
        setcolor(WHITE);
    }
    bar(x, y, x + w, y + h);
    
    settextstyle(DEFAULT_FONT, HORIZ_DIR, FONT_BODY);
    setbkcolor(activeOrHovered ? THEME_ACCENT : THEME_DARK_GRAY);
    
    int text_w = textwidth(toBGIChar(text));
    int text_h = textheight(toBGIChar(text));
    outtextxy(x + (w - text_w) / 2, y + (h - text_h) / 2, toBGIChar(text));
}

void drawBackButton() {
    int max_x = getmaxx();
    int max_y = getmaxy();
    int btn_w = 120;
    int btn_h = 45;
    int x = max_x - btn_w - 30;
    int y = max_y - btn_h - 30;
    
    drawButton(x, y, btn_w, btn_h, "BACK", false);
}

bool checkBackButtonClick(int mx, int my) {
    int max_x = getmaxx();
    int max_y = getmaxy();
    int btn_w = 120;
    int btn_h = 45;
    int x = max_x - btn_w - 30;
    int y = max_y - btn_h - 30;
    
    return isMouseInRect(mx, my, x, y, btn_w, btn_h);
}


void drawMenuOption(const MenuOption& opt, bool highlighted) {
    if (highlighted) {
        setfillstyle(SOLID_FILL, THEME_ACCENT);
        bar(opt.x - 5, opt.y - 5, opt.x + opt.w + 5, opt.y + opt.h + 5);
    }
    
    settextstyle(DEFAULT_FONT, HORIZ_DIR, FONT_BODY);
    setcolor(highlighted ? BLACK : THEME_TEXT);
    setbkcolor(highlighted ? THEME_ACCENT : THEME_BG);
    outtextxy(opt.x, opt.y, toBGIChar(opt.text));
}

void drawCheckbox(int x, int y, int size, bool checked, const string& label, double price) {
    setcolor(THEME_TEXT);
    rectangle(x, y, x + size, y + size);
    
    if (checked) {
        setfillstyle(SOLID_FILL, THEME_ACCENT);
        bar(x + 3, y + 3, x + size - 3, y + size - 3);
        setcolor(BLACK);
        line(x + 5, y + size/2, x + size/2 - 2, y + size - 5);
        line(x + size/2 - 2, y + size - 5, x + size - 5, y + 5);
    } else {
        setfillstyle(SOLID_FILL, THEME_DARK_GRAY);
        bar(x + 2, y + 2, x + size - 2, y + size - 2);
    }
    
    settextstyle(DEFAULT_FONT, HORIZ_DIR, FONT_BODY);
    setcolor(THEME_TEXT);
    setbkcolor(THEME_BG);
    
    stringstream ss;
    ss << label << " (Rs " << fixed << setprecision(0) << price << "/day)";
    outtextxy(x + size + 15, y + 5, toBGIChar(ss.str()));
}

void drawRadioButton(int x, int y, int size, bool selected, bool enabled, const string& label, const string& price_info) {
    if (enabled) {
        setcolor(THEME_TEXT);
    } else {
        setcolor(THEME_DARK_GRAY);
    }
    circle(x + size/2, y + size/2, size/2);
    
    if (selected) {
        setfillstyle(SOLID_FILL, THEME_ACCENT);
        fillellipse(x + size/2, y + size/2, size/2 - 4, size/2 - 4);
    } else {
        setfillstyle(SOLID_FILL, THEME_DARK_GRAY);
        fillellipse(x + size/2, y + size/2, size/2 - 3, size/2 - 3);
    }
    
    settextstyle(DEFAULT_FONT, HORIZ_DIR, FONT_BODY);
    if (enabled) {
        setcolor(THEME_TEXT);
    } else {
        setcolor(THEME_DARK_GRAY);
    }
    setbkcolor(THEME_BG);
    
    string full_text = label;
    if (!price_info.empty()) {
        full_text += " " + price_info;
    }
    outtextxy(x + size + 15, y + 5, toBGIChar(full_text));
}

// ============================================================
// INPUT BOX FUNCTION
// ============================================================

string inputBox(int x, int y, int w, int h) {
    string text = "";
    bool redraw_required = true;
    bool cursor_visible = true;
    long last_cursor_toggle = clock();
    const int CURSOR_BLINK_RATE_MS = 300;

    setcolor(THEME_TEXT);
    settextstyle(DEFAULT_FONT, HORIZ_DIR, FONT_BODY);

    settextstyle(DEFAULT_FONT, HORIZ_DIR, FONT_BODY);

    while (1) {
        long current_time = clock();
        bool blink_time = false;

        if (current_time - last_cursor_toggle > CURSOR_BLINK_RATE_MS) {
            cursor_visible = !cursor_visible;
            last_cursor_toggle = current_time;
            blink_time = true;
        }

        if (redraw_required || blink_time) {
            setfillstyle(SOLID_FILL, THEME_DARK_GRAY); // Use dark gray for input box background
            bar(x + 2, y + 2, x + w - 2, y + h - 2);
            
            setcolor(THEME_TEXT);
            setbkcolor(THEME_DARK_GRAY); // Set background for text to dark gray
            
            settextstyle(DEFAULT_FONT, HORIZ_DIR, FONT_BODY);
            outtextxy(x + 10, y + 10, toBGIChar(text));

            if (cursor_visible) {
                int cursor_x = x + 10 + textwidth(toBGIChar(text));
                int cursor_y1 = y + 8;
                int cursor_y2 = y + h - 8;
                setcolor(THEME_TEXT);
                line(cursor_x, cursor_y1, cursor_x, cursor_y2);
            }
            flip();
            redraw_required = false;
        }

        if (kbhit()) {
            int ch = getch();

            if (ch == 0 || ch == 224) {
                (void)getch();
                continue;
            }

            if (ch == 27) {
                return "__CANCEL__";
            } else if (ch == 13) {
                return text;
            } else if (ch == 8) {
                if (!text.empty()) {
                    text.erase(text.length() - 1, 1);
                    redraw_required = true;
                }
            } else if (ch >= 32 && ch <= 126) {
                if (textwidth(toBGIChar(text + (char)ch)) < w - 20) {
                    text.push_back((char)ch);
                    redraw_required = true;
                }
            }

            cursor_visible = true;
            last_cursor_toggle = current_time;
        }
        delay(10);
    }
}

string inputBoxEnhanced(int x, int y, int w, int h, bool& go_back, bool& clicked_outside, int& click_x, int& click_y) {
    string text = "";
    bool redraw_required = true;
    bool cursor_visible = true;
    long last_cursor_toggle = clock();
    const int CURSOR_BLINK_RATE_MS = 300;
    
    go_back = false;
    clicked_outside = false;

    // CRITICAL: Clear any pending mouse clicks to prevent lingering clicks 
    // from main menu from triggering immediate exit
    clearmouseclick(WM_LBUTTONDOWN);
    clearmouseclick(WM_LBUTTONUP);
    clearmouseclick(WM_LBUTTONDBLCLK);
    waitForMouseRelease();
    while(kbhit()) getch(); // Clear keyboard buffer too
    delay(50); // Small delay to ensure OS events are processed

    // This function is called within a larger screen drawing loop.
    // It should not clear the entire screen or draw the background itself.
    // It only needs to manage its own input box area.
    // The caller is responsible for drawBackground() and flip().
    
    setcolor(THEME_ACCENT); // Highlight active input field
    setlinestyle(SOLID_LINE, 0, 3);
    rectangle(x, y, x + w, y + h);
    setlinestyle(SOLID_LINE, 0, 1);

    settextstyle(DEFAULT_FONT, HORIZ_DIR, FONT_BODY);


    while (1) {
        long current_time = clock();
        bool blink_time = false;

        if (current_time - last_cursor_toggle > CURSOR_BLINK_RATE_MS) {
            cursor_visible = !cursor_visible;
            last_cursor_toggle = current_time;
            blink_time = true;
        }

        if (redraw_required || blink_time) {
            setfillstyle(SOLID_FILL, THEME_DARK_GRAY); // Input box background
            bar(x + 2, y + 2, x + w - 2, y + h - 2);
            
            setcolor(THEME_TEXT);
            setbkcolor(THEME_DARK_GRAY); // Text background
            
            settextstyle(DEFAULT_FONT, HORIZ_DIR, FONT_BODY);
            outtextxy(x + 10, y + 10, toBGIChar(text));

            if (cursor_visible) {
                int cursor_x = x + 10 + textwidth(toBGIChar(text));
                int cursor_y1 = y + 8;
                int cursor_y2 = y + h - 8;
                setcolor(THEME_TEXT);
                line(cursor_x, cursor_y1, cursor_x, cursor_y2);
            }
            flip();
            redraw_required = false;
        }

        if (ismouseclick(WM_LBUTTONDOWN)) {
            int mx, my;
            getmouseclick(WM_LBUTTONDOWN, mx, my);
            
            if (!isMouseInRect(mx, my, x, y, w, h)) {
                clicked_outside = true;
                click_x = mx;
                click_y = my;
                return text;
            }
        }

        if (kbhit()) {
            int ch = getch();

            if (ch == 0 || ch == 224) {
                (void)getch();
                continue;
            }

            if (ch == 27) {
                go_back = true;
                return text;
            } else if (ch == 13) {
                return text;
            } else if (ch == 8) {
                if (!text.empty()) {
                    text.erase(text.length() - 1, 1);
                    redraw_required = true;
                }
            } else if (ch >= 32 && ch <= 126) {
                if (textwidth(toBGIChar(text + (char)ch)) < w - 20) {
                    text.push_back((char)ch);
                    redraw_required = true;
                }
            }

            cursor_visible = true;
            last_cursor_toggle = current_time;
        }
        delay(10);
    }
}

void drawInputField(const InputField& field, bool is_active) {
    int x = field.x;
    int y = field.y;
    int w = field.w;
    int h = field.h;
    
    settextstyle(DEFAULT_FONT, HORIZ_DIR, FONT_BODY);
    setcolor(THEME_TEXT);
    setbkcolor(THEME_BG);
    outtextxy(x, y - 30, toBGIChar(field.label));
    
    if (is_active) {
        setcolor(THEME_ACCENT);
        setlinestyle(SOLID_LINE, 0, 3);
    } else {
        setcolor(THEME_DARK_GRAY);
        setlinestyle(SOLID_LINE, 0, 1);
    }
    rectangle(x, y, x + w, y + h);
    setlinestyle(SOLID_LINE, 0, 1);
    
    setfillstyle(SOLID_FILL, THEME_DARK_GRAY);
    bar(x + 2, y + 2, x + w - 2, y + h - 2);
    
    if (field.is_filled && field.value_ptr != NULL) {
        setcolor(THEME_TEXT);
        setbkcolor(THEME_DARK_GRAY);
        settextstyle(DEFAULT_FONT, HORIZ_DIR, FONT_BODY);
        outtextxy(x + 10, y + 10, toBGIChar(*field.value_ptr));
    }
}
// ============================================================
// MULTI-FIELD EDITOR WITH DIRECT INPUT (replaces inputBoxEnhanced for forms)
// ============================================================

// Returns true if user completed editing, false if cancelled
bool editMultipleFields(vector<InputField>& fields, const string& title, const string& subtitle = "") {
    int max_x = getmaxx();
    int max_y = getmaxy();
    int margin_x = max_x * 0.05;
    
    int activeField = 0;
    bool redraw = true;
    bool cursor_visible = true;
    long last_cursor_toggle = clock();
    const int CURSOR_BLINK_RATE_MS = 400;
    
    // Clear all pending input events
    while(kbhit()) getch();
    clearmouseclick(WM_LBUTTONDOWN);
    clearmouseclick(WM_LBUTTONUP);
    clearmouseclick(WM_LBUTTONDBLCLK);
    waitForMouseRelease();
    delay(100);
    
    while (1) {
        long current_time = clock();
        
        // Cursor blink
        if (current_time - last_cursor_toggle > CURSOR_BLINK_RATE_MS) {
            cursor_visible = !cursor_visible;
            last_cursor_toggle = current_time;
            redraw = true;
        }
        
        if (redraw) {
            drawBackground();
            
            settextstyle(DEFAULT_FONT, HORIZ_DIR, FONT_TITLE);
            setcolor(THEME_ACCENT);
            outtextxy(margin_x, max_y * 0.05, toBGIChar(title));
            
            if (!subtitle.empty()) {
                settextstyle(DEFAULT_FONT, HORIZ_DIR, FONT_BODY);
                setcolor(THEME_TEXT);
                outtextxy(margin_x, max_y * 0.12, toBGIChar(subtitle));
            }
            
            // Draw all fields
            for (size_t i = 0; i < fields.size(); i++) {
                drawInputField(fields[i], (int)i == activeField);
            }
            
            // Draw cursor in active field
            if (cursor_visible && activeField < (int)fields.size()) {
                InputField& active = fields[activeField];
                if (active.value_ptr != NULL) {
                    int cursor_x = active.x + 10 + textwidth(toBGIChar(*active.value_ptr));
                    int cursor_y1 = active.y + 8;
                    int cursor_y2 = active.y + active.h - 8;
                    setcolor(THEME_ACCENT);
                    line(cursor_x, cursor_y1, cursor_x, cursor_y2);
                }
            }
            
            // Draw buttons
            int save_btn_x = margin_x;
            int save_btn_y = max_y * 0.85;
            int save_btn_w = 150;
            int save_btn_h = 40;
            drawButton(save_btn_x, save_btn_y, save_btn_w, save_btn_h, "SAVE", true);
            drawBackButton();
            
            setcolor(THEME_LIGHT_GRAY);
            settextstyle(DEFAULT_FONT, HORIZ_DIR, FONT_SMALL);
            outtextxy(margin_x, max_y * 0.92, toBGIChar("TAB/ENTER=Next field | ESC=Cancel"));
            
            flip();
            redraw = false;
        }
        
        // Handle mouse clicks
        if (ismouseclick(WM_LBUTTONDOWN)) {
            int mx, my;
            getmouseclick(WM_LBUTTONDOWN, mx, my);
            
            if (checkBackButtonClick(mx, my)) {
                return false; // Cancelled
            }
            
            // Check save button
            int save_btn_x = margin_x;
            int save_btn_y = max_y * 0.85;
            int save_btn_w = 150;
            int save_btn_h = 40;
            if (isMouseInRect(mx, my, save_btn_x, save_btn_y, save_btn_w, save_btn_h)) {
                return true; // Save and exit
            }
            
            // Check field clicks
            for (size_t i = 0; i < fields.size(); i++) {
                if (isMouseInRect(mx, my, fields[i].x, fields[i].y, fields[i].w, fields[i].h)) {
                    activeField = i;
                    redraw = true;
                    break;
                }
            }
            // Clicks elsewhere are ignored
        }
        
        // Handle keyboard input
        if (kbhit()) {
            int ch = getch();
            
            // Handle extended keys
            if (ch == 0 || ch == 224) {
                ch = getch();
                // Arrow keys for navigation
                if (ch == 72) { // Up arrow
                    if (activeField > 0) { activeField--; redraw = true; }
                } else if (ch == 80) { // Down arrow
                    if (activeField < (int)fields.size() - 1) { activeField++; redraw = true; }
                }
                continue;
            }
            
            if (ch == 27) { // ESC - cancel
                return false;
            } else if (ch == 9 || ch == 13) { // TAB or ENTER - next field or save
                if (activeField < (int)fields.size() - 1) {
                    activeField++;
                    redraw = true;
                } else {
                    return true; // All fields done, save
                }
            } else if (ch == 8) { // Backspace
                if (activeField < (int)fields.size() && fields[activeField].value_ptr != NULL) {
                    string* val = fields[activeField].value_ptr;
                    if (!val->empty()) {
                        val->pop_back();
                        fields[activeField].is_filled = !val->empty();
                        redraw = true;
                    }
                }
            } else if (ch >= 32 && ch <= 126) { // Printable character
                if (activeField < (int)fields.size() && fields[activeField].value_ptr != NULL) {
                    string* val = fields[activeField].value_ptr;
                    if (val->length() < 25) {
                        val->push_back((char)ch);
                        fields[activeField].is_filled = true;
                        redraw = true;
                    }
                }
            }
        }
        
        delay(10);
    }
}

// ============================================================
// AUTHENTICATION FUNCTION
// ============================================================


bool authenticateUser() {
    delay(300); 
    flushInput();

    string username_val = "";
    string password_val = "";

    int max_x = getmaxx();
    int max_y = getmaxy();

    InputField usernameField;
    usernameField.x = max_x / 2 - 150;
    usernameField.y = max_y / 2 - 80;
    usernameField.w = 300;
    usernameField.h = 40;
    usernameField.label = "Username:";
    usernameField.value_ptr = &username_val;
    usernameField.is_filled = false;
    usernameField.field_id = 0;

    InputField passwordField;
    passwordField.x = max_x / 2 - 150;
    passwordField.y = max_y / 2;
    passwordField.w = 300;
    passwordField.h = 40;
    passwordField.label = "Password:";
    passwordField.value_ptr = &password_val;
    passwordField.is_filled = false;
    passwordField.field_id = 1;
    
    int activeField = 0; // 0 for username, 1 for password
    
    int login_btn_x = max_x / 2 - 100;
    int login_btn_y = max_y / 2 + 80;
    int login_btn_w = 200;
    int login_btn_h = 50;
    
    bool redraw = true;
    bool cursor_visible = true;
    long last_cursor_toggle = clock();
    const int CURSOR_BLINK_RATE_MS = 400;
    
    // Clear all pending input events
    while(kbhit()) getch();
    clearmouseclick(WM_LBUTTONDOWN);
    clearmouseclick(WM_LBUTTONUP);
    clearmouseclick(WM_LBUTTONDBLCLK);
    delay(100);
    
    while (1) {
        long current_time = clock();
        
        // Cursor blink
        if (current_time - last_cursor_toggle > CURSOR_BLINK_RATE_MS) {
            cursor_visible = !cursor_visible;
            last_cursor_toggle = current_time;
            redraw = true;
        }
        
        if (redraw) {
            drawBackground();
            settextstyle(DEFAULT_FONT, HORIZ_DIR, FONT_TITLE);
            setcolor(THEME_ACCENT);
            outtextxy(max_x / 2 - textwidth(toBGIChar("--- Admin Authentication ---")) / 2, max_y / 2 - 150, toBGIChar("--- Admin Authentication ---"));
            
            // Draw username field
            drawInputField(usernameField, activeField == 0);
            // Draw password field  
            drawInputField(passwordField, activeField == 1);
            
            // Draw cursor in active field
            if (cursor_visible) {
                string* active_val = (activeField == 0) ? &username_val : &password_val;
                InputField& active_field = (activeField == 0) ? usernameField : passwordField;
                
                int cursor_x = active_field.x + 10 + textwidth(toBGIChar(*active_val));
                int cursor_y1 = active_field.y + 8;
                int cursor_y2 = active_field.y + active_field.h - 8;
                setcolor(THEME_ACCENT);
                line(cursor_x, cursor_y1, cursor_x, cursor_y2);
            }
            
            drawButton(login_btn_x, login_btn_y, login_btn_w, login_btn_h, "LOGIN", true);
            drawBackButton();
            
            setcolor(THEME_LIGHT_GRAY);
            settextstyle(DEFAULT_FONT, HORIZ_DIR, FONT_SMALL);
            outtextxy(max_x / 2 - 100, max_y / 2 + 145, toBGIChar("Press TAB to switch fields, ESC to go back"));
            
            flip();
            redraw = false;
        }
        
        // Handle mouse clicks
        if (ismouseclick(WM_LBUTTONDOWN)) {
            int mx, my;
            getmouseclick(WM_LBUTTONDOWN, mx, my);
            
            if (checkBackButtonClick(mx, my)) {
                waitForMouseRelease();
                return false;
            }
            
            if (isMouseInRect(mx, my, usernameField.x, usernameField.y, usernameField.w, usernameField.h)) {
                activeField = 0;
                redraw = true;
            } else if (isMouseInRect(mx, my, passwordField.x, passwordField.y, passwordField.w, passwordField.h)) {
                activeField = 1;
                redraw = true;
            } else if (isMouseInRect(mx, my, login_btn_x, login_btn_y, login_btn_w, login_btn_h)) {
                // Attempt login
                if (username_val == "admin" && password_val == "admin123") {
                    waitForMouseRelease();
                    return true;
                } else {
                    // Show error
                    drawBackground();
                    settextstyle(DEFAULT_FONT, HORIZ_DIR, FONT_TITLE);
                    setcolor(THEME_ACCENT);
                    outtextxy(max_x / 2 - textwidth(toBGIChar("--- Admin Authentication ---")) / 2, max_y / 2 - 150, toBGIChar("--- Admin Authentication ---"));
                    drawInputField(usernameField, false);
                    drawInputField(passwordField, false);
                    drawButton(login_btn_x, login_btn_y, login_btn_w, login_btn_h, "LOGIN", true);
                    drawBackButton();

                    setcolor(COLOR(255, 100, 100)); 
                    settextstyle(DEFAULT_FONT, HORIZ_DIR, FONT_BODY);
                    outtextxy(max_x / 2 - textwidth(toBGIChar("Access Denied! Invalid credentials.")) / 2, max_y / 2 + 150, toBGIChar("Access Denied! Invalid credentials."));
                    flip(); 
                    delay(1500);
                    redraw = true;
                }
            }
            // If clicked elsewhere, just ignore (don't exit)
        }
        
        // Handle keyboard input
        if (kbhit()) {
            int ch = getch();
            
            // Handle extended keys (arrows, etc.)
            if (ch == 0 || ch == 224) {
                ch = getch(); // Get extended key code
                continue; // Ignore arrow keys
            }
            
            if (ch == 27) { // ESC
                waitForMouseRelease();
                return false;
            } else if (ch == 9) { // TAB - switch fields
                activeField = 1 - activeField;
                redraw = true;
            } else if (ch == 13) { // ENTER
                if (activeField == 0) {
                    activeField = 1;
                    redraw = true;
                } else {
                    // Attempt login
                    if (username_val == "admin" && password_val == "admin123") {
                        waitForMouseRelease();
                        return true;
                    } else {
                        // Show error
                        drawBackground();
                        settextstyle(DEFAULT_FONT, HORIZ_DIR, FONT_TITLE);
                        setcolor(THEME_ACCENT);
                        outtextxy(max_x / 2 - textwidth(toBGIChar("--- Admin Authentication ---")) / 2, max_y / 2 - 150, toBGIChar("--- Admin Authentication ---"));
                        drawInputField(usernameField, false);
                        drawInputField(passwordField, false);
                        drawButton(login_btn_x, login_btn_y, login_btn_w, login_btn_h, "LOGIN", true);
                        drawBackButton();

                        setcolor(COLOR(255, 100, 100)); 
                        settextstyle(DEFAULT_FONT, HORIZ_DIR, FONT_BODY);
                        outtextxy(max_x / 2 - textwidth(toBGIChar("Access Denied! Invalid credentials.")) / 2, max_y / 2 + 150, toBGIChar("Access Denied! Invalid credentials."));
                        flip(); 
                        delay(1500);
                        redraw = true;
                    }
                }
            } else if (ch == 8) { // Backspace
                string* active_val = (activeField == 0) ? &username_val : &password_val;
                if (!active_val->empty()) {
                    active_val->pop_back();
                    if (activeField == 0) usernameField.is_filled = !username_val.empty();
                    else passwordField.is_filled = !password_val.empty();
                    redraw = true;
                }
            } else if (ch >= 32 && ch <= 126) { // Printable character
                string* active_val = (activeField == 0) ? &username_val : &password_val;
                if (active_val->length() < 20) {
                    active_val->push_back((char)ch);
                    if (activeField == 0) usernameField.is_filled = !username_val.empty();
                    else passwordField.is_filled = !password_val.empty();
                    redraw = true;
                }
            }
        }
        
        delay(10);
    }
}


// ============================================================
// SCREEN DRAWING FUNCTIONS
// ============================================================

void drawMainMenu(int highlighted = -1) {
    setbkcolor(THEME_BG);
    cleardevice();
    applyThemeSettings();

    int max_x = getmaxx();
    int max_y = getmaxy();
    int margin_x = max_x * 0.05;
    int spacing_y = max_y * 0.065;
    
    int img_w = 250;
    int img_h = 250;
    int img_margin_x = 30;
    int img_margin_y = 30;

    int img_left_x = max_x - img_w - img_margin_x;
    int img_top_y = img_margin_y;
    int img_right_x = max_x - img_margin_x;
    int img_bottom_y = img_h + img_margin_y;

    settextstyle(DEFAULT_FONT, HORIZ_DIR, FONT_SMALL);
    setcolor(THEME_LIGHT_GRAY);
    outtextxy(img_left_x, img_top_y - 20, toBGIChar("Hotel Image "));
    
    readimagefile("hotel12.jpg", img_left_x, img_top_y, img_right_x, img_bottom_y);

    settextstyle(DEFAULT_FONT, HORIZ_DIR, FONT_TITLE);
    setcolor(THEME_ACCENT); 
    outtextxy(margin_x, max_y * 0.08, toBGIChar("--- Hotel Management System ---"));

    settextstyle(DEFAULT_FONT, HORIZ_DIR, FONT_BODY);
    setcolor(THEME_TEXT);
    outtextxy(margin_x, max_y * 0.20, toBGIChar("Click or Press a number to select an option:"));

    string options[] = {
        "1. View Available Rooms",
        "2. Create New Booking",
        "3. Admin Settings (Admin Only)",
        "4. Search Booking by PIN (Admin Only)",
        "5. View All Bookings",
        "6. Delete Booking (Admin Only)",
        "7. Exit Application"
    };

    int menu_start_y = max_y * 0.30;
    for (int i = 0; i < 7; i++) {
        MenuOption opt;
        opt.x = margin_x;
        opt.y = menu_start_y + i * spacing_y;
        opt.w = 600;
        opt.h = 30;
        opt.text = options[i];
        drawMenuOption(opt, highlighted == i);
    }

    setcolor(THEME_LIGHT_GRAY);
    settextstyle(DEFAULT_FONT, HORIZ_DIR, FONT_BODY);
    stringstream ss_count;
    ss_count << "Total Bookings: " << g_bookings.size() << " | Total Rooms: " << g_rooms.size();
    outtextxy(margin_x, max_y * 0.88, toBGIChar(ss_count.str()));
}



int getMainMenuChoice() {
    int max_x = getmaxx();
    int max_y = getmaxy();
    int margin_x = max_x * 0.05;
    int spacing_y = max_y * 0.065;
    int menu_start_y = max_y * 0.30;
    
    vector<MenuOption> menu_options;
    
    for (int i = 0; i < 7; i++) {
        MenuOption opt;
        opt.x = margin_x;
        opt.y = menu_start_y + i * spacing_y;
        opt.w = 600;
        opt.h = 30;
        opt.option_number = i + 1;
        menu_options.push_back(opt);
    }
    
    int highlighted = -1;
    
    // Initial draw to the current active page
    drawMainMenu(highlighted);
    flip();
    
    while (1) {
        bool redraw = false;
        delay(10);

        int mx = mousex();
        int my = mousey();
        
        int new_highlight = -1;
        for (size_t i = 0; i < menu_options.size(); i++) {
            if (isMouseInRect(mx, my, menu_options[i].x, menu_options[i].y, 
                                 menu_options[i].w, menu_options[i].h)) {
                new_highlight = i;
                break;
            }
        }
        
        if (new_highlight != highlighted) {
            highlighted = new_highlight;
            redraw = true;
        }
        
        if (redraw) {
            drawMainMenu(highlighted);
            flip();
        }
        
        if (ismouseclick(WM_LBUTTONDOWN)) {
            int mx_click, my_click;
            getmouseclick(WM_LBUTTONDOWN, mx_click, my_click);
            
            for (size_t i = 0; i < menu_options.size(); i++) {
                if (isMouseInRect(mx_click, my_click, menu_options[i].x, menu_options[i].y, 
                                    menu_options[i].w, menu_options[i].h)) {
                    return menu_options[i].option_number;
                }
            }
        }
        
        if (kbhit()) {
            int ch = getch();
            if (ch >= '1' && ch <= '7') {
                return ch - '0';
            } else if (ch == 27) {
                return 7;
            }
        }
    }
}

// ============================================================
// NEW: VIEW AVAILABLE ROOMS WITH ROOM NUMBERS
// ============================================================

void drawAvailableRooms() {
    int current_page = 0;
    int rooms_per_page = 10;
    int total_pages = (g_rooms.size() + rooms_per_page - 1) / rooms_per_page;
    if (total_pages == 0) total_pages = 1; // Ensure at least one page even if no rooms

    while (1) {
        drawBackground(); // Use drawBackground for flicker-free drawing
        
        int max_x = getmaxx();
        int max_y = getmaxy();
        int margin_x = max_x * 0.05;
        int header_y = max_y * 0.18;
        int entry_height = max_y * 0.055;

        settextstyle(DEFAULT_FONT, HORIZ_DIR, FONT_TITLE);
        setcolor(THEME_ACCENT);
        outtextxy(margin_x, max_y * 0.05, toBGIChar("--- Available Rooms ---"));

        // Room counts summary
        settextstyle(DEFAULT_FONT, HORIZ_DIR, FONT_BODY);
        setcolor(THEME_LIGHT_GRAY);
        stringstream ss_summary;
        ss_summary << "Single: " << countAvailableRooms("Single") << "/" << g_single_room_count;
        ss_summary << " | Double: " << countAvailableRooms("Double") << "/" << g_double_room_count;
        ss_summary << " | Suite: " << countAvailableRooms("Suite") << "/" << g_suite_room_count;
        outtextxy(margin_x, max_y * 0.11, toBGIChar(ss_summary.str()));

        // Column headers
        settextstyle(DEFAULT_FONT, HORIZ_DIR, FONT_BODY);
        setcolor(THEME_TEXT);

        int col1_x = margin_x;
        int col2_x = max_x * 0.20;
        int col3_x = max_x * 0.40;
        int col4_x = max_x * 0.65;

        outtextxy(col1_x, header_y, toBGIChar("Room No."));
        outtextxy(col2_x, header_y, toBGIChar("Room Type"));
        outtextxy(col3_x, header_y, toBGIChar("Price/Day"));
        outtextxy(col4_x, header_y, toBGIChar("Status"));
        
        setcolor(THEME_DARK_GRAY);
        line(margin_x, header_y + 25, max_x * 0.85, header_y + 25);

        // Display rooms for current page
        int y_pos = header_y + 35;
        int start_idx = current_page * rooms_per_page;
        int end_idx = start_idx + rooms_per_page;
        if (end_idx > (int)g_rooms.size()) end_idx = g_rooms.size();

        for (int i = start_idx; i < end_idx; i++) {
            const Room& r = g_rooms[i];
            
            settextstyle(DEFAULT_FONT, HORIZ_DIR, FONT_BODY);
            setbkcolor(THEME_BG);

            // Room Number
            stringstream ss_num;
            ss_num << "Room " << r.room_number;
            setcolor(THEME_TEXT);
            outtextxy(col1_x, y_pos, toBGIChar(ss_num.str()));

            // Room Type
            outtextxy(col2_x, y_pos, toBGIChar(r.room_type));

            // Price
            stringstream ss_price;
            ss_price << "Rs " << fixed << setprecision(0) << r.price_per_day << "/day";
            outtextxy(col3_x, y_pos, toBGIChar(ss_price.str()));

            // Status
            if (r.is_available) {
                setcolor(THEME_ACCENT);
                outtextxy(col4_x, y_pos, toBGIChar("AVAILABLE"));
            } else {
                setcolor(COLOR(200, 80, 80));
                outtextxy(col4_x, y_pos, toBGIChar("BOOKED"));
            }

            y_pos += entry_height;
        }

        // Page navigation
        setcolor(THEME_LIGHT_GRAY);
        settextstyle(DEFAULT_FONT, HORIZ_DIR, FONT_BODY);
        
        stringstream ss_page;
        ss_page << "Page " << (current_page + 1) << " of " << total_pages;
        outtextxy(max_x * 0.45, max_y * 0.82, toBGIChar(ss_page.str()));
        
        outtextxy(margin_x, max_y * 0.88, toBGIChar("Press <- / -> for pages, ESC to go Back"));

        // Navigation buttons
        int btn_w = 100;
        int btn_h = 35;
        
        if (current_page > 0) {
            drawButton(margin_x, max_y * 0.80, btn_w, btn_h, "<< Prev", false);
        }
        if (current_page < total_pages - 1) {
            drawButton(max_x * 0.75, max_y * 0.80, btn_w, btn_h, "Next >>", false);
        }

        drawBackButton();

        flip(); // Flip after drawing everything

        // Handle input
        bool waiting = true;
        while (waiting) {
            if (ismouseclick(WM_LBUTTONDOWN)) {
                int mx, my;
                getmouseclick(WM_LBUTTONDOWN, mx, my);
                
                if (checkBackButtonClick(mx, my)) {
                    waitForMouseRelease();
                    return;
                }

                if (current_page > 0 && isMouseInRect(mx, my, margin_x, max_y * 0.80, btn_w, btn_h)) {
                    current_page--;
                    waiting = false;
                }
                if (current_page < total_pages - 1 && isMouseInRect(mx, my, max_x * 0.75, max_y * 0.80, btn_w, btn_h)) {
                    current_page++;
                    waiting = false;
                }
            }
            
            if (kbhit()) {
                int ch = getch();
                if (ch == 27) {
                    waitForMouseRelease();
                    return;
                } else if (ch == 0 || ch == 224) {
                    int ch2 = getch();
                    if (ch2 == 75) { // Left arrow
                        if (current_page > 0) {
                            current_page--;
                            waiting = false;
                        }
                    } else if (ch2 == 77) { // Right arrow
                        if (current_page < total_pages - 1) {
                            current_page++;
                            waiting = false;
                        }
                    }
                }
            }
            delay(10);
        }
    }
}

// ============================================================
// NEW: ADMIN SETTINGS PANEL
// ============================================================

void drawSettingsMenu() {
    while (1) {
        // Flush inputs EVERY loop to prevent fall-through from sub-menus
        delay(200);
        flushInput();
        waitForMouseRelease();

        drawBackground(); // Use drawBackground and flip
        
        int max_x = getmaxx();
        int max_y = getmaxy();
        int margin_x = max_x * 0.05;
        int spacing_y = max_y * 0.08;

        settextstyle(DEFAULT_FONT, HORIZ_DIR, FONT_TITLE);
        setcolor(THEME_ACCENT);
        outtextxy(margin_x, max_y * 0.05, toBGIChar("--- Admin Settings Panel ---"));

        settextstyle(DEFAULT_FONT, HORIZ_DIR, FONT_BODY);
        setcolor(THEME_TEXT);
        outtextxy(margin_x, max_y * 0.15, toBGIChar("Use arrow keys to change values (+/-) or click numbers:"));
        
        setcolor(THEME_LIGHT_GRAY);
        outtextxy(margin_x, max_y * 0.20, toBGIChar("(ESC to go Back to Menu)"));

        drawBackButton();

        int menu_y = max_y * 0.22;
        
        // Define menu options for click detection
        vector<MenuOption> options;
        options.push_back({margin_x, menu_y + 0 * spacing_y, 400, 30, "1. Change Room Prices", 1});
        options.push_back({margin_x, menu_y + 1 * spacing_y, 400, 30, "2. Change Amenity Prices", 2});
        options.push_back({margin_x, menu_y + 2 * spacing_y, 400, 30, "3. Change Meal Price", 3});
        options.push_back({margin_x, menu_y + 3 * spacing_y, 400, 30, "4. Change Number of Rooms", 4});
        options.push_back({margin_x, menu_y + 4 * spacing_y, 400, 30, "5. View Current Settings", 5});
        options.push_back({margin_x, menu_y + 5 * spacing_y, 400, 30, "6. Back to Main Menu", 6});

        int highlighted_option = -1;
        for(size_t i=0; i<options.size(); ++i) {
            drawMenuOption(options[i], false); // Draw all options initially unhighlighted
        }

        setcolor(THEME_ACCENT);
        outtextxy(margin_x, max_y * 0.88, toBGIChar("Press 1-6 or click to select option"));

        flip(); // Flip after drawing everything

        // Wait for input
        int choice = 0;
        while (choice == 0) {
            int mx = mousex();
            int my = mousey();
            int new_highlight = -1;

            for(size_t i=0; i<options.size(); ++i) {
                if (isMouseInRect(mx, my, options[i].x, options[i].y, options[i].w, options[i].h)) {
                    new_highlight = i;
                    break;
                }
            }

            if (new_highlight != highlighted_option) {
                highlighted_option = new_highlight;
                drawBackground(); // Redraw everything
                settextstyle(DEFAULT_FONT, HORIZ_DIR, FONT_TITLE);
                setcolor(THEME_ACCENT);
                outtextxy(margin_x, max_y * 0.05, toBGIChar("--- Admin Settings Panel ---"));
                settextstyle(DEFAULT_FONT, HORIZ_DIR, FONT_BODY);
                setcolor(THEME_TEXT);
                outtextxy(margin_x, max_y * 0.15, toBGIChar("Use arrow keys to change values (+/-) or click numbers:"));
                setcolor(THEME_LIGHT_GRAY);
                outtextxy(margin_x, max_y * 0.20, toBGIChar("(ESC to go Back to Menu)"));
                drawBackButton();
                for(size_t i=0; i<options.size(); ++i) {
                    drawMenuOption(options[i], (int)i == highlighted_option);
                }
                setcolor(THEME_ACCENT);
                outtextxy(margin_x, max_y * 0.88, toBGIChar("Press 1-6 or click to select option"));
                flip();
            }

            if (ismouseclick(WM_LBUTTONDOWN)) {
                int mx_click, my_click;
                getmouseclick(WM_LBUTTONDOWN, mx_click, my_click);
                if (checkBackButtonClick(mx_click, my_click)) {
                    waitForMouseRelease();
                    choice = 6; // Back to Main Menu
                    break;
                }
                for(size_t i=0; i<options.size(); ++i) {
                    if (isMouseInRect(mx_click, my_click, options[i].x, options[i].y, options[i].w, options[i].h)) {
                        waitForMouseRelease(); // Wait for release before entering sub-menu logic
                        choice = options[i].option_number;
                        break;
                    }
                }
            }
            if (kbhit()) {
                int ch = getch();
                if (ch >= '1' && ch <= '6') {
                    choice = ch - '0';
                } else if (ch == 27) {
                    choice = 6; // Back to Main Menu
                }
            }
            delay(10);
        }

        // Handle chosen option
        if (choice == 1) {
            // Change Room Prices - using new editMultipleFields
            stringstream ss_cur;
            ss_cur << "Current: Single=Rs" << g_single_price << ", Double=Rs" << g_double_price << ", Suite=Rs" << g_suite_price;
            
            string single_str_val = to_string((int)g_single_price);
            string double_str_val = to_string((int)g_double_price);
            string suite_str_val = to_string((int)g_suite_price);

            vector<InputField> price_fields;
            price_fields.push_back({margin_x, (int)(max_y * 0.25), (int)(max_x * 0.3), (int)(max_y * 0.06), &single_str_val, "Single Room Price (Rs/day):", true, 0});
            price_fields.push_back({margin_x, (int)(max_y * 0.40), (int)(max_x * 0.3), (int)(max_y * 0.06), &double_str_val, "Double Room Price (Rs/day):", true, 1});
            price_fields.push_back({margin_x, (int)(max_y * 0.55), (int)(max_x * 0.3), (int)(max_y * 0.06), &suite_str_val, "Suite Room Price (Rs/day):", true, 2});

            if (editMultipleFields(price_fields, "--- Change Room Prices ---", ss_cur.str())) {
                // User clicked Save - apply changes
                if (!single_str_val.empty()) {
                    double val; stringstream ss(single_str_val); if (ss >> val && val > 0) g_single_price = val;
                }
                if (!double_str_val.empty()) {
                    double val; stringstream ss(double_str_val); if (ss >> val && val > 0) g_double_price = val;
                }
                if (!suite_str_val.empty()) {
                    double val; stringstream ss(suite_str_val); if (ss >> val && val > 0) g_suite_price = val;
                }
                updateRoomPrices();
                
                drawBackground();
                setcolor(GREEN);
                settextstyle(DEFAULT_FONT, HORIZ_DIR, FONT_BODY);
                outtextxy(margin_x, max_y * 0.50, toBGIChar("Room prices updated successfully!"));
                flip();
                delay(1500);
            }
            choice = 0;
            continue;
        }

        else if (choice == 2) {
            // Change Amenity Prices
            drawBackground();
            
            settextstyle(DEFAULT_FONT, HORIZ_DIR, FONT_TITLE);
            setcolor(THEME_TEXT);
            outtextxy(margin_x, max_y * 0.05, toBGIChar("--- Change Amenity Prices ---"));
            
            settextstyle(DEFAULT_FONT, HORIZ_DIR, FONT_BODY);
            setcolor(THEME_ACCENT);
            outtextxy(margin_x, max_y * 0.90, toBGIChar("Press ESC to cancel any input"));
            
            setcolor(THEME_TEXT);
            
            string ac_str_val = to_string((int)g_ac_price_per_day);
            string bath_str_val = to_string((int)g_bathroom_price_per_day);
            string balc_str_val = to_string((int)g_balcony_price_per_day);
            string pool_str_val = to_string((int)g_swimming_pool_price_per_day);

            InputField ac_field = {margin_x, (int)(max_y * 0.20), (int)(max_x * 0.25), (int)(max_y * 0.05), &ac_str_val, "Enter new AC Price (Rs/day):", true, 0};
            InputField bath_field = {margin_x, (int)(max_y * 0.35), (int)(max_x * 0.25), (int)(max_y * 0.05), &bath_str_val, "Enter new Attached Bathroom Price (Rs/day):", true, 1};
            InputField balc_field = {margin_x, (int)(max_y * 0.50), (int)(max_x * 0.25), (int)(max_y * 0.05), &balc_str_val, "Enter new Balcony Price (Rs/day):", true, 2};
            InputField pool_field = {margin_x, (int)(max_y * 0.65), (int)(max_x * 0.25), (int)(max_y * 0.05), &pool_str_val, "Enter new Swimming Pool Price (Rs/day):", true, 3};

            vector<InputField> amenity_fields = {ac_field, bath_field, balc_field, pool_field};
            int current_input_field = 0;

            while(current_input_field < (int)amenity_fields.size()) {
                drawBackground();
                settextstyle(DEFAULT_FONT, HORIZ_DIR, FONT_TITLE);
                setcolor(THEME_TEXT);
                outtextxy(margin_x, max_y * 0.05, toBGIChar("--- Change Amenity Prices ---"));
                settextstyle(DEFAULT_FONT, HORIZ_DIR, FONT_BODY);
                setcolor(THEME_ACCENT);
                outtextxy(margin_x, max_y * 0.90, toBGIChar("Press ESC to cancel any input"));
                setcolor(THEME_TEXT);

                for(size_t i=0; i<amenity_fields.size(); ++i) {
                    drawInputField(amenity_fields[i], (int)i == current_input_field);
                }
                flip();

                bool go_back_input = false, clicked_outside_input = false;
                int click_x_input = 0, click_y_input = 0;
                string input_res = inputBoxEnhanced(amenity_fields[current_input_field].x, amenity_fields[current_input_field].y, amenity_fields[current_input_field].w, amenity_fields[current_input_field].h, go_back_input, clicked_outside_input, click_x_input, click_y_input);
                
                if (go_back_input) {
                    if (current_input_field == 0) break;
                    current_input_field--;
                    continue;
                }
                if (clicked_outside_input) {
                    bool found_field = false;
                    for(size_t i=0; i<amenity_fields.size(); ++i) {
                        if (isMouseInRect(click_x_input, click_y_input, amenity_fields[i].x, amenity_fields[i].y, amenity_fields[i].w, amenity_fields[i].h)) {
                            current_input_field = i;
                            found_field = true;
                            break;
                        }
                    }
                    if (!found_field) break;
                    continue;
                }

                *amenity_fields[current_input_field].value_ptr = input_res;
                if (!input_res.empty()) amenity_fields[current_input_field].is_filled = true;
                current_input_field++;
            }

            if (!ac_str_val.empty()) { double val; stringstream ss(ac_str_val); if (ss >> val && val >= 0) g_ac_price_per_day = val; }
            if (!bath_str_val.empty()) { double val; stringstream ss(bath_str_val); if (ss >> val && val >= 0) g_bathroom_price_per_day = val; }
            if (!balc_str_val.empty()) { double val; stringstream ss(balc_str_val); if (ss >> val && val >= 0) g_balcony_price_per_day = val; }
            if (!pool_str_val.empty()) { double val; stringstream ss(pool_str_val); if (ss >> val && val >= 0) g_swimming_pool_price_per_day = val; }
            
            drawBackground();
            setcolor(GREEN);
            settextstyle(DEFAULT_FONT, HORIZ_DIR, FONT_BODY);
            outtextxy(margin_x, max_y * 0.78, toBGIChar("Amenity prices updated successfully!"));
            flip();
            delay(1500);
            choice = 0; // Reset choice loop
            continue;
        }
        else if (choice == 3) {
            // Change Meal Price
            drawBackground();
            
            settextstyle(DEFAULT_FONT, HORIZ_DIR, FONT_TITLE);
            setcolor(THEME_TEXT);
            outtextxy(margin_x, max_y * 0.10, toBGIChar("--- Change Meal Price ---"));
            
            settextstyle(DEFAULT_FONT, HORIZ_DIR, FONT_BODY);
            setcolor(THEME_TEXT);
            
            stringstream ss_cur;
            ss_cur << "Current Meal Price: Rs " << g_meal_cost_per_day << "/day";
            outtextxy(margin_x, max_y * 0.25, toBGIChar(ss_cur.str()));
            
            string meal_str_val = to_string((int)g_meal_cost_per_day);
            InputField meal_price_field = {margin_x, (int)(max_y * 0.45), (int)(max_x * 0.3), (int)(max_y * 0.07), &meal_str_val, "Enter new Meal Price (Rs/day):", true, 0};

            drawInputField(meal_price_field, true);
            flip();

            bool go_back_input = false, clicked_outside_input = false;
            int click_x_input = 0, click_y_input = 0;
            string meal_str = inputBoxEnhanced(meal_price_field.x, meal_price_field.y, meal_price_field.w, meal_price_field.h, go_back_input, clicked_outside_input, click_x_input, click_y_input);
            
            if (go_back_input || (clicked_outside_input && !isMouseInRect(click_x_input, click_y_input, meal_price_field.x, meal_price_field.y, meal_price_field.w, meal_price_field.h))) {
                 choice = 0; continue; // Exit to settings menu
            }

            if (!meal_str.empty()) {
                double val;
                stringstream ss(meal_str);
                if (ss >> val && val >= 0) {
                    g_meal_cost_per_day = val;
                    drawBackground();
                    setcolor(GREEN);
                    settextstyle(DEFAULT_FONT, HORIZ_DIR, FONT_BODY);
                    outtextxy(margin_x, max_y * 0.60, toBGIChar("Meal price updated successfully!"));
                    flip();
                }
            }
            delay(1500);
            choice = 0;
            continue;
        }
        else if (choice == 4) {
            // Change Number of Rooms
            drawBackground();
            
            settextstyle(DEFAULT_FONT, HORIZ_DIR, FONT_TITLE);
            setcolor(THEME_TEXT);
            outtextxy(margin_x, max_y * 0.05, toBGIChar("--- Change Number of Rooms ---"));
            
            settextstyle(DEFAULT_FONT, HORIZ_DIR, FONT_BODY);
            setcolor(COLOR(200, 0, 0));
            outtextxy(margin_x, max_y * 0.12, toBGIChar("WARNING: This will reset all room assignments!"));
            
            setcolor(THEME_ACCENT);
            outtextxy(margin_x, max_y * 0.88, toBGIChar("Press ESC to cancel"));
            
            setcolor(THEME_TEXT);
            
            stringstream ss_cur;
            ss_cur << "Current: Single=" << g_single_room_count << ", Double=" << g_double_room_count << ", Suite=" << g_suite_room_count;
            outtextxy(margin_x, max_y * 0.18, toBGIChar(ss_cur.str()));
            
            string single_count_val = to_string(g_single_room_count);
            string double_count_val = to_string(g_double_room_count);
            string suite_count_val = to_string(g_suite_room_count);

            InputField single_count_field = {margin_x, (int)(max_y * 0.33), (int)(max_x * 0.2), (int)(max_y * 0.05), &single_count_val, "Enter number of Single Rooms:", true, 0};
            InputField double_count_field = {margin_x, (int)(max_y * 0.48), (int)(max_x * 0.2), (int)(max_y * 0.05), &double_count_val, "Enter number of Double Rooms:", true, 1};
            InputField suite_count_field = {margin_x, (int)(max_y * 0.63), (int)(max_x * 0.2), (int)(max_y * 0.05), &suite_count_val, "Enter number of Suite Rooms:", true, 2};

            vector<InputField> count_fields = {single_count_field, double_count_field, suite_count_field};
            int current_input_field = 0;

            while(current_input_field < (int)count_fields.size()) {
                drawBackground();
                settextstyle(DEFAULT_FONT, HORIZ_DIR, FONT_TITLE);
                setcolor(THEME_TEXT);
                outtextxy(margin_x, max_y * 0.05, toBGIChar("--- Change Number of Rooms ---"));
                settextstyle(DEFAULT_FONT, HORIZ_DIR, FONT_BODY);
                setcolor(COLOR(200, 0, 0));
                outtextxy(margin_x, max_y * 0.12, toBGIChar("WARNING: This will reset all room assignments!"));
                setcolor(THEME_ACCENT);
                outtextxy(margin_x, max_y * 0.88, toBGIChar("Press ESC to cancel"));
                setcolor(THEME_TEXT);
                outtextxy(margin_x, max_y * 0.18, toBGIChar(ss_cur.str()));

                for(size_t i=0; i<count_fields.size(); ++i) {
                    drawInputField(count_fields[i], (int)i == current_input_field);
                }
                flip();

                bool go_back_input = false, clicked_outside_input = false;
                int click_x_input = 0, click_y_input = 0;
                string input_res = inputBoxEnhanced(count_fields[current_input_field].x, count_fields[current_input_field].y, count_fields[current_input_field].w, count_fields[current_input_field].h, go_back_input, clicked_outside_input, click_x_input, click_y_input);
                
                if (go_back_input) {
                    if (current_input_field == 0) break;
                    current_input_field--;
                    continue;
                }
                if (clicked_outside_input) {
                    bool found_field = false;
                    for(size_t i=0; i<count_fields.size(); ++i) {
                        if (isMouseInRect(click_x_input, click_y_input, count_fields[i].x, count_fields[i].y, count_fields[i].w, count_fields[i].h)) {
                            current_input_field = i;
                            found_field = true;
                            break;
                        }
                    }
                    if (!found_field) break;
                    continue;
                }

                *count_fields[current_input_field].value_ptr = input_res;
                if (!input_res.empty()) count_fields[current_input_field].is_filled = true;
                current_input_field++;
            }

            if (!single_count_val.empty()) { int val; stringstream ss(single_count_val); if (ss >> val && val > 0 && val <= 50) g_single_room_count = val; }
            if (!double_count_val.empty()) { int val; stringstream ss(double_count_val); if (ss >> val && val > 0 && val <= 50) g_double_room_count = val; }
            if (!suite_count_val.empty()) { int val; stringstream ss(suite_count_val); if (ss >> val && val > 0 && val <= 50) g_suite_room_count = val; }
            
            // Reinitialize rooms
            initializeRooms();
            
            drawBackground();
            setcolor(GREEN);
            settextstyle(DEFAULT_FONT, HORIZ_DIR, FONT_BODY);
            outtextxy(margin_x, max_y * 0.75, toBGIChar("Room configuration updated successfully!"));
            flip();
            delay(1500);
            choice = 0;
            continue;
        }
        else if (choice == 5) {
            // View Current Settings
            drawBackground();
            
            settextstyle(DEFAULT_FONT, HORIZ_DIR, FONT_TITLE);
            setcolor(THEME_TEXT);
            outtextxy(margin_x, max_y * 0.05, toBGIChar("--- Current Settings ---"));
            
            settextstyle(DEFAULT_FONT, HORIZ_DIR, FONT_BODY);
            setcolor(THEME_TEXT);
            
            int y_pos = max_y * 0.15;
            int line_h = max_y * 0.055;
            
            outtextxy(margin_x, y_pos, toBGIChar("=== ROOM PRICES ===")); y_pos += line_h;
            
            stringstream ss1; ss1 << "Single Room: Rs " << g_single_price << "/day";
            outtextxy(margin_x + 20, y_pos, toBGIChar(ss1.str())); y_pos += line_h;
            
            stringstream ss2; ss2 << "Double Room: Rs " << g_double_price << "/day";
            outtextxy(margin_x + 20, y_pos, toBGIChar(ss2.str())); y_pos += line_h;
            
            stringstream ss3; ss3 << "Suite Room: Rs " << g_suite_price << "/day";
            outtextxy(margin_x + 20, y_pos, toBGIChar(ss3.str())); y_pos += line_h;
            
            y_pos += line_h / 2;
            outtextxy(margin_x, y_pos, toBGIChar("=== AMENITY PRICES ===")); y_pos += line_h;
            
            stringstream ss4; ss4 << "AC: Rs " << g_ac_price_per_day << "/day";
            outtextxy(margin_x + 20, y_pos, toBGIChar(ss4.str())); y_pos += line_h;
            
            stringstream ss5; ss5 << "Attached Bathroom: Rs " << g_bathroom_price_per_day << "/day";
            outtextxy(margin_x + 20, y_pos, toBGIChar(ss5.str())); y_pos += line_h;
            
            stringstream ss6; ss6 << "Balcony: Rs " << g_balcony_price_per_day << "/day";
            outtextxy(margin_x + 20, y_pos, toBGIChar(ss6.str())); y_pos += line_h;
            
            stringstream ss7; ss7 << "Swimming Pool: Rs " << g_swimming_pool_price_per_day << "/day";
            outtextxy(margin_x + 20, y_pos, toBGIChar(ss7.str())); y_pos += line_h;
            
            y_pos += line_h / 2;
            outtextxy(margin_x, y_pos, toBGIChar("=== OTHER SETTINGS ===")); y_pos += line_h;
            
            stringstream ss8; ss8 << "Meal Plan: Rs " << g_meal_cost_per_day << "/day";
            outtextxy(margin_x + 20, y_pos, toBGIChar(ss8.str())); y_pos += line_h;
            
            y_pos += line_h / 2;
            outtextxy(margin_x, y_pos, toBGIChar("=== ROOM COUNTS ===")); y_pos += line_h;
            
            stringstream ss9; ss9 << "Single: " << g_single_room_count << " | Double: " << g_double_room_count << " | Suite: " << g_suite_room_count;
            outtextxy(margin_x + 20, y_pos, toBGIChar(ss9.str())); y_pos += line_h;
            
            stringstream ss10; ss10 << "Total Rooms: " << g_rooms.size();
            outtextxy(margin_x + 20, y_pos, toBGIChar(ss10.str()));
            
            setcolor(THEME_ACCENT);
            outtextxy(margin_x, max_y * 0.88, toBGIChar("Press any key to go back..."));
            flip();
            getch();
            choice = 0;
            continue;
        }
        else if (choice == 6) {
            return;
        }
    }
}

void displayBookingDetails(const Booking& b, const string& title) {
    while(1) {
        drawBackground();
        int max_x = getmaxx(), max_y = getmaxy(), margin_x = max_x * 0.05, y_pos = max_y * 0.15, spacing = 35;

        settextstyle(DEFAULT_FONT, HORIZ_DIR, FONT_TITLE);
        setcolor(THEME_ACCENT);
        outtextxy(margin_x, max_y * 0.05, toBGIChar(title));

        settextstyle(DEFAULT_FONT, HORIZ_DIR, FONT_BODY);
        setcolor(THEME_TEXT);
        outtextxy(margin_x, y_pos, toBGIChar("Guest: " + b.name)); y_pos += spacing;
        outtextxy(margin_x, y_pos, toBGIChar("Phone: " + b.phone)); y_pos += spacing;
        
        setcolor(THEME_ACCENT);
        outtextxy(margin_x, y_pos, toBGIChar("Security PIN: " + b.pin)); y_pos += spacing;
        
        setcolor(THEME_TEXT);
        outtextxy(margin_x, y_pos, toBGIChar("Duration: " + to_string(b.days) + " days")); y_pos += spacing;
        
        stringstream ss_rooms; ss_rooms << "Rooms: ";
        for(size_t i=0; i<b.assigned_room_numbers.size(); i++) {
            ss_rooms << "No." << b.assigned_room_numbers[i] << (i < b.assigned_room_numbers.size()-1 ? ", " : "");
        }
        outtextxy(margin_x, y_pos, toBGIChar(ss_rooms.str())); y_pos += spacing;
        outtextxy(margin_x, y_pos, toBGIChar("Types: " + b.room_type_str)); y_pos += spacing;
        outtextxy(margin_x, y_pos, toBGIChar("Meals: " + b.meal_str)); y_pos += spacing;
        outtextxy(margin_x, y_pos, toBGIChar("Amenities: " + getAmenitiesString(b))); y_pos += spacing;
        
        setcolor(THEME_ACCENT);
        stringstream ss_total; ss_total << "TOTAL: Rs " << fixed << setprecision(2) << b.total_cost;
        outtextxy(margin_x, y_pos + 10, toBGIChar(ss_total.str()));
        
        drawBackButton();
        flip();

        if (ismouseclick(WM_LBUTTONDOWN)) {
            int mx, my; getmouseclick(WM_LBUTTONDOWN, mx, my);
            if (checkBackButtonClick(mx, my)) break;
        }
        if (kbhit()) { getch(); break; }
        delay(10);
    }
}

// ============================================================
// VIEW BOOKING - LIST VIEW WITH CHECKBOXES
// ============================================================

void manageBookingsView() {
    // Flush inputs
    delay(300);
    flushInput();

    if (g_bookings.empty()) {
        drawBackground();
        int margin_x = getmaxx() * 0.05;
        settextstyle(DEFAULT_FONT, HORIZ_DIR, FONT_TITLE);
        setcolor(THEME_ACCENT);
        outtextxy(margin_x, getmaxy() * 0.10, toBGIChar("--- View Booking Records ---"));
        settextstyle(DEFAULT_FONT, HORIZ_DIR, FONT_BODY);
        setcolor(THEME_TEXT);
        outtextxy(margin_x, getmaxy() * 0.30, toBGIChar("No booking records found."));
        drawBackButton();
        flip();
        while(1) {
            if (ismouseclick(WM_LBUTTONDOWN)) {
                int mx, my; getmouseclick(WM_LBUTTONDOWN, mx, my);
                if (checkBackButtonClick(mx, my)) {
                    waitForMouseRelease();
                    return;
                }
            }
            if (kbhit()) { 
                getch(); 
                waitForMouseRelease();
                return; 
            }
            delay(10);
        }
    }
    
    int current_page = 0;
    int items_per_page = 8;
    int total_pages = (g_bookings.size() + items_per_page - 1) / items_per_page;
    int selected_idx = -1;
    
    while (1) {
        drawBackground();
        int max_x = getmaxx(), max_y = getmaxy(), margin_x = max_x * 0.05;
        int header_y = max_y * 0.15, entry_height = 40;
        
        settextstyle(DEFAULT_FONT, HORIZ_DIR, FONT_TITLE);
        setcolor(THEME_ACCENT);
        outtextxy(margin_x, max_y * 0.05, toBGIChar("--- View Booking Records ---"));
        
        settextstyle(DEFAULT_FONT, HORIZ_DIR, FONT_BODY);
        setcolor(THEME_TEXT);
        outtextxy(margin_x, max_y * 0.10, toBGIChar("Select a record (Radio-style) to view details:"));
        
        int col0_x = margin_x, col1_x = margin_x + 40, col2_x = max_x * 0.12, col3_x = max_x * 0.40, col4_x = max_x * 0.65;
        setcolor(THEME_LIGHT_GRAY);
        outtextxy(col1_x, header_y, toBGIChar("S.N."));
        outtextxy(col2_x, header_y, toBGIChar("Guest Name"));
        outtextxy(col3_x, header_y, toBGIChar("Room(s)"));
        outtextxy(col4_x, header_y, toBGIChar("PIN"));
        
        int start_idx = current_page * items_per_page;
        int end_idx = min((int)g_bookings.size(), start_idx + items_per_page);
        
        vector<int> row_indices;
        vector<int> row_y_positions;
        
        for (int i = start_idx; i < end_idx; i++) {
            int y_pos = header_y + 35 + (i - start_idx) * entry_height;
            drawRadioButton(col0_x, y_pos + 10, 20, selected_idx == i, true, "", "");
            
            setcolor(THEME_TEXT);
            outtextxy(col1_x, y_pos + 10, toBGIChar(to_string(i + 1) + "."));
            outtextxy(col2_x, y_pos + 10, toBGIChar(g_bookings[i].name.substr(0, 15)));
            
            stringstream ss_rooms;
            for(size_t r=0; r<g_bookings[i].assigned_room_numbers.size(); r++) {
                ss_rooms << g_bookings[i].assigned_room_numbers[r] << (r < g_bookings[i].assigned_room_numbers.size()-1 ? "," : "");
            }
            outtextxy(col3_x, y_pos + 10, toBGIChar(ss_rooms.str()));
            outtextxy(col4_x, y_pos + 10, toBGIChar(g_bookings[i].pin));
            
            row_indices.push_back(i);
            row_y_positions.push_back(y_pos);
        }
        
        if (current_page > 0) drawButton(margin_x, max_y * 0.78, 100, 35, "<< Prev", true);
        if (current_page < total_pages - 1) drawButton(max_x * 0.65, max_y * 0.78, 100, 35, "Next >>", true);
        
        drawButton(margin_x, max_y * 0.86, 180, 40, "VIEW DETAILS", selected_idx >= 0);
        drawBackButton();
        flip();
        
        if (ismouseclick(WM_LBUTTONDOWN)) {
            int mx, my; getmouseclick(WM_LBUTTONDOWN, mx, my);
            if (checkBackButtonClick(mx, my)) {
                waitForMouseRelease();
                return;
            }
            if (selected_idx >= 0 && isMouseInRect(mx, my, margin_x, max_y * 0.86, 180, 40)) {
                displayBookingDetails(g_bookings[selected_idx], "--- Booking Details ---");
                continue;
            }
            if (current_page > 0 && isMouseInRect(mx, my, margin_x, max_y * 0.78, 100, 35)) current_page--;
            if (current_page < total_pages-1 && isMouseInRect(mx, my, max_x * 0.65, max_y * 0.78, 100, 35)) current_page++;
            
            for (size_t idx = 0; idx < row_indices.size(); idx++) {
                if (isMouseInRect(mx, my, col0_x, row_y_positions[idx], max_x * 0.70, entry_height)) {
                    selected_idx = row_indices[idx];
                }
            }
        }
        if (kbhit()) {
            int ch = getch();
            if (ch == 27) {
                waitForMouseRelease();
                return;
            }
            if (ch == 13 && selected_idx >= 0) displayBookingDetails(g_bookings[selected_idx], "--- Booking Details ---");
        }
        delay(10);
    }
}

// ============================================================
// DELETE BOOKING - LIST VIEW WITH CHECKBOXES
// ============================================================

void manageBookingsDelete() {
    // Flush inputs
    delay(300);
    flushInput();

    if (g_bookings.empty()) {
        drawBackground();
        int margin_x = getmaxx() * 0.05;
        settextstyle(DEFAULT_FONT, HORIZ_DIR, FONT_TITLE);
        setcolor(THEME_ACCENT);
        outtextxy(margin_x, getmaxy() * 0.10, toBGIChar("--- Delete Booking Records ---"));
        settextstyle(DEFAULT_FONT, HORIZ_DIR, FONT_BODY);
        setcolor(THEME_TEXT);
        outtextxy(margin_x, getmaxy() * 0.30, toBGIChar("No booking records found."));
        drawBackButton();
        flip();
        while(1) {
            if (ismouseclick(WM_LBUTTONDOWN)) {
                int mx, my; getmouseclick(WM_LBUTTONDOWN, mx, my);
                if (checkBackButtonClick(mx, my)) {
                    waitForMouseRelease();
                    return;
                }
            }
            if (kbhit()) { 
                getch(); 
                waitForMouseRelease();
                return; 
            }
            delay(10);
        }
    }
    
    int current_page = 0;
    int items_per_page = 8;
    int total_pages = (g_bookings.size() + items_per_page - 1) / items_per_page;
    
    vector<bool> selected(g_bookings.size(), false);
    
    while (1) {
        drawBackground();
        
        int max_x = getmaxx();
        int max_y = getmaxy();
        int margin_x = max_x * 0.05;
        int header_y = max_y * 0.15;
        int entry_height = 40;
        
        settextstyle(DEFAULT_FONT, HORIZ_DIR, FONT_TITLE);
        setcolor(THEME_ACCENT);
        outtextxy(margin_x, max_y * 0.05, toBGIChar("--- Delete Booking Records ---"));
        
        settextstyle(DEFAULT_FONT, HORIZ_DIR, FONT_BODY);
        setcolor(THEME_TEXT);
        outtextxy(margin_x, max_y * 0.10, toBGIChar("Select records to delete:"));
        
        // Column headers
        int col0_x = margin_x;
        int col1_x = margin_x + 40;
        int col2_x = max_x * 0.12;
        int col3_x = max_x * 0.40;
        int col4_x = max_x * 0.65;
        
        setcolor(THEME_LIGHT_GRAY);
        outtextxy(col1_x, header_y, toBGIChar("S.N."));
        outtextxy(col2_x, header_y, toBGIChar("Guest Name"));
        outtextxy(col3_x, header_y, toBGIChar("Room(s)"));
        outtextxy(col4_x, header_y, toBGIChar("PIN"));
        
        // Display bookings for current page
        int start_idx = current_page * items_per_page;
        int end_idx = min((int)g_bookings.size(), start_idx + items_per_page);
        
        vector<int> row_indices;
        vector<int> row_y_positions;
        
        for (int i = start_idx; i < end_idx; i++) {
            const Booking& b = g_bookings[i];
            int y_pos = header_y + 35 + (i - start_idx) * entry_height;
            
            drawCheckbox(col0_x, y_pos + 10, 20, selected[i], "", 0);
            
            setcolor(THEME_TEXT);
            settextstyle(DEFAULT_FONT, HORIZ_DIR, FONT_BODY);
            
            stringstream ss_num;
            ss_num << i + 1 << ".";
            outtextxy(col1_x, y_pos + 10, toBGIChar(ss_num.str()));
            
            string display_name = b.name;
            if (b.name.length() > 20) display_name = b.name.substr(0, 17) + "...";
            outtextxy(col2_x, y_pos + 10, toBGIChar(display_name));
            
            stringstream ss_rooms;
            for(size_t r=0; r<g_bookings[i].assigned_room_numbers.size(); r++) {
                ss_rooms << g_bookings[i].assigned_room_numbers[r] << (r < g_bookings[i].assigned_room_numbers.size()-1 ? "," : "");
            }
            outtextxy(col3_x, y_pos + 10, toBGIChar(ss_rooms.str()));
            
            outtextxy(col4_x, y_pos + 10, toBGIChar(b.pin));
            
            row_indices.push_back(i);
            row_y_positions.push_back(y_pos);
        }
        
        // Navigation buttons
        int nav_btn_w = 100;
        int nav_btn_h = 35;
        
        if (current_page > 0) {
            drawButton(margin_x, max_y * 0.78, nav_btn_w, nav_btn_h, "<< Prev", true);
        }
        
        stringstream ss_page;
        ss_page << "Page " << (current_page + 1) << " of " << total_pages;
        setcolor(THEME_LIGHT_GRAY);
        settextstyle(DEFAULT_FONT, HORIZ_DIR, FONT_BODY);
        outtextxy(max_x * 0.42, max_y * 0.79, toBGIChar(ss_page.str()));
        
        if (current_page < total_pages - 1) {
            drawButton(max_x * 0.65, max_y * 0.78, nav_btn_w, nav_btn_h, "Next >>", true);
        }
        
        // DELETE button
        int del_btn_x = margin_x;
        int del_btn_y = max_y * 0.86;
        int del_btn_w = 180;
        int del_btn_h = 40;
        
        // Count selected
        int selected_count = 0;
        for (size_t i = 0; i < selected.size(); i++) {
            if (selected[i]) selected_count++;
        }
        
        stringstream ss_del;
        ss_del << "DELETE (" << selected_count << ")";
        drawButton(del_btn_x, del_btn_y, del_btn_w, del_btn_h, ss_del.str(), selected_count > 0);
        
        drawBackButton();
        
        setcolor(THEME_LIGHT_GRAY);
        outtextxy(max_x * 0.30, max_y * 0.93, toBGIChar("ESC to go back"));
        
        flip(); // Flip after drawing everything
        
        // Handle input
        bool waiting = true;
        while (waiting) {
            if (ismouseclick(WM_LBUTTONDOWN)) {
                int mx, my;
                getmouseclick(WM_LBUTTONDOWN, mx, my);
                
                if (checkBackButtonClick(mx, my)) return;
                
                // Check delete button
                if (selected_count > 0 && isMouseInRect(mx, my, del_btn_x, del_btn_y, del_btn_w, del_btn_h)) {
                    // Confirmation and deletion logic here...
                    waiting_for_confirm:
                    drawBackground();
                    setcolor(WHITE);
                    settextstyle(DEFAULT_FONT, HORIZ_DIR, 2);
                    outtextxy(max_x/2 - textwidth(toBGIChar("Are you sure you want to delete?"))/2, max_y/2 - 50, toBGIChar("Are you sure you want to delete?"));
                    drawButton(max_x/2 - 120, max_y/2 + 20, 100, 40, "YES", true);
                    drawButton(max_x/2 + 20, max_y/2 + 20, 100, 40, "NO", true);
                    flip();
                    while(1) {
                        if(ismouseclick(WM_LBUTTONDOWN)) {
                            int cx, cy; getmouseclick(WM_LBUTTONDOWN, cx, cy);
                            if(isMouseInRect(cx, cy, max_x/2 - 120, max_y/2 + 20, 100, 40)) {
                                // Perform deletion
                                for(int i = g_bookings.size()-1; i>=0; i--) {
                                    if(selected[i]) {
                                        for(int rn : g_bookings[i].assigned_room_numbers) {
                                            for(auto& r : g_rooms) if(r.room_number == rn) { r.is_available = true; r.booked_by_pin = ""; break; }
                                        }
                                        g_bookings.erase(g_bookings.begin() + i);
                                    }
                                }
                                // Reset selection and page after deletion
                                selected.clear();
                                selected.resize(g_bookings.size(), false);
                                total_pages = (g_bookings.size() + items_per_page - 1) / items_per_page;
                                if (total_pages == 0) total_pages = 1;
                                if (current_page >= total_pages) current_page = total_pages - 1;
                                if (current_page < 0) current_page = 0;
                                if (g_bookings.empty()) return; // If all deleted, go back
                                waiting = false; // Redraw main delete screen
                                break;
                            }
                            if(isMouseInRect(cx, cy, max_x/2 + 20, max_y/2 + 20, 100, 40)) {
                                waiting = false; // Cancel, redraw main delete screen
                                break;
                            }
                        }
                        if (kbhit()) { // Allow keyboard input for confirmation
                            int ch_confirm = getch();
                            if (ch_confirm == 'Y' || ch_confirm == 'y') {
                                for(int i = g_bookings.size()-1; i>=0; i--) {
                                    if(selected[i]) {
                                        for(int rn : g_bookings[i].assigned_room_numbers) {
                                            for(auto& r : g_rooms) if(r.room_number == rn) { r.is_available = true; r.booked_by_pin = ""; break; }
                                        }
                                        g_bookings.erase(g_bookings.begin() + i);
                                    }
                                }
                                selected.clear();
                                selected.resize(g_bookings.size(), false);
                                total_pages = (g_bookings.size() + items_per_page - 1) / items_per_page;
                                if (total_pages == 0) total_pages = 1;
                                if (current_page >= total_pages) current_page = total_pages - 1;
                                if (current_page < 0) current_page = 0;
                                if (g_bookings.empty()) return;
                                waiting = false;
                                break;
                            } else {
                                waiting = false;
                                break;
                            }
                        }
                        delay(10);
                    }
                    if (!waiting) continue; // If confirmation handled, restart outer loop
                }
                
                // Check navigation buttons
                if (current_page > 0 && isMouseInRect(mx, my, margin_x, max_y * 0.78, nav_btn_w, nav_btn_h)) {
                    current_page--;
                    waiting = false;
                }
                if (current_page < total_pages - 1 && isMouseInRect(mx, my, max_x * 0.65, max_y * 0.78, nav_btn_w, nav_btn_h)) {
                    current_page++;
                    waiting = false;
                }
                
                // Check checkbox clicks
                for (size_t idx = 0; idx < row_indices.size(); idx++) {
                    int row_y = row_y_positions[idx];
                    if (isMouseInRect(mx, my, col0_x - 5, row_y - 5, max_x * 0.70, entry_height)) {
                        int booking_idx = row_indices[idx];
                        selected[booking_idx] = !selected[booking_idx];
                        waiting = false;
                        break;
                    }
                }
            }
            
            if (kbhit()) {
                int ch = getch();
                if (ch == 27) return;
                // Removed arrow key navigation as per instruction's snippet
            }
            delay(10);
        }
    }
}

// ============================================================
// VIEW ALL BOOKINGS
// ============================================================

void viewAllBookings() {
    int current_page = 0;
    int items_per_page = 8; // Number of bookings to display per page
    int total_pages = (g_bookings.size() + items_per_page - 1) / items_per_page;
    if (total_pages == 0) total_pages = 1; // Ensure at least one page even if no bookings

    while(1) {
        drawBackground();
        
        int max_x = getmaxx();
        int max_y = getmaxy();
        int margin_x = max_x * 0.05;

        settextstyle(DEFAULT_FONT, HORIZ_DIR, FONT_TITLE);
        setcolor(THEME_ACCENT);
        outtextxy(margin_x, max_y * 0.05, toBGIChar("--- All Registered Bookings ---"));

        // Table headers
        settextstyle(DEFAULT_FONT, HORIZ_DIR, FONT_BODY);
        setcolor(THEME_TEXT);
        
        int header_y = max_y * 0.13;
        int entry_height = 35;
        
        int col1_x = margin_x;
        int col2_x = max_x * 0.12;
        int col3_x = max_x * 0.38;
        int col4_x = max_x * 0.55;
        int col5_x = max_x * 0.72;

        outtextxy(col1_x, header_y, toBGIChar("S.N."));
        outtextxy(col2_x, header_y, toBGIChar("Guest Name"));
        outtextxy(col3_x, header_y, toBGIChar("Room(s)"));
        outtextxy(col4_x, header_y, toBGIChar("PIN"));
        outtextxy(col5_x, header_y, toBGIChar("Total Cost"));

        setcolor(THEME_DARK_GRAY);
        line(margin_x, header_y + 25, max_x * 0.90, header_y + 25);

        drawBackButton();

        if (g_bookings.empty()) {
            settextstyle(DEFAULT_FONT, HORIZ_DIR, FONT_BODY);
            setcolor(THEME_TEXT);
            outtextxy(margin_x, header_y + entry_height + 10, toBGIChar("No booking records found."));
        } else {
            settextstyle(DEFAULT_FONT, HORIZ_DIR, FONT_BODY);
            setcolor(THEME_TEXT);

            int y_pos = header_y + 40;
            
            int start_idx = current_page * items_per_page;
            int end_idx = min((int)g_bookings.size(), start_idx + items_per_page);

            for (int i = start_idx; i < end_idx; ++i) {
                const Booking& b = g_bookings[i];
                setcolor(THEME_TEXT);
                settextstyle(DEFAULT_FONT, HORIZ_DIR, FONT_BODY);

                stringstream ss_num;
                ss_num << i + 1 << ".";
                outtextxy(col1_x, y_pos, toBGIChar(ss_num.str().c_str()));

                string display_name = b.name;
                if (b.name.length() > 18) {
                    display_name = b.name.substr(0, 15) + "...";
                }
                outtextxy(col2_x, y_pos, toBGIChar(display_name.c_str()));

                stringstream ss_room;
                for(size_t r=0; r<b.assigned_room_numbers.size(); r++) {
                    ss_room << b.assigned_room_numbers[r] << (r < b.assigned_room_numbers.size()-1 ? "," : "");
                }
                outtextxy(col3_x, y_pos, toBGIChar(ss_room.str().c_str()));

                outtextxy(col4_x, y_pos, toBGIChar(b.pin.c_str()));

                stringstream ss_cost;
                ss_cost << "Rs " << fixed << setprecision(0) << b.total_cost;
                outtextxy(col5_x, y_pos, toBGIChar(ss_cost.str().c_str()));

                y_pos += entry_height;
            }
        }

        // Page navigation
        setcolor(THEME_LIGHT_GRAY);
        settextstyle(DEFAULT_FONT, HORIZ_DIR, FONT_BODY);
        
        stringstream ss_page;
        ss_page << "Page " << (current_page + 1) << " of " << total_pages;
        outtextxy(max_x * 0.45, max_y * 0.82, toBGIChar(ss_page.str()));
        
        outtextxy(margin_x, max_y * 0.88, toBGIChar("Press <- / -> for pages, ESC to go Back"));

        // Navigation buttons
        int btn_w = 100;
        int btn_h = 35;
        
        if (current_page > 0) {
            drawButton(margin_x, max_y * 0.80, btn_w, btn_h, "<< Prev", false);
        }
        if (current_page < total_pages - 1) {
            drawButton(max_x * 0.75, max_y * 0.80, btn_w, btn_h, "Next >>", false);
        }

        flip();

        // Handle input
        bool waiting = true;
        while (waiting) {
            if (ismouseclick(WM_LBUTTONDOWN)) {
                int mx, my;
                getmouseclick(WM_LBUTTONDOWN, mx, my);
                
                if (checkBackButtonClick(mx, my)) {
                    return;
                }

                if (current_page > 0 && isMouseInRect(mx, my, margin_x, max_y * 0.80, btn_w, btn_h)) {
                    current_page--;
                    waiting = false;
                }
                if (current_page < total_pages - 1 && isMouseInRect(mx, my, max_x * 0.75, max_y * 0.80, btn_w, btn_h)) {
                    current_page++;
                    waiting = false;
                }
            }
            
            if (kbhit()) {
                int ch = getch();
                if (ch == 27) {
                    return;
                } else if (ch == 0 || ch == 224) {
                    int ch2 = getch();
                    if (ch2 == 75) { // Left arrow
                        if (current_page > 0) {
                            current_page--;
                            waiting = false;
                        }
                    } else if (ch2 == 77) { // Right arrow
                        if (current_page < total_pages - 1) {
                            current_page++;
                            waiting = false;
                        }
                    }
                }
            }
            delay(10);
        }
    }
}

// ============================================================
// AMENITY SELECTION SCREEN
// ============================================================

bool selectAmenities(Booking& booking) {
    int max_x = getmaxx();
    int max_y = getmaxy();
    int margin_x = max_x * 0.05;
    int checkbox_size = 25;
    int checkbox_spacing = max_y * 0.10;
    int start_y = max_y * 0.28;
    
    booking.has_ac = false;
    booking.has_attached_bathroom = false;
    booking.has_balcony = false;
    booking.has_swimming_pool = false;
    // booking.assigned_room_number = 0; // This line is incorrect, Booking struct now has vector<int> assigned_room_numbers

    
    vector<AmenityOption> amenities;
    
    AmenityOption ac_opt;
    ac_opt.x = margin_x;
    ac_opt.y = start_y;
    ac_opt.w = checkbox_size;
    ac_opt.h = checkbox_size;
    ac_opt.text = "Air Conditioning (AC)";
    ac_opt.selected = false;
    ac_opt.price = g_ac_price_per_day;
    amenities.push_back(ac_opt);
    
    AmenityOption bathroom_opt;
    bathroom_opt.x = margin_x;
    bathroom_opt.y = start_y + 1 * checkbox_spacing;
    bathroom_opt.w = checkbox_size;
    bathroom_opt.h = checkbox_size;
    bathroom_opt.text = "Attached Bathroom";
    bathroom_opt.selected = false;
    bathroom_opt.price = g_bathroom_price_per_day;
    amenities.push_back(bathroom_opt);
    
    AmenityOption balcony_opt;
    balcony_opt.x = margin_x;
    balcony_opt.y = start_y + 2 * checkbox_spacing;
    balcony_opt.w = checkbox_size;
    balcony_opt.h = checkbox_size;
    balcony_opt.text = "Balcony";
    balcony_opt.selected = false;
    balcony_opt.price = g_balcony_price_per_day;
    amenities.push_back(balcony_opt);
    
    AmenityOption swimming_opt;
    swimming_opt.x = margin_x;
    swimming_opt.y = start_y + 3 * checkbox_spacing;
    swimming_opt.w = checkbox_size;
    swimming_opt.h = checkbox_size;
    swimming_opt.text = "Swimming Pool Access";
    swimming_opt.selected = false;
    swimming_opt.price = g_swimming_pool_price_per_day;
    amenities.push_back(swimming_opt);
    
    bool redraw_needed = true;
    
    int btn_w = 200;
    int btn_h = 45;
    int btn_x = getmaxx() - 120 - 30 - btn_w - 20; // Positioned to the left of BACK button
    int btn_y = getmaxy() - btn_h - 30;
    
    while (1) {
        if (redraw_needed) {
            drawBackground(); // Flicker-free background
            
            settextstyle(DEFAULT_FONT, HORIZ_DIR, FONT_TITLE);
            setcolor(THEME_TEXT);
            outtextxy(margin_x, max_y * 0.05, toBGIChar("--- Select Room Amenities (Step 4 of 5) ---"));
            
            settextstyle(DEFAULT_FONT, HORIZ_DIR, FONT_BODY);
            setcolor(THEME_TEXT);
            outtextxy(margin_x, max_y * 0.15, toBGIChar("Click checkboxes to select amenities (Press 1-4 to toggle):"));
            
            setcolor(THEME_ACCENT);
            outtextxy(margin_x, max_y * 0.20, toBGIChar("(Press ESC to go Back, Enter to Continue)"));
            
            for (size_t i = 0; i < amenities.size(); i++) {
                drawCheckbox(amenities[i].x, amenities[i].y, checkbox_size, 
                            amenities[i].selected, amenities[i].text, amenities[i].price);
            }
            
            // Navigation buttons
            drawButton(btn_x, btn_y, btn_w, btn_h, "NEXT >>", true);
            drawBackButton();
            
            flip(); // Flip after drawing everything
            redraw_needed = false;
        }
        
        if (ismouseclick(WM_LBUTTONDOWN)) {
            int mx, my;
            getmouseclick(WM_LBUTTONDOWN, mx, my);
            
            if (checkBackButtonClick(mx, my)) return false;
            
            if (isMouseInRect(mx, my, btn_x, btn_y, btn_w, btn_h)) {
                break; // Exit loop to proceed
            }
            
            for (auto& opt : amenities) {
                if (isMouseInRect(mx, my, opt.x, opt.y - 5, 450, checkbox_size + 10)) {
                    opt.selected = !opt.selected;
                    redraw_needed = true;
                    break;
                }
            }
        }
        
        if (kbhit()) {
            int ch = getch();
            if (ch == 27) return false;
            if (ch == 13) break; // Exit loop to proceed
            if (ch >= '1' && ch <= '4') {
                amenities[ch-'1'].selected = !amenities[ch-'1'].selected;
                redraw_needed = true;
            }
        }
        delay(10);
    }
    
    booking.has_ac = amenities[0].selected;
    booking.has_attached_bathroom = amenities[1].selected;
    booking.has_balcony = amenities[2].selected;
    booking.has_swimming_pool = amenities[3].selected;
    
    return true;
}

// ============================================================
// ENHANCED BOOKING FORM
// ============================================================

void drawBookingForm() {
    Booking new_booking;
    
    new_booking.has_ac = false;
    new_booking.has_attached_bathroom = false;
    new_booking.has_balcony = false;
    new_booking.has_swimming_pool = false;
    new_booking.assigned_room_numbers.clear();

    
    int max_x = getmaxx();
    int max_y = getmaxy();
    int margin_x = max_x * 0.05;
    const int INPUT_BOX_W = max_x * 0.55;
    const int INPUT_BOX_H = max_y * 0.06;
    const int FIELD_SPACING = max_y * 0.12;

    string temp_name = "";
    string temp_address = "";
    string temp_phone = "";
    string temp_days = "";

    vector<InputField> fields;
    
    InputField field_name;
    field_name.x = margin_x;
    field_name.y = max_y * 0.15;
    field_name.w = INPUT_BOX_W;
    field_name.h = INPUT_BOX_H;
    field_name.label = "1. Enter Your Name (Alphabets only):";
    field_name.value_ptr = &temp_name;
    field_name.is_filled = false;
    field_name.field_id = 0;
    fields.push_back(field_name);
    
    InputField field_address;
    field_address.x = margin_x;
    field_address.y = max_y * 0.15 + 1 * FIELD_SPACING;
    field_address.w = INPUT_BOX_W;
    field_address.h = INPUT_BOX_H;
    field_address.label = "2. Enter Your Address:";
    field_address.value_ptr = &temp_address;
    field_address.is_filled = false;
    field_address.field_id = 1;
    fields.push_back(field_address);
    
    InputField field_phone;
    field_phone.x = margin_x;
    field_phone.y = max_y * 0.15 + 2 * FIELD_SPACING;
    field_phone.w = max_x * 0.45;
    field_phone.h = INPUT_BOX_H;
    field_phone.label = "3. Enter Your Phone Number (10 digits):";
    field_phone.value_ptr = &temp_phone;
    field_phone.is_filled = false;
    field_phone.field_id = 2;
    fields.push_back(field_phone);
    
    InputField field_days;
    field_days.x = margin_x;
    field_days.y = max_y * 0.15 + 3 * FIELD_SPACING;
    field_days.w = max_x * 0.25;
    field_days.h = INPUT_BOX_H;
    field_days.label = "4. Enter Number of Days staying (1-365):";
    field_days.value_ptr = &temp_days;
    field_days.is_filled = false;
    field_days.field_id = 3;
    fields.push_back(field_days);

    int current_field = 0;
    

    bool step1_done = false;
    bool redraw_step1 = true;
    long last_cursor_toggle = clock();
    bool cursor_visible = true;
    string error_msg = "";
    
    while (!step1_done) {
        if (redraw_step1 || (clock() - last_cursor_toggle > 400)) {
            if (clock() - last_cursor_toggle > 400) {
                cursor_visible = !cursor_visible;
                last_cursor_toggle = clock();
            }
            
            drawBackground();
            
            settextstyle(DEFAULT_FONT, HORIZ_DIR, FONT_TITLE);
            setcolor(THEME_ACCENT);
            outtextxy(margin_x, max_y * 0.03, toBGIChar("--- Room Booking Form (Step 1 of 5) ---"));
            
            settextstyle(DEFAULT_FONT, HORIZ_DIR, FONT_SMALL);
            setcolor(THEME_ACCENT);
            outtextxy(margin_x, max_y * 0.08, toBGIChar("Enter details and press Enter. Click or use ESC to go back."));
            
            for (size_t i = 0; i < fields.size(); i++) {
                drawInputField(fields[i], (int)i == current_field);
            }
            
            // Draw Cursor
            if (cursor_visible && current_field < (int)fields.size()) {
                string& cur_val = *fields[current_field].value_ptr;
                int cx = fields[current_field].x + 10 + textwidth(toBGIChar(cur_val));
                int cy1 = fields[current_field].y + 10;
                int cy2 = fields[current_field].y + fields[current_field].h - 10;
                setcolor(THEME_TEXT);
                line(cx, cy1, cx, cy2);
            }

            if (!error_msg.empty()) {
                setcolor(COLOR(255, 100, 100));
                settextstyle(DEFAULT_FONT, HORIZ_DIR, FONT_BODY);
                outtextxy(margin_x, fields[current_field].y + fields[current_field].h + 10, toBGIChar(error_msg));
            }
            
            drawBackButton();
            flip();
            redraw_step1 = false;
        }

        if (ismouseclick(WM_LBUTTONDOWN)) {
            int mx, my;
            getmouseclick(WM_LBUTTONDOWN, mx, my);
            
            if (checkBackButtonClick(mx, my)) return;

            for (size_t i = 0; i < fields.size(); i++) {
                if (isMouseInRect(mx, my, fields[i].x, fields[i].y, fields[i].w, fields[i].h)) {
                    current_field = i;
                    error_msg = "";
                    redraw_step1 = true;
                    break;
                }
            }
        }

        if (kbhit()) {
            int ch = getch();
            if (ch == 27) return; // ESC
            
            if (ch == 13) { // Enter - Validation
                string input_result = *fields[current_field].value_ptr;
                bool is_valid = false;
                
                if (current_field == 0) {
                    if (!input_result.empty()) {
                        bool has_non_alpha = false;
                        for (char c : input_result) if (!isalpha(c) && c != ' ') { has_non_alpha = true; break; }
                        if (!has_non_alpha) { temp_name = input_result; is_valid = true; }
                        else error_msg = "Name must contain only alphabets!";
                    } else error_msg = "Name cannot be empty!";
                }
                else if (current_field == 1) {
                    if (!input_result.empty()) { temp_address = input_result; is_valid = true; }
                    else error_msg = "Address cannot be empty!";
                }
                else if (current_field == 2) {
                    bool all_digits = true;
                    for (char c : input_result) if (!isdigit(c)) { all_digits = false; break; }
                    if (all_digits && input_result.length() == 10) { temp_phone = input_result; is_valid = true; }
                    else error_msg = "Phone must be exactly 10 digits!";
                }
                else if (current_field == 3) {
                    int d = 0; stringstream ss(input_result);
                    if (ss >> d && d > 0 && d <= 365) { temp_days = input_result; is_valid = true; }
                    else error_msg = "Days must be between 1 and 365!";
                }

                if (is_valid) {
                    fields[current_field].is_filled = true;
                    error_msg = "";
                    current_field++;
                    if (current_field == (int)fields.size()) step1_done = true;
                }
                redraw_step1 = true;
            } else {
                handleInputField(fields[current_field], ch);
                error_msg = "";
                redraw_step1 = true;
                cursor_visible = true;
                last_cursor_toggle = clock();
            }
        }
        delay(10);
    }

    new_booking.name = temp_name;
    new_booking.address = temp_address;
    new_booking.phone = temp_phone;
    stringstream ss_res(temp_days); ss_res >> new_booking.days;

    // =========================================
    // STEP 2: Room Selection with Multi-Select
    // =========================================
    // =========================================
    // STEP 2: Room Selection with Multi-Select
    // =========================================
    bool room_selected[3] = {false, false, false};
    string room_names[3] = {"Single", "Double", "Suite"};
    string full_room_names[3] = {"Single Room", "Double Room", "Suite Room"};
    
    bool room_selection_done = false;
    bool redraw_room = true;
    bool next_btn_hovered = false;

    while (!room_selection_done) {
        if (redraw_room) {
            drawBackground();
            
            int avail[3] = {countAvailableRooms("Single"), countAvailableRooms("Double"), countAvailableRooms("Suite")};
            
            settextstyle(DEFAULT_FONT, HORIZ_DIR, FONT_TITLE);
            setcolor(THEME_ACCENT);
            outtextxy(margin_x, max_y * 0.05, toBGIChar("--- Room Booking Form (Step 2 of 5) ---"));
            
            settextstyle(DEFAULT_FONT, HORIZ_DIR, FONT_BODY);
            setcolor(THEME_TEXT);
            outtextxy(margin_x, max_y * 0.13, toBGIChar("Select Room Types (Select multiple if needed):"));
            
            setcolor(THEME_LIGHT_GRAY);
            outtextxy(margin_x, max_y * 0.18, toBGIChar("(ESC to go Back, Enter to continue)"));
            
            int menu_y_start = max_y * 0.27;
            int menu_spacing = max_y * 0.10;
            int cb_size = 22;
            
            double prices[3] = {g_single_price, g_double_price, g_suite_price};
            for(int i=0; i<3; i++) {
                stringstream ss;
                ss << full_room_names[i] << " (Rs " << prices[i] << "/day) - " << avail[i] << " avail";
                drawCheckbox(margin_x, menu_y_start + i * menu_spacing, cb_size, room_selected[i], ss.str(), 0);
            }
            
            // NEXT button
            int next_btn_w = 150;
            int next_btn_h = 45;
            int next_btn_x = max_x - 120 - 30 - next_btn_w - 20; // Left of BACK
            int next_btn_y = max_y - next_btn_h - 30;
            
            bool any_selected = false;
            for(int i=0; i<3; i++) if(room_selected[i]) any_selected = true;
            
            // Hover effect for NEXT button (Red to Electric Green)
            drawButton(next_btn_x, next_btn_y, next_btn_w, next_btn_h, "NEXT >>", next_btn_hovered && any_selected);
            drawBackButton();
            
            flip();
            redraw_room = false;
        }

        int mx = mousex();
        int my = mousey();
        int next_btn_w = 150;
        int next_btn_h = 45;
        int next_btn_x = max_x - 120 - 30 - next_btn_w - 20;
        int next_btn_y = max_y - next_btn_h - 30;

        bool is_over_next = isMouseInRect(mx, my, next_btn_x, next_btn_y, next_btn_w, next_btn_h);
        if (is_over_next != next_btn_hovered) {
            next_btn_hovered = is_over_next;
            redraw_room = true;
        }

        if (ismouseclick(WM_LBUTTONDOWN)) {
            int mx_click, my_click;
            getmouseclick(WM_LBUTTONDOWN, mx_click, my_click);
            if (checkBackButtonClick(mx_click, my_click)) return;
            
            bool any_selected = false;
            for(int i=0; i<3; i++) if(room_selected[i]) any_selected = true;

            if (any_selected && is_over_next) {
                room_selection_done = true;
                continue;
            }
            
            int menu_y_start = max_y * 0.27;
            int menu_spacing = max_y * 0.10;
            int cb_size = 22;
            int avail[3] = {countAvailableRooms("Single"), countAvailableRooms("Double"), countAvailableRooms("Suite")};

            for(int i=0; i<3; i++) {
                if (isMouseInRect(mx_click, my_click, margin_x, menu_y_start + i * menu_spacing - 5, 550, cb_size + 10) && avail[i] > 0) {
                    room_selected[i] = !room_selected[i];
                    redraw_room = true;
                }
            }
        }
        
        if (kbhit()) {
            int ch = getch();
            if (ch == 27) return;
            bool any_selected = false;
            for(int i=0; i<3; i++) if(room_selected[i]) any_selected = true;
            if (ch == 13 && any_selected) { room_selection_done = true; continue; }
            if (ch >= '1' && ch <= '3') {
                int avail[3] = {countAvailableRooms("Single"), countAvailableRooms("Double"), countAvailableRooms("Suite")};
                if (avail[ch-'1'] > 0) {
                    room_selected[ch-'1'] = !room_selected[ch-'1'];
                    redraw_room = true;
                }
            }
        }
        delay(10);
    }
    
    // Assign rooms and build summary
    new_booking.room_types.clear();
    new_booking.assigned_room_numbers.clear();
    new_booking.room_type_str = "";
    
    for(int i=0; i<3; i++) {
        if(room_selected[i]) {
            int ridx = findAvailableRoom(room_names[i]);
            if(ridx != -1) {
                new_booking.room_types.push_back(full_room_names[i]);
                new_booking.assigned_room_numbers.push_back(g_rooms[ridx].room_number);
                if(!new_booking.room_type_str.empty()) new_booking.room_type_str += ", ";
                new_booking.room_type_str += full_room_names[i];
            }
        }
    }

    // =========================================
    // STEP 3: Meal Selection with Checkboxes
    // =========================================
    bool meal_selected[6] = {false, false, false, false, false, false};
    string meal_options[6] = {
        "Breakfast Only", "Lunch & Dinner", "Snacks & Light Meals",
        "Special Packages (Full Board)", "Room Service Access", "No Meal Plan"
    };
    double m_prices[6] = {g_meal_cost_per_day, g_meal_cost_per_day, g_meal_cost_per_day, g_meal_cost_per_day * 1.5, g_meal_cost_per_day, 0};
    
    bool meal_selection_done = false;
    bool redraw_meal = true;
    bool next_meal_hovered = false;

    while (!meal_selection_done) {
        if (redraw_meal) {
            drawBackground();
            
            settextstyle(DEFAULT_FONT, HORIZ_DIR, FONT_TITLE);
            setcolor(THEME_ACCENT);
            outtextxy(margin_x, max_y * 0.05, toBGIChar("--- Room Booking Form (Step 3 of 5) ---"));
            
            settextstyle(DEFAULT_FONT, HORIZ_DIR, FONT_BODY);
            setcolor(THEME_TEXT);
            outtextxy(margin_x, max_y * 0.12, toBGIChar("Select Meal Plans (Multiple allowed):"));
            
            int meal_y_start = max_y * 0.23;
            int meal_spacing = max_y * 0.08;
            int cb_size = 22;
            
            for (int i = 0; i < 6; i++) {
                stringstream ss;
                ss << meal_options[i] << (m_prices[i] > 0 ? " (Rs " + to_string((int)m_prices[i]) + "/day)" : "");
                drawCheckbox(margin_x, meal_y_start + i * meal_spacing, cb_size, meal_selected[i], ss.str(), 0);
            }
            
            int next_btn_w = 150;
            int next_btn_h = 45;
            int next_btn_x = max_x - 120 - 30 - next_btn_w - 20; // Left of BACK
            int next_btn_y = max_y - next_btn_h - 30;
            
            bool any_m = false;
            for(int i=0; i<6; i++) if(meal_selected[i]) any_m = true;
            
            drawButton(next_btn_x, next_btn_y, next_btn_w, next_btn_h, "NEXT >>", next_meal_hovered && any_m);
            drawBackButton();
            
            flip();
            redraw_meal = false;
        }

        int mx = mousex();
        int my = mousey();
        int next_btn_w = 150;
        int next_btn_h = 45;
        int next_btn_x = max_x - 120 - 30 - next_btn_w - 20;
        int next_btn_y = max_y - next_btn_h - 30;

        bool is_over_next = isMouseInRect(mx, my, next_btn_x, next_btn_y, next_btn_w, next_btn_h);
        if (is_over_next != next_meal_hovered) {
            next_meal_hovered = is_over_next;
            redraw_meal = true;
        }
        
        if (ismouseclick(WM_LBUTTONDOWN)) {
            int mx_click, my_click;
            getmouseclick(WM_LBUTTONDOWN, mx_click, my_click);
            if (checkBackButtonClick(mx_click, my_click)) return;
            
            bool any_m = false;
            for(int i=0; i<6; i++) if(meal_selected[i]) any_m = true;

            if (any_m && is_over_next) {
                meal_selection_done = true;
                continue;
            }
            
            int meal_y_start = max_y * 0.23;
            int meal_spacing = max_y * 0.08;
            int cb_size = 22;

            for (int i = 0; i < 6; i++) {
                if (isMouseInRect(mx_click, my_click, margin_x, meal_y_start + i * meal_spacing - 5, 550, cb_size + 10)) {
                    meal_selected[i] = !meal_selected[i];
                    redraw_meal = true;
                }
            }
        }
        
        if (kbhit()) {
            int ch = getch();
            if (ch == 27) return;
            bool any_m = false;
            for(int i=0; i<6; i++) if(meal_selected[i]) any_m = true;
            if (ch == 13 && any_m) { meal_selection_done = true; continue; }
            if (ch >= '1' && ch <= '6') {
                meal_selected[ch-'1'] = !meal_selected[ch-'1'];
                redraw_meal = true;
            }
        }
        delay(10);
    }
    
    new_booking.meal_plans.clear();
    new_booking.meal_str = "";
    for(int i=0; i<6; i++) {
        if(meal_selected[i]) {
            new_booking.meal_plans.push_back(meal_options[i]);
            if(!new_booking.meal_str.empty()) new_booking.meal_str += ", ";
            new_booking.meal_str += meal_options[i];
        }
    }


    // =========================================
    // STEP 4: Amenity Selection
    // =========================================
    if (!selectAmenities(new_booking)) {
        return;
    }

    // =========================================
    // Generate Random PIN and Complete Booking
    // =========================================
    new_booking.pin = generateRandomPIN();
    new_booking.total_cost = calculateCost(new_booking);
    
    // Mark room as booked
    // This part needs to be updated to handle multiple rooms if selected
    for(int target_room_num : new_booking.assigned_room_numbers) {
        for(size_t i = 0; i < g_rooms.size(); i++) {
            Room& current_room = g_rooms[i];
            if(current_room.room_number == target_room_num) {
                current_room.is_available = false;
                current_room.booked_by_pin = new_booking.pin;
                break;
            }
        }
    }
    
    g_bookings.push_back(new_booking);

    // =========================================
    // STEP 5: Final Confirmation
    // =========================================
    while(1) {
        drawBackground();
        settextstyle(DEFAULT_FONT, HORIZ_DIR, FONT_TITLE);
        setcolor(THEME_ACCENT);
        outtextxy(margin_x, max_y * 0.10, toBGIChar("--- Booking Successfully Confirmed! ---"));
        
        settextstyle(DEFAULT_FONT, HORIZ_DIR, FONT_BODY);
        setcolor(THEME_TEXT);
        outtextxy(margin_x, max_y * 0.22, toBGIChar("Thank you for choosing our hotel!"));
        
        stringstream ss_pin;
        ss_pin << "Your Security PIN: " << new_booking.pin;
        setcolor(THEME_ACCENT);
        outtextxy(margin_x, max_y * 0.32, toBGIChar(ss_pin.str()));
        
        setcolor(THEME_LIGHT_GRAY);
        outtextxy(margin_x, max_y * 0.42, toBGIChar("IMPORTANT: Save this PIN for future reference."));
        
        setcolor(THEME_TEXT);
        string am_sum = "Amenities: " + getAmenitiesString(new_booking);
        outtextxy(margin_x, max_y * 0.52, toBGIChar(am_sum));
        
        stringstream ss_total;
        ss_total << "Total Cost: Rs " << fixed << setprecision(2) << new_booking.total_cost;
        setcolor(THEME_TEXT); // Changed to THEME_TEXT as requested
        outtextxy(margin_x, max_y * 0.62, toBGIChar(ss_total.str()));
        
        int v_btn_w = 250;
        int v_btn_h = 45;
        int v_btn_x = max_x - 120 - 30 - v_btn_w - 20;
        int v_btn_y = max_y - v_btn_h - 30;
        drawButton(v_btn_x, v_btn_y, v_btn_w, v_btn_h, "VIEW FULL DETAILS", true);
        drawBackButton();

        flip();
        
        if (ismouseclick(WM_LBUTTONDOWN)) {
            int mx, my; getmouseclick(WM_LBUTTONDOWN, mx, my);
            if (checkBackButtonClick(mx, my)) break;
            if (isMouseInRect(mx, my, v_btn_x, v_btn_y, v_btn_w, v_btn_h)) break;
        }
        if (kbhit()) { getch(); break; }
        delay(10);
    }

    const Booking& created_booking = g_bookings.back();
    displayBookingDetails(created_booking, "--- Your Confirmed Booking Details ---");
}

// ============================================================
// MAIN FUNCTION
// ============================================================

int main() {
    
    initwindow(1366, 768, "Hotel Management System");

    // Load and cache background image
    readimagefile("hotel12.jpg", 0, 0, 1365, 767);
    long bg_size = imagesize(0, 0, 1365, 767);
    g_bg_buffer = malloc(bg_size);
    if (g_bg_buffer != NULL) {
        getimage(0, 0, 1365, 767, g_bg_buffer);
        
        // Bake darkening effect directly into buffer
        unsigned char pattern[8] = {0xAA, 0x55, 0xAA, 0x55, 0xAA, 0x55, 0xAA, 0x55};
        setfillpattern((char*)pattern, BLACK);
        bar(0, 0, 1365, 767); // Apply 50% dark pattern
        
        getimage(0, 0, 1365, 767, g_bg_buffer); // Recapture darkening
    }

    // Initialize rooms (loads from file if persistent)
    initializeRooms();
    loadBookings(); // Load bookings separately

    while (1) {
        int choice = getMainMenuChoice();
        
        // Debounce delay to prevent rapid switching / double clicks
        delay(200); 
        flushInput();
        
        if (choice == 1) {
            drawAvailableRooms();
        } 
        else if (choice == 2) {
            drawBookingForm();
            saveAll(); // Save after potential booking
        } 
        else if (choice == 3) {
            // Admin Settings
            if (authenticateUser()) {
                // Ensure inputs are flushed again before entering settings logic
                delay(300);
                flushInput();
                drawSettingsMenu();
                saveAll(); // Save after settings changes
                // Additional flush after returning from settings
                delay(300);
                flushInput();
            }
            // Flush after auth (successful or not) to prevent rapid switching
            delay(200);
            flushInput();
        }
        else if (choice == 4) {
            if (authenticateUser()) {
                delay(300);
                flushInput();
                manageBookingsView();
                // Additional flush after returning
                delay(300);
                flushInput();
            }
            // Flush after auth (successful or not) to prevent rapid switching
            delay(200);
            flushInput();
        }
        else if (choice == 5) {
            viewAllBookings(); 
        }
        else if (choice == 6) {
            if (authenticateUser()) {
                delay(300);
                flushInput();
                manageBookingsDelete();
                saveAll(); // Save after deletion
                // Additional flush after returning
                delay(300);
                flushInput();
            }
            // Flush after auth (successful or not) to prevent rapid switching
            delay(200);
            flushInput();
        }
        else if (choice == 7) {
            saveAll(); // Save all data before exiting
            break;
        }
    }
    
    closegraph();
    return 0;
}
