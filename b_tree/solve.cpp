#include<bits/stdc++.h>
using namespace std;

int t;

void solve() {
    int n;
    cin >> n;
    unordered_map<int,pair<int,int>> father;
    stack<int> saved;
    vector<pair<int,int>> res;
    int idx = n + 1;
    for (int i = 1; i<= n; i++) {
        saved.push(i);
        father[i] = make_pair(i,i);
        while(saved.size() > 1) {
            int l1 = saved.top();
            saved.pop();
            int l2 = saved.top();
            saved.pop();
            cout << "? " << father[l2].first << ' ' << father[l1].second << endl;
            int tg;
            cin >> tg;
            if (tg == 1) {
                saved.push(idx);
                father[idx] = make_pair(father[l2].first,father[l1].second);
                res.push_back(make_pair(l2,l1));
                idx++;
            } else {
                saved.push(l2);
                saved.push(l1);
                break;
            }
        }
        if (idx == 2*n) break;
    }
    cout << "! ";
    for (pair<int,int> &p:res) {
        cout << p.first << ' ' << p.second << ' ' ;
    }
    cout << endl;
}

int main() {
    cin >> t;
    while (t--) {
        solve();
    }
    return 0;
}