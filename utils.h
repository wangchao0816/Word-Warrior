#ifndef UTILS_H
#define UTILS_H

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include <time.h>

/* ========== 跨平台兼容 ========== */

// Windows 字符串比较适配
#ifdef _WIN32
    #define strcasecmp _stricmp
#endif

// 清屏宏
#ifdef _WIN32
    #define CLEAR_SCREEN() system("cls")
#else
    #define CLEAR_SCREEN() system("clear")
#endif

/* ========== 颜色方案 ========== */
#define COLOR_RED     "\033[31m"
#define COLOR_GREEN   "\033[32m"
#define COLOR_YELLOW  "\033[33m"
#define COLOR_BLUE    "\033[34m"
#define COLOR_CYAN    "\033[36m"
#define COLOR_MAGENTA "\033[35m"
#define COLOR_RESET   "\033[0m"

/* ========== 边框字符 ========== */
#define H_LINE "="
#define V_LINE "|"
#define TL "+"
#define TR "+"
#define BL "+"
#define BR "+"

/* ========== 休眠宏（跨平台） ========== */
#ifdef _WIN32
    #include <windows.h>
    #define SLEEP_MS(ms) Sleep(ms)
#else
    #define SLEEP_MS(ms) \
        do { \
            struct timespec ts = {0, (ms) * 1000000L}; \
            nanosleep(&ts, NULL); \
        } while(0)
#endif

/* ========== 安全内存分配 ========== */
#define SAFE_MALLOC(ptr, size) do {                     \
    (ptr) = malloc(size);                               \
    if ((ptr) == NULL) {                                \
        fprintf(stderr, "内存分配失败！%s:%d\n",        \
                __FILE__, __LINE__);                    \
        exit(1);                                        \
    }                                                   \
} while(0)

#define SAFE_REALLOC(ptr, size) do {                    \
    void *_new = realloc((ptr), size);                  \
    if (_new == NULL) {                                 \
        fprintf(stderr, "内存重分配失败！%s:%d\n",      \
                __FILE__, __LINE__);                    \
        free((ptr));                                    \
        exit(1);                                        \
    }                                                   \
    (ptr) = _new;                                       \
} while(0)

/* ========== 工具函数声明 ========== */

// 清空输入缓冲区
void clearInputBuffer(void);

// 等待用户按 Enter 继续
void waitEnter(void);

// 字符串模糊匹配（忽略大小写和前后空格）
int fuzzyMatch(const char *input, const char *answer);

// 读取一行用户输入（去除末尾换行符）
void readLine(char *buf, int size);

// 读取单个按键（Windows 下可检测方向键，无需按 Enter）
// 返回：-1 ↑，0 ↓，-2 Enter，其他 → 字符 ASCII 值
int readKey(void);

// 填空模式首字母提示
void printFillBlankHint(const char *word);

#endif /* UTILS_H */
