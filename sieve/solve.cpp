#include<bits/stdc++.h>
using namespace std;
#define MAX 1000100
#define ll long long

bool isPrime[MAX];
int primeDiv[MAX];
int t;
ll result[MAX];

void init() {
    memset(primeDiv,0,sizeof(primeDiv));
    memset(isPrime,true,sizeof(isPrime));
    isPrime[0] = isPrime[1] = false;
    for (int i = 2; i * i < MAX; i++) {
        if (!isPrime[i]) continue;
        else {
            primeDiv[i] = i;
            for (int j = i * i; j < MAX; j+=i) {
                isPrime[j] = false;
                primeDiv[j] = i;
            }
        }
    }
    for (int i = 0 ; i< MAX; i++) {
        if (primeDiv[i] == 0 ) primeDiv[i] = i;
    }
    cin >> t;
}

void solve(int i) {
    ll res = 0;
    int n;
    cin >> n;
    vector<int> arr(n-1);
    for (auto &x: arr) cin >> x;
    vector <bool> check_boi(n,false);
    vector <pair<int,int>> prime_pos;
    vector <pair<int,int>> boi_pos;
    vector <int> prime_rank(n+1,0);
    for (int i = 0; i<arr.size(); i++) {
        if (isPrime[arr[i]]) {
            prime_pos.push_back(make_pair(i,arr[i]));
            prime_rank[arr[i]] = int(prime_pos.size());
        } else {
            boi_pos.push_back(make_pair(i,arr[i]));
        }
    }
    int cur_prime_idx = 0;
    int R = 0;
    for (pair<int,int> &p: boi_pos) {
        int b_val = p.second;
        int b_pos = p.first;
        while (cur_prime_idx < int(prime_pos.size()) && prime_pos[cur_prime_idx].first < b_pos) {
            cur_prime_idx ++;
        }
        int g0 = cur_prime_idx;
        int v = b_val;
        int rmin = INT_MAX;
        while (v > 1) {
            int p = primeDiv[v];
            rmin = min(rmin, prime_rank[p]);
            while ( v % p == 0) v/=p;
        }
        R = max(R, rmin);
        if ( R > g0) res += 1ll * (R - g0);
    }
    result[idx] = res;
}


int main() {
    ios::sync_with_stdio(false);
    cin.tie(nullptr);
    init();
    // for (int i = 0; i< t;i++) {
    //     solve(i);
    // }
    // for (int i = 0; i<t; i++) {
    //     cout << result[i] <<endl;
    // }
    return 0;
}