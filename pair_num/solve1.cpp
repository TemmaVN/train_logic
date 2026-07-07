#include<bits/stdc++.h>
using namespace std;

#define MAX 1000100
#define MAXA 1001

int n;
int primeDiv[MAX];
vector <int> arr;
long long arr_res[MAX];
bool isPrime[MAX];
void init() {
    cin >> n;
    for (int i = 0; i< n; i++) {
        int tg;
        cin >> tg;
        arr.push_back(tg);
    }
    memset(arr_res,0,sizeof(arr_res));
    memset(isPrime,true,sizeof(isPrime));
}

void sieve() {
    for (int i = 1; i< MAX; i++) {
        primeDiv[i] = i;
    }
    for (int i = 2; i <MAXA; i++) {
        if (isPrime[i]) {
            for (int j = i*i; j <MAX; j+=i) {
                while (primeDiv[j]%(i*i) == 0) primeDiv[j] /= (i*i);
            }
        }
    }
}

void solve(){
    for (int i : arr) {
        arr_res[primeDiv[i]] ++;
    }
    long long res = 0;
    for (int i = 1; i< MAX; i++) {
        res += arr_res[i]*(arr_res[i] - 1) / 2;
    }
    cout << res;
}

int main(){
    init();
    sieve();
    solve();
    return 0;
}