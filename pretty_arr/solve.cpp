#include<bits/stdc++.h>
using namespace std;
#define MAX 1000100
#define ll long long
#define MOD (int(1e9) + 7)

int primeDiv[MAX +1], sumExp[MAX + 1];
int ques, n;
bool used[MAX];
vector <int> primes;
int pw(int p, int k) {
    int res = 1;
    int mul = p;
    while (k > 0) {
        if (k & 1) res = 1ll * res * mul % MOD;
        mul = 1ll * mul * mul % MOD;
        k >>= 1;
    }
    return res;
}

void init() {
    memset(primeDiv, 0, sizeof(primeDiv));
    memset(sumExp, 0, sizeof(sumExp));
    memset(used, false, sizeof(used));
}

void eranthores(void) {
    for (int i = 2; i*i<= MAX; i++) {
        if (primeDiv[i] == 0) for (int j = i*i; j <= MAX; j+= i) {
            primeDiv[j] = i;
        }
    }
    for (int i = 2; i< MAX;i++) {
        if (primeDiv[i] == 0) {
            primeDiv[i] = i;
            primes.push_back(i);
        }
    }
}

vector <pair<int,int>> factorizes(int x) {
    vector <pair<int, int>> v;
    while (x > 1) {
        int p = primeDiv[x];
        v.push_back(make_pair(p,0));
        while (x %p==0) {
            x/=p; 
            v.back().second++;
        }
    }
    return v;

}

int solve1() {
    int res = 1;
    for (int i = 2; i<= n;i++) {
        vector <pair<int, int >> v = factorizes(i);
        for (const pair<int,int> &p: v) {
            sumExp[p.first] += p.second;
        }
    }
    for (int i : primes) {
        int tmp = sumExp[i];
        if (tmp % 2 == 1 ) tmp--;
        res = 1ll * res * pw(i,tmp) % MOD;
    }
    memset(sumExp,0,sizeof(sumExp));
    return res;
}

int solve2() {
    for (int i = 2; i<=n ; i++) {
        vector<pair<int,int>> v = factorizes(i);
        for (const pair<int,int> &p : v) {
            sumExp[p.first] += p.second;
        }
    }
    vector<int> oddPrimes;
    for (int p : primes) if (sumExp[p] % 2 != 0 ) 
    {
        oddPrimes.push_back(p);
    }
    int res = n;
    int i = 0 ;
    for ( int j = oddPrimes.size() - 1; j >= 0; j--) {
        if (i<j && 1ll * oddPrimes[i] * oddPrimes[j] <= n) {
            used[i] = true;
            i++;
        }
    }
    for (int j = 0; j < int(oddPrimes.size()) ; j++) if (!used[j]) res--;
    return res;
}



int main(){
    init();
    eranthores();
    cin >> ques >> n ;
    if ( ques ==  1)  cout << solve1()<<endl;
    else cout << solve2() << endl;
    return 0;
}