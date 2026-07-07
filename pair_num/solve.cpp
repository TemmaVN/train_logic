#include <bits/stdc++.h>
using namespace std;
#define MAXA 1000100
int square_free[MAXA];
long long cnt[MAXA];
int n;

void init(){
    cin >> n;
    memset(cnt, 0,sizeof(cnt));
}

void sieve() {

}

int main() {
    ios_base::sync_with_stdio(false);
    cin.tie(NULL);
    int n;
    if (!(cin >> n)) return 0;
    long long res = 0;
    sieve();
    for (int i = 0; i<n;i++){
        int k;
        cin >> k;
        cnt[square_free[k]]++;
    }

    for (int i = 1; i<MAXA;i++){
        if (cnt[i] > 1) res += ((cnt[i]-1)*(cnt[i]))/2;

    }

    cout << res;
    return 0;
}