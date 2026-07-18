#include <stdio.h>
#include <stdlib.h>
#include <time.h>

#ifdef _WIN32
#include <windows.h>
#endif

#include "wordbank.h"
#include "quiz.h"
#include "game.h"
#include "review.h"
#include "stats.h"
#include "utils.h"

/* ========== 函数声明 ========== */

static void showSplash(void);
static void mainMenu(void);
static void listWordbanks(void);

#define DATA_DIR "data/"
#define DEFAULT_WORDBANK "data/words.txt"

/* ========== 主函数 ========== */

int main(void) {
    // 设置控制台编码（Windows UTF-8）
#ifdef _WIN32
    SetConsoleOutputCP(CP_UTF8);
    SetConsoleCP(CP_UTF8);
#endif

    // 初始化随机种子
    srand((unsigned int)time(NULL));

    // 加载默认词库
    loadWordBank(DEFAULT_WORDBANK);

    // 显示欢迎画面
    showSplash();

    // 进入主菜单循环
    mainMenu();

    // 退出前保存错误计数
    saveErrorCounts();

    // 释放内存
    freeWordBank();

    CLEAR_SCREEN();
    printf("===============================================================\n");
    printf("  📚 感谢使用单词勇士！再见！\n");
    printf("===============================================================\n");

    waitEnter();

    return 0;
}

/* ========== 启动画面 ========== */

static void showSplash(void) {
    CLEAR_SCREEN();
    printf("+============================================================+\n");
    printf("|          📚 单词勇士 · Word Warrior                        |\n");
    printf("|  当前词库：%s（共 %d 词）\n", g_bank.name, g_bank.total);
    printf("|                                                             |\n");
    printf("|                    按 Enter 开始...                          |\n");
    printf("+============================================================+\n");
    clearInputBuffer();
    getchar();
}

/* ========== 主菜单 ========== */

static void mainMenu(void) {
    char buf[16];

    while (1) {
        CLEAR_SCREEN();
        printf("==============================================================\n");
        printf("  📖 1. 浏览词库\n");
        printf("  🎯 2. 随机抽背（快速出 10 题，自动混合中译英/英译中）\n");

        if (g_bank.total > 0) {
            printf("  ✍️ 3. 测验模式（选择题/填空/默写）\n");
            printf("  ⚔️ 4. 游戏模式（生存/闯关）\n");
            printf("  🔁 5. 错词复习\n");
        } else {
            printf(COLOR_YELLOW "  ✍️ 3. 测验模式 (⚠️ 词库为空)\n" COLOR_RESET);
            printf(COLOR_YELLOW "  ⚔️ 4. 游戏模式 (⚠️ 词库为空)\n" COLOR_RESET);
            printf(COLOR_YELLOW "  🔁 5. 错词复习 (⚠️ 词库为空)\n" COLOR_RESET);
        }

        printf("  📊 6. 学习统计\n");
        printf("  📂 7. 切换词库\n");
        printf("  🏆 8. 排行榜\n");
        printf("  ❌ Q. 退出程序\n");
        printf("==============================================================\n");
        printf("  请输入选项：");

        readLine(buf, sizeof(buf));

        // 退出
        if (strcasecmp(buf, "Q") == 0) {
            return;
        }

        int choice;
        if (sscanf(buf, "%d", &choice) != 1) {
            printf(COLOR_YELLOW "  无效选项，请重新输入\n" COLOR_RESET);
            SLEEP_MS(500);
            continue;
        }

        switch (choice) {
            case 1:
                browseWords();
                break;
            case 2:
                quizRandom();
                break;
            case 3:
                if (g_bank.total > 0) quizMenu();
                else { printf(COLOR_RED "  ❌ 词库为空，请先加载词库\n" COLOR_RESET); waitEnter(); }
                break;
            case 4:
                if (g_bank.total > 0) gameMenu();
                else { printf(COLOR_RED "  ❌ 词库为空，请先加载词库\n" COLOR_RESET); waitEnter(); }
                break;
            case 5:
                if (g_bank.total > 0) reviewWrongWords();
                else { printf(COLOR_RED "  ❌ 词库为空，请先加载词库\n" COLOR_RESET); waitEnter(); }
                break;
            case 6:
                showStats();
                break;
            case 7:
                listWordbanks();
                break;
            case 8:
                showLeaderboard();
                break;
            default:
                printf(COLOR_YELLOW "  无效选项，请重新输入\n" COLOR_RESET);
                SLEEP_MS(500);
                break;
        }
    }
}

/* ========== 切换词库 ========== */

#define MAX_WORDBANKS 100

static void listWordbanks(void) {
    CLEAR_SCREEN();
    printf("===============================================================\n");
    printf("  📂 切换词库  当前：%s\n", g_bank.name);
    printf("  +----------------------------------------------------+\n");

    WIN32_FIND_DATAA ffd;
    HANDLE hFind;
    char searchPath[MAX_PATH];
    snprintf(searchPath, sizeof(searchPath), "%s*.txt", DATA_DIR);

    hFind = FindFirstFileA(searchPath, &ffd);
    if (hFind == INVALID_HANDLE_VALUE) {
        printf("  |  ⚠️ data/ 目录下未找到词库文件（*.txt）\n");
        printf("  |  0. 返回主菜单\n");
        printf("  +----------------------------------------------------+\n");
        waitEnter();
        return;
    }

    char files[MAX_WORDBANKS][256];
    char displayNames[MAX_WORDBANKS][256];
    int count = 0;

    do {
        if (ffd.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) continue;

        // 确认是 .txt 文件
        int len = (int)strlen(ffd.cFileName);
        if (len < 4 || strcasecmp(ffd.cFileName + len - 4, ".txt") != 0) continue;

        if (count >= MAX_WORDBANKS) break;

        strcpy(files[count], ffd.cFileName);

        // 读取文件第一行，提取词库名称
        char filepath[1024];
        snprintf(filepath, sizeof(filepath), "%s%s", DATA_DIR, ffd.cFileName);
        FILE *fp = fopen(filepath, "r");
        if (fp) {
            char line[256];
            if (fgets(line, sizeof(line), fp)) {
                const char *prefix = "词库名称：";
                char *p = strstr(line, prefix);
                if (p != NULL) {
                    p += strlen(prefix);
                    // 去掉尾部换行符
                    char *nl = strchr(p, '\n');
                    if (nl) *nl = '\0';
                    nl = strchr(p, '\r');
                    if (nl) *nl = '\0';
                    strcpy(displayNames[count], p);
                } else {
                    // 没有名称头，用文件名（去掉 .txt）作为显示名
                    strncpy(displayNames[count], ffd.cFileName, len - 4);
                    displayNames[count][len - 4] = '\0';
                }
            } else {
                strncpy(displayNames[count], ffd.cFileName, len - 4);
                displayNames[count][len - 4] = '\0';
            }
            fclose(fp);
        } else {
            strncpy(displayNames[count], ffd.cFileName, len - 4);
            displayNames[count][len - 4] = '\0';
        }
        count++;
    } while (FindNextFileA(hFind, &ffd) != 0);
    FindClose(hFind);

    if (count == 0) {
        printf("  |  ⚠️ data/ 目录下未找到词库文件（*.txt）\n");
        printf("  |  0. 返回主菜单\n");
        printf("  +----------------------------------------------------+\n");
        waitEnter();
        return;
    }

    printf("  |  序号  词库名称\n");
    printf("  |  ----  ------------------------\n");
    for (int i = 0; i < count; i++) {
        printf("  |  %2d.   %-24s\n", i + 1, displayNames[i]);
    }
    printf("  |   0.   返回主菜单\n");
    printf("  +----------------------------------------------------+\n");
    printf("  请选择：");

    char buf[16];
    readLine(buf, sizeof(buf));
    int choice;
    if (sscanf(buf, "%d", &choice) != 1 || choice < 0 || choice > count) {
        return;
    }
    if (choice == 0) return;

    char filepath[1024];
    snprintf(filepath, sizeof(filepath), "%s%s", DATA_DIR, files[choice - 1]);

    // 验证文件存在
    FILE *test = fopen(filepath, "r");
    if (test == NULL) {
        printf(COLOR_RED "  ❌ 错误：未找到词库文件 %s\n" COLOR_RESET, filepath);
        waitEnter();
        return;
    }
    fclose(test);

    // 先保存当前词库的错误计数
    saveErrorCounts();

    // 切换词库
    switchWordBank(filepath);

    printf(COLOR_GREEN "  ✅ 已切换到词库：%s（共 %d 词）\n" COLOR_RESET, g_bank.name, g_bank.total);
    SLEEP_MS(800);
}
