#include <bits/stdc++.h>
using namespace std;
 
int main() {
    ios_base::sync_with_stdio(false);
    cin.tie(nullptr);
 
    int ntest;
    cin >> ntest;
 
    // side: 0 = Row, 1 = Col
    struct Op { int side, idx, val; };
 
    string out;
    while (ntest--) {
        int n, m;
        cin >> n >> m;
 
        vector<vector<int>> a(n, vector<int>(m));
        for (int r = 0; r < n; r++)
            for (int c = 0; c < m; c++)
                cin >> a[r][c];
 
        // Danh sách liên kết vòng: chỉ số n là sentinel cho hàng, m cho cột.

        vector<int> r_next(n + 1), r_prev(n + 1), c_next(m + 1), c_prev(m + 1);
        for (int r = 0; r <= n; r++) {
            r_next[r] = (r + 1) % (n + 1);
            r_prev[r] = (r + n) % (n + 1);
        }
        for (int c = 0; c <= m; c++) {
            c_next[c] = (c + 1) % (m + 1);
            c_prev[c] = (c + m) % (m + 1);
        }
 
        // Số chỗ "phân tách" giữa hai phần tử kề nhau (trong hàng / trong cột).
        vector<int> r_cnt_sep(n, 0), c_cnt_sep(m, 0);
        for (int r = 0; r < n; r++) {
            int s = 0;
            for (int c = 1; c < m; c++) s += (a[r][c] != a[r][c - 1]);
            r_cnt_sep[r] = s;
        }
        for (int c = 0; c < m; c++) {
            int s = 0;
            for (int r = 1; r < n; r++) s += (a[r][c] != a[r - 1][c]);
            c_cnt_sep[c] = s;
        }
 
        vector<Op> ans;
        while (r_next[n] != n && c_next[m] != m) {
            // Tìm một hàng đồng nhất (không còn chỗ phân tách)
            int r = -1;
            for (int i = 0; i < n; i++)
                if (r_cnt_sep[i] == 0) { r = i; break; }
 
            if (r != -1) {
                int i0 = c_next[m];     // cột đầu tiên còn hoạt động
                int prv = r_prev[r];
                int nxt = r_next[r];
                ans.push_back({0, r, a[r][i0]});
                r_cnt_sep[r] = m;       // loại khỏi việc tìm kiếm sau này
                for (int i = i0; i != m; i = c_next[i]) {
                    if (prv != n && a[prv][i] != a[r][i]) c_cnt_sep[i]--;
                    if (nxt != n && a[nxt][i] != a[r][i]) c_cnt_sep[i]--;
                    if (nxt != n && prv != n && a[prv][i] != a[nxt][i]) c_cnt_sep[i]++;
                }
                r_next[prv] = nxt;
                r_prev[nxt] = prv;
                continue;
            }
 
            // Tìm một cột đồng nhất
            int c = -1;
            for (int i = 0; i < m; i++)
                if (c_cnt_sep[i] == 0) { c = i; break; }
 
            if (c != -1) {
                int i0 = r_next[n];     // hàng đầu tiên còn hoạt động
                int prv = c_prev[c];
                int nxt = c_next[c];
                ans.push_back({1, c, a[i0][c]});
                c_cnt_sep[c] = n;       // loại khỏi việc tìm kiếm sau này
                for (int i = i0; i != n; i = r_next[i]) {
                    if (prv != m && a[i][prv] != a[i][c]) r_cnt_sep[i]--;
                    if (nxt != m && a[i][nxt] != a[i][c]) r_cnt_sep[i]--;
                    if (nxt != m && prv != m && a[i][prv] != a[i][nxt]) r_cnt_sep[i]++;
                }
                c_next[prv] = nxt;
                c_prev[nxt] = prv;
                continue;
            }
 
            break;
        }
 
        if (r_next[n] != n && c_next[m] != m) {
            out += "NO\n";
            continue;
        }
 
        out += "YES\n";
        out += to_string((int)ans.size());
        out += '\n';
        for (int k = (int)ans.size() - 1; k >= 0; k--) {
            const Op &op = ans[k];
            out += (op.side == 0 ? "0 " : "1 ");
            out += to_string(op.idx + 1);
            out += ' ';
            out += to_string(op.val);
            out += '\n';
        }
    }
 
    cout << out;
    return 0;
}
