# data-structure-lab

数据结构课程实验与学习笔记仓库（C/C++，Visual Studio 工程）。

## 目录结构

```
data-structure-lab
├── linear list/     线性表实验：顺序表、单链表、双向链表、循环链表、双向循环链表
├── stack.cpp/       栈实验：顺序栈 sqstack、链栈 listack
├── queue/           队列实验：环形队列 sqqueue、链队列 lqueue
├── code/            学习笔记配套的独立示例代码（g++ 可直接编译）
├── notes/           数据结构学习笔记（每日更新，索引见 notes/README.md）
└── daily-log/       每日学习日志
```

## 学习路线

- [x] 线性表（顺序表、单链表、双向链表、循环链表）
- [x] 栈（顺序栈、链栈）
- [x] 队列（环形队列、链队列）
- [x] 树与二叉树
- [x] 二叉搜索树 / 平衡二叉树
- [x] 堆与优先队列
- [x] 图（存储结构、DFS、BFS、最小生成树、最短路）
- [x] 查找（顺序、折半、散列）
- [x] 排序（插入、交换、选择、归并、基数）
- [x] 二叉树的线索化
- [x] 并查集（QuickFind / QuickUnion）
- [x] Huffman 树与 Huffman 编码、树与森林转换
- [x] 图的十字链表和邻接多重表
- [x] 拓扑排序
- [x] 关键路径（AOE 网）
- [x] 基数排序与桶排序
- [x] 红黑树（概述、插入、删除）
- [x] B 树与 B+ 树
- [x] 动态规划初探与 01 背包问题
- [x] Floyd 算法及复杂度分析
- [x] KMP 算法

专题深化（路线完成后，围绕已学主题深化，不重复已有内容）：

- [x] Trie 树（字典树）与前缀匹配 —— 查找章节深化：插入/查找/前缀计数/删除剪枝/字典序遍历
- [x] 线段树与树状数组 —— 树章节深化：区间和/区间最值/单点更新/逆序数/懒标记区间加/差分区间更新

## 编译方式

各实验目录为独立的 Visual Studio 工程，直接打开对应 `.sln` 即可；
`code/` 下的示例代码用 g++ 单文件编译：

```bash
g++ -std=c++17 -Wall -Wextra -o demo code/2026-10-15-binary_tree.cpp
./demo
```

## 说明

- 仓库只跟踪源码与文档，`*.vs/`、`x64/` 等构建产物和 IDE 缓存不入库（见 `.gitignore`）。
- 笔记与配套代码按日期命名，最新进度见 [`notes/README.md`](notes/README.md)。
