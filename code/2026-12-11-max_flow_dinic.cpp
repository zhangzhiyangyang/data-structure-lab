// 网络流之最大流（Dinic 算法）与最小割
// 配套笔记：notes/2026-12-11-网络流最大流与最小割.md
// 编译：g++ -std=c++17 -Wall -Wextra -o maxflow code/2026-12-11-max_flow_dinic.cpp
//
// 覆盖内容：
//   (1) 经典图（CLRS 教材例）求最大流              —— 练习 1
//   (2) 同一图的最小割容量与割边还原               —— 练习 2
//   (3) 二分图最大匹配（建模为最大流）             —— 练习 3
//   (4) 边不相交路径数（单位容量最大流）           —— 练习 4
//   (5) 边界情况：s == t、以及 s 到 t 不连通        —— 练习 5
//   (6) 与 Edmonds-Karp 随机对拍，验证 Dinic 正确
//
// 核心思想：
//   max-flow min-cut theorem：最大流的值等于最小割的容量。
//   Dinic = BFS 分层 + DFS 只沿「层号 +1」的边找阻塞流 + 当前弧优化。

#include <algorithm>
#include <climits>
#include <iostream>
#include <queue>
#include <random>
#include <utility>
#include <vector>

using namespace std;

// ==================== 一、Dinic 最大流 ====================

class Dinic {
public:
    // 一条有向边。反向边与它在残量网络中成对出现。
    struct Edge {
        int to;         // 这条边指向的顶点
        int rev;        // 反向边在 g_[to] 里的下标，用来 O(1) 找到它
        long long cap;  // 剩余容量（正向边可继续推送的量）
    };

    explicit Dinic(int n) : n_(n), g_(n), level_(n), it_(n) {}

    // 加一条 u -> v、容量为 cap 的有向边，同时建立容量 0 的反向边
    void addEdge(int u, int v, long long cap) {
        // 正向边：rev 指向「即将加入 g_[v] 的那条反向边」的下标
        g_[u].push_back({v, static_cast<int>(g_[v].size()), cap});
        // 反向边：rev 指回正向边在 g_[u] 里的下标
        g_[v].push_back({u, static_cast<int>(g_[u].size()) - 1, 0});
    }

    // 求源点 s 到汇点 t 的最大流
    long long maxFlow(int s, int t) {
        if (s == t) return 0;                    // 源汇重合，按定义流为 0
        long long flow = 0;
        while (bfs(s, t)) {                      // 只要残量网络里还有 s->t 通路
            fill(it_.begin(), it_.end(), 0);     // 每一轮分层重置当前弧
            while (true) {
                long long pushed = dfs(s, t, LLONG_MAX);
                if (pushed == 0) break;          // 本轮阻塞流已榨干
                flow += pushed;
            }
        }
        return flow;
    }

    // 最大流求完后调用：在残量网络上从 s 出发 BFS，
    // 能到达的点集就是最小割的 S 侧（源侧）。
    vector<char> minCutSet(int s) {
        vector<char> vis(n_, false);
        queue<int> q;
        vis[s] = true;
        q.push(s);
        while (!q.empty()) {
            int u = q.front();
            q.pop();
            for (const Edge& e : g_[u]) {
                if (e.cap > 0 && !vis[e.to]) {   // 只沿还有剩余容量的边走
                    vis[e.to] = true;
                    q.push(e.to);
                }
            }
        }
        return vis;
    }

private:
    int n_;                    // 顶点数
    vector<vector<Edge>> g_;   // 邻接表：g_[u] 保存从 u 出发的边
    vector<int> level_;        // BFS 分层：到源点的最少边数，-1 表示不可达
    vector<int> it_;           // 当前弧：记录每个点扫到了第几条边

    // BFS 建立分层图，返回汇点 t 是否可达
    bool bfs(int s, int t) {
        fill(level_.begin(), level_.end(), -1);
        queue<int> q;
        level_[s] = 0;
        q.push(s);
        while (!q.empty()) {
            int u = q.front();
            q.pop();
            for (const Edge& e : g_[u]) {
                if (e.cap > 0 && level_[e.to] < 0) {
                    level_[e.to] = level_[u] + 1;
                    q.push(e.to);
                }
            }
        }
        return level_[t] >= 0;
    }

    // 在分层图上沿「层号 +1」的方向找一条增广路，返回可推送量
    long long dfs(int u, int t, long long f) {
        if (u == t) return f;
        // it_[u] 用引用，扫过的无用边不会在本轮重复访问（当前弧优化）
        for (int& i = it_[u]; i < static_cast<int>(g_[u].size()); ++i) {
            Edge& e = g_[u][i];
            if (e.cap > 0 && level_[e.to] == level_[u] + 1) {
                long long d = dfs(e.to, t, min(f, e.cap));
                if (d > 0) {
                    e.cap -= d;                 // 正向边剩余容量减少
                    g_[e.to][e.rev].cap += d;   // 反向边剩余容量增加（退流）
                    return d;
                }
            }
        }
        return 0;                                // 这个点已无可用出边
    }
};

// 保存原始边，用于还原最小割（Dinic 会修改 cap，不能直接回读）
struct OrigEdge {
    int u, v;
    long long cap;
};

// ==================== 二、Edmonds-Karp（仅用于对拍） ====================
// 朴素 BFS 找增广路，用容量矩阵维护残量。规模小，只作正确性对照。
long long maxFlowEK(int n, const vector<OrigEdge>& edges, int s, int t) {
    if (s == t) return 0;
    vector<vector<long long>> cap(n, vector<long long>(n, 0));
    for (const auto& e : edges) cap[e.u][e.v] += e.cap; // 平行边容量叠加
    long long flow = 0;
    while (true) {
        vector<int> pre(n, -1);
        pre[s] = s;
        queue<int> q;
        q.push(s);
        while (!q.empty() && pre[t] == -1) {
            int u = q.front();
            q.pop();
            for (int v = 0; v < n; ++v) {
                if (pre[v] == -1 && cap[u][v] > 0) {
                    pre[v] = u;
                    q.push(v);
                }
            }
        }
        if (pre[t] == -1) break;                 // 再也找不到增广路
        long long aug = LLONG_MAX;
        for (int v = t; v != s; v = pre[v]) aug = min(aug, cap[pre[v]][v]);
        for (int v = t; v != s; v = pre[v]) {    // 沿路径更新残量
            cap[pre[v]][v] -= aug;
            cap[v][pre[v]] += aug;
        }
        flow += aug;
    }
    return flow;
}

// 构建 CLRS 教材经典最大流图（6 个顶点）
// 顶点：0=s, 1=v1, 2=v2, 3=v3, 4=v4, 5=t
vector<OrigEdge> buildClrsGraph() {
    return {
        {0, 1, 16}, {0, 2, 13}, {1, 2, 10}, {2, 1, 4}, {1, 3, 12},
        {3, 2, 9},  {2, 4, 14}, {4, 3, 7},  {3, 5, 20}, {4, 5, 4},
    };
}

int main() {
    // ---------- (1) 经典图最大流 ----------
    cout << "===== (1) 经典图最大流（CLRS） =====\n";
    {
        int n = 6, s = 0, t = 5;
        vector<OrigEdge> es = buildClrsGraph();
        Dinic din(n);
        for (const auto& e : es) din.addEdge(e.u, e.v, e.cap);
        cout << "最大流 = " << din.maxFlow(s, t) << "\n"; // 期望 23
    }

    // ---------- (2) 最小割容量与割边还原 ----------
    cout << "\n===== (2) 最小割容量与割边 =====\n";
    {
        int n = 6, s = 0, t = 5;
        vector<OrigEdge> es = buildClrsGraph();
        Dinic din(n);
        for (const auto& e : es) din.addEdge(e.u, e.v, e.cap);
        long long mf = din.maxFlow(s, t);
        vector<char> inS = din.minCutSet(s);     // S 侧可达点
        cout << "最小割边（从 S 侧指向 T 侧）：\n";
        long long cutCap = 0;
        for (const auto& e : es) {
            if (inS[e.u] && !inS[e.v] && e.cap > 0) {
                cout << "  " << e.u << " -> " << e.v
                     << "  容量 " << e.cap << "\n";
                cutCap += e.cap;
            }
        }
        cout << "最小割容量 = " << cutCap
             << "（应等于最大流 " << mf << "）\n";
    }

    // ---------- (3) 二分图最大匹配 ----------
    cout << "\n===== (3) 二分图最大匹配（建模为最大流） =====\n";
    {
        // 左部 0..3，右部 4..7，源点 8，汇点 9
        int n = 10, s = 8, t = 9;
        Dinic din(n);
        // 左侧同学喜欢的右侧任务（左 -> 右）
        vector<pair<int, int>> likes = {
            {0, 4}, {0, 5}, {1, 4}, {2, 5}, {2, 6}, {2, 7}, {3, 6}};
        for (int i = 0; i < 4; ++i) din.addEdge(s, i, 1);        // 源 -> 每个左点
        for (int j = 0; j < 4; ++j) din.addEdge(4 + j, t, 1);    // 每个右点 -> 汇
        for (const auto& p : likes) din.addEdge(p.first, p.second, 1);
        cout << "最大匹配数 = " << din.maxFlow(s, t) << "\n";     // 期望 4
    }

    // ---------- (4) 边不相交路径数 ----------
    cout << "\n===== (4) 边不相交路径数（单位容量） =====\n";
    {
        // 0=s, 1=a, 2=b, 3=t，每条边容量均为 1
        int n = 4, s = 0, t = 3;
        vector<OrigEdge> es = {
            {0, 1, 1}, {0, 2, 1}, {1, 3, 1}, {2, 3, 1}, {1, 2, 1}};
        Dinic din(n);
        for (const auto& e : es) din.addEdge(e.u, e.v, e.cap);
        cout << "最多边不相交路径数 = " << din.maxFlow(s, t) << "\n"; // 期望 2
    }

    // ---------- (5) 边界情况 ----------
    cout << "\n===== (5) 边界情况 =====\n";
    {
        Dinic d1(1);
        cout << "(5a) s == t 时最大流 = " << d1.maxFlow(0, 0) << "\n"; // 0

        Dinic d2(2); // 0 与 1 之间没有任何边
        cout << "(5b) 不连通时最大流 = " << d2.maxFlow(0, 1) << "\n";  // 0

        Dinic d3(2); // 只有 1 -> 0 的边，0 到 1 方向仍不可达
        d3.addEdge(1, 0, 5);
        cout << "(5c) 边方向相反时最大流 = " << d3.maxFlow(0, 1) << "\n"; // 0
    }

    // ---------- (6) 与 Edmonds-Karp 随机对拍 ----------
    cout << "\n===== (6) 与 Edmonds-Karp 随机对拍 =====\n";
    {
        mt19937 rng(20261211);   // 固定种子，结果可复现
        int agree = 0;
        const int rounds = 200;
        for (int iter = 0; iter < rounds; ++iter) {
            int n = 2 + static_cast<int>(rng() % 7); // 2..8 个点
            int s = 0, t = n - 1;
            int m = static_cast<int>(rng() % (n * 2 + 1)); // 边数
            vector<OrigEdge> es;
            for (int k = 0; k < m; ++k) {
                int u = static_cast<int>(rng() % n);
                int v = static_cast<int>(rng() % n);
                if (u == v) continue;            // 跳过自环
                long long c = 1 + static_cast<long long>(rng() % 10);
                es.push_back({u, v, c});
            }
            Dinic din(n);
            for (const auto& e : es) din.addEdge(e.u, e.v, e.cap);
            long long a = din.maxFlow(s, t);
            long long b = maxFlowEK(n, es, s, t);
            if (a == b) {
                ++agree;
            } else {
                cout << "  不一致：n=" << n << " dinic=" << a
                     << " ek=" << b << "\n";
            }
        }
        cout << "对拍 " << rounds << " 组，一致 " << agree << " 组\n"; // 200/200
    }

    return 0;
}

// ==================== 预期输出 ====================
//
// ===== (1) 经典图最大流（CLRS） =====
// 最大流 = 23
//
// ===== (2) 最小割容量与割边 =====
// 最小割边（从 S 侧指向 T 侧）：
//   1 -> 3  容量 12
//   4 -> 3  容量 7
//   4 -> 5  容量 4
// 最小割容量 = 23（应等于最大流 23）
//
// ===== (3) 二分图最大匹配（建模为最大流） =====
// 最大匹配数 = 4
//
// ===== (4) 边不相交路径数（单位容量） =====
// 最多边不相交路径数 = 2
//
// ===== (5) 边界情况 =====
// (5a) s == t 时最大流 = 0
// (5b) 不连通时最大流 = 0
// (5c) 边方向相反时最大流 = 0
//
// ===== (6) 与 Edmonds-Karp 随机对拍 =====
// 对拍 200 组，一致 200 组
