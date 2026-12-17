// AC 自动机（Aho-Corasick）：一次扫描文本，找出所有模式串的全部出现
// 覆盖：Trie 插入、BFS 求 fail 并补全 Trie 图、沿 fail 链计数、fail 树子树累加、
//       匹配位置、敏感词过滤、与朴素逐模式查找的随机对拍（练习 1~5 答案）
#include <algorithm>
#include <cstdlib>
#include <cstring>
#include <iostream>
#include <queue>
#include <string>
#include <vector>
using namespace std;

// ============ 单个节点 ============
// next[26]：完整转移表。初始 -1 表示"还没有边"，build() 后每个位置都被补全成 DFA 转移。
// fail：失配指针；ids：以该节点结尾的模式串编号（允许多个不同模式内容相同）。
struct Node {
    int next[26];
    int fail;
    vector<int> ids;
    Node() : fail(0) {
        memset(next, -1, sizeof(next));  // -1 = 当前还没有这条边
    }
};

class AhoCorasick {
private:
    vector<Node> trie;              // 节点池，根节点编号固定为 0
    vector<string> pats;            // 模式串内容，下标即模式编号
    vector<vector<int>> failTree;   // fail 树：failTree[parent] 存所有 fail 指向 parent 的节点

public:
    AhoCorasick() { trie.emplace_back(); }  // 建根节点

    // (1) 插入一个模式串，idx 为它的编号
    void insert(const string& s, int idx) {
        int u = 0;                          // 从根出发
        for (char ch : s) {
            int c = ch - 'a';               // 只处理小写字母
            if (trie[u].next[c] == -1) {    // 这条边还不存在 -> 新建节点
                trie[u].next[c] = (int)trie.size();
                trie.emplace_back();
            }
            u = trie[u].next[c];            // 沿边走到下一层
        }
        trie[u].ids.push_back(idx);         // 走到末尾，登记"有模式在此结束"
    }

    // 便捷方法：追加模式串并自动分配编号
    void addPattern(const string& s) {
        insert(s, (int)pats.size());
        pats.push_back(s);
    }

    // (2) BFS 构建 fail 指针 + 补全 Trie 图为 DFA，同时建立 fail 树
    void build() {
        failTree.assign(trie.size(), vector<int>());
        queue<int> q;

        // 第 0 层：根的直接孩子
        for (int c = 0; c < 26; ++c) {
            int v = trie[0].next[c];
            if (v != -1) {
                trie[v].fail = 0;               // 根的孩子 fail 指向根
                failTree[0].push_back(v);       // 挂到 fail 树（必须在补全前挂）
                q.push(v);
            } else {
                trie[0].next[c] = 0;            // 根缺失的转移补成"回到自己"
            }
        }

        // 逐层 BFS
        while (!q.empty()) {
            int u = q.front(); q.pop();
            for (int c = 0; c < 26; ++c) {
                int v = trie[u].next[c];
                if (v != -1) {
                    // 真实孩子：fail = 父亲 fail 状态走同一字符后的转移
                    trie[v].fail = trie[trie[u].fail].next[c];
                    failTree[trie[v].fail].push_back(v);  // 先挂 fail 树（此时 next 还是真实边）
                    q.push(v);
                } else {
                    // 缺失边：补全成 fail 状态的同字符转移 -> 得到完全 DFA
                    trie[u].next[c] = trie[trie[u].fail].next[c];
                }
            }
        }
    }

    // (3) 沿 fail 链统计每个模式的出现次数（直观做法）
    vector<int> matchCountSimple(const string& text) const {
        vector<int> res(pats.size(), 0);
        int u = 0;
        for (char ch : text) {
            if (ch < 'a' || ch > 'z') { u = 0; continue; }  // 非小写字母 -> 回到根
            u = trie[u].next[ch - 'a'];                      // DFA 转移，文本不回退
            // 当前状态 u 及其所有 fail 祖先，都是"以当前位置结尾"的匹配
            for (int v = u; v != 0; v = trie[v].fail) {
                for (int id : trie[v].ids) res[id]++;
            }
        }
        return res;
    }

    // (4) fail 树子树累加法：大量模式时更高效
    vector<int> matchCountByFailTree(const string& text) const {
        vector<int> visit(trie.size(), 0);
        int u = 0;
        for (char ch : text) {
            if (ch < 'a' || ch > 'z') { u = 0; continue; }
            u = trie[u].next[ch - 'a'];
            visit[u]++;             // 记录到达该状态的次数
        }
        // 显式遍历 fail 树得到"父在子前"的顺序，再逆序把子累加到父。
        // 注意：fail 父的编号不一定比子小（与插入顺序有关），不能按编号降序！
        vector<int> order;
        queue<int> q;
        q.push(0);
        while (!q.empty()) {
            int x = q.front(); q.pop();
            order.push_back(x);
            for (int child : failTree[x]) q.push(child);
        }
        vector<int> cnt = visit;
        for (int i = (int)order.size() - 1; i >= 1; --i) {
            int x = order[i];
            cnt[trie[x].fail] += cnt[x];   // 子树访问量上卷到 fail 父
        }
        vector<int> res(pats.size(), 0);
        for (int v = 0; v < (int)trie.size(); ++v) {
            for (int id : trie[v].ids) res[id] += cnt[v];
        }
        return res;
    }

    // (5) 输出每个模式的全部起始下标（升序）
    vector<vector<int>> matchPositions(const string& text) const {
        vector<vector<int>> res(pats.size());
        int u = 0;
        for (int i = 0; i < (int)text.size(); ++i) {
            char ch = text[i];
            if (ch < 'a' || ch > 'z') { u = 0; continue; }
            u = trie[u].next[ch - 'a'];
            for (int v = u; v != 0; v = trie[v].fail) {
                for (int id : trie[v].ids) {
                    int start = i + 1 - (int)pats[id].size();  // 终点 i 反推起点
                    if (start >= 0) res[id].push_back(start);
                }
            }
        }
        for (auto& vec : res) sort(vec.begin(), vec.end());    // 起点天然升序，排序求稳
        return res;
    }

    // (6) 敏感词过滤：命中区间的每个字符替换为 mask
    string filter(const string& text, char mask) const {
        string out = text;
        auto pos = matchPositions(text);
        for (int id = 0; id < (int)pats.size(); ++id) {
            int len = (int)pats[id].size();
            for (int start : pos[id]) {
                for (int k = start; k < start + len && k < (int)out.size(); ++k) {
                    out[k] = mask;   // 重叠命中也统一置为掩码
                }
            }
        }
        return out;
    }

    const string& pattern(int id) const { return pats[id]; }
    int patternCount() const { return (int)pats.size(); }
};

// 朴素逐模式查找（string::find 循环，允许重叠）作为对拍基准
int naiveCount(const string& text, const string& p) {
    int cnt = 0;
    size_t at = 0;
    while ((at = text.find(p, at)) != string::npos) {
        ++cnt;
        ++at;   // 前进 1 个字符，从而计入重叠出现
    }
    return cnt;
}

// 简易可复现随机（线性同余），避免依赖系统随机种子
static unsigned int rngState = 12345;
int nextRand(int lo, int hi) {
    rngState = rngState * 1103515245u + 12345u;
    return lo + (int)((rngState >> 8) % (unsigned int)(hi - lo + 1));
}

int main() {
    cout << boolalpha;

    // ===== 练习 1：多模式匹配计数 =====
    cout << "=== (1) 多模式匹配计数 ===\n";
    {
        AhoCorasick ac;
        for (auto& p : vector<string>{"he", "she", "his", "hers"}) ac.addPattern(p);
        ac.build();
        string text = "shershehis";
        vector<int> cnt = ac.matchCountSimple(text);
        for (int i = 0; i < ac.patternCount(); ++i) {
            cout << "模式 " << ac.pattern(i) << " : " << cnt[i] << " 次\n";
        }
    }

    // ===== 练习 2：全部起始下标 =====
    cout << "\n=== (2) 匹配起始位置 ===\n";
    {
        AhoCorasick ac;
        for (auto& p : vector<string>{"he", "she", "his", "hers"}) ac.addPattern(p);
        ac.build();
        auto pos = ac.matchPositions("shershehis");
        for (int i = 0; i < ac.patternCount(); ++i) {
            cout << ac.pattern(i) << " :";
            for (int x : pos[i]) cout << ' ' << x;
            cout << '\n';
        }
    }

    // ===== 练习 3：敏感词过滤 =====
    cout << "\n=== (3) 敏感词过滤 ===\n";
    {
        AhoCorasick ac;
        for (auto& p : vector<string>{"bad", "evil", "foo"}) ac.addPattern(p);
        ac.build();
        string text = "this is bad and evil, not foo";
        cout << "原文: " << text << '\n';
        cout << "过滤: " << ac.filter(text, '*') << '\n';
    }

    // ===== 练习 4：fail 树统计（后缀传递） + 两法一致性 =====
    cout << "\n=== (4) fail 树统计（后缀传递） ===\n";
    {
        AhoCorasick ac;
        for (auto& p : vector<string>{"a", "ba", "aba"}) ac.addPattern(p);
        ac.build();
        string text = "ababa";
        vector<int> simple = ac.matchCountSimple(text);
        vector<int> tree = ac.matchCountByFailTree(text);
        for (int i = 0; i < ac.patternCount(); ++i) {
            cout << "模式 " << ac.pattern(i) << " : fail树 " << tree[i]
                 << ", 沿链 " << simple[i] << " 次\n";
        }
        cout << "两法一致: " << (simple == tree ? "YES" : "NO") << '\n';
    }

    // ===== 练习 5：随机对拍 200 组 =====
    cout << "\n=== (5) 随机对拍（200 组） ===\n";
    {
        int passed = 0;
        for (int round = 0; round < 200; ++round) {
            AhoCorasick ac;
            int m = nextRand(1, 6);               // 1~6 个模式
            for (int i = 0; i < m; ++i) {
                int len = nextRand(1, 4);
                string p;
                for (int k = 0; k < len; ++k) p += char('a' + nextRand(0, 2)); // 字母表 a~c
                ac.addPattern(p);
            }
            ac.build();
            int n = nextRand(1, 30);
            string text;
            for (int k = 0; k < n; ++k) text += char('a' + nextRand(0, 2));

            vector<int> got = ac.matchCountByFailTree(text);
            bool ok = (got.size() == (size_t)m);
            if (ok) {
                for (int i = 0; i < m; ++i) {
                    if (got[i] != naiveCount(text, ac.pattern(i))) { ok = false; break; }
                }
            }
            if (ok) ++passed;
        }
        cout << "对拍结果: " << (passed == 200 ? "PASS" : "FAIL")
             << " (" << passed << "/200)\n";
    }

    // ===== 补充：重复模式与重叠出现 =====
    cout << "\n=== (补充) 重复模式与重叠出现 ===\n";
    {
        AhoCorasick ac;
        ac.addPattern("aa");        // 编号 0
        ac.addPattern("aa");        // 编号 1：内容相同的重复模式
        ac.build();
        vector<int> cnt = ac.matchCountSimple("aaa");
        cout << "\"aa\" 在 \"aaa\" 中出现: " << cnt[0] << " 次（重叠计入）\n";
        cout << "重复模式两编号计数相同: " << (cnt[0] == cnt[1] ? "YES" : "NO") << '\n';
    }

    /* 预期输出（g++ -std=c++17 -Wall -Wextra 编译，实际运行核对一致）：
=== (1) 多模式匹配计数 ===
模式 he : 2 次
模式 she : 2 次
模式 his : 1 次
模式 hers : 1 次

=== (2) 匹配起始位置 ===
he : 1 5
she : 0 4
his : 7
hers : 1

=== (3) 敏感词过滤 ===
原文: this is bad and evil, not foo
过滤: this is *** and ****, not ***

=== (4) fail 树统计（后缀传递） ===
模式 a : fail树 3, 沿链 3 次
模式 ba : fail树 2, 沿链 2 次
模式 aba : fail树 2, 沿链 2 次
两法一致: YES

=== (5) 随机对拍（200 组） ===
对拍结果: PASS (200/200)

=== (补充) 重复模式与重叠出现 ===
"aa" 在 "aaa" 中出现: 2 次（重叠计入）
重复模式两编号计数相同: YES
    */
    return 0;
}
