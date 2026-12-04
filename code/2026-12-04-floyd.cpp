/* ============================================================
 * Floyd 算法及复杂度分析（2026-12-04）
 * 功能：多源最短路的完整实现与验证
 *   (1) 练习 1：5 点有向图全源最短路，输出距离矩阵与 1→5 路径
 *   (2) 练习 2：含负权回路的图，验证 dist[3][3] < 0（负环检测）
 *   (3) 练习 3：展示 k=2 一轮中 dist[1][3] 由 8 变 5 的松弛过程
 *   (4) 练习 4：传递闭包（把 min/加法 换成 or/与）
 *   (5) 练习 5：无向图用 Floyd 外层 k 求最小环
 * 编译：g++ -std=c++17 -Wall -Wextra -o floyd_check floyd.cpp
 * ============================================================ */
#include <iostream>
#include <iomanip>
#include <vector>
#include <bitset>
using namespace std;

/* ---------- 公共常量 ----------
 * 顶点编号从 1 开始，最大 200 个。
 * 距离用 long long：INF 参与加法不会溢出（易错点 2） */
const int N = 205;
const long long INF = 1e18;

int n;                          // 顶点数（每个测试用例前重置）

/* dist[i][j]：i→j 当前最短距离；nxt[i][j]：i 去 j 的下一跳（路径还原用） */
long long dist[N][N];
int nxt[N][N];

/* ---------- 初始化 ----------
 * dist[i][i] = 0（易错点 4）；无边为 INF；nxt[i][j] = j（易错点 6） */
void initGraph() {
    for (int i = 1; i <= n; ++i)
        for (int j = 1; j <= n; ++j) {
            dist[i][j] = (i == j) ? 0 : INF;
            nxt[i][j]  = j;     // 默认"直飞"：想去 j，第一步就到 j
        }
}

/* ---------- 加边 ----------
 * 有向：dist[u][v] 取 min 处理重边（易错点 3）
 * 无向：额外补 dist[v][u]（易错点 5） */
void addEdge(int u, int v, long long w, bool directed) {
    if (w < dist[u][v]) { dist[u][v] = w; nxt[u][v] = v; }
    if (!directed && w < dist[v][u]) { dist[v][u] = w; nxt[v][u] = u; }
}

/* ---------- Floyd 核心：五行主循环 ----------
 * k 必须在最外层（易错点 1）；
 * dist[i][k] 为 INF 时跳过，避免无效计算（顺带防溢出） */
void floyd() {
    for (int k = 1; k <= n; ++k)            // 中转点
        for (int i = 1; i <= n; ++i) {      // 起点
            if (dist[i][k] >= INF) continue; // i 到不了 k，本轮对 i 无松弛可做
            for (int j = 1; j <= n; ++j) {  // 终点
                if (dist[k][j] >= INF) continue;
                if (dist[i][k] + dist[k][j] < dist[i][j]) {   // 松弛
                    dist[i][j] = dist[i][k] + dist[k][j];
                    nxt[i][j]  = nxt[i][k];                   // 路径还原：先照去 k 的走法走
                }
            }
        }
}

/* ---------- 只跑一轮 k 中转的松弛（练习 5 使用，结构与 floyd 的第 k 轮相同） ---------- */
void floydOneRound(int k) {
    for (int i = 1; i <= n; ++i) {
        if (dist[i][k] >= INF) continue;
        for (int j = 1; j <= n; ++j) {
            if (dist[k][j] >= INF) continue;
            if (dist[i][k] + dist[k][j] < dist[i][j]) {
                dist[i][j] = dist[i][k] + dist[k][j];
                nxt[i][j]  = nxt[i][k];
            }
        }
    }
}

/* ---------- 负环检测：扫对角线（性质 6） ---------- */
bool hasNegativeCycle() {
    for (int i = 1; i <= n; ++i)
        if (dist[i][i] < 0) return true;
    return false;
}

/* ---------- 路径还原：沿 nxt 从 s 跳到 t ---------- */
vector<int> getPath(int s, int t) {
    vector<int> path = {s};
    while (s != t) { s = nxt[s][t]; path.push_back(s); }
    return path;
}

/* ---------- 打印距离矩阵（INF 显示为 "INF"，行首带顶点号） ---------- */
void printMatrix(const char* title) {
    cout << title << "\n     ";
    for (int j = 1; j <= n; ++j) cout << setw(6) << j;
    cout << "\n";
    for (int i = 1; i <= n; ++i) {
        cout << setw(5) << i << ":";
        for (int j = 1; j <= n; ++j) {
            if (dist[i][j] >= INF) cout << setw(6) << "INF";
            else                   cout << setw(6) << dist[i][j];
        }
        cout << "\n";
    }
}

/* ============================================================
 * 练习 1：有向图 5 点，边 1→2(3) 1→3(8) 2→3(2) 3→4(-1) 4→5(4) 2→5(9)
 * 期望：dist[1][5] = 8（1→2→3→4→5 = 3+2-1+4 = 8，比直连 9 更短），
 *       dist[2][1] = INF（不可达）
 * ============================================================ */
void test1() {
    cout << "(1) 练习1：5点有向图全源最短路\n";
    n = 5;
    initGraph();
    addEdge(1, 2, 3, true);
    addEdge(1, 3, 8, true);
    addEdge(2, 3, 2, true);
    addEdge(3, 4, -1, true);
    addEdge(4, 5, 4, true);
    addEdge(2, 5, 9, true);
    floyd();
    printMatrix("  最短距离矩阵：");
    cout << "  dist[1][5] = " << dist[1][5] << "\n";
    cout << "  dist[2][1] = " << (dist[2][1] >= INF ? -1 : dist[2][1])
         << "  (-1 表示不可达，实际存 INF)\n";
    vector<int> path = getPath(1, 5);
    cout << "  1→5 路径：";
    for (size_t i = 0; i < path.size(); ++i)
        cout << path[i] << (i + 1 < path.size() ? " -> " : "\n");
    cout << "\n";
}

/* ============================================================
 * 练习 2：负权回路检测
 * 边 1→2(3) 3→4(-4) 4→5(-4) 5→3(1)：环 3→4→5→3 权和 = -4-4+1 = -7 < 0
 * 期望：dist[3][3] < 0，hasNegativeCycle() = true，
 *       且 3、4、5 互相可达的点对距离被"绕环变负"（结果无意义）
 * ============================================================ */
void test2() {
    cout << "(2) 练习2：负权回路检测\n";
    n = 5;
    initGraph();
    addEdge(1, 2, 3, true);
    addEdge(3, 4, -4, true);   // 环 3→4→5→3：-4 + (-4) + 1 = -7 < 0
    addEdge(4, 5, -4, true);
    addEdge(5, 3, 1, true);
    floyd();
    printMatrix("  距离矩阵：");
    cout << "  dist[3][3] = " << dist[3][3]
         << (dist[3][3] < 0 ? "  < 0 → 存在负权回路！" : "  未检出负环") << "\n";
    cout << "  hasNegativeCycle() = " << (hasNegativeCycle() ? "true" : "false") << "\n";
    cout << "  说明：3、4、5 互相可达，绕环一圈 -7，最短路不存在（结果无意义）\n\n";
}

/* ============================================================
 * 练习 3：手动演示 k=2 一轮里 dist[1][3] 从 8 → 5
 * 数据同练习 1（取前 3 点）。k=2 时
 * dist[1][3] = min(8, dist[1][2] + dist[2][3]) = min(8, 3+2) = 5
 * 期望输出：k=1 时无改善，k=2 松弛后变 5
 * ============================================================ */
void test3() {
    cout << "(3) 练习3：k=2 一轮对 dist[1][3] 的松弛演示\n";
    n = 3;
    initGraph();
    addEdge(1, 2, 3, true);
    addEdge(1, 3, 8, true);
    addEdge(2, 3, 2, true);
    // k=1：1 号点本身是起点，经 1 中转不会更短，dist[1][3] 保持 8
    cout << "  k=1 轮后 dist[1][3] = " << dist[1][3] << "（1 号点中转无帮助，不变）\n";
    // k=2：检查 dist[1][2] + dist[2][3] = 3 + 2 = 5 < 8
    long long before = dist[1][3];
    if (dist[1][2] + dist[2][3] < dist[1][3]) {
        dist[1][3] = dist[1][2] + dist[2][3];
        nxt[1][3] = nxt[1][2];
    }
    cout << "  k=2 松弛：dist[1][2]+dist[2][3] = " << dist[1][2] << "+" << dist[2][3]
         << " = " << dist[1][2] + dist[2][3] << " < " << before << "\n";
    cout << "  k=2 轮后 dist[1][3] = " << dist[1][3] << "（经 2 号点中转更短）\n\n";
}

/* ============================================================
 * 练习 4：传递闭包（4 点，边 1→2 2→3 3→4）
 * 期望：reach[1][4]=true（1→2→3→4 间接可达），reach[4][1]=false
 * ============================================================ */
void test4() {
    cout << "(4) 练习4：传递闭包（Warshall）\n";
    const int m = 4;
    bitset<8> reach[9];                     // reach[i][j] = i 可达 j
    // 初始化：直连边 + 自身可达
    reach[1][2] = reach[2][3] = reach[3][4] = true;
    for (int i = 1; i <= m; ++i) reach[i][i] = true;
    // 与 Floyd 同构的三重循环：min/加法 换成 or/与
    for (int k = 1; k <= m; ++k)
        for (int i = 1; i <= m; ++i)
            if (reach[i][k])
                reach[i] |= reach[k];       // i 经 k 能到的，都并入 i 的可达集
    // 打印可达矩阵（T/F）
    cout << "  reach 矩阵：\n     ";
    for (int j = 1; j <= m; ++j) cout << setw(3) << j;
    cout << "\n";
    for (int i = 1; i <= m; ++i) {
        cout << setw(5) << i << ":";
        for (int j = 1; j <= m; ++j) cout << setw(3) << (reach[i][j] ? 'T' : 'F');
        cout << "\n";
    }
    cout << "  reach[1][4] = " << (reach[1][4] ? "true" : "false")
         << "，reach[4][1] = " << (reach[4][1] ? "true" : "false") << "\n\n";
}

/* ============================================================
 * 练习 5：无向图最小环
 * 边 1-2(1) 2-3(2) 3-4(3) 4-1(4) 1-3(10)
 * Floyd 求法：外层 k，枚举 i<j<k，ans = min(ans, dist[i][j] + w(k,i) + w(k,j))
 * 期望：最小环 = 1-2-3-4-1，权值和 = 1+2+3+4 = 10
 * ============================================================ */
void test5() {
    cout << "(5) 练习5：无向图最小环\n";
    n = 4;
    initGraph();
    long long w[N][N] = {};                 // 原始边权（与 dist 分开存）
    auto addU = [&](int u, int v, long long ww) {
        addEdge(u, v, ww, false);
        w[u][v] = w[v][u] = ww;
    };
    addU(1, 2, 1);
    addU(2, 3, 2);
    addU(3, 4, 3);
    addU(4, 1, 4);
    addU(1, 3, 10);
    long long best = INF;
    int bi = 0, bj = 0, bk = 0;
    for (int k = 1; k <= n; ++k) {
        // 在用 k 中转前，先检查"经过 k 的环"：i<j<k 保证三点互异
        for (int i = 1; i < k; ++i)
            for (int j = i + 1; j < k; ++j)
                if (dist[i][j] < INF && w[k][i] > 0 && w[k][j] > 0)
                    if (dist[i][j] + w[k][i] + w[k][j] < best) {
                        best = dist[i][j] + w[k][i] + w[k][j];
                        bi = i; bj = j; bk = k;
                    }
        floydOneRound(k);                   // 完成第 k 轮中转松弛
    }
    cout << "  最小环权值和 = " << best << "（由顶点 " << bi << ", " << bj << ", " << bk
         << " 构成，即 1-2-3-4-1 环）\n";
    cout << "  1-3 直边(10)不参与最优环：它与 1-2-3 路径(1+2=3)组成的环 = 13 > 10\n\n";
}

int main() {
    cout << "Floyd 算法及复杂度分析 —— 配套测试\n\n";
    test1();
    test2();
    test3();
    test4();
    test5();
    return 0;
}

/* ============================================================
 * 预期输出
 * ============================================================
Floyd 算法及复杂度分析 —— 配套测试

(1) 练习1：5点有向图全源最短路
  最短距离矩阵：
          1     2     3     4     5
    1:     0     3     5     4     8
    2:   INF     0     2     1     5
    3:   INF   INF     0    -1     3
    4:   INF   INF   INF     0     4
    5:   INF   INF   INF   INF     0
  dist[1][5] = 8
  dist[2][1] = -1  (-1 表示不可达，实际存 INF)
  1→5 路径：1 -> 2 -> 3 -> 4 -> 5

(2) 练习2：负权回路检测
  距离矩阵：
          1     2     3     4     5
    1:     0     3   INF   INF   INF
    2:   INF     0   INF   INF   INF
    3:   INF   INF    -7   -11   -15
    4:   INF   INF    -3    -7   -11
    5:   INF   INF    -6   -10   -14
  dist[3][3] = -7  < 0 → 存在负权回路！
  hasNegativeCycle() = true
  说明：3、4、5 互相可达，绕环一圈 -7，最短路不存在（结果无意义）

(3) 练习3：k=2 一轮对 dist[1][3] 的松弛演示
  k=1 轮后 dist[1][3] = 8（1 号点中转无帮助，不变）
  k=2 松弛：dist[1][2]+dist[2][3] = 3+2 = 5 < 8
  k=2 轮后 dist[1][3] = 5（经 2 号点中转更短）

(4) 练习4：传递闭包（Warshall）
  reach 矩阵：
       1  2  3  4
    1:  T  T  T  T
    2:  F  T  T  T
    3:  F  F  T  T
    4:  F  F  F  T
  reach[1][4] = true，reach[4][1] = false

(5) 练习5：无向图最小环
  最小环权值和 = 10（由顶点 1, 3, 4 构成，即 1-2-3-4-1 环）
  1-3 直边(10)不参与最优环：它与 1-2-3 路径(1+2=3)组成的环 = 13 > 10
 * ============================================================ */
