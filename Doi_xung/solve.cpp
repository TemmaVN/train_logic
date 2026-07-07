#include<bits/stdc++.h>
using namespace std;

#define MAX 100100
#define MLEN 1000100
#define ll long long

int n;
unordered_map<int, int> arr;
ll solve() {
    ll res = 0;
    cin >> n;
    for (int i = 0; i < n ;i++) {
        int data = 0;
        string tg;
        cin >> tg;
        for (char c : tg) {
            data ^= (1 << (c - 'a'));
        }
        if (arr.count(data)) {
            res += arr[data];
        }
        for (int j = 0; j<26;j++) {
            int tg_data = data^(1 << j);
            if (arr.count(tg_data)) {
                res += arr[tg_data];
            }
        }
        arr[data]++;
    }
    return res;
}

int main() {
    cout << solve() <<endl;
    return 0;
}