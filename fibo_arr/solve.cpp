#include <iostream>
#include <vector>
#include <climits>
using namespace std;
typedef long long ll;
typedef unsigned long long ull;
 
/*
================================================================================
 BÀI: DÃY NGẮN NHẤT
 Ý tưởng cốt lõi:
   - Cần đa tập các số Fibonacci sao cho:  TỔNG = m  và  XOR = n,  ÍT phần tử nhất.
   - Gọi S = tập các giá trị Fibonacci xuất hiện SỐ LẺ lần.
        => XOR của cả dãy = XOR của S  =>  cần XOR(S) = n.
   - Mọi phần tử "dư" đều đi theo CẶP (f,f): tăng tổng 2f, KHÔNG đổi XOR.
        => phần tổng còn thiếu  rem = m - sum(S)  được lấp bằng các cặp.
           Mỗi cặp đóng góp 2f vào tổng và 2 vào số phần tử.
           Cần các f có tổng = rem/2 = pp, ÍT số hạng nhất => Zeckendorf.
   - Vậy:  k = |S| + 2 * z(pp),  với pp = (m - sum(S)) / 2.
   - Đáp số = min trên MỌI S thỏa  XOR(S)=n  và  sum(S) ≤ m.
================================================================================
*/
 
int main(){
    ios_base::sync_with_stdio(false);   // tăng tốc cin/cout
    cin.tie(nullptr);
 
    int T;
    cin >> T;
    while(T--){
        ll m, n;
        cin >> m >> n;
 
        /* ---------- (1) ĐIỀU KIỆN CẦN nhanh ----------
           - TỔNG luôn >= XOR  => m >= n.
           - TỔNG cùng tính chẵn/lẻ với XOR => (m - n) phải chẵn. */
           if(m < n || ((m - n) & 1LL)){
            cout << -1 << '\n';
            continue;
        }
 
        /* ---------- (2) Sinh các giá trị Fibonacci DƯƠNG, PHÂN BIỆT, ≤ m ----------
           Dãy: 1,2,3,5,8,13,...  (mỗi giá trị là 1 "biến" 0/1). */
        vector<ll> fib;
        {
            ll a = 1, b = 2;
            fib.push_back(1);
            while(b <= m){ fib.push_back(b); ll c = a + b; a = b; b = c; }
        }
        int V = (int)fib.size();            // V ≤ ~58  => mặt nạ "comp" vừa trong 64 bit.
 
        /* ---------- (3) KHỬ GAUSS TRÊN GF(2) ----------
           Tìm S sao cho XOR các giá trị = n  <=>  giải A·x = n trên GF(2). */
        const int MAXBIT = 42;              // giá trị & n đều < 2^40, lấy 42 cho chắc.
        vector<ull> pval(MAXBIT, 0), pcomp(MAXBIT, 0);
        vector<char> hasp(MAXBIT, 0);
        vector<ull> nullb;                  // cơ sở không gian nghiệm thuần nhất (XOR-giá-trị = 0)
 
        for(int i = 0; i < V; i++){
            ull val = (ull)fib[i];          // giá trị (bị khử dần)
            ull comp = (1ULL << i);         // tổ hợp biến tạo nên val (bất biến: XOR fib[bit] = val)
            bool placed = false;
            for(int b = MAXBIT - 1; b >= 0; b--){
                if(!((val >> b) & 1ULL)) continue;
                if(hasp[b]){ val ^= pval[b]; comp ^= pcomp[b]; }          // khử bit b
                else { hasp[b] = 1; pval[b] = val; pcomp[b] = comp; placed = true; break; } // trụ mới
            }
            if(!placed) nullb.push_back(comp);   // val về 0 mà không tạo trụ => vector nullspace
        }
 
        /* ---------- (4) TÌM 1 NGHIỆM RIÊNG cho XOR = n ---------- */
        ull target = (ull)n, sol = 0;
        bool ok = true;
        for(int b = MAXBIT - 1; b >= 0; b--){
            if((target >> b) & 1ULL){
                if(hasp[b]){ target ^= pval[b]; sol ^= pcomp[b]; }
                else { ok = false; break; }      // bit không khử được => n không biểu diễn được
            }
        }
        if(!ok || target != 0){ cout << -1 << '\n'; continue; }   // hệ vô nghiệm => -1
 
        int d = (int)nullb.size();          // số chiều nullspace => duyệt 2^d nghiệm.
 
        // Tổng giá trị của 1 mặt nạ biến
        auto sumset = [&](ull s) -> ll {
            ll su = 0; ull t = s;
            while(t){ 
                int p = __builtin_ctzll(t); 
                t &= t - 1; 
                su += fib[p]; 
            }
            return su;
        };

 
        // z(P): SỐ FIBONACCI ÍT NHẤT có tổng = P (tham lam Zeckendorf, tối ưu cho hệ Fibonacci)
        auto zeck = [&](ll P) -> ll {
            ll cnt = 0;
            for(int i = V - 1; i >= 0 && P > 0; i--)
                if(fib[i] <= P){ P -= fib[i]; cnt++; }
            return cnt;                      // P chắc chắn về 0 (Fibonacci là dãy đầy đủ)
        };
 
        /* ---------- (5) DUYỆT MỌI NGHIỆM S, lấy k nhỏ nhất (mã Gray) ---------- */
        ll best = LLONG_MAX;
        ull curset = sol;
        ll cursum = sumset(curset);
        int curpc = __builtin_popcountll(curset);

        auto consider = [&](){
            if(cursum <= m){                 // cần sum(S) ≤ m để còn chỗ cho các cặp
                ll pp = (m - cursum) / 2;    // (m - cursum) luôn chẵn nhờ điều kiện (1)
                ll cand = (ll)curpc + 2 * zeck(pp);
                if(cand < best) best = cand;
            }
        };
        consider();                          // xét chính nghiệm riêng (tổ hợp rỗng)
 
        if(d > 0){
            ull total = 1ULL << d;
            for(ull g = 1; g < total; g++){
                int j = __builtin_ctzll(g);  // mã Gray: bước này lật đúng vector nullb[j]
                ull f = nullb[j];
                while(f){
                    int p = __builtin_ctzll(f); f &= f - 1;
                    if((curset >> p) & 1ULL){ curset ^= (1ULL << p); cursum -= fib[p]; curpc--; }
                    else                     { curset ^= (1ULL << p); cursum += fib[p]; curpc++; }
                }
                consider();
            }
        }
 
        if(best == LLONG_MAX) cout << -1 << '\n';
        else cout << best << '\n';
    }
    return 0;
}
 