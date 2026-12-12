// 后缀数组（Suffix Array）与 LCP：倍增构造 + Kasai 求 height + RMQ 查询 + 四类经典应用
#include <algorithm>
#include <iostream>
#include <random>
#include <string>
#include <vector>
using namespace std;

// ============================================================
// 一、后缀数组主体
// ============================================================
struct SuffixArray {
    int n;                       // 串长
    string s;                    // 原串（不含哨兵）
    vector<int> sa;              // sa[k]：字典序第 k 小的后缀起始下标
    vector<int> rnk;             // rnk[i]：起始于 i 的后缀的排名（0..n-1）
    vector<int> height;          // height[k] = LCP(sa[k], sa[k-1])，height[0] = 0
    vector<vector<int> > st;     // 稀疏表，用于 height 上的 RMQ（区间最小值）
    vector<int> lg;              // lg[i] = floor(log2(i))

    // ---------- 构造：先按首字符排序，再逐轮倍增 ----------
    void build(const string& str) {
        s = str;
        n = static_cast<int>(s.size());
        sa.resize(n);
        rnk.assign(n, 0);
        for (int i = 0; i < n; ++i) sa[i] = i;

        // 第 0 轮：按首字符（当作 unsigned char 避免负数）排序并压缩成 0.. 的紧凑排名
        sort(sa.begin(), sa.end(), [&](int a, int b) {
            return static_cast<unsigned char>(s[a]) < static_cast<unsigned char>(s[b]);
        });
        rnk[sa[0]] = 0;
        for (int i = 1; i < n; ++i) {
            int prev = sa[i - 1], cur = sa[i];
            rnk[cur] = rnk[prev] +
                (static_cast<unsigned char>(s[prev]) != static_cast<unsigned char>(s[cur]));
        }

        // 倍增：已知长度 k 的排名，按 (rnk[i], rnk[i+k]) 双关键字重排
        // 若排名已互异（rnk[sa[n-1]] == n-1）则提前结束
        for (int k = 1; k < n && rnk[sa[n - 1]] < n - 1; k <<= 1) {
            sort(sa.begin(), sa.end(), [&](int a, int b) {
                if (rnk[a] != rnk[b]) return rnk[a] < rnk[b];
                int ra = (a + k < n) ? rnk[a + k] : -1;   // 越界视为最小 -1
                int rb = (b + k < n) ? rnk[b + k] : -1;
                return ra < rb;
            });
            vector<int> tmp(n, 0);
            tmp[sa[0]] = 0;
            for (int i = 1; i < n; ++i) {
                int prev = sa[i - 1], cur = sa[i];
                int p2 = (prev + k < n) ? rnk[prev + k] : -1;
                int c2 = (cur + k < n) ? rnk[cur + k] : -1;
                tmp[cur] = tmp[prev] +
                    ((rnk[prev] != rnk[cur]) || (p2 != c2));
            }
            rnk = tmp;
        }
        buildHeight();
        buildST();
    }

    // ---------- Kasai 算法：O(n) 求 height ----------
    void buildHeight() {
        height.assign(n, 0);
        int k = 0;                              // 当前已匹配的公共前缀长度
        for (int i = 0; i < n; ++i) {
            int r = rnk[i];
            if (r == 0) { k = 0; continue; }    // 排名 0 的前面没有后缀，height[0]=0
            int j = sa[r - 1];                  // 排名刚好前一位的后缀起点
            while (i + k < n && j + k < n && s[i + k] == s[j + k]) ++k;
            height[r] = k;
            if (k > 0) --k;                     // 关键：下一轮最多从 k-1 开始
        }
    }

    // ---------- 在 height 上建稀疏表，支持 O(1) 区间最小值 ----------
    void buildST() {
        lg.assign(n + 1, 0);
        for (int i = 2; i <= n; ++i) lg[i] = lg[i / 2] + 1;
        int K = lg[n] + 1;
        st.assign(K, vector<int>(n, 0));
        st[0] = height;
        for (int k = 1; k < K; ++k) {
            int len = 1 << k, half = len >> 1;
            for (int i = 0; i + len <= n; ++i)
                st[k][i] = min(st[k - 1][i], st[k - 1][i + half]);
        }
    }

    // ---------- LCP(i, j)：后缀 i 与后缀 j 的最长公共前缀 ----------
    int lcp(int i, int j) const {
        if (i == j) return n - i;               // 同一个后缀，公共前缀就是它自身
        int a = rnk[i], b = rnk[j];
        if (a > b) swap(a, b);                  // 统一 a < b，取 height[a+1..b]
        ++a;                                    // 区间变为 [a, b]
        int len = b - a + 1;
        int k = lg[len];
        return min(st[k][a], st[k][b - (1 << k) + 1]);
    }
};

// ============================================================
// 二、经典应用
// ============================================================

// 应用1：不同子串个数 = n(n+1)/2 - Σheight
long long countDistinctSubstrings(const SuffixArray& sa) {
    long long total = 1LL * sa.n * (sa.n + 1) / 2;   // 全部子串（含重复）
    long long repeat = 0;                              // 被重复计数的部分
    for (int i = 0; i < sa.n; ++i) repeat += sa.height[i];
    return total - repeat;
}

// 应用2：最长重复子串（允许重叠）= height 最大值对应的后缀前缀
string longestRepeated(const SuffixArray& sa) {
    int best = 0, pos = 0;
    for (int k = 0; k < sa.n; ++k)
        if (sa.height[k] > best) { best = sa.height[k]; pos = sa.sa[k]; }
    return sa.s.substr(pos, best);
}

// 应用3：两个串的最长公共子串——拼接后用 LCS 判定（分隔符 '$' 唯一且最小）
string longestCommonSubstring(const string& a, const string& b) {
    string comb = a + "$" + b;                 // '$' 不在小写字母表中，且只出现一次
    SuffixArray sa;
    sa.build(comb);
    int la = static_cast<int>(a.size());
    int best = 0, posInA = 0;
    for (int k = 1; k < sa.n; ++k) {
        int x = sa.sa[k - 1], y = sa.sa[k];
        bool cross = (x < la && y > la) || (y < la && x > la); // 一左一右，分属两串
        if (!cross) continue;
        // LCP 不会跨过唯一的分隔符，故 height[k] 即为公共子串长度
        if (sa.height[k] > best) {
            best = sa.height[k];
            posInA = (x < la) ? x : y;          // 取落在 a 内的那个起点
        }
    }
    return a.substr(posInA, best);
}

// 比较后缀 s[pos..] 与模式 key 的前缀关系：返回 -1(后缀小) / 0(key是前缀或相等) / 1(后缀大)
static int cmpSuffixKey(const string& s, int pos, const string& key) {
    int i = 0, ns = static_cast<int>(s.size()), nk = static_cast<int>(key.size());
    while (i < nk && pos + i < ns) {
        if (s[pos + i] < key[i]) return -1;
        if (s[pos + i] > key[i]) return 1;
        ++i;
    }
    if (i == nk) return 0;                      // key 是后缀的前缀（完整匹配到 key 末尾）
    return -1;                                  // 后缀比 key 短
}

// 在 sa 上二分：第一个后缀 >= key 的排名位置
static int lowerBoundKey(const SuffixArray& sa, const string& key) {
    int lo = 0, hi = sa.n;
    while (lo < hi) {
        int mid = (lo + hi) / 2;
        if (cmpSuffixKey(sa.s, sa.sa[mid], key) >= 0) hi = mid;
        else lo = mid + 1;
    }
    return lo;
}

// 应用4：模式串 pat 在原串中出现次数
int countOccurrences(const SuffixArray& sa, const string& pat) {
    if (pat.empty()) return 0;
    string patNext = pat;
    ++patNext[patNext.size() - 1];              // 末字符 +1，界定 [pat, patNext) 区间
    return lowerBoundKey(sa, patNext) - lowerBoundKey(sa, pat);
}

// ============================================================
// 三、辅助：暴力 LCP（仅用于随机对拍验证正确性）
// ============================================================
static int bruteLCP(const string& s, int i, int j) {
    int k = 0, n = static_cast<int>(s.size());
    while (i + k < n && j + k < n && s[i + k] == s[j + k]) ++k;
    return k;
}

// ============================================================
// main：测试与练习答案
// ============================================================
int main() {
    // 示例串 banana
    SuffixArray sa;
    sa.build("banana");

    cout << "(1) banana 的后缀数组 sa / 排名 rnk / 相邻 LCP height:" << endl;
    cout << "    sa    :";
    for (int i = 0; i < sa.n; ++i) cout << ' ' << sa.sa[i];
    cout << endl;
    cout << "    rnk   :";
    for (int i = 0; i < sa.n; ++i) cout << ' ' << sa.rnk[i];
    cout << endl;
    cout << "    height:";
    for (int i = 0; i < sa.n; ++i) cout << ' ' << sa.height[i];
    cout << endl;

    cout << "(2) LCP 查询（后缀起点下标）:" << endl;
    cout << "    lcp(0,2)=" << sa.lcp(0, 2)
         << "  lcp(1,3)=" << sa.lcp(1, 3)
         << "  lcp(3,5)=" << sa.lcp(3, 5)
         << "  lcp(1,1)=" << sa.lcp(1, 1) << endl;

    long long sumHeight = 0;
    for (int h : sa.height) sumHeight += h;
    cout << "(3) banana 不同子串数 = " << countDistinctSubstrings(sa)
         << "（总子串 " << 1LL * sa.n * (sa.n + 1) / 2
         << " - Σheight " << sumHeight << " = " << countDistinctSubstrings(sa) << "）" << endl;

    cout << "(4) banana 最长重复子串 = \"" << longestRepeated(sa) << "\"" << endl;

    cout << "(5) LCS(banana, anana) = \"" << longestCommonSubstring("banana", "anana") << "\"" << endl;

    cout << "(6) banana 中各模式出现次数: ana=" << countOccurrences(sa, "ana")
         << "  na=" << countOccurrences(sa, "na")
         << "  a=" << countOccurrences(sa, "a")
         << "  x=" << countOccurrences(sa, "x") << endl;

    // 练习题答案
    SuffixArray sa2;
    sa2.build("mississippi");
    cout << "(7) 练习1 mississippi 的 sa / height:" << endl;
    cout << "    sa    :";
    for (int i = 0; i < sa2.n; ++i) cout << ' ' << sa2.sa[i];
    cout << endl;
    cout << "    height:";
    for (int i = 0; i < sa2.n; ++i) cout << ' ' << sa2.height[i];
    cout << endl;

    SuffixArray sa3;
    sa3.build("aaaa");
    cout << "(8) 练习2 \"aaaa\" 不同子串数 = " << countDistinctSubstrings(sa3) << endl;

    SuffixArray sa4;
    sa4.build("ababab");
    cout << "(9) 练习3 \"ababab\" 最长重复子串 = \"" << longestRepeated(sa4) << "\"" << endl;

    cout << "(10) 练习4 LCS(abcdef, zabcf) = \"" << longestCommonSubstring("abcdef", "zabcf") << "\"" << endl;

    cout << "(11) 练习5 mississippi 中 \"issi\" 出现次数 = "
         << countOccurrences(sa2, "issi") << endl;

    // 随机对拍：验证 lcp() 与 height[] 是否与暴力一致
    mt19937 rng(20261212);
    int fail = 0;
    for (int t = 0; t < 1000; ++t) {
        int len = 1 + static_cast<int>(rng() % 12);
        string x;
        for (int i = 0; i < len; ++i) x.push_back(static_cast<char>('a' + rng() % 4));
        SuffixArray s;
        s.build(x);
        // 校验 height[k] 与暴力 LCP 一致
        for (int k = 1; k < s.n; ++k)
            if (s.height[k] != bruteLCP(x, s.sa[k], s.sa[k - 1])) { ++fail; break; }
        // 校验随机若干对的 lcp 查询
        for (int q = 0; q < 5; ++q) {
            int i = static_cast<int>(rng() % len), j = static_cast<int>(rng() % len);
            if (s.lcp(i, j) != bruteLCP(x, i, j)) { ++fail; break; }
        }
    }
    cout << "(12) 随机对拍 1000 组: " << (fail == 0 ? "PASS" : "FAIL") << endl;

    return 0;
}

/*
========================= 预期输出 =========================
(1) banana 的后缀数组 sa / 排名 rnk / 相邻 LCP height:
    sa    : 5 3 1 0 4 2
    rnk   : 3 2 5 1 4 0
    height: 0 1 3 0 0 2
(2) LCP 查询（后缀起点下标）:
    lcp(0,2)=0  lcp(1,3)=3  lcp(3,5)=1  lcp(1,1)=5
(3) banana 不同子串数 = 15（总子串 21 - Σheight 6 = 15）
(4) banana 最长重复子串 = "ana"
(5) LCS(banana, anana) = "anana"
(6) banana 中各模式出现次数: ana=2  na=2  a=3  x=0
(7) 练习1 mississippi 的 sa / height:
    sa    : 10 7 4 1 0 9 8 6 3 5 2
    height: 0 1 1 4 0 0 1 0 2 1 3
(8) 练习2 "aaaa" 不同子串数 = 4
(9) 练习3 "ababab" 最长重复子串 = "abab"
(10) 练习4 LCS(abcdef, zabcf) = "abc"
(11) 练习5 mississippi 中 "issi" 出现次数 = 2
(12) 随机对拍 1000 组: PASS
=============================================================
*/
