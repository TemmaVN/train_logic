#include<bits/stdc++.h>
using namespace std;
#define MAX int(1e9 + 7)
#define ll long long

int t;

bool comparePair(pair<int,int> &a, pair<int,int> &b) {
    return (a.first - a.second) > (b.first - b.second);
}

void solve(){
    int n, k, s;
    cin >> n >> k >> s;
    vector<int> arr(n);
    for (int i = 0; i< n;i++) {
        cin >> arr[i];
    }
    vector<pair<int,int>> out;
    int idx = 0;
    while (idx<n && arr[idx] <= s) idx++;
    if (idx == n) {
        int count = 0;
        int curr = 0;
        for (int i = 0; i<n;i++) {
            curr += arr[i];
            if (curr > s) {
                curr = arr[i];
                count ++;
            }
        }
        if (curr > 0) count++;
        if (count > k) cout << k - 1 << endl;
        else cout << k << endl;
        return;
    }
    for (int i = idx+1; i<n;i++) {
        if (arr[i] > s) {
            out.push_back(make_pair(idx,i));
            idx = i;
        }
    }
    if (int(out.size()) == 0) {
        cout << k-1 << endl;
        return;
    }
    sort(out.begin(), out.end(), comparePair);
    int delta = 0;
    int count = 0;
    bool fin = false;
    for (pair<int,int> &p: out) {
        delta += p.second - p.first;
        if (delta <= n-k) count++;
        else fin = true;
        if (fin) break;
    }
    cout << k - int(out.size()) + count - 1<< endl;
}

int main() {
    ios_base::sync_with_stdio(false);
    cin.tie(NULL);
    cin >> t;
    while (t--) {
        solve();
    }
}