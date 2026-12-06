/* ============================================================
 * Trie 树（字典树）与前缀匹配（2026-12-06）
 * 功能：Trie 的完整实现与验证（定长数组孩子表，字符集 a~z）
 *   (1) 练习 1：插入 app/apple/ape/cat/capture/car，统计结点数与前缀 passCnt
 *   (2) 练习 2：search 与 startsWith 的区别、前缀计数
 *   (3) 练习 3：删除 app（含剪枝判断），再删 apple/ape 观察路径回收
 *   (4) 练习 4：字典序遍历，与 std::set 排序结果对照
 *   (5) 练习 5：Trie 与「排序数组+二分」的复杂度场景分析
 * 编译：g++ -std=c++17 -Wall -Wextra -o trie_check 2026-12-06-trie.cpp
 * ============================================================ */
#include <iostream>
#include <vector>
#include <string>
#include <set>
using namespace std;

static const int SIGMA = 26;   // 字符集大小：小写字母 a~z

/* ---------- 结点：字符表 + 两个计数 ----------
 * child[c] ：字符 ('a'+c) 对应的子结点下标，-1 表示这条边不存在
 * passCnt  ：有多少个单词的路径经过本结点（= 以本结点前缀开头的单词数）
 * endCnt   ：有多少个单词恰好在本结点结束（支持重复插入）
 * 结点本身不存字符，字符编码在「父结点 child 的下标」里。 */
struct Node {
    int child[SIGMA];
    int passCnt;
    int endCnt;
    Node() : passCnt(0), endCnt(0) {
        for (int i = 0; i < SIGMA; ++i) child[i] = -1;  // -1 表示无边
    }
};

struct Trie {
    vector<Node> nodes;               // 结点池，nodes[0] 恒为根（代表空串）
    Trie() { nodes.emplace_back(); }  // 构造即放入根

    /* 找到串 s 对应结点下标，走不通返回 -1（不改变任何计数） */
    int findNode(const string& s) const {
        int u = 0;
        for (char ch : s) {
            int idx = ch - 'a';
            if (idx < 0 || idx >= SIGMA) return -1;   // 非小写字母，防御
            int v = nodes[u].child[idx];
            if (v == -1) return -1;
            u = v;
        }
        return u;
    }

    /* 插入：每经过一个结点 passCnt++，结尾 endCnt++ */
    void insert(const string& s) {
        int u = 0;
        nodes[u].passCnt++;            // 根被所有非空单词经过
        for (char ch : s) {
            int idx = ch - 'a';
            if (nodes[u].child[idx] == -1) {
                nodes[u].child[idx] = (int)nodes.size();  // 连边指向新结点
                nodes.emplace_back();                     // 新建结点
            }
            u = nodes[u].child[idx];
            nodes[u].passCnt++;
        }
        nodes[u].endCnt++;
    }

    /* 精确查找：路径存在且结尾 endCnt>0 才算完整单词 */
    bool search(const string& s) const {
        if (s.empty()) return false;   // 本实现约定空串不是单词
        int u = findNode(s);
        return u != -1 && nodes[u].endCnt > 0;
    }

    /* 前缀判断：路径走得通即可，不检查 endCnt */
    bool startsWith(const string& s) const {
        return findNode(s) != -1;
    }

    /* 前缀计数：以 s 为前缀的单词数 = s 结点的 passCnt */
    int countPrefix(const string& s) const {
        int u = findNode(s);
        return u == -1 ? 0 : nodes[u].passCnt;
    }

    /* 某结点是否有任一孩子 */
    bool hasChild(int u) const {
        for (int c = 0; c < SIGMA; ++c)
            if (nodes[u].child[c] != -1) return true;
        return false;
    }

    /* 删除的递归内核：自顶向下减计数，自底向上剪 passCnt==0 的结点
     * 返回：以 u 为根的子树是否可以整体从父结点断开 */
    bool eraseAt(int u, const string& s, int depth) {
        if (depth == (int)s.size()) {          // 到达结尾结点
            nodes[u].endCnt--;                 // 撤掉一个「单词在此结束」
            nodes[u].passCnt--;
            return nodes[u].passCnt == 0;      // 无单词经过则可剪
        }
        int idx = s[depth] - 'a';
        int v = nodes[u].child[idx];
        bool cut = eraseAt(v, s, depth + 1);   // 先处理子树
        if (cut) nodes[u].child[idx] = -1;     // 子树已空，断开这条边
        nodes[u].passCnt--;
        // 根结点（u==0）即使 passCnt==0 也不剪；返回是否可让父结点断开
        return u != 0 && nodes[u].passCnt == 0;
    }

    /* 删除单词：存在才删，避免误删不存在的串 */
    bool erase(const string& s) {
        if (!search(s)) return false;
        eraseAt(0, s, 0);
        return true;
    }

    /* 字典序遍历：按孩子下标 0~25 升序 DFS，天然字典序 */
    void dfsCollect(int u, string& path, vector<string>& out) const {
        for (int k = 0; k < nodes[u].endCnt; ++k)  // 重复插入收集多次
            out.push_back(path);
        for (int c = 0; c < SIGMA; ++c) {
            int v = nodes[u].child[c];
            if (v != -1) {
                path.push_back(char('a' + c));
                dfsCollect(v, path, out);
                path.pop_back();
            }
        }
    }
    vector<string> words() const {
        vector<string> out;
        string path;
        dfsCollect(0, path, out);
        return out;
    }
};

int main() {
    cout << "========== Trie 树验证 ==========" << endl;

    /* (1) 练习 1：插入六个单词，观察结构 */
    cout << "(1) 插入 app, apple, ape, cat, capture, car" << endl;
    Trie t;
    const char* ws[] = {"app", "apple", "ape", "cat", "capture", "car"};
    for (const char* w : ws) t.insert(w);
    cout << "    结点总数(含根) = " << (int)t.nodes.size() << endl;
    cout << "    countPrefix(\"ap\") = " << t.countPrefix("ap")
         << "（app/apple/ape 都经过 a-p）" << endl;
    cout << "    endCnt>0 且还有孩子的结点（某单词是另一单词的前缀）：" << endl;
    // 直接检查各插入单词对应结点：只有 "app" 既是单词又有孩子 'l'
    for (const char* w : ws) {
        int u = t.findNode(w);
        if (t.nodes[u].endCnt > 0 && t.hasChild(u))
            cout << "      \"" << w << "\": endCnt=" << t.nodes[u].endCnt
                 << ", passCnt=" << t.nodes[u].passCnt << endl;
    }

    /* (2) 练习 2：search 与 startsWith 的区别 */
    cout << "(2) search 与 startsWith 的区别" << endl;
    cout << "    search(\"app\")      = " << (t.search("app") ? "true" : "false")
         << "（app 是完整单词）" << endl;
    cout << "    search(\"ap\")       = " << (t.search("ap") ? "true" : "false")
         << "（ap 只是前缀，未单独插入）" << endl;
    cout << "    startsWith(\"ap\")   = " << (t.startsWith("ap") ? "true" : "false")
         << "（路径存在即可）" << endl;
    cout << "    countPrefix(\"ca\")  = " << t.countPrefix("ca")
         << "（cat/capture/car）" << endl;
    cout << "    countPrefix(\"cap\") = " << t.countPrefix("cap")
         << "（capture）" << endl;

    /* (3) 练习 3：删除 App 与剪枝 */
    cout << "(3) 删除 app 与剪枝" << endl;
    t.erase("app");
    cout << "    删除 app 后 countPrefix(\"app\") = " << t.countPrefix("app")
         << "（apple 仍经过）" << endl;
    cout << "    结点 \"app\" 是否被剪枝？"
         << (t.findNode("app") == -1 ? "是" : "否")
         << "（passCnt=1>0，不能剪）" << endl;
    t.erase("apple");
    t.erase("ape");
    cout << "    再删 apple、ape 后 startsWith(\"ap\") = "
         << (t.startsWith("ap") ? "true" : "false")
         << "（a-p 路径 passCnt 归零被剪）" << endl;
    cout << "    剩余单词数（字典序）：";
    {
        vector<string> v = t.words();
        for (size_t i = 0; i < v.size(); ++i) {
            if (i) cout << " ";
            cout << v[i];
        }
        cout << endl;
    }

    /* (4) 练习 4：字典序遍历与 std::set 对照 */
    cout << "(4) 字典序遍历，与 std::set 对照" << endl;
    Trie t2;
    const char* ws2[] = {"zoo", "apple", "app", "banana", "ape"};
    set<string> st;
    for (const char* w : ws2) { t2.insert(w); st.insert(w); }
    vector<string> v2 = t2.words();
    cout << "    Trie 前序 : ";
    for (size_t i = 0; i < v2.size(); ++i) { if (i) cout << " "; cout << v2[i]; }
    cout << endl;
    cout << "    std::set : ";
    bool first = true;
    for (const string& w : st) { if (!first) cout << " "; first = false; cout << w; }
    cout << endl;
    cout << "    两者一致？" << (v2 == vector<string>(st.begin(), st.end()) ? "是" : "否") << endl;

    /* (5) 练习 5：复杂度场景分析（文字结论） */
    cout << "(5) Trie 与「排序数组+二分」对比" << endl;
    cout << "    精确查找长10单词：Trie O(10)；排序+二分 O(10·log1e5)≈O(10·17)" << endl;
    cout << "    枚举以 pre 开头：Trie O(|pre|)+子树大小；二分需排序后顺序扫，前缀稀疏时仍要扫描相邻区间" << endl;
    cout << "    结论：前缀/字典序密集 → Trie 更合适；只需精确查找且前缀稀疏 → 散列表更省空间" << endl;
    cout << "    前缀几乎不共享时 M≈N·L，Trie 空间退化为 O(N·L·σ)，反而比散列表浪费" << endl;

    cout << "========== 验证结束 ==========" << endl;
    return 0;
}

/* ============================================================
 * 预期输出（由实际运行回填，逐行核对）：
========== Trie 树验证 ==========
(1) 插入 app, apple, ape, cat, capture, car
    结点总数(含根) = 16
    countPrefix("ap") = 3（app/apple/ape 都经过 a-p）
    endCnt>0 且还有孩子的结点（某单词是另一单词的前缀）：
      "app": endCnt=1, passCnt=2
(2) search 与 startsWith 的区别
    search("app")      = true（app 是完整单词）
    search("ap")       = false（ap 只是前缀，未单独插入）
    startsWith("ap")   = true（路径存在即可）
    countPrefix("ca")  = 3（cat/capture/car）
    countPrefix("cap") = 1（capture）
(3) 删除 app 与剪枝
    删除 app 后 countPrefix("app") = 1（apple 仍经过）
    结点 "app" 是否被剪枝？否（passCnt=1>0，不能剪）
    再删 apple、ape 后 startsWith("ap") = false（a-p 路径 passCnt 归零被剪）
    剩余单词数（字典序）：capture car cat
(4) 字典序遍历，与 std::set 对照
    Trie 前序 : ape app apple banana zoo
    std::set : ape app apple banana zoo
    两者一致？是
(5) Trie 与「排序数组+二分」对比
    精确查找长10单词：Trie O(10)；排序+二分 O(10·log1e5)≈O(10·17)
    枚举以 pre 开头：Trie O(|pre|)+子树大小；二分需排序后顺序扫，前缀稀疏时仍要扫描相邻区间
    结论：前缀/字典序密集 → Trie 更合适；只需精确查找且前缀稀疏 → 散列表更省空间
    前缀几乎不共享时 M≈N·L，Trie 空间退化为 O(N·L·σ)，反而比散列表浪费
========== 验证结束 ==========
 * ============================================================ */
