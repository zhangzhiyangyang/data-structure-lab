// 莫队算法（Mo's Algorithm）完整实现：基础莫队 / 奇偶排序优化 / 区间众数频次 / 带修莫队
// 编译：g++ -std=c++17 -Wall -Wextra -o mo mo_algorithm.cpp
// 约定：全文区间均为 0-indexed 闭区间 [l, r]，答案见文件末尾「预期输出」块。

#include <algorithm>
#include <cmath>
#include <iostream>
#include <random>
#include <vector>

using namespace std;

// ============================ 通用小工具 ============================

// 求数组最大值（用来给计数数组定长度，本题值域非负）
int maxValue(const vector<int>& a) {
    int m = 0;
    for (int x : a) m = max(m, x);
    return m;
}

// 暴力求区间不同值个数：O(区间长度)
// 用途：作为「对拍」（随机造数据比对答案）的标准答案
int bruteDistinct(const vector<int>& a, int l, int r, int maxVal) {
    vector<char> seen(maxVal + 1, 0);
    int cnt = 0;
    for (int i = l; i <= r; ++i) {
        if (!seen[a[i]]) {   // 第一次见到这个值
            seen[a[i]] = 1;
            ++cnt;
        }
    }
    return cnt;
}

// 询问结构体
//   l、r：闭区间端点
//   id  ：原始输入序号，排序后靠它把答案填回原位
struct Query {
    int l, r, id;
};

// ============================ 一、基础莫队：区间不同值个数 ============================
// 维护对象：cnt[v] = 当前窗口 [curL, curR] 内值 v 出现的次数
//           curAns = 当前窗口内不同值的个数
// 转移：add(pos) 把 a[pos] 加入窗口；remove(pos) 把 a[pos] 移出窗口，均为 O(1)
class MoDistinct {
public:
    explicit MoDistinct(const vector<int>& arr)
        : a(arr), curAns(0), moves(0) {
        cnt.assign(maxValue(arr) + 1, 0);
    }

    // 求解所有询问。blockSize 为块大小 B；oddEven 为是否启用奇偶排序
    vector<int> solve(vector<Query> qs, int blockSize, bool oddEven) {
        const int B = max(1, blockSize);

        // 排序：先按左端点所在块升序；块内按右端点排序
        // 奇偶排序：奇数块右端点降序、偶数块升序，使右指针在跨块时不必「跳回」开头
        sort(qs.begin(), qs.end(), [B, oddEven](const Query& x, const Query& y) {
            int bx = x.l / B, by = y.l / B;
            if (bx != by) return bx < by;
            if (oddEven && (bx & 1)) return x.r > y.r;
            return x.r < y.r;
        });

        vector<int> ans(qs.size(), 0);
        int curL = 0, curR = -1;   // 初始窗口为空：curL > curR
        curAns = 0;
        moves = 0;
        fill(cnt.begin(), cnt.end(), 0);

        // 四个 while：把窗口从旧位置「挪」到新询问的 [l, r]
        // 顺序无关正确性，但四个方向都要写全，否则 cnt 会算错
        for (const Query& q : qs) {
            while (curL > q.l) add(--curL);   // 左端向左扩
            while (curR < q.r) add(++curR);   // 右端向右扩
            while (curL < q.l) remove(curL++); // 左端向右缩
            while (curR > q.r) remove(curR--); // 右端向左缩
            ans[q.id] = curAns;
        }
        return ans;
    }

    // 指针移动总步数（用于比较排序策略的优劣）
    long long moveCount() const { return moves; }

private:
    void add(int pos) {
        ++moves;
        if (cnt[a[pos]] == 0) ++curAns;   // 0 -> 1：这个值第一次出现
        ++cnt[a[pos]];
    }
    void remove(int pos) {
        ++moves;
        --cnt[a[pos]];
        if (cnt[a[pos]] == 0) --curAns;   // 1 -> 0：这个值彻底消失
    }

    vector<int> a;
    vector<int> cnt;
    int curAns;
    long long moves;
};

// ============================ 二、区间众数频次（只关心「出现最多的值出现了几次」）============================
// 比求众数本身容易：维护 cnt[v] 和 numWithCnt[c]（出现次数恰为 c 的值有几个）
// 以及 curMax（当前最大出现次数）。增删都只改变 1 次出现次数，故 curMax 每次最多变 1，可 O(1) 维护
class MoMode {
public:
    explicit MoMode(const vector<int>& arr)
        : a(arr), curMax(0) {
        int mv = maxValue(arr);
        cnt.assign(mv + 1, 0);
        numWithCnt.assign(arr.size() + 1, 0);   // 出现次数最大不会超过区间长度 n
    }

    vector<int> solve(vector<Query> qs, int blockSize) {
        const int B = max(1, blockSize);
        sort(qs.begin(), qs.end(), [B](const Query& x, const Query& y) {
            int bx = x.l / B, by = y.l / B;
            if (bx != by) return bx < by;
            if (bx & 1) return x.r > y.r;   // 统一使用奇偶排序
            return x.r < y.r;
        });

        vector<int> ans(qs.size(), 0);
        int curL = 0, curR = -1;
        curMax = 0;
        fill(cnt.begin(), cnt.end(), 0);
        fill(numWithCnt.begin(), numWithCnt.end(), 0);

        for (const Query& q : qs) {
            while (curL > q.l) add(--curL);
            while (curR < q.r) add(++curR);
            while (curL < q.l) remove(curL++);
            while (curR > q.r) remove(curR--);
            ans[q.id] = curMax;
        }
        return ans;
    }

private:
    void add(int pos) {
        int v = a[pos];
        if (cnt[v] > 0) --numWithCnt[cnt[v]];   // 离开「出现 cnt[v] 次」这一档
        ++cnt[v];
        ++numWithCnt[cnt[v]];                   // 进入下一档
        if (cnt[v] > curMax) curMax = cnt[v];
    }
    void remove(int pos) {
        int v = a[pos];
        --numWithCnt[cnt[v]];                   // 离开当前档
        if (cnt[v] == curMax && numWithCnt[curMax] == 0) --curMax;   // 最高档空了，上限降 1
        --cnt[v];
        if (cnt[v] > 0) ++numWithCnt[cnt[v]];   // cnt 变成 0 的不计入任何档
    }

    vector<int> a;
    vector<int> cnt;         // cnt[v]：值 v 的出现次数
    vector<int> numWithCnt;  // numWithCnt[c]：出现次数恰为 c 的值的个数
    int curMax;              // 当前最大出现次数
};

// ============================ 三、带修莫队（单点修改 + 区间查询）============================
// 多出「时间」这一维：询问变成 (l, r, t)，t 表示第 t 次修改之后的状态
// 排序三元组 (l/B, r/B, t)，块大小取 n^(2/3)，总复杂度 O(n^(5/3))
struct Modification {
    int pos, oldVal, newVal;   // 必须记下旧值，时间回退时才能还原
};
struct Query3 {
    int l, r, t, id;
};

class MoWithUpdate {
public:
    MoWithUpdate(const vector<int>& init, const vector<Modification>& ms, int maxVal)
        : a(init), mods(ms), cnt(maxVal + 2, 0),
          curAns(0), curL(0), curR(-1), curT(0) {}

    vector<int> solve(vector<Query3> qs, int blockSize) {
        const int B = max(1, blockSize);
        sort(qs.begin(), qs.end(), [B](const Query3& x, const Query3& y) {
            int lx = x.l / B, ly = y.l / B;
            if (lx != ly) return lx < ly;                       // 第一关键字：l 所属块
            int rx = x.r / B, ry = y.r / B;
            if (rx != ry) return (lx & 1) ? rx > ry : rx < ry;   // 第二关键字：r 所属块
            return (rx & 1) ? x.t > y.t : x.t < y.t;            // 第三关键字：时间 t
        });

        vector<int> ans(qs.size(), 0);
        fill(cnt.begin(), cnt.end(), 0);
        curAns = 0;
        curL = 0;
        curR = -1;
        curT = 0;

        for (const Query3& q : qs) {
            while (curT < q.t) applyMod(curT++);      // 时间前进：执行修改
            while (curT > q.t) rollbackMod(--curT);   // 时间回退：撤销修改
            while (curL > q.l) addVal(a[--curL]);
            while (curR < q.r) addVal(a[++curR]);
            while (curL < q.l) removeVal(a[curL++]);
            while (curR > q.r) removeVal(a[curR--]);
            ans[q.id] = curAns;
        }
        return ans;
    }

private:
    void addVal(int v) { if (cnt[v]++ == 0) ++curAns; }
    void removeVal(int v) { if (--cnt[v] == 0) --curAns; }

    void applyMod(int idx) {
        const Modification& m = mods[idx];
        // 只有被改的位置在当前窗口内，才需要动计数
        if (curL <= m.pos && m.pos <= curR) {
            removeVal(a[m.pos]);   // 此刻 a[m.pos] 恰好等于 m.oldVal
            addVal(m.newVal);
        }
        a[m.pos] = m.newVal;       // 无论是否在窗口内，数组本身都要改成新值
    }
    void rollbackMod(int idx) {
        const Modification& m = mods[idx];
        if (curL <= m.pos && m.pos <= curR) {
            removeVal(a[m.pos]);   // 此刻 a[m.pos] 恰好等于 m.newVal
            addVal(m.oldVal);
        }
        a[m.pos] = m.oldVal;
    }

    vector<int> a;
    vector<Modification> mods;
    vector<int> cnt;
    int curAns;
    int curL, curR, curT;
};

// ============================ 四、区间内「至少出现两次」的值的种类数 ============================
class MoDup {
public:
    explicit MoDup(const vector<int>& arr)
        : a(arr), dupCnt(0) {
        cnt.assign(maxValue(arr) + 1, 0);
    }

    vector<int> solve(vector<Query> qs, int blockSize) {
        const int B = max(1, blockSize);
        sort(qs.begin(), qs.end(), [B](const Query& x, const Query& y) {
            int bx = x.l / B, by = y.l / B;
            if (bx != by) return bx < by;
            if (bx & 1) return x.r > y.r;
            return x.r < y.r;
        });

        vector<int> ans(qs.size(), 0);
        int curL = 0, curR = -1;
        dupCnt = 0;
        fill(cnt.begin(), cnt.end(), 0);

        for (const Query& q : qs) {
            while (curL > q.l) add(--curL);
            while (curR < q.r) add(++curR);
            while (curL < q.l) remove(curL++);
            while (curR > q.r) remove(curR--);
            ans[q.id] = dupCnt;
        }
        return ans;
    }

private:
    void add(int pos) {
        int v = a[pos];
        ++cnt[v];
        if (cnt[v] == 2) ++dupCnt;   // 1 -> 2 时刻：这个值「首次变重复」
    }
    void remove(int pos) {
        int v = a[pos];
        if (cnt[v] == 2) --dupCnt;   // 2 -> 1 时刻：这个值不再重复
        --cnt[v];
    }

    vector<int> a;
    vector<int> cnt;
    int dupCnt;   // 出现次数 >= 2 的值的种类数
};

// ============================ main：五组测试 ============================
int main() {
    // 示例数组，n = 10
    const vector<int> a = {1, 2, 3, 1, 3, 2, 1, 4, 2, 3};

    // 五个示例询问（闭区间）
    vector<Query> qs = {
        {0, 3, 0},
        {1, 5, 1},
        {0, 9, 2},
        {3, 3, 3},
        {4, 7, 4},
    };
    const vector<string> qsText = {"[0,3]", "[1,5]", "[0,9]", "[3,3]", "[4,7]"};

    // -------------------- (1) 基础莫队 --------------------
    cout << "(1) 基础莫队：区间不同值个数\n";
    cout << "    a =";
    for (int x : a) cout << ' ' << x;
    cout << "\n";
    {
        MoDistinct mo(a);
        vector<int> ans = mo.solve(qs, 3, true);   // n=10，块大小取 3（约 sqrt(n)）
        for (size_t i = 0; i < ans.size(); ++i)
            cout << "    " << qsText[i] << " 不同值 " << ans[i] << "\n";
    }

    // 随机对拍：n = q = 300，值域 [0, 20]
    {
        const int N = 300, Q = 300, V = 20;
        mt19937 rng(12345);
        uniform_int_distribution<int> valDist(0, V), posDist(0, N - 1);
        vector<int> rnd(N);
        for (int& x : rnd) x = valDist(rng);

        vector<Query> rq(Q);
        for (int i = 0; i < Q; ++i) {
            int x = posDist(rng), y = posDist(rng);
            if (x > y) swap(x, y);
            rq[i] = {x, y, i};
        }

        MoDistinct mo(rnd);
        int B = max(1, static_cast<int>(N / sqrt(static_cast<double>(Q))));
        vector<int> got = mo.solve(rq, B, true);

        int bad = 0;
        for (int i = 0; i < Q; ++i)
            if (got[i] != bruteDistinct(rnd, rq[i].l, rq[i].r, V)) ++bad;
        cout << "    随机对拍（n=" << N << ", q=" << Q
             << "）：不一致 " << bad << " 处\n";
    }

    // -------------------- (2) 指针移动步数：普通排序 vs 奇偶排序 --------------------
    cout << "(2) 指针移动步数对比\n";
    {
        const int N = 2000, Q = 2000, V = 500;
        mt19937 rng(20261213);
        uniform_int_distribution<int> valDist(0, V), posDist(0, N - 1);
        vector<int> big(N);
        for (int& x : big) x = valDist(rng);

        vector<Query> bq(Q);
        for (int i = 0; i < Q; ++i) {
            int x = posDist(rng), y = posDist(rng);
            if (x > y) swap(x, y);
            bq[i] = {x, y, i};
        }

        const int B = max(1, static_cast<int>(N / sqrt(static_cast<double>(Q))));
        MoDistinct m1(big), m2(big);
        vector<int> ans1 = m1.solve(bq, B, false);   // 只按 (块, r) 排序
        long long s1 = m1.moveCount();
        vector<int> ans2 = m2.solve(bq, B, true);    // 加奇偶排序
        long long s2 = m2.moveCount();

        cout << "    n=" << N << ", q=" << Q << ", 块大小 B=" << B << "\n";
        cout << "    普通排序  移动 " << s1 << " 步\n";
        cout << "    奇偶排序  移动 " << s2 << " 步，约为普通排序的 "
             << (s2 * 100 / s1) << "%\n";
        cout << "    两种策略答案相同：" << (ans1 == ans2 ? "是" : "否") << "\n";

        int bad = 0;
        for (int i = 0; i < Q; ++i)
            if (ans1[i] != bruteDistinct(big, bq[i].l, bq[i].r, V)) ++bad;
        cout << "    与暴力对拍：不一致 " << bad << " 处\n";
    }

    // -------------------- (3) 区间众数频次 --------------------
    cout << "(3) 区间众数频次（出现最多的值出现了几次）\n";
    {
        MoMode mm(a);
        vector<int> ans = mm.solve(qs, 3);
        for (size_t i = 0; i < ans.size(); ++i)
            cout << "    " << qsText[i] << " 众数频次 " << ans[i] << "\n";
    }

    // -------------------- (4) 带修莫队 --------------------
    cout << "(4) 带修莫队（单点修改 + 区间不同值）\n";
    {
        // 模拟一串操作：type 0 = 把 a[x] 改成 y；type 1 = 查询 [x, y] 的不同值个数
        struct Op { int type, x, y; };
        const vector<Op> ops = {
            {0, 1, 5},   // 修改：a[1] = 5
            {1, 0, 4},   // 查询 [0,4]
            {0, 6, 2},   // 修改：a[6] = 2
            {1, 0, 9},   // 查询 [0,9]
            {1, 2, 7},   // 查询 [2,7]
            {0, 9, 5},   // 修改：a[9] = 5
            {1, 3, 9},   // 查询 [3,9]
        };

        vector<int> cur = a;              // 按时间顺序演化的数组
        vector<Modification> mods;        // 所有修改（含旧值）
        vector<Query3> q3;
        vector<vector<int>> snapshot;     // 每个查询发生时的数组快照，供暴力对拍
        vector<string> q3Text;
        int maxV = maxValue(a);

        for (const Op& op : ops) {
            if (op.type == 0) {
                mods.push_back({op.x, cur[op.x], op.y});
                cur[op.x] = op.y;
                maxV = max(maxV, op.y);
            } else {
                q3.push_back({op.x, op.y, static_cast<int>(mods.size()), static_cast<int>(q3.size())});
                snapshot.push_back(cur);
                q3Text.push_back("[" + to_string(op.x) + "," + to_string(op.y) + "]");
            }
        }

        int B = max(1, static_cast<int>(pow(a.size(), 2.0 / 3.0)));   // 带修莫队：n^(2/3)
        MoWithUpdate mo(a, mods, maxV);
        vector<int> ans = mo.solve(q3, B);

        cout << "    共 " << mods.size() << " 次修改、" << q3.size()
             << " 次查询，块大小 B=" << B << "\n";
        int bad = 0;
        for (size_t i = 0; i < ans.size(); ++i) {
            int expect = bruteDistinct(snapshot[i], q3[i].l, q3[i].r, maxV);
            if (ans[i] != expect) ++bad;
            cout << "    " << q3Text[i] << " 不同值 " << ans[i]
                 << "（暴力 " << expect << "）\n";
        }
        cout << "    带修莫队与暴力对拍：不一致 " << bad << " 处\n";
    }

    // -------------------- (5) 练习答案 --------------------
    cout << "(5) 练习答案\n";
    {
        // 练习 2：区间内「至少出现两次」的值的种类数
        MoDup md(a);
        vector<int> dup = md.solve(qs, 3);

        // 练习 5：区间内是否存在重复元素 <=> 众数频次 >= 2
        // 练习 3：区间众数频次
        MoMode mm(a);
        vector<int> mode = mm.solve(qs, 3);

        cout << "    (2) 至少出现两次的种类数：";
        for (size_t i = 0; i < dup.size(); ++i)
            cout << (i ? " " : "") << qsText[i] << "=" << dup[i];
        cout << "\n";
        cout << "    (3) 众数频次：";
        for (size_t i = 0; i < mode.size(); ++i)
            cout << (i ? " " : "") << qsText[i] << "=" << mode[i];
        cout << "\n";
        cout << "    (5) 是否存在重复元素：";
        for (size_t i = 0; i < mode.size(); ++i)
            cout << (i ? " " : "") << qsText[i] << "="
                 << (mode[i] >= 2 ? "有" : "无");
        cout << "\n";
    }

    return 0;
}

/*
预期输出
------------------------------------------------------------
(1) 基础莫队：区间不同值个数
    a = 1 2 3 1 3 2 1 4 2 3
    [0,3] 不同值 3
    [1,5] 不同值 3
    [0,9] 不同值 4
    [3,3] 不同值 1
    [4,7] 不同值 4
    随机对拍（n=300, q=300）：不一致 0 处
(2) 指针移动步数对比
    n=2000, q=2000, 块大小 B=44
    普通排序  移动 114424 步
    奇偶排序  移动 74850 步，约为普通排序的 65%
    两种策略答案相同：是
    与暴力对拍：不一致 0 处
(3) 区间众数频次（出现最多的值出现了几次）
    [0,3] 众数频次 2
    [1,5] 众数频次 2
    [0,9] 众数频次 3
    [3,3] 众数频次 1
    [4,7] 众数频次 1
(4) 带修莫队（单点修改 + 区间不同值）
    共 3 次修改、4 次查询，块大小 B=4
    [0,4] 不同值 3（暴力 3）
    [0,9] 不同值 5（暴力 5）
    [2,7] 不同值 4（暴力 4）
    [3,9] 不同值 5（暴力 5）
    带修莫队与暴力对拍：不一致 0 处
(5) 练习答案
    (2) 至少出现两次的种类数：[0,3]=1 [1,5]=2 [0,9]=3 [3,3]=0 [4,7]=0
    (3) 众数频次：[0,3]=2 [1,5]=2 [0,9]=3 [3,3]=1 [4,7]=1
    (5) 是否存在重复元素：[0,3]=有 [1,5]=有 [0,9]=有 [3,3]=无 [4,7]=无
------------------------------------------------------------
*/
