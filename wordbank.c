#include "wordbank.h"

WordBank g_bank;

#define DATA_DIR "data/"
#define MAX_LINE_LEN 256
#define INIT_CAPACITY 8

/* ---------- 辅助函数 ---------- */

// 检测并跳过 UTF-8 BOM
static void skipBOM(FILE *fp) {
    unsigned char bom[3];
    if (fread(bom, 1, 3, fp) == 3) {
        if (!(bom[0] == 0xEF && bom[1] == 0xBB && bom[2] == 0xBF)) {
            rewind(fp); // 不是 BOM，回到文件开头
        }
    } else {
        rewind(fp);
    }
}

// 从字符串末尾去除 \r \n
static void chomp(char *s) {
    size_t len = strlen(s);
    while (len > 0 && (s[len - 1] == '\n' || s[len - 1] == '\r')) {
        s[--len] = '\0';
    }
}

/* ---------- 公开函数 ---------- */

void loadWordBank(const char *filename) {
    FILE *fp = fopen(filename, "r");
    if (fp == NULL) {
        printf(COLOR_RED "❌ 错误：未找到词库文件 %s\n" COLOR_RESET, filename);
        printf("按 Enter 退出...");
        clearInputBuffer();
        getchar();
        exit(1);
    }

    // 跳过 BOM
    skipBOM(fp);

    // 初始化
    g_bank.capacity = INIT_CAPACITY;
    g_bank.total = 0;
    SAFE_MALLOC(g_bank.words, g_bank.capacity * sizeof(Word));
    strcpy(g_bank.name, "未知词库");
    strncpy(g_bank.bank_file, filename, sizeof(g_bank.bank_file) - 1);
    g_bank.bank_file[sizeof(g_bank.bank_file) - 1] = '\0';

    char line[MAX_LINE_LEN];
    int line_num = 0;

    while (fgets(line, sizeof(line), fp)) {
        line_num++;
        chomp(line);

        // 跳过注释行
        if (line[0] == '#') {
            // 解析词库名称
            if (sscanf(line, "# 词库名称：%31[^\n]", g_bank.name) == 1) {
                // 成功读取名称
            }
            continue;
        }

        // 跳过空行
        if (line[0] == '\0') continue;

        // 解析字段：单词|释义|难度
        char *english = strtok(line, "|");
        char *chinese = strtok(NULL, "|");
        char *diff_str = strtok(NULL, "|");

        if (english == NULL || chinese == NULL || diff_str == NULL) {
            printf(COLOR_YELLOW "⚠️ 第 %d 行格式错误，已跳过\n" COLOR_RESET, line_num);
            continue;
        }

        // 动态扩容
        if (g_bank.total >= g_bank.capacity) {
            g_bank.capacity *= 2;
            SAFE_REALLOC(g_bank.words, g_bank.capacity * sizeof(Word));
        }

        Word *w = &g_bank.words[g_bank.total];
        w->id = g_bank.total;
        strncpy(w->english, english, sizeof(w->english) - 1);
        w->english[sizeof(w->english) - 1] = '\0';
        strncpy(w->chinese, chinese, sizeof(w->chinese) - 1);
        w->chinese[sizeof(w->chinese) - 1] = '\0';
        w->difficulty = atoi(diff_str);
        if (w->difficulty < 1) w->difficulty = 1;
        if (w->difficulty > 3) w->difficulty = 3;
        w->error_count = 0;
        w->correct_count = 0;
        w->reviewed = 0;

        g_bank.total++;
    }

    fclose(fp);

    // 加载跨会话错误计数
    loadErrorCounts();
}

void freeWordBank(void) {
    if (g_bank.words) {
        free(g_bank.words);
        g_bank.words = NULL;
    }
    g_bank.total = 0;
    g_bank.capacity = 0;
}

void browseWords(void) {
    if (g_bank.total == 0) {
        printf(COLOR_YELLOW "📭 词库为空，无内容可浏览\n" COLOR_RESET);
        waitEnter();
        return;
    }

    int page = 0;
    const int per_page = 10;
    int total_pages = (g_bank.total + per_page - 1) / per_page;

    while (1) {
        CLEAR_SCREEN();
        printf("=============================================================\n");
        printf("  📖 浏览词库 -- 第 %d/%d 页（共 %d 词）\n", page + 1, total_pages, g_bank.total);
        printf("  +--------------------------------------------------------+\n");
        printf("  | %-3s | %-16s | %-10s | %s |\n", "#", "英文", "中文", "难度");
        printf("  |-----|-----------------|------------|------|\n");

        int start = page * per_page;
        int end = start + per_page;
        if (end > g_bank.total) end = g_bank.total;

        for (int i = start; i < end; i++) {
            Word *w = &g_bank.words[i];
            const char *diff_stars = w->difficulty == 1 ? "*  " :
                                     w->difficulty == 2 ? "** " : "***";
            printf("  | %-3d | %-16s | %-10s | %s |\n",
                   i + 1, w->english, w->chinese, diff_stars);
        }

        printf("  +--------------------------------------------------------+\n");
        printf("  ↓ / Enter 下一页  |  ↑ 上一页  |  Q 返回\n");
        printf("=============================================================\n");

        int key = readKey();

        if (key == 'Q' || key == 'q') {
            break;
        }

        if (key == -1 || key == -4) {   // ↑ 或 ← → 上一页
            if (page > 0) {
                page--;
            } else {
                page = total_pages - 1;
            }
        } else if (key == 0 || key == -3 || key == -2) {  // ↓ 或 → 或 Enter → 下一页
            page++;
            if (page >= total_pages) {
                page = 0;
            }
        }
        // 其他按键忽略
    }
}

int switchWordBank(const char *filename) {
    freeWordBank();
    loadWordBank(filename);
    return 0;
}

int *filterByDifficulty(int difficulty, int *n) {
    // 先统计符合条件的数量
    int count = 0;
    for (int i = 0; i < g_bank.total; i++) {
        if (g_bank.words[i].difficulty == difficulty) {
            count++;
        }
    }
    *n = count;
    if (count == 0) return NULL;

    int *indices = (int *)malloc(count * sizeof(int));
    if (indices == NULL) return NULL;

    int idx = 0;
    for (int i = 0; i < g_bank.total; i++) {
        if (g_bank.words[i].difficulty == difficulty) {
            indices[idx++] = i;
        }
    }
    return indices;
}

/* ---------- 错误计数持久化 ---------- */

// 从词库文件名推导错误记录文件名
// 如 "data/words.txt" → "data/words.err"
static void buildErrFilePath(const char *wordbank_path, char *err_path, size_t size) {
    strncpy(err_path, wordbank_path, size - 1);
    err_path[size - 1] = '\0';
    char *dot = strrchr(err_path, '.');
    if (dot) {
        strncpy(dot, ".err", size - (size_t)(dot - err_path));
    } else {
        strncat(err_path, ".err", size - strlen(err_path) - 1);
    }
}

void loadErrorCounts(void) {
    char err_file[MAX_LINE_LEN];
    buildErrFilePath(g_bank.bank_file, err_file, sizeof(err_file));

    FILE *fp = fopen(err_file, "r");
    if (fp == NULL) return; // 文件不存在，使用默认值 0

    char line[MAX_LINE_LEN];
    while (fgets(line, sizeof(line), fp)) {
        chomp(line);
        if (line[0] == '#' || line[0] == '\0') continue;

        int id, error_c, correct_c;
        if (sscanf(line, "%d|%d|%d", &id, &error_c, &correct_c) == 3) {
            if (id >= 0 && id < g_bank.total) {
                g_bank.words[id].error_count = error_c;
                g_bank.words[id].correct_count = correct_c;
            }
        }
    }
    fclose(fp);
}

void saveErrorCounts(void) {
    char err_file[MAX_LINE_LEN];
    buildErrFilePath(g_bank.bank_file, err_file, sizeof(err_file));

    FILE *fp = fopen(err_file, "w");
    if (fp == NULL) {
        printf(COLOR_YELLOW "⚠️ 无法写入错误记录文件\n" COLOR_RESET);
        return;
    }

    fprintf(fp, "# 单词错误记录 - %s\n", g_bank.name);
    fprintf(fp, "# 格式：单词ID|累计答错次数|累计答对次数\n");

    for (int i = 0; i < g_bank.total; i++) {
        Word *w = &g_bank.words[i];
        fprintf(fp, "%d|%d|%d\n", i, w->error_count, w->correct_count);
    }

    fclose(fp);
}
