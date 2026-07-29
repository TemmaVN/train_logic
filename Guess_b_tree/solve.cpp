#include<bits/stdc++.h>
using namespace std;

int t;

void solve() {
    int n;
    cin >> n;
    vector<pair<int,int>> lr(n+1,make_pair(0,0));
    unordered_map<int,int> father;
    vector<pair<int,int>> the_pair;
    int now = n+1;
    for (int i = 1; i<n;i++) {
        cout << "? " << i << ' ' << i+1 << endl;
        int ques;
        cin >> ques;
        if (ques == 1) {
            the_pair.push_back(make_pair(i,i+1));
            lr[i] = lr[i+1] = make_pair(i,i+1);
            father[i] = father[i+1] = now;
            now++;
        }
    }   
}

int main(){
    cin >> t;
    while(t--) {
        solve();
    } 
}