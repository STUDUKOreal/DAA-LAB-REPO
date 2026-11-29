#include <iostream>
#include <vector>
#include <string>
using namespace std;

// Create LPS array
vector<int> createLPS(string pattern) {
    int m = pattern.length();
    vector<int> lps(m, 0);

    int len = 0;
    int i = 1;

    while (i < m) {
        if (pattern[i] == pattern[len]) {
            len++;
            lps[i] = len;
            i++;
        }
        else {
            if (len != 0) {
                len = lps[len - 1];
            }
            else {
                lps[i] = 0;
                i++;
            }
        }
    }

    return lps;
}

void KMP(string text, string pattern) {

    vector<int> lps = createLPS(pattern);

    int i = 0;  // text
    int j = 0;  // pattern

    while (i < text.length()) {

        if (text[i] == pattern[j]) {
            i++;
            j++;
        }

        if (j == pattern.length()) {
            cout << "Pattern found at index " << i - j << endl;

            j = lps[j - 1];
        }

        else if (i < text.length() && text[i] != pattern[j]) {

            if (j != 0)
                j = lps[j - 1];
            else
                i++;
        }
    }
}

int main() {

    string text = "AAABABC";
    string pattern = "ABC";

    KMP(text, pattern);

    return 0;
}