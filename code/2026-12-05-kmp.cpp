/* ============================================================
 * KMP 算法（2026-12-05）
 * 功能：字符串模式匹配的完整实现与验证（0 起始下标 + 哨兵 next[0] = -1）
 *   (1) 练习 1：手算模式串 "ababaca" 的 next 数组，解释 next[5]=3
 *   (2) 练习 2：S="ababcabcacbab" 中查 P="abcac"，首次位置与比较次数（KMP vs BF）
 *   (3) 练习 3：模式串 "aaaab" 的 next 与 nextval 对照
 *   (4) 练习 4："abab" 在 "ababab" 中的重叠匹配次数（j=next[m] vs j=0）
 *   (5) 练习 5：误写 j=next[j-1] 时 next[-1] 越界的分析
 * 编译：g++ -std=c++17 -Wall -Wextra -o kmp_check kmp.cpp
 * ============================================================ */
#include <iostream>
#include <vector>
#include <string>
using namespace std;

/* ---------- 匹配结果：首个匹配位置 + 字符比较次数 ---------- */
struct MatchResult {
    int   pos;   // 首次匹配的起始下标（0 起始），-1 表示未找到
    long long cmp; // 字符比较次数（用于 KMP 与 BF 的量化对比）
};

/* ---------- KMP 匹配器（顺序存储：string + 整型 next 表） ----------
 * 注意 next 表长度为 m+1：nxt[0]=-1 是哨兵，nxt[1..m-1] 供失配回退，
 * nxt[m] 是【整个模式串】的最长相等真前后缀长度，专供匹配成功后继续找重叠。 */
struct KMPMatcher {
    string        pat;      // 模式串 P
    int           m;        // 模式串长度
    vector<int>   nxt;      // nxt[j]：P[0..j-1] 的最长相等真前后缀长度，nxt[0] = -1
    vector<int>   nextval;  // 优化版 next，跳过无意义比较

    explicit KMPMatcher(const string& p)
        : pat(p), m((int)p.size()), nxt(p.size() + 1), nextval(p.size() + 1) {
        buildNext();
        buildNextval();
    }

    /* 构造 next：模式串"自己匹配自己"的双指针递推。
     * 循环上界取 m（而非 m-1），额外算出 nxt[m] = 整个 P 的 border 长度。 */
    void buildNext() {
        nxt.assign(m + 1, 0);
        if (m == 0) return;
        nxt[0] = -1;                 // 哨兵
        int i = 0, j = -1;
        while (i < m) {              // i<m：让 nxt[m] 也被赋值（重叠匹配要用到）
            if (j == -1 || pat[i] == pat[j]) {
                ++i; ++j;
                nxt[i] = j;          // 又多匹配一位：P[0..i-1] 的 border 长度为 j
            } else {
                j = nxt[j];          // 失配：按已匹配的 border 回退 j
            }
        }
    }

    /* 构造 nextval：若退回后字符仍相同，则一次退到底。
     * 只需算 0..m-1；第 m 位没有对应字符 pat[m]，直接沿用 nxt[m]。 */
    void buildNextval() {
        nextval.assign(m + 1, 0);
        if (m == 0) return;
        nextval[0] = -1;
        for (int i = 1; i < m; ++i) {
            if (nxt[i] != -1 && pat[i] == pat[nxt[i]])  // 防御 nxt[i] = -1 越界
                nextval[i] = nextval[nxt[i]];
            else
                nextval[i] = nxt[i];
        }
        nextval[m] = nxt[m];         // 匹配成功后回退用完整 border，不参与字符比较
    }

    /* 首次匹配：返回位置与字符比较次数；improved=true 时用 nextval */
    MatchResult findFirst(const string& s, bool improved) const {
        const vector<int>& jump = improved ? nextval : nxt;
        int n = (int)s.size();
        long long cmp = 0;
        int i = 0, j = 0;
        if (m == 0) return { -1, 0 };
        while (i < n) {
            if (j == -1) { ++i; ++j; continue; }  // 哨兵：直接前进，无字符比较
            ++cmp;                                // 下面这次 s[i] 与 pat[j] 的比较
            if (s[i] == pat[j]) { ++i; ++j; }
            else                { j = jump[j]; }  // 失配：只退 j，i 绝不回退
            if (j == m) return { i - m, cmp };     // j 到达末尾：匹配成功
        }
        return { -1, cmp };
    }

    /* 统计全部匹配次数（允许重叠）。
     * 匹配成功后 j = jump[m]（整个 P 的 border），把已匹配段的最长真前后缀
     * 与模式串前缀对齐，从而不漏掉重叠匹配。 */
    int countAll(const string& s, bool improved) const {
        const vector<int>& jump = improved ? nextval : nxt;
        int n = (int)s.size();
        int cnt = 0, i = 0, j = 0;
        if (m == 0 || m > n) return 0;
        while (i < n) {
            if (j == -1) { ++i; ++j; continue; }
            if (s[i] == pat[j]) { ++i; ++j; }
            else                { j = jump[j]; }
            if (j == m) {
                ++cnt;
                j = jump[m];   // 关键：保留整个模式串的最长真前后缀 → 支持重叠
            }
        }
        return cnt;
    }

    /* 对照演示：匹配成功后粗暴令 j = 0，会漏掉重叠匹配 */
    int countAllResetZero(const string& s) const {
        int n = (int)s.size();
        int cnt = 0, i = 0, j = 0;
        if (m == 0 || m > n) return 0;
        while (i < n) {
            if (j == -1) { ++i; ++j; continue; }
            if (s[i] == pat[j]) { ++i; ++j; }
            else                { j = nxt[j]; }
            if (j == m) { ++cnt; j = 0; }   // 错误做法：直接归零
        }
        return cnt;
    }

    /* 打印 next / nextval 的 0..m-1 位（与笔记表格一致，第 m 位仅供内部回退） */
    void printTable() const {
        cout << "    next   : [";
        for (int i = 0; i < m; ++i) { if (i) cout << ", "; cout << nxt[i]; }
        cout << "]" << endl;
        cout << "    nextval: [";
        for (int i = 0; i < m; ++i) { if (i) cout << ", "; cout << nextval[i]; }
        cout << "]" << endl;
    }
};

/* ---------- BF 朴素匹配：作为比较次数的对照组 ---------- */
MatchResult bfFindFirst(const string& s, const string& p) {
    int n = (int)s.size(), m = (int)p.size();
    long long cmp = 0;
    if (m == 0) return { -1, 0 };
    for (int st = 0; st <= n - m; ++st) {
        int k = 0;
        while (k < m) {
            ++cmp;                       // 逐字符比较，计数
            if (s[st + k] != p[k]) break; // 失配：换下一个起点
            ++k;
        }
        if (k == m) return { st, cmp };
    }
    return { -1, cmp };
}

int main() {
    cout << "========== KMP 算法验证 ==========" << endl;

    /* (1) 练习 1：ababaca 的 next 数组 */
    cout << "(1) 模式串 \"ababaca\" 的 next 表" << endl;
    KMPMatcher k1("ababaca");
    k1.printTable();
    cout << "    next[5] = " << k1.nxt[5]
         << " 含义：P[0..2]=\"aba\" 与 P[2..4]=\"aba\" 相等，P[5] 失配时 j 退到 3" << endl;

    /* (2) 练习 2：KMP 与 BF 的首次匹配与比较次数 */
    cout << "(2) S=\"ababcabcacbab\" 中查 P=\"abcac\"" << endl;
    string s2 = "ababcabcacbab";
    KMPMatcher k2("abcac");
    MatchResult rk = k2.findFirst(s2, false);
    MatchResult rv = k2.findFirst(s2, true);
    MatchResult rb = bfFindFirst(s2, "abcac");
    cout << "    KMP(next)     : 首次位置 = " << rk.pos << ", 比较次数 = " << rk.cmp << endl;
    cout << "    KMP(nextval)  : 首次位置 = " << rv.pos << ", 比较次数 = " << rv.cmp << endl;
    cout << "    BF(朴素)      : 首次位置 = " << rb.pos << ", 比较次数 = " << rb.cmp << endl;
    cout << "    校验 S[" << rk.pos << ".." << rk.pos + 4 << "] = \""
         << s2.substr(rk.pos, 5) << "\"" << endl;

    /* (3) 练习 3：aaaab 的 next 与 nextval */
    cout << "(3) 模式串 \"aaaab\" 的 next 与 nextval" << endl;
    KMPMatcher k3("aaaab");
    k3.printTable();
    cout << "    位置 1/2/3：P[i]==P[next[i]] 均为 'a'，nextval 一次退到 -1" << endl;
    cout << "    位置 4：P[4]='b' != P[3]='a'，nextval[4] 保持为 3" << endl;

    /* (4) 练习 4：重叠匹配 abab in ababab */
    cout << "(4) \"abab\" 在 \"ababab\" 中的匹配次数（允许重叠）" << endl;
    KMPMatcher k4("abab");
    k4.printTable();
    cout << "    nxt[4]=2（整个 \"abab\" 的 border \"ab\"）" << endl;
    cout << "    j=next[m] 策略   : " << k4.countAll("ababab", false) << " 次（位置 0 和 2）" << endl;
    cout << "    j=0 策略(错误)   : " << k4.countAllResetZero("ababab") << " 次（漏掉重叠的第 2 次）" << endl;

    /* (5) 练习 5：误写 j=next[j-1] 的越界分析 */
    cout << "(5) 若把失配时的 j=next[j] 误写成 j=next[j-1]" << endl;
    KMPMatcher k5("abcac");
    cout << "    P=\"abcac\" 的 next: [";
    for (int i = 0; i < k5.m; ++i) { if (i) cout << ", "; cout << k5.nxt[i]; }
    cout << "]" << endl;
    cout << "    失配若发生在 j=0：next[0-1]=next[-1] 下标越界，读到非法值" << endl;
    cout << "    可能令 j 变成 -2 之类的负数：j==-1 的哨兵判断拦不住，i 不再前进 → 循环异常" << endl;

    cout << "========== 验证结束 ==========" << endl;
    return 0;
}

/* ============================================================
 * 预期输出（由实际运行回填，逐行核对）：
========== KMP 算法验证 ==========
(1) 模式串 "ababaca" 的 next 表
    next   : [-1, 0, 0, 1, 2, 3, 0]
    nextval: [-1, 0, -1, 0, -1, 3, -1]
    next[5] = 3 含义：P[0..2]="aba" 与 P[2..4]="aba" 相等，P[5] 失配时 j 退到 3
(2) S="ababcabcacbab" 中查 P="abcac"
    KMP(next)     : 首次位置 = 5, 比较次数 = 12
    KMP(nextval)  : 首次位置 = 5, 比较次数 = 12
    BF(朴素)      : 首次位置 = 5, 比较次数 = 16
    校验 S[5..9] = "abcac"
(3) 模式串 "aaaab" 的 next 与 nextval
    next   : [-1, 0, 1, 2, 3]
    nextval: [-1, -1, -1, -1, 3]
    位置 1/2/3：P[i]==P[next[i]] 均为 'a'，nextval 一次退到 -1
    位置 4：P[4]='b' != P[3]='a'，nextval[4] 保持为 3
(4) "abab" 在 "ababab" 中的匹配次数（允许重叠）
    next   : [-1, 0, 0, 1]
    nextval: [-1, 0, -1, 0]
    nxt[4]=2（整个 "abab" 的 border "ab"）
    j=next[m] 策略   : 2 次（位置 0 和 2）
    j=0 策略(错误)   : 1 次（漏掉重叠的第 2 次）
(5) 若把失配时的 j=next[j] 误写成 j=next[j-1]
    P="abcac" 的 next: [-1, 0, 0, 0, 1]
    失配若发生在 j=0：next[0-1]=next[-1] 下标越界，读到非法值
    可能令 j 变成 -2 之类的负数：j==-1 的哨兵判断拦不住，i 不再前进 → 循环异常
========== 验证结束 ==========
 * ============================================================ */
