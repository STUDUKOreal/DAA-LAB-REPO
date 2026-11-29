#define _WIN32_IE 0x0500
#include <windows.h>
#include <chrono>
#include <cstring>
#include <algorithm>
#include <commdlg.h>
#include <commctrl.h>
#include "backend.h"
using namespace std;

string filename = "";
vector<Book> books;
HWND bookIDBox, searchTitleBox, issuerNameBox, issuerSapBox, allowedTimeBox, fineRateBox, linearRadio, binaryRadio, bubbleRadio, mergeRadio, quickRadio;
HWND resultID, resultTitle, resultAuthor, resultStatus, searchTimeLabel, sortTimeLabel, bookList, titleLabel, csvPathBox;

#define ID_SEARCH 101
#define ID_ISSUE 102
#define ID_RETURN 103
#define ID_ALL 104
#define ID_AVAILABLE 105
#define ID_ISSUED 106
#define ID_LINEAR 201
#define ID_BINARY 202
#define ID_BUBBLE 301
#define ID_MERGE 302
#define ID_QUICK 303
#define ID_SHOW_FINE 107
#define ID_TITLE_SEARCH 401
#define ID_BROWSE_CSV 402

void setText(HWND control, string text) {
    SetWindowTextA(control, text.c_str());
}

void enableSorting(bool enable) {
    EnableWindow(bubbleRadio, enable);
    EnableWindow(mergeRadio, enable);
    EnableWindow(quickRadio, enable);
}

int getBookIDFromBox() {
    char text[50];
    GetWindowTextA(bookIDBox, text, 50);
    if (strlen(text) == 0) return -1;
    return atoi(text);
}

void showBook(Book& book) {
    setText(resultID, "Book ID: " + to_string(book.getBookID()));
    setText(resultTitle, "Title: " + book.getTitle());
    setText(resultAuthor, "Author: " + book.getAuthor());
    setText(resultStatus, "Status: " + string(book.getIsIssued() ? "Issued" : "Available"));
}

string formatIssueTime(time_t issueTime) {
    if (issueTime == 0) return "---";

    tm* timeInfo = localtime(&issueTime);
    if (timeInfo == NULL) return "---";

    char buffer[30];
    strftime(buffer, sizeof(buffer), "%d-%m-%Y %H:%M:%S", timeInfo);
    return string(buffer);
}

void clearList() {
    ListView_DeleteAllItems(bookList);
}

void addBookToList(Book& book) {
    int row = ListView_GetItemCount(bookList);

    string id = to_string(book.getBookID());
    string status = book.getIsIssued() ? "Issued" : "Available";
    string issuer = book.getIsIssued() ? book.getIssuerName() : "---";
    string sapID = book.getIsIssued() ? book.getIssuerSapID() : "---";
    string issueTime = book.getIsIssued() ? formatIssueTime(book.getIssueTime()) : "---";

    LVITEMA item = {};
    item.mask = LVIF_TEXT;
    item.iItem = row;
    item.iSubItem = 0;
    item.pszText = (LPSTR)id.c_str();
    ListView_InsertItem(bookList, &item);

    ListView_SetItemText(bookList, row, 1, (LPSTR)book.getTitle().c_str());
    ListView_SetItemText(bookList, row, 2, (LPSTR)book.getAuthor().c_str());
    ListView_SetItemText(bookList, row, 3, (LPSTR)status.c_str());
    ListView_SetItemText(bookList, row, 4, (LPSTR)issuer.c_str());
    ListView_SetItemText(bookList, row, 5, (LPSTR)sapID.c_str());
    ListView_SetItemText(bookList, row, 6, (LPSTR)issueTime.c_str());
}

void displayAllGUI() {
    clearList();
    for (int i = 0; i < books.size(); i++) addBookToList(books[i]);
}

void displayAvailableGUI() {
    clearList();
    for (int i = 0; i < books.size(); i++) {
        if (books[i].getIsIssued() == false) addBookToList(books[i]);
    }
}

void displayIssuedGUI() {
    clearList();
    for (int i = 0; i < books.size(); i++) {
        if (books[i].getIsIssued() == true) addBookToList(books[i]);
    }
}

string getTextFromBox(HWND box) {
    char text[200];
    GetWindowTextA(box, text, 200);
    return string(text);
}

void liveTitleSearch() {
    string searchText = getTextFromBox(searchTitleBox);
    if (searchText.empty()) {
        displayAllGUI();
        return;
    }

    vector<int> indexes;
    vector<int> scores;
    for (int i = 0; i < books.size(); i++) {
        int score = matchScore(books[i].getTitle(), searchText);
        if (score > 0) {
            indexes.push_back(i);
            scores.push_back(score);
        }
    }

    for (int i = 0; i < scores.size(); i++) {
        for (int j = i + 1; j < scores.size(); j++) {
            if (scores[j] > scores[i]) {
                int tempScore = scores[i];
                scores[i] = scores[j];
                scores[j] = tempScore;
                int tempIndex = indexes[i];
                indexes[i] = indexes[j];
                indexes[j] = tempIndex;
            }
        }
    }

    clearList();
    for (int i = 0; i < indexes.size(); i++) {
        addBookToList(books[indexes[i]]);
    }
}

void searchBookGUI(HWND hwnd) {
    int targetID = getBookIDFromBox();
    if (targetID == -1) {
        MessageBoxA(hwnd, "Enter a Book ID.", "Error", MB_OK);
        return;
    }
    int result = -1;
    if (SendMessage(linearRadio, BM_GETCHECK, 0, 0) == BST_CHECKED) {
        auto start = chrono::high_resolution_clock::now();
        for (int i = 0; i < 100000; i++) result = linearSearch(books, targetID);
        auto end = chrono::high_resolution_clock::now();
        auto searchTime = chrono::duration_cast<chrono::nanoseconds>(end - start);
        setText(searchTimeLabel, "Linear Search Time: " + to_string(searchTime.count()) + " nanoseconds");
        setText(sortTimeLabel, "Sorting Time: Not required");
        if (result != -1) showBook(books[result]);
    } else {
        vector<Book> sortedBooks = books;
        auto sortStart = chrono::high_resolution_clock::now();
        if (SendMessage(bubbleRadio, BM_GETCHECK, 0, 0) == BST_CHECKED) bubbleSort(sortedBooks);
        else if (SendMessage(mergeRadio, BM_GETCHECK, 0, 0) == BST_CHECKED) mergeSort(sortedBooks, 0, sortedBooks.size() - 1);
        else quickSort(sortedBooks, 0, sortedBooks.size() - 1);
        auto sortEnd = chrono::high_resolution_clock::now();
        auto sortTime = chrono::duration_cast<chrono::nanoseconds>(sortEnd - sortStart);
        auto searchStart = chrono::high_resolution_clock::now();
        for (int i = 0; i < 100000; i++) result = binarySearch(sortedBooks, targetID);
        auto searchEnd = chrono::high_resolution_clock::now();
        auto searchTime = chrono::duration_cast<chrono::nanoseconds>(searchEnd - searchStart);
        setText(sortTimeLabel, "Sorting Time: " + to_string(sortTime.count()) + " nanoseconds");
        setText(searchTimeLabel, "Binary Search Time: " + to_string(searchTime.count()) + " nanoseconds");
        if (result != -1) showBook(sortedBooks[result]);
    }
    if (result == -1) MessageBoxA(hwnd, "Book not found.", "Search", MB_OK);
}

void issueBookGUI(HWND hwnd) {
    if (filename.empty()) {
        MessageBoxA(hwnd, "Select a CSV file first.", "CSV File", MB_OK);
        return;
    }
    int id = getBookIDFromBox();
    if (id == -1) {
        MessageBoxA(hwnd, "Enter a Book ID.", "Error", MB_OK);
        return;
    }
    int index = linearSearch(books, id);
    if (index == -1) {
        MessageBoxA(hwnd, "Book not found.", "Issue Book", MB_OK);
        return;
    }
    if (books[index].getIsIssued()) {
        MessageBoxA(hwnd, "Book is already issued.", "Issue Book", MB_OK);
        return;
    }

    string name = getTextFromBox(issuerNameBox);
    string sapID = getTextFromBox(issuerSapBox);
    if (name.empty() || sapID.empty()) {
        MessageBoxA(hwnd, "Enter issuer name and SAP ID.", "Issue Book", MB_OK);
        return;
    }

    books[index].setIsIssued(true);
    books[index].setIssuerName(name);
    books[index].setIssuerSapID(sapID);
    books[index].setIssueTime(time(0));
    saveBooksToCSV(books, filename);
    showBook(books[index]);
    displayAllGUI();
    MessageBoxA(hwnd, "Book issued successfully.", "Issue Book", MB_OK);
}

void returnBookGUI(HWND hwnd) {
    if (filename.empty()) {
        MessageBoxA(hwnd, "Select a CSV file first.", "CSV File", MB_OK);
        return;
    }
    int id = getBookIDFromBox();
    if (id == -1) {
        MessageBoxA(hwnd, "Enter a Book ID.", "Error", MB_OK);
        return;
    }
    int index = linearSearch(books, id);
    if (index == -1) {
        MessageBoxA(hwnd, "Book not found.", "Return Book", MB_OK);
        return;
    }
    if (!books[index].getIsIssued()) {
        MessageBoxA(hwnd, "Book is already available.", "Return Book", MB_OK);
        return;
    }
    books[index].setIsIssued(false);
    books[index].clearIssueDetails();
    saveBooksToCSV(books, filename);
    showBook(books[index]);
    displayAllGUI();
    MessageBoxA(hwnd, "Book returned successfully.", "Return Book", MB_OK);
}

void showFineGUI(HWND hwnd) {
    int id = getBookIDFromBox();
    if (id == -1) {
        MessageBoxA(hwnd, "Enter a Book ID.", "Show Fine", MB_OK);
        return;
    }
    int index = linearSearch(books, id);
    if (index == -1) {
        MessageBoxA(hwnd, "Book not found.", "Show Fine", MB_OK);
        return;
    }
    if (!books[index].getIsIssued()) {
        MessageBoxA(hwnd, "This book is not currently issued.", "Show Fine", MB_OK);
        return;
    }

    int allowedMinutes = atoi(getTextFromBox(allowedTimeBox).c_str());
    double finePerMinute = atof(getTextFromBox(fineRateBox).c_str());
    if (allowedMinutes < 0 || finePerMinute < 0) {
        MessageBoxA(hwnd, "Enter valid fine settings.", "Show Fine", MB_OK);
        return;
    }

    double fine = calculateFine(books[index], allowedMinutes, finePerMinute);
    string message = "Student: " + books[index].getIssuerName() +
                     "\nSAP ID: " + books[index].getIssuerSapID() +
                     "\nCurrent Fine: Rs. " + to_string(fine);
    MessageBoxA(hwnd, message.c_str(), "Current Fine", MB_OK);
}

void chooseCSVFile(HWND hwnd) {
    char filePath[MAX_PATH] = "";

    OPENFILENAMEA fileDialog = {};
    fileDialog.lStructSize = sizeof(fileDialog);
    fileDialog.hwndOwner = hwnd;
    fileDialog.lpstrFilter = "CSV Files (*.csv)\0*.csv\0All Files (*.*)\0*.*\0";
    fileDialog.lpstrFile = filePath;
    fileDialog.nMaxFile = MAX_PATH;
    fileDialog.Flags = OFN_FILEMUSTEXIST | OFN_PATHMUSTEXIST;

    if (GetOpenFileNameA(&fileDialog)) {
        filename = filePath;
        setText(csvPathBox, filename);

        books = loadBooksFromCSV(filename);

        if (books.empty()) {
            MessageBoxA(hwnd, "Could not load books from this CSV.", "CSV Error", MB_OK | MB_ICONERROR);
            return;
        }

        displayAllGUI();
        MessageBoxA(hwnd, "CSV loaded successfully.", "CSV File", MB_OK);
    }
}

LRESULT CALLBACK WindowProcedure(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam) {
    switch (msg) {
    case WM_CREATE: {
        titleLabel = CreateWindowA("STATIC", "LIBRARY MANAGEMENT SYSTEM", WS_VISIBLE | WS_CHILD | SS_CENTER, 330, 20, 400, 30, hwnd, NULL, NULL, NULL);

        CreateWindowA("STATIC", "CSV File:", WS_VISIBLE | WS_CHILD, 40, 55, 70, 25, hwnd, NULL, NULL, NULL);
        csvPathBox = CreateWindowA("EDIT", "No CSV selected", WS_VISIBLE | WS_CHILD | WS_BORDER | ES_READONLY, 110, 50, 750, 28, hwnd, NULL, NULL, NULL);
        CreateWindowA("BUTTON", "Browse", WS_VISIBLE | WS_CHILD, 875, 50, 125, 28, hwnd, (HMENU)ID_BROWSE_CSV, NULL, NULL);

        // LEFT SIDE - original ID search and algorithms
        CreateWindowA("STATIC", "Book ID:", WS_VISIBLE | WS_CHILD, 40, 100, 80, 25, hwnd, NULL, NULL, NULL);
        bookIDBox = CreateWindowA("EDIT", "", WS_VISIBLE | WS_CHILD | WS_BORDER | ES_NUMBER, 120, 95, 180, 30, hwnd, NULL, NULL, NULL);

        CreateWindowA("STATIC", "Searching Algorithm", WS_VISIBLE | WS_CHILD, 40, 145, 180, 25, hwnd, NULL, NULL, NULL);
        linearRadio = CreateWindowA("BUTTON", "Linear Search", WS_VISIBLE | WS_CHILD | BS_AUTORADIOBUTTON | WS_GROUP, 40, 175, 140, 25, hwnd, (HMENU)ID_LINEAR, NULL, NULL);
        binaryRadio = CreateWindowA("BUTTON", "Binary Search", WS_VISIBLE | WS_CHILD | BS_AUTORADIOBUTTON, 190, 175, 140, 25, hwnd, (HMENU)ID_BINARY, NULL, NULL);
        SendMessage(linearRadio, BM_SETCHECK, BST_CHECKED, 0);

        CreateWindowA("STATIC", "Sorting Algorithm", WS_VISIBLE | WS_CHILD, 40, 215, 180, 25, hwnd, NULL, NULL, NULL);
        bubbleRadio = CreateWindowA("BUTTON", "Bubble Sort", WS_VISIBLE | WS_CHILD | BS_AUTORADIOBUTTON | WS_GROUP, 40, 245, 120, 25, hwnd, (HMENU)ID_BUBBLE, NULL, NULL);
        mergeRadio = CreateWindowA("BUTTON", "Merge Sort", WS_VISIBLE | WS_CHILD | BS_AUTORADIOBUTTON, 170, 245, 120, 25, hwnd, (HMENU)ID_MERGE, NULL, NULL);
        quickRadio = CreateWindowA("BUTTON", "Quick Sort", WS_VISIBLE | WS_CHILD | BS_AUTORADIOBUTTON, 300, 245, 120, 25, hwnd, (HMENU)ID_QUICK, NULL, NULL);
        SendMessage(quickRadio, BM_SETCHECK, BST_CHECKED, 0);
        enableSorting(false);

        CreateWindowA("BUTTON", "Search Book", WS_VISIBLE | WS_CHILD, 40, 290, 150, 35, hwnd, (HMENU)ID_SEARCH, NULL, NULL);
        CreateWindowA("BUTTON", "Issue Book", WS_VISIBLE | WS_CHILD, 200, 290, 130, 35, hwnd, (HMENU)ID_ISSUE, NULL, NULL);
        CreateWindowA("BUTTON", "Return Book", WS_VISIBLE | WS_CHILD, 340, 290, 130, 35, hwnd, (HMENU)ID_RETURN, NULL, NULL);

        CreateWindowA("BUTTON", "All Books", WS_VISIBLE | WS_CHILD, 40, 355, 150, 35, hwnd, (HMENU)ID_ALL, NULL, NULL);
        CreateWindowA("BUTTON", "Available Books", WS_VISIBLE | WS_CHILD, 200, 355, 170, 35, hwnd, (HMENU)ID_AVAILABLE, NULL, NULL);
        CreateWindowA("BUTTON", "Issued Books", WS_VISIBLE | WS_CHILD, 380, 355, 150, 35, hwnd, (HMENU)ID_ISSUED, NULL, NULL);

        // RIGHT SIDE - issuer, fine and title search
        CreateWindowA("STATIC", "Issuer Name:", WS_VISIBLE | WS_CHILD, 600, 100, 100, 25, hwnd, NULL, NULL, NULL);
        issuerNameBox = CreateWindowA("EDIT", "", WS_VISIBLE | WS_CHILD | WS_BORDER, 700, 95, 300, 25, hwnd, NULL, NULL, NULL);

        CreateWindowA("STATIC", "SAP ID:", WS_VISIBLE | WS_CHILD, 600, 135, 80, 25, hwnd, NULL, NULL, NULL);
        issuerSapBox = CreateWindowA("EDIT", "", WS_VISIBLE | WS_CHILD | WS_BORDER, 700, 130, 300, 25, hwnd, NULL, NULL, NULL);

        CreateWindowA("STATIC", "Allowed min:", WS_VISIBLE | WS_CHILD, 600, 170, 95, 25, hwnd, NULL, NULL, NULL);
        allowedTimeBox = CreateWindowA("EDIT", "5", WS_VISIBLE | WS_CHILD | WS_BORDER | ES_NUMBER, 700, 165, 80, 25, hwnd, NULL, NULL, NULL);
        CreateWindowA("STATIC", "Fine Rs/min:", WS_VISIBLE | WS_CHILD, 800, 170, 100, 25, hwnd, NULL, NULL, NULL);
        fineRateBox = CreateWindowA("EDIT", "1", WS_VISIBLE | WS_CHILD | WS_BORDER, 905, 165, 95, 25, hwnd, NULL, NULL, NULL);

        CreateWindowA("BUTTON", "Show Fine", WS_VISIBLE | WS_CHILD, 600, 205, 140, 35, hwnd, (HMENU)ID_SHOW_FINE, NULL, NULL);

        CreateWindowA("STATIC", "Search by Title:", WS_VISIBLE | WS_CHILD, 600, 255, 110, 25, hwnd, NULL, NULL, NULL);
        searchTitleBox = CreateWindowA("EDIT", "", WS_VISIBLE | WS_CHILD | WS_BORDER, 710, 250, 290, 30, hwnd, (HMENU)ID_TITLE_SEARCH, NULL, NULL);

        // Book details / timing - kept separate from the new controls
        resultID = CreateWindowA("STATIC", "Book ID:", WS_VISIBLE | WS_CHILD, 600, 305, 400, 25, hwnd, NULL, NULL, NULL);
        resultTitle = CreateWindowA("STATIC", "Title:", WS_VISIBLE | WS_CHILD, 600, 335, 400, 25, hwnd, NULL, NULL, NULL);
        resultAuthor = CreateWindowA("STATIC", "Author:", WS_VISIBLE | WS_CHILD, 600, 365, 400, 25, hwnd, NULL, NULL, NULL);
        resultStatus = CreateWindowA("STATIC", "Status:", WS_VISIBLE | WS_CHILD, 600, 395, 400, 25, hwnd, NULL, NULL, NULL);
        searchTimeLabel = CreateWindowA("STATIC", "Search Time:", WS_VISIBLE | WS_CHILD, 600, 425, 400, 25, hwnd, NULL, NULL, NULL);
        sortTimeLabel = CreateWindowA("STATIC", "Sorting Time:", WS_VISIBLE | WS_CHILD, 600, 455, 400, 25, hwnd, NULL, NULL, NULL);

        bookList = CreateWindowA(WC_LISTVIEWA, "", WS_VISIBLE | WS_CHILD | WS_BORDER | LVS_REPORT | LVS_SINGLESEL, 40, 510, 960, 290, hwnd, NULL, GetModuleHandle(NULL), NULL);
        ListView_SetExtendedListViewStyle(bookList, LVS_EX_FULLROWSELECT | LVS_EX_GRIDLINES);

        LVCOLUMNA column = {};
        column.mask = LVCF_TEXT | LVCF_WIDTH | LVCF_SUBITEM;

        column.pszText = (LPSTR)"ID";
        column.cx = 45;
        ListView_InsertColumn(bookList, 0, &column);

        column.pszText = (LPSTR)"Book Title";
        column.cx = 220;
        ListView_InsertColumn(bookList, 1, &column);

        column.pszText = (LPSTR)"Author";
        column.cx = 170;
        ListView_InsertColumn(bookList, 2, &column);

        column.pszText = (LPSTR)"Status";
        column.cx = 85;
        ListView_InsertColumn(bookList, 3, &column);

        column.pszText = (LPSTR)"Issuer Name";
        column.cx = 130;
        ListView_InsertColumn(bookList, 4, &column);

        column.pszText = (LPSTR)"SAP ID";
        column.cx = 105;
        ListView_InsertColumn(bookList, 5, &column);

        column.pszText = (LPSTR)"Issue Time";
        column.cx = 170;
        ListView_InsertColumn(bookList, 6, &column);

        displayAllGUI();
        break;
    }

    case WM_COMMAND:
        switch (LOWORD(wParam)) {
        case ID_LINEAR:
            if (HIWORD(wParam) == BN_CLICKED) {
                SendMessage(linearRadio, BM_SETCHECK, BST_CHECKED, 0);
                SendMessage(binaryRadio, BM_SETCHECK, BST_UNCHECKED, 0);
                enableSorting(false);
                setText(sortTimeLabel, "Sorting Time: Not required");
            }
            break;
        case ID_BINARY:
            if (HIWORD(wParam) == BN_CLICKED) {
                SendMessage(binaryRadio, BM_SETCHECK, BST_CHECKED, 0);
                SendMessage(linearRadio, BM_SETCHECK, BST_UNCHECKED, 0);
                enableSorting(true);
            }
            break;
        case ID_BROWSE_CSV:
            if (HIWORD(wParam) == BN_CLICKED) chooseCSVFile(hwnd);
            break;
        case ID_TITLE_SEARCH:
            if (HIWORD(wParam) == EN_CHANGE) liveTitleSearch();
            break;
        case ID_SHOW_FINE: showFineGUI(hwnd); break;
        case ID_SEARCH: searchBookGUI(hwnd); break;
        case ID_ISSUE: issueBookGUI(hwnd); break;
        case ID_RETURN: returnBookGUI(hwnd); break;
        case ID_ALL: displayAllGUI(); break;
        case ID_AVAILABLE: displayAvailableGUI(); break;
        case ID_ISSUED: displayIssuedGUI(); break;
        }
        break;

    case WM_DESTROY:
        PostQuitMessage(0);
        break;

    default:
        return DefWindowProcA(hwnd, msg, wParam, lParam);
    }
    return 0;
}

int main() {
    InitCommonControls();

    HINSTANCE hInstance = GetModuleHandle(NULL);
    const char CLASS_NAME[] = "LibraryManagementWindow";
    WNDCLASSA wc = {};
    wc.lpfnWndProc = WindowProcedure;
    wc.hInstance = hInstance;
    wc.lpszClassName = CLASS_NAME;
    wc.hCursor = LoadCursor(NULL, IDC_ARROW);
    wc.hbrBackground = (HBRUSH)(COLOR_WINDOW + 1);
    RegisterClassA(&wc);
    HWND hwnd = CreateWindowExA(0, CLASS_NAME, "Library Management System", WS_OVERLAPPEDWINDOW, CW_USEDEFAULT, CW_USEDEFAULT, 1060, 850, NULL, NULL, hInstance, NULL);
    if (hwnd == NULL) return 0;
    ShowWindow(hwnd, SW_SHOW);
    UpdateWindow(hwnd);
    MSG msg = {};
    while (GetMessage(&msg, NULL, 0, 0)) {
        TranslateMessage(&msg);
        DispatchMessage(&msg);
    }
    return 0;
}
