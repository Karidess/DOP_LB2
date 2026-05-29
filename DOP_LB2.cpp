#include <iostream>
#include <fstream>
#include <string>
#include <vector>
#include <algorithm>
#include <climits>

using namespace std;

int readIntFromJSON(const string& content, const string& key, size_t startPos) {
    size_t keyPos = content.find("\"" + key + "\"", startPos);
    if (keyPos == string::npos) return 0;

    size_t colonPos = content.find(':', keyPos);
    if (colonPos == string::npos) return 0;

    size_t numStart = colonPos + 1;
    while (numStart < content.size() && (content[numStart] < '0' || content[numStart] > '9')) {
        numStart++;
    }

    size_t numEnd = numStart;
    while (numEnd < content.size() && content[numEnd] >= '0' && content[numEnd] <= '9') {
        numEnd++;
    }

    return stoi(content.substr(numStart, numEnd - numStart));
}

string readStringFromJSON(const string& content, const string& key, size_t startPos) {
    size_t keyPos = content.find("\"" + key + "\"", startPos);
    if (keyPos == string::npos) return "";

    size_t colonPos = content.find(':', keyPos);
    if (colonPos == string::npos) return "";

    size_t quoteStart = content.find('"', colonPos + 1);
    if (quoteStart == string::npos) return "";
    quoteStart++;

    size_t quoteEnd = content.find('"', quoteStart);
    if (quoteEnd == string::npos) return "";

    return content.substr(quoteStart, quoteEnd - quoteStart);
}

vector<pair<int, int>> readWalletFromJSON(const string& content, size_t startPos) {
    vector<pair<int, int>> wallet;

    size_t arrayStart = content.find('[', startPos);
    if (arrayStart == string::npos) return wallet;

    size_t pos = arrayStart + 1;

    while (pos < content.size()) {
        size_t pairStart = content.find('[', pos);
        if (pairStart == string::npos) break;

        size_t pairEnd = content.find(']', pairStart);
        if (pairEnd == string::npos) break;

        string pairStr = content.substr(pairStart + 1, pairEnd - pairStart - 1);
        size_t comma = pairStr.find(',');

        if (comma != string::npos) {
            int value = stoi(pairStr.substr(0, comma));
            int count = stoi(pairStr.substr(comma + 1));
            wallet.push_back({ value, count });
        }

        pos = pairEnd + 1;
    }

    return wallet;
}

int main() {
    ifstream file("C:/Users/User/Desktop/code_OP/DOP_LB2/input.json");
    if (!file.is_open()) {
        cout << "Error." << endl;
        ofstream outFile("output.json");
        outFile << "[\n  {\n    \"dispense\": []\n  }\n]\n";
        outFile.close();
        return 0;
    }

    string content((istreambuf_iterator<char>(file)), istreambuf_iterator<char>());
    file.close();

    size_t objStart = content.find('{');
    if (objStart == string::npos) {
        cout << "Error!" << endl;
        return 0;
    }

    vector<pair<int, int>> wallet = readWalletFromJSON(content, objStart);
    int amount = readIntFromJSON(content, "amount", objStart);
    string strategy = readStringFromJSON(content, "strategy", objStart);

    if (wallet.empty()) {
        cout << "Wallet empty" << endl;
        return 0;
    }

    vector<pair<int, int>> result;

    if (strategy == "MAX") {
        sort(wallet.begin(), wallet.end(), [](auto& a, auto& b) { return a.first > b.first; });
        for (auto& [value, available] : wallet) {
            if (amount == 0) break;
            int use = min(available, amount / value);
            if (use > 0) {
                result.push_back({ value, use });
                amount -= use * value;
            }
        }
    }
    else if (strategy == "MIN") {
        sort(wallet.begin(), wallet.end(), [](auto& a, auto& b) { return a.first < b.first; });

        vector<int> denominations;
        vector<int> max_counts;
        for (auto& [value, available] : wallet) {
            denominations.push_back(value);
            max_counts.push_back(available);
        }
        int n = denominations.size();

        vector<int> dp(amount + 1, INT_MAX / 2);
        dp[0] = 0;

        vector<vector<int>> used_coins(amount + 1, vector<int>(n, 0));

        for (int i = 0; i < n; i++) {
            int value = denominations[i];
            int max_count = max_counts[i];

            for (int sum = 0; sum <= amount; sum++) {
                if (dp[sum] < INT_MAX / 2) {
                    for (int k = 1; k <= max_count && sum + k * value <= amount; k++) {
                        if (dp[sum] + k < dp[sum + k * value]) {
                            dp[sum + k * value] = dp[sum] + k;
                            used_coins[sum + k * value] = used_coins[sum];
                            used_coins[sum + k * value][i] += k;
                        }
                    }
                }
            }
        }

        if (amount > 0 && dp[amount] < INT_MAX / 2) {
            for (int i = 0; i < n; i++) {
                if (used_coins[amount][i] > 0) {
                    result.push_back({ denominations[i], used_coins[amount][i] });
                }
            }
        }

        sort(result.begin(), result.end());
    }
    else if (strategy == "UNIFORM") {
        sort(wallet.begin(), wallet.end(), [](auto& a, auto& b) { return a.first < b.first; });

        int n = wallet.size();
        int best_diff = INT_MAX;
        vector<int> best_used(n, 0);
        int max_possible_count = 0;
        if (n > 0 && wallet[0].first > 0) {
            max_possible_count = amount / wallet[0].first + 1;
        }

        for (int min_count = 0; min_count <= max_possible_count; min_count++) {
            vector<int> used(n, 0);
            int remaining = amount;
            bool possible = true;
            for (int i = 0; i < n; i++) {
                int count = min(min_count, wallet[i].second);
                if (count * wallet[i].first > remaining) {
                    count = remaining / wallet[i].first;
                }
                used[i] = count;
                remaining -= count * wallet[i].first;
            }
            if (remaining > 0) {
                for (int i = n - 1; i >= 0; i--) {
                    if (wallet[i].second > used[i]) {
                        int max_add = min(wallet[i].second - used[i], remaining / wallet[i].first);
                        used[i] += max_add;
                        remaining -= max_add * wallet[i].first;
                    }
                }
            }

            if (remaining == 0) {
                int max_used = 0, min_used = INT_MAX;
                for (int i = 0; i < n; i++) {
                    max_used = max(max_used, used[i]);
                    min_used = min(min_used, used[i]);
                }

                int diff = max_used - min_used;
                if (diff < best_diff) {
                    best_diff = diff;
                    best_used = used;
                }
            }
        }
        if (best_diff != INT_MAX) {
            for (int i = 0; i < n; i++) {
                if (best_used[i] > 0) {
                    result.push_back({ wallet[i].first, best_used[i] });
                }
            }
            sort(result.begin(), result.end());
        }
    }

    ofstream outFile("output.json");
    outFile << "[\n";
    outFile << "  {\n    \"dispense\": [";
    for (int j = 0; j < result.size(); j++) {
        outFile << "[" << result[j].first << ", " << result[j].second << "]";
        if (j != result.size() - 1) outFile << ", ";
    }
    outFile << "]\n  }\n";
    outFile << "]\n";
    outFile.close();

    return 0;
}