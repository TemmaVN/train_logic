#include<bits/stdc++.h>
using namespace std;

int n,m,p;
unordered_map<int,int> fullSet;

void init(void) {
    cin >> n >> m >> p;
}

void solve() {
    int k = 0;
    for (int i = 1; i <= n; i++) {
        int ai;
        cin >> ai;
        if (fullSet[ai] < p) {
            fullSet[ai]++;
        } else {
            bool still = false;
            for (int j = ai; j > 0; j--) {
                if(fullSet[j] < p) {
                    fullSet[j]++;
                    still = true;
                    break;
                }
            }
            if (!still) {
                k = -1;
            }
        }
    }
    vector<int> res;
    for (int i = 1; i<=m;i++) {
        int bi;
        cin >> bi;
        if (k == -1) continue;
        if (fullSet[bi] < p) {
            fullSet[bi] ++;
            res.push_back(i);
        }
        else {
            for (int j = bi;j>0;j--) {
                if (fullSet[j] < p) {
                    fullSet[j] ++;
                    res.push_back(i);
                    break;
                }
            }
        }
    }
    if (k == -1) cout << k << endl;
    else {
        k = int(res.size());
        cout << k << endl;
        for (int i : res) cout << i << ' ';
    }
}

int main() {
    init();
    solve();
    return 0;
}