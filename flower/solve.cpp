#include <bits/stdc++.h>
using namespace std;
 
const int MAXN = 2005;
 
int   n, K;
short a[MAXN][MAXN];
int   pre[MAXN];
char  lan[MAXN];
 
inline int readInt() {
    static char buf[1 << 16];
    static int len = 0, pos = 0;
    auto getChar = [&]() -> int {
        if (pos == len) { len = (int)fread(buf, 1, sizeof(buf), stdin); pos = 0; if (!len) return -1; }
        return buf[pos++];
    };
    int c = getChar();
    while (c != -1 && (c < '0' || c > '9')) c = getChar();
    int x = 0;
    while (c >= '0' && c <= '9') { x = x * 10 + (c - '0'); c = getChar(); }
    return x;
}
 
inline bool canPlaceLan(int i) {
    for (int j = 1; j <= i; ++j) {
        int lanOld = pre[i - 1] - pre[j - 1];
        int prevMax = (i - 1 >= j) ? a[j][i - 1] : 0;
        int newMax  = (prevMax > lanOld) ? max(lanOld + 1, prevMax) : lanOld + 1;
        if (newMax != a[j][i]) return false;
    }
    return true;
}
 
inline bool canPlaceMinor(int i) {
    for (int j = 1; j <= i; ++j) {
        int lanCnt = pre[i - 1] - pre[j - 1];
        int minorCnt = (i - j + 1) - lanCnt;
        int half = (minorCnt + 1) / 2;
        int v = a[j][i];
        if (v < lanCnt) return false;
        bool ok = (v == lanCnt && lanCnt >= half)
               || (v >= lanCnt && v >= half && v <= minorCnt);
        if (!ok) return false;
    }
    return true;
}
 
inline bool suffixCanHold(int i, int rem) {
    int len = n - i;
    if (rem < 0 || rem > len) return false;
    int sufMax = (i + 1 <= n) ? a[i + 1][n] : 0;
    if (rem > sufMax)         return false;
    if (rem < len - 2 * sufMax) return false;
    return true;
}
 
bool verifyFromRight() {
    for (int i = 1; i <= n; ++i) {
        if (!lan[i]) continue;
        for (int j = i; j <= n; ++j) {
            int lanRight = pre[j] - pre[i];
            int prevMax  = (i + 1 <= j) ? a[i + 1][j] : 0;
            int newMax   = (prevMax > lanRight) ? max(lanRight + 1, prevMax) : lanRight + 1;
            if (newMax != a[i][j]) return false;
        }
    }
    return true;
}
 
bool solve(int i, int placed) {
    if (i > n) return placed == K && verifyFromRight();
 
    bool minorOK = suffixCanHold(i, K - placed)     && canPlaceMinor(i);
    bool lanOK   = placed + 1 <= K
                && suffixCanHold(i, K - placed - 1)  && canPlaceLan(i);
 
    int order[2], m = 0;
    if      ( minorOK && !lanOK) order[m++] = 0;
    else if (!minorOK &&  lanOK) order[m++] = 1;
    else if ( minorOK &&  lanOK) { order[m++] = 0; order[m++] = 1; }
 
    for (int t = 0; t < m; ++t) {
        int v = order[t];
        lan[i] = v;
        pre[i] = pre[i - 1] + v;
        if (solve(i + 1, placed + v)) return true;
    }
    lan[i] = 0;
    pre[i] = pre[i - 1];
    return false;
}
 
int main() {
    n = readInt();
    for (int i = 1; i <= n; ++i)
        for (int j = i; j <= n; ++j)
            a[i][j] = (short)readInt();
 
    K = a[1][n];
    pre[0] = 0;
    solve(1, 0);
 
    string out;
    for (int i = 1; i <= n; ++i)
        if (lan[i]) { out += to_string(i); out += ' '; }
    if (!out.empty()) out.back() = '\n'; else out += '\n';
    fputs(out.c_str(), stdout);
    return 0;
}