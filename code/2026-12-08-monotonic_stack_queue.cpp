// 单调栈与单调队列：把"找边界 / 找窗口最值"从 O(n^2) 压到 O(n)
// 配套笔记：notes/2026-12-08-单调栈与单调队列.md
// 编译：g++ -std=c++17 -Wall -Wextra -o mono code/2026-12-08-monotonic_stack_queue.cpp
//
// 覆盖内容：
//   (1) 下一个更小元素（左/右）        —— 练习 1：单调栈双侧边界
//   (2) 下一个更大元素                —— 模板一：递减栈
//   (3) 每日温度                      —— 模板二：栈里存下标、答案存距离
//   (4) 柱状图最大矩形                —— 模板三：递增栈 + 哨兵
//   (5) 接雨水                        —— 模板四：递减栈按层累加
//   (6) 滑动窗口最大值 / 最小值       —— 模板五：手写数组双端队列 / std::deque
//   (7) 股票跨度                      —— 递减栈，均摊 O(1)
//   (8) 极差 <= limit 的最长子数组    —— 双单调队列 + 双指针
//   (9) 长度 <= k 的最大子段和        —— 前缀和 + 单调队列优化 DP

#include <algorithm>
#include <deque>
#include <iostream>
#include <string>
#include <vector>

using namespace std;

// ============================ 工具函数 ============================

// 把 vector<int> 打印成一行空格分隔的数字（末尾不留空格）
static void printVec(const vector<int>& v) {
    for (size_t i = 0; i < v.size(); ++i) {
        if (i) cout << ' ';
        cout << v[i];
    }
}

// ==================== (1) 下一个更小元素（练习 1） ====================

// 右侧第一个严格更小的元素值；不存在返回 -1
// 思路：维护"递增栈"（栈底小、栈顶大）。当前 a[i] 比栈顶小，说明栈顶找到了答案。
// 复杂度：每个下标只入栈一次、出栈一次 —— 均摊 O(n)
vector<int> nextSmallerRight(const vector<int>& a) {
    int n = (int)a.size();
    vector<int> ans(n, -1);   // 默认没有更小的
    vector<int> st;           // 存下标，对应值从栈底到栈顶递增
    for (int i = 0; i < n; ++i) {
        // 只要栈顶的值比当前大，栈顶就"等到了"它的右侧第一个更小值 a[i]
        while (!st.empty() && a[st.back()] > a[i]) {
            ans[st.back()] = a[i];
            st.pop_back();
        }
        st.push_back(i);
    }
    return ans;               // 栈里剩下的，右侧都不存在更小值
}

// 左侧第一个严格更小的元素值；不存在返回 -1
// 与上面"对称"：从左往右扫，先弹出所有 >= a[i] 的元素，剩下的栈顶就是答案
vector<int> nextSmallerLeft(const vector<int>& a) {
    int n = (int)a.size();
    vector<int> ans(n, -1);
    vector<int> st;           // 仍然是递增栈
    for (int i = 0; i < n; ++i) {
        // 相等也弹掉，保证留下来的是"严格更小"
        while (!st.empty() && a[st.back()] >= a[i]) st.pop_back();
        ans[i] = st.empty() ? -1 : a[st.back()];
        st.push_back(i);
    }
    return ans;
}

// ==================== (2) 下一个更大元素（模板一） ====================

// 右侧第一个更大元素值；不存在返回 -1。与 nextSmallerRight 只差一个比较符
vector<int> nextGreaterRight(const vector<int>& a) {
    int n = (int)a.size();
    vector<int> ans(n, -1);
    vector<int> st;           // 递减栈：栈底大、栈顶小
    for (int i = 0; i < n; ++i) {
        while (!st.empty() && a[st.back()] < a[i]) {
            ans[st.back()] = a[i];   // 结算：i 就是 j 的答案
            st.pop_back();
        }
        st.push_back(i);
    }
    return ans;
}

// ==================== (3) 每日温度（模板二） ====================

// 对每天返回"还要等几天才更暖"，不会更暖则为 0
// 与模板一同构，只是答案从"值"变成"下标距离"
vector<int> dailyTemperatures(const vector<int>& T) {
    int n = (int)T.size();
    vector<int> ans(n, 0), st;   // 递减栈，存下标
    for (int i = 0; i < n; ++i) {
        while (!st.empty() && T[st.back()] < T[i]) {
            ans[st.back()] = i - st.back();   // 距离 = 右下标 - 左下标
            st.pop_back();
        }
        st.push_back(i);
    }
    return ans;
}

// ==================== (4) 柱状图最大矩形（模板三） ====================

// 以某根柱子为高的最大矩形：宽度 = 右边界 - 左边界 - 1
// 递增栈在"出栈瞬间"同时确定左右边界；末尾补 0 作哨兵，把栈清空
long long largestRectangleArea(const vector<int>& h0) {
    vector<int> h = h0;       // 拷贝一份，避免修改实参
    h.push_back(0);           // 哨兵：高度 0 比所有柱子都矮，保证全部出栈
    vector<int> st;           // 递增栈，存下标
    long long best = 0;
    for (int i = 0; i < (int)h.size(); ++i) {
        while (!st.empty() && h[st.back()] >= h[i]) {
            long long height = h[st.back()];
            st.pop_back();
            int left = st.empty() ? -1 : st.back();       // 左边界（不含）
            long long width = i - left - 1;               // 右边界 i 也不含
            best = max(best, height * width);
        }
        st.push_back(i);
    }
    return best;
}

// ==================== (5) 接雨水（模板四） ====================

// 递减栈按"层"累加：弹出槽底 bottom，左壁是新栈顶，右壁是当前 i
long long trapRain(const vector<int>& h) {
    long long water = 0;
    vector<int> st;           // 递减栈，存下标
    for (int i = 0; i < (int)h.size(); ++i) {
        while (!st.empty() && h[st.back()] < h[i]) {
            int bottom = st.back();
            st.pop_back();
            if (st.empty()) break;              // 左侧没有壁，这一层兜不住水
            int left = st.back();
            int depth = min(h[left], h[i]) - h[bottom];   // 这一层水深
            water += 1LL * depth * (i - left - 1);        // 这一层水面宽度
        }
        st.push_back(i);
    }
    return water;
}

// ==================== (6) 滑动窗口最值（模板五） ====================

// 手写数组当双端队列（不 new、不 vector::erase），最贴近"数据结构课"的写法
// 队列 q[head, tail) 中存下标，对应值单调递减，队头即窗口最大值
vector<int> slidingWindowMaxByArray(const vector<int>& a, int k) {
    vector<int> res;
    int n = (int)a.size();
    if (n == 0 || k <= 0 || k > n) return res;    // 边界：空数组 / 非法 k
    vector<int> q(n);                              // 每个下标最多进队一次
    int head = 0, tail = 0;
    for (int i = 0; i < n; ++i) {
        // 第一步：队头过期（滑出窗口左侧 [i-k+1, i]）
        while (tail > head && q[head] <= i - k) ++head;
        // 第二步：队尾淘汰"又旧又小"的元素，再压入 i
        while (tail > head && a[q[tail - 1]] <= a[i]) --tail;
        q[tail++] = i;
        // 第三步：窗口成形（至少 k 个元素）才产出答案
        if (i >= k - 1) res.push_back(a[q[head]]);
    }
    return res;
}

// 同样的问题，用 std::deque 写，只把比较符反过来，即得窗口最小值
vector<int> slidingWindowMin(const vector<int>& a, int k) {
    vector<int> res;
    int n = (int)a.size();
    if (n == 0 || k <= 0 || k > n) return res;
    deque<int> q;                                  // 递增队列，队头是最小值
    for (int i = 0; i < n; ++i) {
        while (!q.empty() && q.front() <= i - k) q.pop_front();   // 过期
        while (!q.empty() && a[q.back()] >= a[i]) q.pop_back();   // 淘汰更大/相等的
        q.push_back(i);
        if (i >= k - 1) res.push_back(a[q.front()]);
    }
    return res;
}

// ==================== (7) 股票跨度（练习 5） ====================

// span[i] = 从 i 往前数，连续多少个交易日价格 <= 今天（含今天）
// 递减栈：栈里留下的都是"比今天贵"的日子，弹出那些更便宜的（它们已被今天覆盖）
vector<int> stockSpan(const vector<int>& price) {
    int n = (int)price.size();
    vector<int> span(n, 0), st;
    for (int i = 0; i < n; ++i) {
        while (!st.empty() && price[st.back()] <= price[i]) st.pop_back();
        span[i] = st.empty() ? i + 1 : i - st.back();   // 距离就是跨度
        st.push_back(i);
    }
    return span;
}

// ==================== (8) 双单调队列（练习 4） ====================

// 最长连续子数组，满足 max - min <= limit
// 双指针：r 右移扩张；超限则 l 右移收缩。两个单调队列分别维护窗口内 max / min
int longestSubarrayLimit(const vector<int>& a, int limit) {
    int n = (int)a.size();
    int left = 0, best = 0;
    deque<int> mx;    // 递减，队头是窗口最大值
    deque<int> mn;    // 递增，队头是窗口最小值
    for (int r = 0; r < n; ++r) {
        while (!mx.empty() && a[mx.back()] <= a[r]) mx.pop_back();
        mx.push_back(r);
        while (!mn.empty() && a[mn.back()] >= a[r]) mn.pop_back();
        mn.push_back(r);
        // 极差超限：不断左移，直到两个队头都还在窗口内
        while (a[mx.front()] - a[mn.front()] > limit) {
            ++left;
            if (mx.front() < left) mx.pop_front();
            if (mn.front() < left) mn.pop_front();
        }
        best = max(best, r - left + 1);
    }
    return best;
}

// ==================== (9) 单调队列优化 DP（练习 5 后半） ====================

// 长度不超过 k 的最大子段和
// sum(l..r) = pre[r] - pre[l-1]，固定 r 只需在 [r-k, r-1] 里找最小的 pre
// 这正是"长度 k 的滑动窗口最小值"——用递增单调队列维护 pre 的下标
long long maxSubarrayAtMostK(const vector<int>& a, int k) {
    int n = (int)a.size();
    if (n == 0 || k <= 0) return 0;
    vector<long long> pre(n + 1, 0);
    for (int i = 1; i <= n; ++i) pre[i] = pre[i - 1] + a[i - 1];
    deque<int> q;                     // 存 pre 的下标，pre 值递增
    q.push_back(0);                   // pre[0] = 0
    long long best = pre[1];          // 至少取一个元素
    for (int r = 1; r <= n; ++r) {
        while (!q.empty() && q.front() < r - k) q.pop_front();  // 保证 l-1 >= r-k
        best = max(best, pre[r] - pre[q.front()]);
        while (!q.empty() && pre[q.back()] >= pre[r]) q.pop_back();
        q.push_back(r);
    }
    return best;
}

// ============================ main：测试 ============================

int main() {
    // ---------- (1) 下一个更小元素（左/右） ----------
    vector<int> a1 = {4, 2, 5, 1, 3};
    cout << "(1) 下一个更小元素，a = 4 2 5 1 3" << endl;
    cout << "    右侧: ";
    printVec(nextSmallerRight(a1));
    cout << endl;
    cout << "    左侧: ";
    printVec(nextSmallerLeft(a1));
    cout << endl;

    // ---------- (2) 下一个更大元素 ----------
    vector<int> a2 = {2, 1, 2, 4, 3};
    cout << "(2) 下一个更大元素，a = 2 1 2 4 3" << endl;
    cout << "    ans : ";
    printVec(nextGreaterRight(a2));
    cout << endl;

    // ---------- (3) 每日温度 ----------
    vector<int> t3 = {73, 74, 75, 71, 69, 72, 76, 73};
    cout << "(3) 每日温度，T = 73 74 75 71 69 72 76 73" << endl;
    cout << "    等待天数: ";
    printVec(dailyTemperatures(t3));
    cout << endl;

    // ---------- (4) 柱状图最大矩形 ----------
    vector<int> h4 = {2, 1, 5, 6, 2, 3};
    cout << "(4) 柱状图最大矩形，h = 2 1 5 6 2 3" << endl;
    cout << "    最大面积: " << largestRectangleArea(h4) << endl;

    // ---------- (5) 接雨水 ----------
    vector<int> h5 = {0, 1, 0, 2, 1, 0, 1, 3, 2, 1, 2, 1};
    cout << "(5) 接雨水，h = 0 1 0 2 1 0 1 3 2 1 2 1" << endl;
    cout << "    雨水总量: " << trapRain(h5) << endl;

    // ---------- (6) 滑动窗口最值 ----------
    vector<int> a6 = {1, 3, -1, -3, 5, 3, 6, 7};
    cout << "(6) 滑动窗口 k = 3，a = 1 3 -1 -3 5 3 6 7" << endl;
    cout << "    窗口最大值: ";
    printVec(slidingWindowMaxByArray(a6, 3));
    cout << endl;
    cout << "    窗口最小值: ";
    printVec(slidingWindowMin(a6, 3));
    cout << endl;

    // ---------- (7) 股票跨度 ----------
    vector<int> p7 = {100, 80, 60, 70, 60, 75, 85};
    cout << "(7) 股票跨度，p = 100 80 60 70 60 75 85" << endl;
    cout << "    span: ";
    printVec(stockSpan(p7));
    cout << endl;

    // ---------- (8) 极差 <= limit 的最长子数组 ----------
    vector<int> a8 = {8, 2, 4, 7};
    cout << "(8) 极差 <= 4 的最长连续子数组，a = 8 2 4 7" << endl;
    cout << "    最长长度: " << longestSubarrayLimit(a8, 4) << endl;

    // ---------- (9) 长度 <= k 的最大子段和 ----------
    vector<int> a9 = {3, -1, 4, -2, 5, -3, 2};
    cout << "(9) 长度 <= 3 的最大子段和，a = 3 -1 4 -2 5 -3 2" << endl;
    cout << "    最大子段和: " << maxSubarrayAtMostK(a9, 3) << endl;

    return 0;
}

/* ============================ 预期输出 ============================
(1) 下一个更小元素，a = 4 2 5 1 3
    右侧: 2 1 1 -1 -1
    左侧: -1 -1 2 -1 1
(2) 下一个更大元素，a = 2 1 2 4 3
    ans : 4 2 4 -1 -1
(3) 每日温度，T = 73 74 75 71 69 72 76 73
    等待天数: 1 1 4 2 1 1 0 0
(4) 柱状图最大矩形，h = 2 1 5 6 2 3
    最大面积: 10
(5) 接雨水，h = 0 1 0 2 1 0 1 3 2 1 2 1
    雨水总量: 6
(6) 滑动窗口 k = 3，a = 1 3 -1 -3 5 3 6 7
    窗口最大值: 3 3 5 5 6 7
    窗口最小值: -1 -3 -3 -3 3 3
(7) 股票跨度，p = 100 80 60 70 60 75 85
    span: 1 1 1 2 1 4 6
(8) 极差 <= 4 的最长连续子数组，a = 8 2 4 7
    最长长度: 2
(9) 长度 <= 3 的最大子段和，a = 3 -1 4 -2 5 -3 2
    最大子段和: 7
================================================================== */
