#ifndef WORD_BANK_H
#define WORD_BANK_H

#include "utils.h"

/* ========== 数据结构 ========== */

typedef struct {
    int id;               // 唯一编号
    char english[64];     // 外文 / 术语
    char chinese[128];    // 释义 / 中文
    int difficulty;       // 难度：1-简单 2-普通 3-困难
    int error_count;      // 累计答错次数
    int correct_count;    // 累计答对次数
    int reviewed;         // 已复习标记（0/1）
} Word;

typedef struct {
    Word *words;          // 动态数组
    int total;            // 单词总数
    int capacity;         // 数组容量
    char name[32];        // 词库名称
    char bank_file[128];  // 当前词库文件路径
} WordBank;

/* ========== 全局变量声明 ========== */
extern WordBank g_bank;

/* ========== 函数声明 ========== */

// 从文件加载词库，解析 # 词库名称： 元信息
void loadWordBank(const char *filename);

// 释放词库动态内存
void freeWordBank(void);

// 分页浏览单词（10 词/页）
void browseWords(void);

// 切换词库
int switchWordBank(const char *filename);

// 按难度筛选单词，返回筛选后的索引数组，n 为个数
int *filterByDifficulty(int difficulty, int *n);

// 加载错误计数（从 error_counts.dat）
void loadErrorCounts(void);

// 保存错误计数（到 error_counts.dat）
void saveErrorCounts(void);

#endif /* WORD_BANK_H */
