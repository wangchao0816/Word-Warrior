#include "review.h"

#define INPUT_BUF 128

/* ---------- 辅助函数 ---------- */

// 收集需复习的单词索引，返回数量，按 error_count 降序排列
static int collectReviewWords(int *indices, int max_count) {
    int count = 0;
    for (int i = 0; i < g_bank.total; i++) {
        if (g_bank.words[i].error_count > 0) {
            indices[count++] = i;
            if (count >= max_count) break;
        }
    }

    // 按 error_count 降序（冒泡）
    for (int i = 0; i < count - 1; i++) {
        for (int j = 0; j < count - 1 - i; j++) {
            if (g_bank.words[indices[j]].error_count <
                g_bank.words[indices[j + 1]].error_count) {
                int tmp = indices[j];
                indices[j] = indices[j + 1];
                indices[j + 1] = tmp;
            }
        }
    }

    return count;
}

/* ---------- 公开函数 ---------- */

void reviewWrongWords(void) {
    if (g_bank.total == 0) {
        printf(COLOR_RED "❌ 词库为空\n" COLOR_RESET);
        waitEnter();
        return;
    }

    // 重置所有单词的 reviewed 标记
    for (int i = 0; i < g_bank.total; i++) {
        g_bank.words[i].reviewed = 0;
    }

    int indices[512];
    int count = collectReviewWords(indices, 512);

    if (count == 0) {
        CLEAR_SCREEN();
        printf("===============================================================\n");
        printf(COLOR_GREEN "  🎉 太棒了！当前没有需要复习的单词！\n" COLOR_RESET);
        printf("===============================================================\n");
        waitEnter();
        return;
    }

    // 显示复习列表
    while (1) {
        CLEAR_SCREEN();
        printf("===============================================================\n");
        printf("  🔁 错词复习  -- 共 %d 个需复习单词\n", count);
        printf("  +--------------------------------------------------------+\n");
        printf("  | %-3s | %-16s | %-10s | %-6s |\n", "#", "英文", "中文", "答错次数");
        printf("  |-----|-----------------|------------|--------|\n");

        // 重新收集，跳过已复习的
        int display_count = 0;
        int display_indices[512];
        for (int i = 0; i < count; i++) {
            if (!g_bank.words[indices[i]].reviewed) {
                display_indices[display_count++] = indices[i];
            }
        }

        if (display_count == 0) {
            printf(COLOR_GREEN "  |  🎉 所有单词已复习完毕！                 |\n" COLOR_RESET);
            printf("  +--------------------------------------------------------+\n");
            waitEnter();
            return;
        }

        for (int i = 0; i < display_count && i < 10; i++) {
            Word *w = &g_bank.words[display_indices[i]];
            printf("  | %-3d | %-16s | %-10s | %-6d |\n",
                   i + 1, w->english, w->chinese, w->error_count);
        }
        printf("  +--------------------------------------------------------+\n");
        printf("  （按答错次数降序排列）\n");
        printf("  按 Enter 开始复习  |  Q 返回主菜单\n");
        printf("===============================================================\n");

        char input[16];
        readLine(input, sizeof(input));
        if (strcasecmp(input, "Q") == 0) break;

        // 开始复习
        for (int i = 0; i < display_count; i++) {
            Word *w = &g_bank.words[display_indices[i]];
            if (w->reviewed) continue; // 已复习过，跳过

            CLEAR_SCREEN();
            printf("===============================================================\n");
            printf("  🔁 错词复习  %d/%d\n", i + 1, display_count);
            printf("  +--------------------------------------------------------+\n");
            printf("  |  英文：%s\n", w->english);
            printf("  |  中文：%s\n", w->chinese);
            printf("  |  已答错 %d 次\n", w->error_count);
            printf("  +--------------------------------------------------------+\n");
            printf("  请回想并输入中文释义（输入 0 跳过，Q 返回列表）：");

            char answer[INPUT_BUF];
            readLine(answer, sizeof(answer));

            if (strcmp(answer, "0") == 0) {
                printf("\n  按 Enter 继续下一词...");
                clearInputBuffer();
                getchar();
                w->reviewed = 1;  // 跳过也标记为已复习，避免重复出现
                continue;
            }
            if (strcasecmp(answer, "Q") == 0) {
                break;  // 退出复习循环，回到列表页
            }

            if (answer[0] == '\0') {
                printf(COLOR_RED "  ❌ 输入为空！\n" COLOR_RESET);
            } else if (fuzzyMatch(answer, w->chinese)) {
                printf(COLOR_GREEN "  ✅ 回答正确！\n" COLOR_RESET);
                w->error_count--;
                w->correct_count++;
                if (w->error_count < 0) w->error_count = 0;
            } else {
                printf(COLOR_RED "  ❌ 错误！正确答案：%s\n" COLOR_RESET, w->chinese);
                w->error_count++;
            }

            w->reviewed = 1;

            printf("\n  按 Enter 继续...");
            clearInputBuffer();
            getchar();
        }

        // 一轮复习结束，检查是否还有需复习的
        int remaining = 0;
        for (int i = 0; i < count; i++) {
            if (!g_bank.words[indices[i]].reviewed &&
                g_bank.words[indices[i]].error_count > 0) {
                remaining++;
            }
        }

        if (remaining == 0) {
            CLEAR_SCREEN();
            printf(COLOR_GREEN "  🎉 所有单词已复习完毕！\n" COLOR_RESET);
            waitEnter();
            break;
        }

        printf("\n  还有 %d 个单词需继续复习。\n", remaining);
        printf("  按 Enter 继续下一轮...");
        clearInputBuffer();
        getchar();
    }
}

void focusReview(void) {
    // 按难度选择集中复习
    printf(COLOR_YELLOW "  🔍 选择难度集中复习（1-简单 2-普通 3-困难）：");
    char buf[16];
    readLine(buf, sizeof(buf));
    int diff;
    if (sscanf(buf, "%d", &diff) != 1 || diff < 1 || diff > 3) {
        printf(COLOR_RED "  无效难度\n" COLOR_RESET);
        waitEnter();
        return;
    }

    // 收集指定难度中 error_count >= 3 的单词
    int indices[512];
    int count = 0;
    for (int i = 0; i < g_bank.total; i++) {
        if (g_bank.words[i].difficulty == diff && g_bank.words[i].error_count > 0) {
            indices[count++] = i;
        }
    }

    if (count == 0) {
        printf(COLOR_GREEN "  🎉 该难度没有需要复习的单词！\n" COLOR_RESET);
        waitEnter();
        return;
    }

    printf("  共 %d 个单词需要复习。按 Enter 开始...", count);
    clearInputBuffer();
    getchar();

    // 逐个复习
    for (int i = 0; i < count; i++) {
        Word *w = &g_bank.words[indices[i]];

        CLEAR_SCREEN();
        printf("===============================================================\n");
        printf("  🔍 集中复习（难度 %d）  %d/%d\n", diff, i + 1, count);
        printf("  英文：%s\n", w->english);
        printf("  中文：%s\n", w->chinese);
        printf("  请回忆：");

        char input[INPUT_BUF];
        readLine(input, sizeof(input));

        if (input[0] == '\0') {
            printf(COLOR_RED "  ❌ 输入为空\n" COLOR_RESET);
        } else if (fuzzyMatch(input, w->chinese)) {
            printf(COLOR_GREEN "  ✅ 正确\n" COLOR_RESET);
            w->error_count--;
            w->correct_count++;
            if (w->error_count < 0) w->error_count = 0;
        } else {
            printf(COLOR_RED "  ❌ 错误！中文：%s\n" COLOR_RESET, w->chinese);
            w->error_count++;
        }

        if (i < count - 1) {
            printf("\n  按 Enter 继续...");
            clearInputBuffer();
            getchar();
        }
    }

    printf(COLOR_GREEN "\n  🎉 集中复习完成！\n" COLOR_RESET);
    waitEnter();
}

void updateReviewStatus(int word_index, int is_correct) {
    if (word_index < 0 || word_index >= g_bank.total) return;

    Word *w = &g_bank.words[word_index];
    if (is_correct) {
        w->error_count--;
        w->correct_count++;
        if (w->error_count < 0) w->error_count = 0;
    } else {
        w->error_count++;
    }
}
