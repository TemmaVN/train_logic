#include<bits/stdc++.h>
using namespace std;
#define MAXN 520
#define MAXM 250050

int t;

void init() {
    cin >> t;
}

bool check_line(int a, string s) {
    if (s[a] == '1') return true;
    else return false;
}

void solve() {
    int n,m;
    cin >> n >> m ;
    string s;
    cin >> s;
    vector<int> p(n+1,0);
    for (int i = 1; i<=n; i++) {
        cin >> p[i];
    }
    vector<pair<int, int>> graph(m);
    for (int i =m-1; i>=0;i--) {
        int u,v;
        cin >> u >> v;
        graph[i] = make_pair(u,v);
    }

}
