// Tarjan 强连通分量与缩点：一次 DFS 求出有向图的全部 SCC，再构造缩点 DAG
// 配套笔记：notes/2026-12-10-Tarjan强连通分量与缩点.md
// 编译：g++ -std=c++17 -Wall -Wextra -o scc code/2026-12-10-tarjan_scc.cpp
//
// 覆盖内容：
//   (1) Tarjan 求强连通分量             —— 练习 1
//   (2) 判断整张图是否强连通           —— 练习 2
//   (3) 缩点、去重并拓扑排序           —— 练习 3
//   (4) 在缩点 DAG 上查询可达性        —— 练习 4
//   (5) 用 SCC 解决 2-SAT              —— 练习 5
//
// 核心思想：
//   dfn[u] 是 u 第一次被访问的时间戳；low[u] 是 u 的子树能回到的最早时间戳。
//   当 low[u] == dfn[u] 时，u 是当前 SCC 的根，把 Tarjan 栈弹到 u 为止。

#include <algorithm>
#include <functional>
#include <iostream>
#include <queue>
#include <set>
#include <utility>
#include <vector>

using namespace std;

// ==================== 一、Tarjan 求强连通分量 ====================

class TarjanSCC {
public:
    explicit TarjanSCC(const vector<vector<int>>& graph)
        : n_(static_cast<int>(graph.size())), g_(graph) {
        reset();
    }

    // 对每个尚未访问的顶点启动 DFS，保证非强连通图也不会漏点
    void run() {
        reset();
        for (int u = 0; u < n_; ++u) {
            if (dfn_[u] == 0) dfs(u);
        }
    }

    int componentCount() const { return sccCount_; }
    const vector<int>& componentOf() const { return comp_; }

private:
    int n_;                         // 顶点数
    vector<vector<int>> g_; // 邻接表
    vector<int> dfn_;        // 首次访问时间戳，0 表示未访问
    vector<int> low_;        // 能到达的最小 dfn
    vector<int> comp_;       // 所属 SCC 编号
    vector<int> stk_;        // Tarjan 栈
    vector<char> inStk_;     // 是否仍在栈中
    int timer_ = 0;                 // 时间戳计数器
    int sccCount_ = 0;              // SCC 数量

    void reset() {
        dfn_.assign(n_, 0);
        low_.assign(n_, 0);
        comp_.assign(n_, -1);
        inStk_.assign(n_, false);
        stk_.clear();
        timer_ = 0;
        sccCount_ = 0;
    }

    void dfs(int u) {
        // 1.  u 第一次访问：时间戳与 low 都先记成当前时间
        dfn_[u] = low_[u] = ++timer_;
        stk_.push_back(u);
        inStk_[u] = true;

        // 2. 扫描 u 的每条出边
        for (int v : g_[u]) {
            if (dfn_[v] == 0) {
                // 树边：v 尚未访问，递归后把 v 的 low 回传
                dfs(v);
                low_[u] = min(low_[u], low_[v]);
            } else if (inStk_[v]) {
                // 回边：v 仍在栈中，只能更新为 v 的访问时间
                low_[u] = min(low_[u], dfn_[v]);
            }
            // 若 v 已访问且已出栈，说明它属于已结算的 SCC，忽略
        }

        // 3. low[u] == dfn[u]：u 是当前 SCC 的根，弹栈到 u 为止
        if (low_[u] == dfn_[u]) {
            while (true) {
                int v = stk_.back();
                stk_.pop_back();
                inStk_[v] = false;
                comp_[v] = sccCount_;
                if (v == u) break;
            }
            ++sccCount_;
        }
    }
};

// ==================== 二、编号归一化（仅为输出稳定） ====================

struct NormalizedSCC {
    vector<vector<int>> components; // 每个分量内部排序
    vector<int> compOf;                  // 重新编号后的所属分量
};

NormalizedSCC normalizeSCC(const vector<int>& oldComp,
                           int oldCount, int n) {
    vector<vector<int>> buckets(oldCount);
    for (int v = 0; v < n; ++v) buckets[oldComp[v]].push_back(v);

    vector<vector<int>> components;
    for (auto& bucket : buckets) {
        if (bucket.empty()) continue;
        sort(bucket.begin(), bucket.end());
        components.push_back(bucket);
    }
    sort(components.begin(), components.end(),
         [](const vector<int>& a, const vector<int>& b) {
             return a.front() < b.front();
         });

    vector<int> oldToNew(oldCount, -1);
    for (int i = 0; i < static_cast<int>(components.size()); ++i) {
        oldToNew[oldComp[components[i].front()]] = i;
    }

    vector<int> compOf(n);
    for (int v = 0; v < n; ++v) compOf[v] = oldToNew[oldComp[v]];
    return {components, compOf};
}

// ==================== 三、缩点、拓扑排序与可达性 ====================

struct Condensation {
    vector<vector<int>> dag; // 缩点后的邻接表
    vector<pair<int, int>> edges; // 去重后的跨分量边
};

Condensation buildCondensation(const vector<vector<int>>& g,
                               const vector<int>& comp,
                               int sccCount) {
    set<pair<int, int>> edgeSet;
    for (int u = 0; u < static_cast<int>(g.size()); ++u) {
        for (int v : g[u]) {
            int cu = comp[u], cv = comp[v];
            if (cu != cv) edgeSet.insert({cu, cv}); // 丢弃自环并去重
        }
    }

    Condensation result;
    result.dag.assign(sccCount, {});
    result.edges.assign(edgeSet.begin(), edgeSet.end());
    for (auto [cu, cv] : result.edges) result.dag[cu].push_back(cv);
    for (auto& adj : result.dag) sort(adj.begin(), adj.end());
    return result;
}

// Kahn 拓扑排序；小根堆保证相同入度下按编号优先，输出确定
vector<int> topologicalOrder(const vector<vector<int>>& dag) {
    int n = static_cast<int>(dag.size());
    vector<int> indeg(n, 0);
    for (int u = 0; u < n; ++u)
        for (int v : dag[u]) ++indeg[v];

    priority_queue<int, vector<int>, greater<int>> pq;
    for (int u = 0; u < n; ++u)
        if (indeg[u] == 0) pq.push(u);

    vector<int> order;
    while (!pq.empty()) {
        int u = pq.top();
        pq.pop();
        order.push_back(u);
        for (int v : dag[u]) {
            if (--indeg[v] == 0) pq.push(v);
        }
    }
    return order;
}

// 在 DAG 上做一次 BFS，判断 start 是否能到达 target
bool reachable(const vector<vector<int>>& dag,
               int start, int target) {
    if (start == target) return true;
    vector<char> visited(dag.size(), false);
    queue<int> q;
    q.push(start);
    visited[start] = true;
    while (!q.empty()) {
        int u = q.front();
        q.pop();
        for (int v : dag[u]) {
            if (v == target) return true;
            if (!visited[v]) {
                visited[v] = true;
                q.push(v);
            }
        }
    }
    return false;
}

// ==================== 四、2-SAT ====================

class TwoSAT {
public:
    explicit TwoSAT(int variableCount)
        : n_(variableCount), g_(2 * variableCount) {}

    // 文字编码：2*i 表示 x_i = false，2*i + 1 表示 x_i = true
    static int literal(int variable, bool value) {
        return 2 * variable + (value ? 1 : 0);
    }

    // 加入子句 (a ∨ b)：等价于 ¬a→b 且 ¬b→a
    void addClause(int a, int b) {
        g_[a ^ 1].push_back(b);
        g_[b ^ 1].push_back(a);
    }

    bool solve(vector<int>* assignment = nullptr) {
        TarjanSCC tarjan(g_);
        tarjan.run();
        const auto& comp = tarjan.componentOf();

        // 同一变量的两个文字在同一 SCC，说明既推真又推假
        for (int i = 0; i < n_; ++i) {
            if (comp[2 * i] == comp[2 * i + 1]) return false;
        }

        if (assignment != nullptr) {
            assignment->assign(n_, 0);
            for (int i = 0; i < n_; ++i) {
                // Tarjan 原始编号是弹栈顺序（近似逆拓扑），未做归一化
                (*assignment)[i] = comp[2 * i] > comp[2 * i + 1] ? 1 : 0;
            }
        }
        return true;
    }

private:
    int n_;
    vector<vector<int>> g_;
};

// ==================== 五、main 测试 ====================

int main() {
    // 构造练习图：三个 SCC 之间形成一条 DAG
    // {0,1,2} -> {3,4,5} -> {6,7}
    vector<vector<int>> g(8);
    auto addEdge = [&g](int u, int v) { g[u].push_back(v); };
    addEdge(0, 1);
    addEdge(1, 2);
    addEdge(2, 0);
    addEdge(2, 3);
    addEdge(3, 4);
    addEdge(4, 5);
    addEdge(5, 3);
    addEdge(5, 6);
    addEdge(6, 7);
    addEdge(7, 6);

    // (1) Tarjan 求 SCC
    TarjanSCC tarjan(g);
    tarjan.run();
    auto normalized = normalizeSCC(tarjan.componentOf(),
                                   tarjan.componentCount(),
                                   static_cast<int>(g.size()));
    cout << "(1) Tarjan 强连通分量\n";
    cout << "SCC count: " << normalized.components.size() << '\n';
    for (int i = 0; i < static_cast<int>(normalized.components.size()); ++i) {
        cout << "component " << i << ":";
        for (int v : normalized.components[i]) cout << ' ' << v;
        cout << '\n';
    }

    // (2) 判断整张图是否强连通：只有一个 SCC 即可
    cout << "(2) 判断强连通\n";
    cout << "graph strongly connected: "
         << (normalized.components.size() == 1 ? "true" : "false") << '\n';
    vector<vector<int>> cycle(3);
    cycle[0].push_back(1);
    cycle[1].push_back(2);
    cycle[2].push_back(0);
    TarjanSCC cycleTarjan(cycle);
    cycleTarjan.run();
    cout << "cycle graph strongly connected: "
         << (cycleTarjan.componentCount() == 1 ? "true" : "false") << '\n';

    // (3) 缩点并拓扑排序
    auto condensation = buildCondensation(g, normalized.compOf,
                                          static_cast<int>(normalized.components.size()));
    auto topo = topologicalOrder(condensation.dag);
    cout << "(3) 缩点 DAG\n";
    cout << "DAG edges:";
    for (int i = 0; i < static_cast<int>(condensation.edges.size()); ++i) {
        if (i) cout << ',';
        cout << ' ' << condensation.edges[i].first
             << "->" << condensation.edges[i].second;
    }
    cout << '\n';
    cout << "topological order:";
    for (int c : topo) cout << ' ' << c;
    cout << '\n';

    // (4) 原图可达性转化为缩点图可达性
    cout << "(4) 缩点图可达性\n";
    cout << "reachable(0, 7): "
         << (reachable(condensation.dag, normalized.compOf[0], normalized.compOf[7]) ? "true" : "false") << '\n';
    cout << "reachable(7, 0): "
         << (reachable(condensation.dag, normalized.compOf[7], normalized.compOf[0]) ? "true" : "false") << '\n';
    cout << "reachable(3, 6): "
         << (reachable(condensation.dag, normalized.compOf[3], normalized.compOf[6]) ? "true" : "false") << '\n';
    cout << "reachable(6, 3): "
         << (reachable(condensation.dag, normalized.compOf[6], normalized.compOf[3]) ? "true" : "false") << '\n';

    // (5) 2-SAT：可满足公式与矛盾公式各一组
    cout << "(5) 2-SAT\n";
    TwoSAT sat(3);
    sat.addClause(TwoSAT::literal(0, true),  TwoSAT::literal(1, true));
    sat.addClause(TwoSAT::literal(0, false), TwoSAT::literal(1, true));
    sat.addClause(TwoSAT::literal(0, true),  TwoSAT::literal(1, false));
    sat.addClause(TwoSAT::literal(1, false), TwoSAT::literal(2, true));
    vector<int> assignment;
    bool ok = sat.solve(&assignment);
    cout << "satisfiable: " << (ok ? "true" : "false") << '\n';
    if (ok) {
        cout << "assignment:";
        for (int value : assignment) cout << ' ' << value;
        cout << '\n';
    }

    TwoSAT contradiction(1);
    contradiction.addClause(TwoSAT::literal(0, true), TwoSAT::literal(0, true));
    contradiction.addClause(TwoSAT::literal(0, false), TwoSAT::literal(0, false));
    cout << "contradiction satisfiable: "
         << (contradiction.solve() ? "true" : "false") << '\n';
    return 0;
}

/*
预期输出：
(1) Tarjan 强连通分量
SCC count: 3
component 0: 0 1 2
component 1: 3 4 5
component 2: 6 7
(2) 判断强连通
graph strongly connected: false
cycle graph strongly connected: true
(3) 缩点 DAG
DAG edges: 0->1, 1->2
topological order: 0 1 2
(4) 缩点图可达性
reachable(0, 7): true
reachable(7, 0): false
reachable(3, 6): true
reachable(6, 3): false
(5) 2-SAT
satisfiable: true
assignment: 1 1 1
contradiction satisfiable: false
*/
