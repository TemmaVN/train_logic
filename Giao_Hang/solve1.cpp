#include<bits/stdc++.h>
using namespace std;

#define MAX 1000100
#define ll long long
int n,m,p;
int curOrders[MAX];
pair<int,int> newOrders[MAX];

void init(){
    cin >> n >> m >> p;
    for (int i = 1; i <= n; i++) {
        cin >> curOrders[i];
    }
    for (int i = 1; i<=m;i++) {
        cin >> newOrders[i].first;
        newOrders[i].second = i;
    }
    sort(newOrders + 1, newOrders + m + 1, greater<pair<int,int>>());
}

bool isOK(int k) {
    vector<int> all;
    for (int i = 1; i<=n;i++) all.push_back(curOrders[i]);
    for (int i = 1; i<=k;i++) all.push_back(newOrders[i].first);
    sort(all.begin(), all.end());
    for (int i = 0 ; i< int(all.size()); i++) 
    if ((1ll * all[i]*p) < (i+1)) return false;
    return true;
}

void solve() {
    if (!isOK(0)) {
        cout << -1  << endl;
        return;
    }
    int l = 0;
    int r = m;
    int ans = 0;
    while (l <= r) {
        int mid= (l+r)/2;
        if(isOK(mid)) {
            ans = mid;
            l = mid + 1;
        }
        else r = mid - 1;
    }
    cout << ans << endl;
    vector<int> indicates;
    for (int i = 1; i<=ans;i++) indicates.push_back(newOrders[i].second);
    sort(indicates.begin(), indicates.end());
    for (int i: indicates) cout << i << ' ';
}

int main() {
    ios_base::sync_with_stdio(false);
    cin.tie(NULL);
    init();
    solve();
    return 0;
}