#include "backend.h"
#include <iostream>
#include <fstream>
#include <sstream>
#include <cctype>
#include <ctime>
using namespace std;

Book::Book(int id, string t, string a, bool issued, string issuer, string sapID, time_t issuedAt) {
    bookID = id;
    title = t;
    author = a;
    isIssued = issued;
    issuerName = issuer;
    issuerSapID = sapID;
    issueTime = issuedAt;
}

int Book::getBookID() {
    return bookID;
}

string Book::getTitle() {
    return title;
}

string Book::getAuthor() {
    return author;
}

bool Book::getIsIssued() {
    return isIssued;
}

void Book::setIsIssued(bool status) {
    isIssued = status;
}

string Book::getIssuerName() { return issuerName; }
string Book::getIssuerSapID() { return issuerSapID; }
time_t Book::getIssueTime() { return issueTime; }
void Book::setIssuerName(string name) { issuerName = name; }
void Book::setIssuerSapID(string sapID) { issuerSapID = sapID; }
void Book::setIssueTime(time_t time) { issueTime = time; }
void Book::clearIssueDetails() {
    issuerName = "";
    issuerSapID = "";
    issueTime = 0;
}

void Book::displayBook() {
    cout << "ID: " << bookID << "\n"
         << "Title: " << title << "\n"
         << "Author: " << author << "\n"
         << "Status: " << (isIssued ? "Issued" : "Available") << endl;
}

vector<Book> loadBooksFromCSV(string filename) {
    vector<Book> books;
    ifstream file(filename);
    if (!file.is_open()) {
        cout << "Could not open " << filename << endl;
        return books;
    }
    string line;
    getline(file, line);
    while (getline(file, line)) {
        if (line.empty()) continue;
        stringstream ss(line);
        string id, title, author, status, issuer, sapID, issueTimeDisplay, issueTimestamp;
        getline(ss, id, ',');
        getline(ss, title, ',');
        getline(ss, author, ',');
        getline(ss, status, ',');
        getline(ss, issuer, ',');
        getline(ss, sapID, ',');
        getline(ss, issueTimeDisplay, ',');
        getline(ss, issueTimestamp);

        bool issued = (status == "Issued");
        time_t issuedAt = 0;

        if (issuer == "---") issuer = "";
        if (sapID == "---") sapID = "";

        // New CSV uses the final column for the internal Unix timestamp.
        // Old CSV files that stored the timestamp in column 7 still work too.
        if (!issueTimestamp.empty() && issueTimestamp != "---") {
            issuedAt = (time_t)stoll(issueTimestamp);
        }
        else if (!issueTimeDisplay.empty() && issueTimeDisplay != "---") {
            bool onlyNumbers = true;
            for (int i = 0; i < issueTimeDisplay.length(); i++) {
                if (!isdigit(issueTimeDisplay[i])) onlyNumbers = false;
            }
            if (onlyNumbers) issuedAt = (time_t)stoll(issueTimeDisplay);
        }

        books.push_back(Book(stoi(id), title, author, issued, issuer, sapID, issuedAt));
    }
    file.close();
    return books;
}

void saveBooksToCSV(vector<Book>& books, string filename) {
    ofstream file(filename);
    if (!file.is_open()) {
        cout << "Could not update CSV file!\n";
        return;
    }
    file << "Book ID,Title,Author,Status,Issuer Name,SAP ID,Issue Time,Issue Timestamp\n";
    for (int i = 0; i < books.size(); i++) {
        string issuer = "---";
        string sapID = "---";
        string issueTimeText = "---";
        string timestampText = "---";

        if (books[i].getIsIssued() && books[i].getIssueTime() != 0) {
            issuer = books[i].getIssuerName();
            sapID = books[i].getIssuerSapID();

            time_t issuedAt = books[i].getIssueTime();
            tm* local = localtime(&issuedAt);
            char buffer[30];
            strftime(buffer, sizeof(buffer), "%d-%m-%Y %H:%M:%S", local);
            issueTimeText = buffer;
            timestampText = to_string((long long)issuedAt);
        }

        file << books[i].getBookID() << ","
             << books[i].getTitle() << ","
             << books[i].getAuthor() << ","
             << (books[i].getIsIssued() ? "Issued" : "Available") << ","
             << issuer << ","
             << sapID << ","
             << issueTimeText << ","
             << timestampText << "\n";
    }
    file.close();
}

int linearSearch(vector<Book>& books, int targetID) {
    for (int i = 0; i < books.size(); i++) {
        if (books[i].getBookID() == targetID) return i;
    }
    return -1;
}

int binarySearch(vector<Book>& books, int targetID) {
    int low = 0;
    int high = books.size() - 1;
    while (low <= high) {
        int mid = low + (high - low) / 2;
        if (books[mid].getBookID() == targetID) return mid;
        else if (books[mid].getBookID() < targetID) low = mid + 1;
        else high = mid - 1;
    }
    return -1;
}

int partition(vector<Book>& books, int low, int high) {
    int pivot = books[high].getBookID();
    int i = low - 1;
    for (int j = low; j < high; j++) {
        if (books[j].getBookID() < pivot) {
            i++;
            Book temp = books[i];
            books[i] = books[j];
            books[j] = temp;
        }
    }
    Book temp = books[i + 1];
    books[i + 1] = books[high];
    books[high] = temp;
    return i + 1;
}

void quickSort(vector<Book>& books, int low, int high) {
    if (low < high) {
        int pivot = partition(books, low, high);
        quickSort(books, low, pivot - 1);
        quickSort(books, pivot + 1, high);
    }
}

void merge(vector<Book>& books, int left, int mid, int right) {
    vector<Book> temp;
    int i = left;
    int j = mid + 1;
    while (i <= mid && j <= right) {
        if (books[i].getBookID() <= books[j].getBookID()) temp.push_back(books[i++]);
        else temp.push_back(books[j++]);
    }
    while (i <= mid) temp.push_back(books[i++]);
    while (j <= right) temp.push_back(books[j++]);
    for (int k = 0; k < temp.size(); k++) books[left + k] = temp[k];
}

void mergeSort(vector<Book>& books, int left, int right) {
    if (left >= right) return;
    int mid = left + (right - left) / 2;
    mergeSort(books, left, mid);
    mergeSort(books, mid + 1, right);
    merge(books, left, mid, right);
}

void bubbleSort(vector<Book>& books) {
    int n = books.size();
    for (int i = 0; i < n - 1; i++) {
        for (int j = 0; j < n - i - 1; j++) {
            if (books[j].getBookID() > books[j + 1].getBookID()) {
                Book temp = books[j];
                books[j] = books[j + 1];
                books[j + 1] = temp;
            }
        }
    }
}

void issueBook(vector<Book>& books, string filename) {
    int id;
    cout << "Enter Book ID to issue: ";
    cin >> id;
    for (int i = 0; i < books.size(); i++) {
        if (books[i].getBookID() == id) {
            if (books[i].getIsIssued()) cout << "Book is already issued!\n";
            else {
                books[i].setIsIssued(true);
                saveBooksToCSV(books, filename);
                cout << "Book issued successfully!\n";
            }
            return;
        }
    }
    cout << "Book not found!\n";
}

void returnBook(vector<Book>& books, string filename) {
    int id;
    cout << "Enter Book ID to return: ";
    cin >> id;
    for (int i = 0; i < books.size(); i++) {
        if (books[i].getBookID() == id) {
            if (books[i].getIsIssued()) {
                books[i].setIsIssued(false);
                saveBooksToCSV(books, filename);
                cout << "Book returned successfully!\n";
            } else cout << "Book is already available!\n";
            return;
        }
    }
    cout << "Book not found!\n";
}

void displayBooks(vector<Book>& books) {
    cout << "\n===== ALL BOOKS =====\n";
    for (int i = 0; i < books.size(); i++) {
        books[i].displayBook();
        cout << "-------------------\n";
    }
}

void displayAvailableBooks(vector<Book>& books) {
    cout << "\n===== AVAILABLE BOOKS =====\n";
    for (int i = 0; i < books.size(); i++) {
        if (books[i].getIsIssued() == false) {
            books[i].displayBook();
            cout << "-------------------\n";
        }
    }
}

void displayIssuedBooks(vector<Book>& books) {
    cout << "\n===== ISSUED BOOKS =====\n";
    for (int i = 0; i < books.size(); i++) {
        if (books[i].getIsIssued() == true) {
            books[i].displayBook();
            cout << "-------------------\n";
        }
    }
}

string toLower(string text) {
    for (int i = 0; i < text.length(); i++) {
        text[i] = tolower(text[i]);
    }
    return text;
}

vector<string> splitWords(string text) {
    vector<string> words;
    string word;
    stringstream ss(text);
    while (ss >> word) {
        words.push_back(word);
    }
    return words;
}

int matchScore(string bookName, string searchText) {
    bookName = toLower(bookName);
    searchText = toLower(searchText);
    vector<string> bookWords = splitWords(bookName);
    vector<string> searchWords = splitWords(searchText);
    int score = 0;
    for (int i = 0; i < searchWords.size(); i++) {
        for (int j = 0; j < bookWords.size(); j++) {
            if (searchWords[i] == bookWords[j]) {
                score = score + 20;
                break;
            } else if (bookWords[j].find(searchWords[i]) == 0) {
                score = score + 10;
                break;
            }
        }
    }
    return score;
}

double calculateFine(Book& book, int allowedMinutes, double finePerMinute) {
    if (!book.getIsIssued() || book.getIssueTime() == 0) return 0;
    time_t currentTime = time(0);
    double seconds = difftime(currentTime, book.getIssueTime());
    int minutes = (int)(seconds / 60);
    if (minutes > allowedMinutes) {
        int lateMinutes = minutes - allowedMinutes;
        return lateMinutes * finePerMinute;
    }
    return 0;
}
