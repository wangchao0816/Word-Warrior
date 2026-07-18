#include "stats.h"
#include "game.h"

#define STATS_FILE "data/stats.dat"
#define LEADERBOARD_FILE "data/leaderboard.dat"
#define MAX_LINE 256
#define MAX_RECORDS 1000
#define MAX_LEADERBOARD 100

/* ---------- 辅助函数 ---------- */

static void chomp(char *s) {
    size_t len = strlen(s);
    while (len > 0 && (s[len - 1] == '\n' || s[len - 1] == '\r')) {
        s[--len] = '\0';
    }
}

/* ---------- 统计（学习记录） ---------- */

void saveSession(QuizSession *session) {
    if (session->total_questions <= 0) return;

    session->end_time = time(NULL);
    int seconds = (int)difftime(session->end_time, session->start_time);

    FILE *fp = fopen(STATS_FILE, "a");
    if (fp == NULL) {
        printf(COLOR_YELLOW "⚠️ 无法写入统计文件\n" COLOR_RESET);
        return;
    }

    // 如果文件为空，写入表头
    fseek(fp, 0, SEEK_END);
    long fsize = ftell(fp);
    if (fsize == 0) {
        fprintf(fp, "# 学习记录\n");
        fprintf(fp, "# 格式：日期|总题数|正确数|学习秒数|词库名\n");
    }

    time_t now = session->end_time;
    struct tm *tm_info = localtime(&now);
    char date_str[12];
    strftime(date_str, sizeof(date_str), "%Y-%m-%d", tm_info);

    fprintf(fp, "%s|%d|%d|%d|%s\n",
            date_str,
            session->total_questions,
            session->correct,
            seconds,
            session->wordbank_name);

    fclose(fp);
}

int loadHistory(StatRecord *records, int max_records) {
    FILE *fp = fopen(STATS_FILE, "r");
    if (fp == NULL) return 0;

    char line[MAX_LINE];
    int count = 0;

    while (fgets(line, sizeof(line), fp) && count < max_records) {
        chomp(line);
        if (line[0] == '#' || line[0] == '\0') continue;

        if (sscanf(line, "%11[^|]|%d|%d|%d|%31[^\n]",
                   records[count].date,
                   &records[count].total,
                   &records[count].correct,
                   &records[count].seconds,
                   records[count].wordbank_name) == 5) {
            count++;
        }
    }

    fclose(fp);
    return count;
}

void showStats(void) {
    StatRecord records[MAX_RECORDS];
    int count = loadHistory(records, MAX_RECORDS);

    // 计算累计统计
    int total_questions = 0;
    int total_correct = 0;

    for (int i = 0; i < count; i++) {
        total_questions += records[i].total;
        total_correct += records[i].correct;
    }

    CLEAR_SCREEN();
    printf("===============================================================\n");
    printf("  📊 学习统计\n");

    if (count == 0) {
        printf("  +---------------------------------------+\n");
        printf("  |   暂无学习记录                         |\n");
        printf("  +---------------------------------------+\n");
    } else {
        printf("  +---------------------------------------+\n");

        // 显示最近一次记录
        StatRecord *last = &records[count - 1];
        printf("  |  📅 学习日期：%s\n", last->date);
        int min = last->seconds / 60;
        int sec = last->seconds % 60;
        printf("  |  ⏱  本次时长：%d 分 %d 秒\n", min, sec);
        printf("  |  📝 总题数：%d\n", last->total);
        printf("  |  ✅ 正确：%d     ❌ 错误：%d\n", last->correct, last->total - last->correct);
        float rate = last->total > 0 ?
            (float)last->correct / last->total * 100 : 0;
        printf("  |  📈 正确率：%.1f%%\n", rate);
        printf("  |  📚 当前词库：%s\n", last->wordbank_name);

        printf("  +---------------------------------------+\n");

        // 累计统计
        float total_rate = total_questions > 0 ?
            (float)total_correct / total_questions * 100 : 0;
        printf("  |  🗂️  历史总题数：%d\n", total_questions);
        printf("  |  📊 累计正确率：%.1f%%\n", total_rate);

        // 已掌握单词（correct_count >= 1 且 error_count == 0）
        int mastered = 0;
        for (int i = 0; i < g_bank.total; i++) {
            if (g_bank.words[i].correct_count >= 1 && g_bank.words[i].error_count == 0) {
                mastered++;
            }
        }
        printf("  |  📖 已掌握单词：%d\n", mastered);
        printf("  +---------------------------------------+\n");
    }

    waitEnter();
}

/* ---------- 排行榜 ---------- */

int loadLeaderboard(LeaderboardEntry *entries, int max_count) {
    FILE *fp = fopen(LEADERBOARD_FILE, "r");
    if (fp == NULL) return 0;

    char line[MAX_LINE];
    int count = 0;

    while (fgets(line, sizeof(line), fp) && count < max_count) {
        chomp(line);
        if (line[0] == '#' || line[0] == '\0') continue;

        if (sscanf(line, "%19[^|]|%d|%11[^|]|%31[^\n]",
                   entries[count].player_name,
                   &entries[count].score,
                   entries[count].date,
                   entries[count].wordbank_name) == 4) {
            count++;
        }
    }

    fclose(fp);
    return count;
}

void saveLeaderboard(LeaderboardEntry *entries, int count) {
    // 按分数降序排序（冒泡）
    for (int i = 0; i < count - 1; i++) {
        for (int j = 0; j < count - 1 - i; j++) {
            if (entries[j].score < entries[j + 1].score) {
                LeaderboardEntry tmp = entries[j];
                entries[j] = entries[j + 1];
                entries[j + 1] = tmp;
            }
        }
    }

    // 只保存前 10 名
    if (count > 10) count = 10;

    FILE *fp = fopen(LEADERBOARD_FILE, "w");
    if (fp == NULL) return;

    fprintf(fp, "# 生存模式排行榜\n");
    fprintf(fp, "# 格式：玩家名|得分|日期|词库名\n");

    for (int i = 0; i < count; i++) {
        fprintf(fp, "%s|%d|%s|%s\n",
                entries[i].player_name,
                entries[i].score,
                entries[i].date,
                entries[i].wordbank_name);
    }

    fclose(fp);
}

void showLeaderboard(void) {
    LeaderboardEntry entries[MAX_LEADERBOARD];
    int count = loadLeaderboard(entries, MAX_LEADERBOARD);

    CLEAR_SCREEN();
    printf("===============================================================\n");
    printf("  🏆 生存模式排行榜  --  TOP 10\n");

    if (count == 0) {
        printf("  +----------------------------------------------------+\n");
        printf("  |  暂无排行榜数据                                     |\n");
        printf("  +----------------------------------------------------+\n");
    } else {
        printf("  +----------------------------------------------------+\n");
        printf("  |  %-4s | %-10s | %-7s | %-10s |\n", "排名", "玩家", "得分", "日期");
        printf("  |-------|------------|---------|------------|\n");

        for (int i = 0; i < count && i < 10; i++) {
            printf("  |  %-4d | %-10s | %-7d | %-10s |\n",
                   i + 1,
                   entries[i].player_name,
                   entries[i].score,
                   entries[i].date);
        }
        printf("  +----------------------------------------------------+\n");
    }

    waitEnter();
}
