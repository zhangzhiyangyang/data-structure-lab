// 专题深化：线段树与树状数组（Fenwick Tree）——区间查询两大核心结构
// 覆盖：树状数组单点更新/区间和/逆序数统计；线段树建树/区间和/区间最值/单点更新；
//       懒标记线段树区间加+区间求和；树状数组差分实现区间更新+单点查询。
#include <iostream>
#include <vector>
#include <algorithm>
#include <climits>
using namespace std;

// ============================================================
// 一、树状数组 Fenwick Tree（下标 1 ~ n，内部 tree[i] 管辖区间的和）
// ============================================================
class Fenwick {
private:
    int n;                 // 元素个数（有效下标 1..n）
    vector<int> tree;      // tree[i] = 区间 [i-lowbit(i)+1, i] 的和

    // lowbit(x)：取 x 的最低位 1 所代表的值，如 lowbit(6)=2、lowbit(8)=8
    static int lowbit(int x) { return x & -x; }

public:
    // 构造函数：建一个大小为 n 的全 0 树状数组
    explicit Fenwick(int n_) : n(n_), tree(n_ + 1, 0) {}

    // 单点加：在下标 idx 处增加 delta
    // 沿着 i += lowbit(i) 向上更新所有覆盖 idx 的结点
    void add(int idx, int delta) {
        for (int i = idx; i <= n; i += lowbit(i)) {
            tree[i] += delta;
        }
    }

    // 前缀和：返回 a[1] + a[2] + ... + a[idx]
    // 沿着 i -= lowbit(i) 向上累加互不重叠的区间
    int sumPrefix(int idx) const {
        int res = 0;
        for (int i = idx; i > 0; i -= lowbit(i)) {
            res += tree[i];
        }
        return res;
    }

    // 区间和：a[l..r] = 前缀和(r) - 前缀和(l-1)
    int rangeSum(int l, int r) const {
        return sumPrefix(r) - sumPrefix(l - 1);
    }
};

// ============================================================
// 二、逆序数统计（练习 2）：先离散化，再用树状数组计数
// ============================================================
// 思路：从左到右扫描，处理 a[i] 时，树里存的是「已出现元素的排名」计数。
//       前面比 a[i] 大的个数 = i - (前面排名 <= rank 的个数) = i - sumPrefix(rank)。
long long countInversions(const vector<int>& a) {
    vector<int> vals = a;
    sort(vals.begin(), vals.end());
    // 去重，得到有序的唯一值表，元素值 -> 排名（从 1 开始）
    vals.erase(unique(vals.begin(), vals.end()), vals.end());

    int n = (int)a.size();
    Fenwick bit((int)vals.size());
    long long inv = 0;
    for (int i = 0; i < n; ++i) {
        // rank：a[i] 在排序去重表中的位置 +1（lower_bound 返回 0 基下标）
        int rank = (int)(lower_bound(vals.begin(), vals.end(), a[i]) - vals.begin()) + 1;
        inv += i - bit.sumPrefix(rank);   // i 是已出现的元素个数
        bit.add(rank, 1);
    }
    return inv;
}

// ============================================================
// 三、线段树 Segment Tree（数组模拟完全二叉树，下标 1..4n）
//     支持：建树、区间和查询、区间最大值查询、单点更新
// ============================================================
class SegTree {
private:
    int n;                 // 叶子对应的原数组长度（下标 1..n）
    vector<int> a;         // 原数组副本，a[0] 忽略
    vector<int> sum;       // sum[p]：结点 p 代表区间的元素和
    vector<int> mx;        // mx[p]：结点 p 代表区间的最大值

    // 由左右孩子更新父结点
    void pushUp(int p) {
        sum[p] = sum[p * 2] + sum[p * 2 + 1];
        mx[p] = max(mx[p * 2], mx[p * 2 + 1]);
    }

    // 建树：结点 p 对应区间 [l, r]
    void build(int p, int l, int r) {
        if (l == r) {                 // 到达叶子
            sum[p] = a[l];
            mx[p] = a[l];
            return;
        }
        int mid = (l + r) / 2;
        build(p * 2, l, mid);
        build(p * 2 + 1, mid + 1, r);
        pushUp(p);
    }

    // 区间和查询：[L, R] 与 [l, r] 的交集
    int querySum(int p, int l, int r, int L, int R) const {
        if (L <= l && r <= R) return sum[p];   // 完全覆盖，直接返回
        int mid = (l + r) / 2, res = 0;
        if (L <= mid) res += querySum(p * 2, l, mid, L, R);
        if (R > mid) res += querySum(p * 2 + 1, mid + 1, r, L, R);
        return res;
    }

    // 区间最大值查询
    int queryMax(int p, int l, int r, int L, int R) const {
        if (L <= l && r <= R) return mx[p];
        int mid = (l + r) / 2, res = INT_MIN;
        if (L <= mid) res = max(res, queryMax(p * 2, l, mid, L, R));
        if (R > mid) res = max(res, queryMax(p * 2 + 1, mid + 1, r, L, R));
        return res;
    }

    // 单点更新：把原数组 pos 位置的值改为 val
    void pointUpdate(int p, int l, int r, int pos, int val) {
        if (l == r) {
            sum[p] = val;
            mx[p] = val;
            return;
        }
        int mid = (l + r) / 2;
        if (pos <= mid) pointUpdate(p * 2, l, mid, pos, val);
        else pointUpdate(p * 2 + 1, mid + 1, r, pos, val);
        pushUp(p);
    }

public:
    // 构造：arr 下标从 1 开始，arr[0] 忽略
    explicit SegTree(const vector<int>& arr) {
        a = arr;
        n = (int)a.size() - 1;
        sum.assign(4 * n + 4, 0);
        mx.assign(4 * n + 4, 0);
        build(1, 1, n);
    }
    int rangeSum(int l, int r) const { return querySum(1, 1, n, l, r); }
    int rangeMax(int l, int r) const { return queryMax(1, 1, n, l, r); }
    void update(int pos, int val) { pointUpdate(1, 1, n, pos, val); }
};

// ============================================================
// 四、懒标记线段树（练习 4）：区间加 + 区间求和
//     lazy[p] 记录「结点 p 上尚未下推到孩子的增加值」
// ============================================================
class LazySegTree {
private:
    int n;
    vector<long long> sum;    // 区间和可能较大，用 long long
    vector<long long> lazy;   // 懒标记

    void pushUp(int p) { sum[p] = sum[p * 2] + sum[p * 2 + 1]; }

    // 对结点 p 代表的区间整体加 v：直接改 sum 与 lazy，不必下探
    void apply(int p, int l, int r, int v) {
        sum[p] += (long long)v * (r - l + 1);
        lazy[p] += v;
    }

    // 下推懒标记到左右孩子
    void pushDown(int p, int l, int r) {
        if (lazy[p] == 0) return;           // 没有待下推标记
        int mid = (l + r) / 2;
        apply(p * 2, l, mid, (int)lazy[p]);
        apply(p * 2 + 1, mid + 1, r, (int)lazy[p]);
        lazy[p] = 0;
    }

    void build(int p, int l, int r, const vector<int>& a) {
        if (l == r) { sum[p] = a[l]; return; }
        int mid = (l + r) / 2;
        build(p * 2, l, mid, a);
        build(p * 2 + 1, mid + 1, r, a);
        pushUp(p);
    }

    void rangeAdd(int p, int l, int r, int L, int R, int v) {
        if (L <= l && r <= R) { apply(p, l, r, v); return; }  // 完全覆盖
        pushDown(p, l, r);                                    // 先下推再递归
        int mid = (l + r) / 2;
        if (L <= mid) rangeAdd(p * 2, l, mid, L, R, v);
        if (R > mid) rangeAdd(p * 2 + 1, mid + 1, r, L, R, v);
        pushUp(p);
    }

    long long query(int p, int l, int r, int L, int R) {
        if (L <= l && r <= R) return sum[p];
        pushDown(p, l, r);
        int mid = (l + r) / 2;
        long long res = 0;
        if (L <= mid) res += query(p * 2, l, mid, L, R);
        if (R > mid) res += query(p * 2 + 1, mid + 1, r, L, R);
        return res;
    }

public:
    explicit LazySegTree(const vector<int>& a) {
        n = (int)a.size() - 1;              // a 下标从 1 开始
        sum.assign(4 * n + 4, 0);
        lazy.assign(4 * n + 4, 0);
        build(1, 1, n, a);
    }
    void add(int l, int r, int v) { rangeAdd(1, 1, n, l, r, v); }
    long long rangeSum(int l, int r) { return query(1, 1, n, l, r); }
};

// ============================================================
// 五、树状数组差分（练习 5）：区间更新 + 单点查询
//     在差分数组 d 上建树状数组：给 [l,r] 加 v 等价于 d[l]+=v、d[r+1]-=v；
//     查询 a[p] 的当前值 = 差分数组前缀和 = bit.sumPrefix(p)。
// ============================================================
class RangeAddPointQuery {
private:
    int n;
    Fenwick bit;   // 建立在差分数组上的树状数组
public:
    explicit RangeAddPointQuery(int n_) : n(n_), bit(n_) {}
    // 区间更新：把 [l, r] 每个元素都加 v
    void rangeAdd(int l, int r, int v) {
        bit.add(l, v);
        if (r + 1 <= n) bit.add(r + 1, -v);   // r+1 越界则无需减
    }
    // 单点查询：返回下标 p 处元素当前的值
    int pointQuery(int p) const { return bit.sumPrefix(p); }
};

// ============================================================
// main：逐题测试，输出标签与笔记练习一一对应
// ============================================================
int main() {
    cout << "======= (1) 树状数组：单点更新 + 区间和 =======\n";
    {
        // 下标 1..8，a[0] 占位
        int a[] = { 0, 2, 5, 1, 6, 3, 8, 4, 7 };
        Fenwick bit(8);
        for (int i = 1; i <= 8; ++i) bit.add(i, a[i]);
        cout << "前缀和 sumPrefix(6) = " << bit.sumPrefix(6) << "\n";
        cout << "区间和 [3,6] = " << bit.rangeSum(3, 6) << "\n";
        bit.add(4, 3);   // a[4]: 6 -> 9
        cout << "a[4]+=3 后，区间和 [3,6] = " << bit.rangeSum(3, 6) << "\n";
        cout << "a[4]+=3 后，前缀和 sumPrefix(6) = " << bit.sumPrefix(6) << "\n";
    }

    cout << "\n======= (2) 树状数组：逆序数（离散化）=======\n";
    {
        vector<int> a = { 300, 100, 400, 200, 500 };
        cout << "数组: ";
        for (size_t i = 0; i < a.size(); ++i) { if (i) cout << " "; cout << a[i]; }
        cout << "\n";
        cout << "逆序数 = " << countInversions(a) << "\n";
    }

    cout << "\n======= (3) 线段树：区间和 / 区间最值 / 单点更新 =======\n";
    {
        vector<int> a = { 0, 1, 3, 2, 5, 4, 6, 7, 8 };  // 下标 1..8
        SegTree st(a);
        cout << "区间和 [2,5] = " << st.rangeSum(2, 5) << "\n";
        cout << "区间最大值 [2,5] = " << st.rangeMax(2, 5) << "\n";
        st.update(3, 10);   // a[3]: 2 -> 10
        cout << "a[3]=10 后，区间和 [2,5] = " << st.rangeSum(2, 5) << "\n";
        cout << "a[3]=10 后，区间最大值 [2,5] = " << st.rangeMax(2, 5) << "\n";
        cout << "a[3]=10 后，全局和 [1,8] = " << st.rangeSum(1, 8) << "\n";
    }

    cout << "\n======= (4) 懒标记线段树：区间加 + 区间求和 =======\n";
    {
        vector<int> a = { 0, 1, 1, 1, 1, 1, 1, 1, 1 };  // 下标 1..8，初值全 1
        LazySegTree st(a);
        st.add(2, 6, 5);    // [2,6] 每个元素 +5
        cout << "[2,6]+5 后，区间和 [1,8] = " << st.rangeSum(1, 8) << "\n";
        cout << "[2,6]+5 后，区间和 [3,5] = " << st.rangeSum(3, 5) << "\n";
        st.add(1, 4, 2);    // [1,4] 每个元素再 +2
        cout << "[1,4]+2 后，区间和 [1,4] = " << st.rangeSum(1, 4) << "\n";
        cout << "[1,4]+2 后，区间和 [1,8] = " << st.rangeSum(1, 8) << "\n";
    }

    cout << "\n======= (5) 树状数组差分：区间更新 + 单点查询 =======\n";
    {
        RangeAddPointQuery q(6);
        q.rangeAdd(2, 5, 3);   // [2,5] 每个元素 +3
        q.rangeAdd(4, 6, 2);   // [4,6] 每个元素 +2
        cout << "两次区间更新后各点值: ";
        for (int p = 1; p <= 6; ++p) {
            if (p > 1) cout << " ";
            cout << q.pointQuery(p);
        }
        cout << "\n";
    }

    return 0;
}

/* ============================================================
预期输出（g++ -std=c++17 -Wall -Wextra，零警告零错误）：
======= (1) 树状数组：单点更新 + 区间和 =======
前缀和 sumPrefix(6) = 25
区间和 [3,6] = 18
a[4]+=3 后，区间和 [3,6] = 21
a[4]+=3 后，前缀和 sumPrefix(6) = 28

======= (2) 树状数组：逆序数（离散化）=======
数组: 300 100 400 200 500
逆序数 = 3

======= (3) 线段树：区间和 / 区间最值 / 单点更新 =======
区间和 [2,5] = 14
区间最大值 [2,5] = 5
a[3]=10 后，区间和 [2,5] = 22
a[3]=10 后，区间最大值 [2,5] = 10
a[3]=10 后，全局和 [1,8] = 44

======= (4) 懒标记线段树：区间加 + 区间求和 =======
[2,6]+5 后，区间和 [1,8] = 33
[2,6]+5 后，区间和 [3,5] = 18
[1,4]+2 后，区间和 [1,4] = 27
[1,4]+2 后，区间和 [1,8] = 41

======= (5) 树状数组差分：区间更新 + 单点查询 =======
两次区间更新后各点值: 0 3 3 5 5 2
============================================================ */
