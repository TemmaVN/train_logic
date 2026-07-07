#include<bits/stdc++.h>
using namespace std;
#define MAX int(5*(1e5) + 7)

int n,q;
vector<int> f;
void init() {
    cin >> n >> q;
    int tg;
    vector<int> p(n+1,0);
    f.push_back(0);
    vector<bool> check(n+1, false);
    for (int i = 0; i<n;i++) {
        cin >> tg;
        f.push_back(tg);
    }
    for (int i = n; i>1; i--) {
        p[f[i] + 1] = i;
        check[f[i] + 1] = true;
        for (int j = 1; j <i; j++) {
            if (f[j] >= f[i]) f[j]++;
        }
    }
}

int main () {
    init();
}