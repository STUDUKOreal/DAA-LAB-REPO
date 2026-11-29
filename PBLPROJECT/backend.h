#ifndef BACKEND_H
#define BACKEND_H

#include <vector>
#include <string>
#include <ctime>
using namespace std;

class Book {
private:
    int bookID;
    string title;
    string author;
    bool isIssued;
    string issuerName;
    string issuerSapID;
    time_t issueTime;
public:
    Book(int id, string t, string a, bool issued = false, string issuer = "", string sapID = "", time_t issuedAt = 0);
    int getBookID();
    string getTitle();
    string getAuthor();
    bool getIsIssued();
    void setIsIssued(bool status);
    string getIssuerName();
    string getIssuerSapID();
    time_t getIssueTime();
    void setIssuerName(string name);
    void setIssuerSapID(string sapID);
    void setIssueTime(time_t time);
    void clearIssueDetails();
    void displayBook();
};

vector<Book> loadBooksFromCSV(string filename);
void saveBooksToCSV(vector<Book>& books, string filename);
int linearSearch(vector<Book>& books, int targetID);
int binarySearch(vector<Book>& books, int targetID);
int partition(vector<Book>& books, int low, int high);
void quickSort(vector<Book>& books, int low, int high);
void merge(vector<Book>& books, int left, int mid, int right);
void mergeSort(vector<Book>& books, int left, int right);
void bubbleSort(vector<Book>& books);
void issueBook(vector<Book>& books, string filename);
void returnBook(vector<Book>& books, string filename);
void displayBooks(vector<Book>& books);
void displayAvailableBooks(vector<Book>& books);
void displayIssuedBooks(vector<Book>& books);

string toLower(string text);
vector<string> splitWords(string text);
int matchScore(string bookName, string searchText);
double calculateFine(Book& book, int allowedMinutes, double finePerMinute);

#endif
