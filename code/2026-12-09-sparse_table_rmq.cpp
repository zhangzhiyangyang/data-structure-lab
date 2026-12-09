// ST 表与 RMQ：用 O(n log n) 预处理换 O(1) 区间最值查询（仅限静态数组、幂等运算）
// 配套笔记：notes/2026-12-09-ST表与RMQ.md
// 编译：g++ -std=c++17 -Wall -Wextra -o rmq code/2026-12-09-sparse_table_rmq.cpp
//
// 覆盖内容：
//   (1) 一维 RMQ（最大/最小）        —— 练习 1：模板题，含 l == r 的退化区间
//   (2) 随机对拍                     —— 与暴力 O(n) 扫描逐组比对，验证正确性
//   (3) 打印建表各层                 —— 练习 2：看清 f[k][i] 怎么一层层长出来
//   (4) 区间 GCD                     —— 练习 3：把 op 换成 gcd，表结构完全复用
//   (5) 欧拉序 + ST 表求 LCA         —— 练习 4：单次查询 O(1) 的最近公共祖先
//   (6) 二维 RMQ（子矩阵最大值）     —— 定理 6：4 个角点查表，O(1)
//   (7) 区间极差（最大值 - 最小值）  —— 练习 5：两张表配合使用
//
// 核心思想：
//   若 op 满足结合律且幂等（op(x, x) == x，如 max/min/gcd/按位与），
//   那么用两个长度 2^k 的块"重叠覆盖"查询区间不会算错，
//   于是查询只需两次查表 + 一次合并 = O(1)。

#include <algorithm>
#include <iostream>
#include <limits>
#include <numeric>
#include <random>
#include <string>
#include <vector>

// ==================== 一、幂等运算（op 对象） ====================

// 最大值运算
struct MaxOp {
    int operator()(int a, int b) const { return a > b ? a : b; }
};

// 最小值运算
struct MinOp {
    int operator()(int a, int b) const { return a < b ? a : b; }
};

// 最大公约数运算（gcd(x, x) == x，是幂等的，所以也能用 ST 表）
struct GcdOp {
    int operator()(int a, int b) const { return std::gcd(a, b); }
};

// 返回"深度更小的下标"的运算，专供 LCA 使用：表里存下标，比较时才看深度
struct ArgMinByDepth {
    const std::vector<int>* dep = nullptr; // 指向欧拉序对应的深度数组
    int operator()(int i, int j) const {
        return (*dep)[i] <= (*dep)[j] ? i : j; // 深度相同取较小下标，结果更稳定
    }
};

// ==================== 二、一维 ST 表 ====================

// T 是元素类型，Op 是幂等运算
template <typename T, typename Op>
class SparseTable {
public:
    SparseTable() = default;

    // 构造即建表
    SparseTable(const std::vector<T>& a, Op op) { build(a, op); }

    // 建表：先算 lg 表，再逐层两两合并
    void build(const std::vector<T>& a, Op op) {
        n_ = static_cast<int>(a.size());
        op_ = op;

        // lg_[len] = floor(log2(len))，整数递推，避免浮点 log2 的误差
        lg_.assign(n_ + 1, 0);
        for (int i = 2; i <= n_; ++i) lg_[i] = lg_[i / 2] + 1;

        int K = lg_[n_] + 1; // 层数：0..K-1，第 k 层块长 2^k
        f_.assign(K, std::vector<T>(n_));
        if (n_ == 0) return;

        // 第 0 层：元素本身
        for (int i = 0; i < n_; ++i) f_[0][i] = a[i];

        // 第 k 层 = 两个第 k-1 层的块拼起来
        for (int k = 1; k < K; ++k) {
            int half = 1 << (k - 1); // 半块长度
            for (int i = 0; i + (1 << k) <= n_; ++i)
                f_[k][i] = op_(f_[k - 1][i], f_[k - 1][i + half]);
        }
    }

    // 查询 [l, r]（闭区间）：两块重叠覆盖，O(1)
    T query(int l, int r) const {
        int k = lg_[r - l + 1];
        return op_(f_[k][l], f_[k][r - (1 << k) + 1]);
    }

    int size() const { return n_; }

    // 打印每一层的有效部分，用来观察建表过程
    void printLevels(const std::string& title) const {
        std::cout << "    " << title << std::endl;
        for (int k = 0; k < static_cast<int>(f_.size()); ++k) {
            int cnt = n_ - (1 << k) + 1; // 该层有效元素个数
            std::cout << "      k=" << k << " (len " << (1 << k) << "):";
            for (int i = 0; i < cnt; ++i) std::cout << ' ' << f_[k][i];
            std::cout << std::endl;
        }
    }

private:
    int n_ = 0;
    Op op_{};
    std::vector<int> lg_;           // lg_[len] = floor(log2(len))
    std::vector<std::vector<T>> f_; // f_[k][i]：从 i 开始、长 2^k 的区间最值
};

// ==================== 三、二维 ST 表（子矩阵最值） ====================

class SparseTable2D {
public:
    void build(const std::vector<std::vector<int>>& a) {
        n_ = static_cast<int>(a.size());
        m_ = n_ > 0 ? static_cast<int>(a[0].size()) : 0;
        if (n_ == 0 || m_ == 0) return;

        lgN_.assign(n_ + 1, 0);
        lgM_.assign(m_ + 1, 0);
        for (int i = 2; i <= n_; ++i) lgN_[i] = lgN_[i / 2] + 1;
        for (int j = 2; j <= m_; ++j) lgM_[j] = lgM_[j / 2] + 1;

        int K1 = lgN_[n_] + 1;
        int K2 = lgM_[m_] + 1;
        // st_[k1][k2] 是一个长 n*m 的扁平矩阵：下标 i*m + j
        st_.assign(K1, std::vector<std::vector<int>>(K2, std::vector<int>(n_ * m_, 0)));

        // 第 (0,0) 层：原矩阵
        for (int i = 0; i < n_; ++i)
            for (int j = 0; j < m_; ++j) st_[0][0][i * m_ + j] = a[i][j];

        // 先横向扩展（k1 = 0）
        for (int k2 = 1; k2 < K2; ++k2) {
            int half = 1 << (k2 - 1);
            int len2 = 1 << k2;
            for (int i = 0; i < n_; ++i)
                for (int j = 0; j + len2 <= m_; ++j) {
                    int base = i * m_ + j;
                    st_[0][k2][base] = std::max(st_[0][k2 - 1][base], st_[0][k2 - 1][base + half]);
                }
        }

        // 再纵向逐层合并（k1 >= 1）
        for (int k1 = 1; k1 < K1; ++k1) {
            int half = 1 << (k1 - 1);
            int len1 = 1 << k1;
            for (int k2 = 0; k2 < K2; ++k2) {
                int len2 = 1 << k2;
                for (int i = 0; i + len1 <= n_; ++i)
                    for (int j = 0; j + len2 <= m_; ++j) {
                        int base = i * m_ + j;
                        int below = (i + half) * m_ + j;
                        st_[k1][k2][base] =
                            std::max(st_[k1 - 1][k2][base], st_[k1 - 1][k2][below]);
                    }
            }
        }
    }

    // 查询子矩阵 [r1..r2] × [c1..c2] 的最大值：4 个角点查表
    int queryMax(int r1, int c1, int r2, int c2) const {
        int k1 = lgN_[r2 - r1 + 1];
        int k2 = lgM_[c2 - c1 + 1];
        int r3 = r2 - (1 << k1) + 1;
        int c3 = c2 - (1 << k2) + 1;
        int best = std::numeric_limits<int>::min();
        const int rs[2] = {r1, r3};
        const int cs[2] = {c1, c3};
        for (int x = 0; x < 2; ++x)
            for (int y = 0; y < 2; ++y)
                best = std::max(best, st_[k1][k2][rs[x] * m_ + cs[y]]);
        return best;
    }

private:
    int n_ = 0, m_ = 0;
    std::vector<int> lgN_, lgM_;
    std::vector<std::vector<std::vector<int>>> st_;
};

// ==================== 四、树上 LCA（欧拉序 + ST 表） ====================

// 一次 DFS 生成欧拉序 euler、对应深度 depth、结点第一次出现的下标 first
void dfsEuler(int u, int parent, int d, const std::vector<std::vector<int>>& g,
              std::vector<int>& euler, std::vector<int>& depth, std::vector<int>& first) {
    first[u] = static_cast<int>(euler.size());
    euler.push_back(u);
    depth.push_back(d);
    for (int v : g[u]) {
        if (v == parent) continue;   // 只往子结点走
        dfsEuler(v, u, d + 1, g, euler, depth, first);
        euler.push_back(u);          // 回溯也要记一次，这是欧拉序长度 2n-1 的原因
        depth.push_back(d);
    }
}

// 暴力求最值，仅用于对拍
int bruteMax(const std::vector<int>& a, int l, int r) {
    int best = a[l];
    for (int i = l + 1; i <= r; ++i) best = std::max(best, a[i]);
    return best;
}

int bruteMin(const std::vector<int>& a, int l, int r) {
    int best = a[l];
    for (int i = l + 1; i <= r; ++i) best = std::min(best, a[i]);
    return best;
}

int main() {
    // ---------------- (1) 一维 RMQ：最大值与最小值 ----------------
    std::vector<int> a = {3, 1, 4, 1, 5, 9, 2, 6, 5, 3, 5}; // 11 个元素
    SparseTable<int, MaxOp> stMax(a, MaxOp{});
    SparseTable<int, MinOp> stMin(a, MinOp{});

    std::cout << "(1) 一维 RMQ，a = 3 1 4 1 5 9 2 6 5 3 5（n = 11）" << std::endl;
    const int queries[5][2] = {{0, 10}, {2, 5}, {6, 8}, {0, 0}, {7, 10}};
    for (const auto& q : queries) {
        int l = q[0], r = q[1];
        std::cout << "    [" << l << ", " << r << "] max = " << stMax.query(l, r)
                  << ", min = " << stMin.query(l, r) << std::endl;
    }

    // ---------------- (2) 随机对拍：ST 表 vs 暴力 ----------------
    std::mt19937 gen(20261209); // 固定种子，结果可复现
    const int n = 2000;
    std::vector<int> big(n);
    std::uniform_int_distribution<int> valueDist(-1000, 1000);
    for (int i = 0; i < n; ++i) big[i] = valueDist(gen);

    SparseTable<int, MaxOp> bigMax(big, MaxOp{});
    SparseTable<int, MinOp> bigMin(big, MinOp{});

    const int qn = 20000;
    std::uniform_int_distribution<int> idxDist(0, n - 1);
    int mismatch = 0;
    for (int t = 0; t < qn; ++t) {
        int l = idxDist(gen), r = idxDist(gen);
        if (l > r) std::swap(l, r);
        if (bigMax.query(l, r) != bruteMax(big, l, r)) ++mismatch;
        if (bigMin.query(l, r) != bruteMin(big, l, r)) ++mismatch;
    }
    std::cout << "(2) 随机对拍：n = 2000，q = 20000（种子 20261209）" << std::endl;
    if (mismatch == 0) {
        std::cout << "    与暴力扫描完全一致，未发现错误" << std::endl;
    } else {
        std::cout << "    发现 " << mismatch << " 处不一致（不应出现）" << std::endl;
    }

    // ---------------- (3) 打印建表各层（最大值版） ----------------
    std::cout << "(3) 建表过程：a = 3 1 4 1 5 9 2 6 5 3 5，最大值版" << std::endl;
    stMax.printLevels("每层 f[k][i]：");

    // ---------------- (4) 区间 GCD（换一个幂等运算） ----------------
    std::vector<int> b = {12, 18, 24, 30, 36, 42, 8};
    SparseTable<int, GcdOp> stGcd(b, GcdOp{});
    std::cout << "(4) 区间 GCD，b = 12 18 24 30 36 42 8" << std::endl;
    const int gcdQ[5][2] = {{0, 6}, {0, 0}, {2, 4}, {4, 6}, {1, 3}};
    for (const auto& q : gcdQ) {
        std::cout << "    gcd[" << q[0] << ", " << q[1] << "] = " << stGcd.query(q[0], q[1])
                  << std::endl;
    }

    // ---------------- (5) 树上 LCA ----------------
    // 树（以 1 为根）：1-2, 1-3, 2-4, 2-5, 4-6, 3-7
    const int N = 7;
    std::vector<std::vector<int>> g(N + 1);
    auto addEdge = [&g](int u, int v) {
        g[u].push_back(v);
        g[v].push_back(u);
    };
    addEdge(1, 2);
    addEdge(1, 3);
    addEdge(2, 4);
    addEdge(2, 5);
    addEdge(4, 6);
    addEdge(3, 7);

    std::vector<int> euler, depth, first(N + 1, 0);
    dfsEuler(1, 0, 0, g, euler, depth, first);

    // 在 depth 上建表：表里必须存"下标"，比较时才看深度
    // （若直接拿 depth 建表，表里存的是深度值本身，不是位置，查询结果无法映射回结点）
    std::vector<int> eulerPos(euler.size());
    std::iota(eulerPos.begin(), eulerPos.end(), 0); // 0, 1, 2, ..., 2n-2

    ArgMinByDepth argMin;
    argMin.dep = &depth;
    SparseTable<int, ArgMinByDepth> stLca(eulerPos, argMin);

    std::cout << "(5) 树上 LCA（欧拉序 + ST 表），树边：1-2 1-3 2-4 2-5 4-6 3-7" << std::endl;
    std::cout << "    欧拉序:";
    for (int x : euler) std::cout << ' ' << x;
    std::cout << std::endl;
    std::cout << "    深度  :";
    for (int d : depth) std::cout << ' ' << d;
    std::cout << std::endl;

    const int lcaQ[5][2] = {{6, 5}, {6, 7}, {4, 6}, {5, 5}, {7, 3}};
    for (const auto& q : lcaQ) {
        int u = q[0], v = q[1];
        int l = first[u], r = first[v];
        if (l > r) std::swap(l, r);
        int pos = stLca.query(l, r); // 深度最小的位置
        std::cout << "    LCA(" << u << ", " << v << ") = " << euler[pos] << "（在欧拉序 "
                  << l << ".." << r << " 中取深度最小）" << std::endl;
    }

    // ---------------- (6) 二维 RMQ：子矩阵最大值 ----------------
    std::vector<std::vector<int>> mat = {
        {3, 8, 1, 4, 9},
        {2, 7, 6, 5, 3},
        {8, 4, 9, 2, 1},
        {6, 5, 3, 7, 0},
    };
    SparseTable2D st2d;
    st2d.build(mat);

    std::cout << "(6) 二维 RMQ（4 行 5 列矩阵）：" << std::endl;
    for (const auto& row : mat) {
        std::cout << "      ";
        for (int x : row) std::cout << ' ' << x;
        std::cout << std::endl;
    }
    const int rects[5][4] = {{0, 0, 3, 4}, {1, 1, 2, 3}, {0, 0, 1, 1}, {2, 2, 3, 4}, {3, 0, 3, 4}};
    for (const auto& rc : rects) {
        std::cout << "    子矩阵 [" << rc[0] << ".." << rc[2] << "] x [" << rc[1] << ".." << rc[3]
                  << "] 最大值 = " << st2d.queryMax(rc[0], rc[1], rc[2], rc[3]) << std::endl;
    }

    // ---------------- (7) 区间极差：最大值 - 最小值 ----------------
    std::vector<int> c = {4, 9, 2, 7, 5, 1, 8};
    SparseTable<int, MaxOp> cMax(c, MaxOp{});
    SparseTable<int, MinOp> cMin(c, MinOp{});
    std::cout << "(7) 区间极差，c = 4 9 2 7 5 1 8" << std::endl;
    const int spanQ[5][2] = {{0, 6}, {1, 3}, {4, 6}, {2, 5}, {0, 0}};
    for (const auto& q : spanQ) {
        int mx = cMax.query(q[0], q[1]);
        int mn = cMin.query(q[0], q[1]);
        std::cout << "    [" << q[0] << ", " << q[1] << "] max = " << mx << ", min = " << mn
                  << ", 极差 = " << (mx - mn) << std::endl;
    }

    return 0;
}

/* ============================ 预期输出 ============================
(1) 一维 RMQ，a = 3 1 4 1 5 9 2 6 5 3 5（n = 11）
    [0, 10] max = 9, min = 1
    [2, 5] max = 9, min = 1
    [6, 8] max = 6, min = 2
    [0, 0] max = 3, min = 3
    [7, 10] max = 6, min = 3
(2) 随机对拍：n = 2000，q = 20000（种子 20261209）
    与暴力扫描完全一致，未发现错误
(3) 建表过程：a = 3 1 4 1 5 9 2 6 5 3 5，最大值版
    每层 f[k][i]：
      k=0 (len 1): 3 1 4 1 5 9 2 6 5 3 5
      k=1 (len 2): 3 4 4 5 9 9 6 6 5 5
      k=2 (len 4): 4 5 9 9 9 9 6 6
      k=3 (len 8): 9 9 9 9
(4) 区间 GCD，b = 12 18 24 30 36 42 8
    gcd[0, 6] = 2
    gcd[0, 0] = 12
    gcd[2, 4] = 6
    gcd[4, 6] = 2
    gcd[1, 3] = 6
(5) 树上 LCA（欧拉序 + ST 表），树边：1-2 1-3 2-4 2-5 4-6 3-7
    欧拉序: 1 2 4 6 4 2 5 2 1 3 7 3 1
    深度  : 0 1 2 3 2 1 2 1 0 1 2 1 0
    LCA(6, 5) = 2（在欧拉序 3..6 中取深度最小）
    LCA(6, 7) = 1（在欧拉序 3..10 中取深度最小）
    LCA(4, 6) = 4（在欧拉序 2..3 中取深度最小）
    LCA(5, 5) = 5（在欧拉序 6..6 中取深度最小）
    LCA(7, 3) = 3（在欧拉序 9..10 中取深度最小）
(6) 二维 RMQ（4 行 5 列矩阵）：
       3 8 1 4 9
       2 7 6 5 3
       8 4 9 2 1
       6 5 3 7 0
    子矩阵 [0..3] x [0..4] 最大值 = 9
    子矩阵 [1..2] x [1..3] 最大值 = 9
    子矩阵 [0..1] x [0..1] 最大值 = 8
    子矩阵 [2..3] x [2..4] 最大值 = 9
    子矩阵 [3..3] x [0..4] 最大值 = 7
(7) 区间极差，c = 4 9 2 7 5 1 8
    [0, 6] max = 9, min = 1, 极差 = 8
    [1, 3] max = 9, min = 2, 极差 = 7
    [4, 6] max = 8, min = 1, 极差 = 7
    [2, 5] max = 7, min = 1, 极差 = 6
    [0, 0] max = 4, min = 4, 极差 = 0
================================================================== */
