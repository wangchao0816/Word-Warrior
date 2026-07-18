#ifndef STATS_H
#define STATS_H

#include "wordbank.h"
#include "quiz.h"

// 学习记录行
typedef struct {
    char date[12];
    int total;
    int correct;
    int seconds;
    char wordbank_name[32];
} StatRecord;

// 排行榜条目
typedef struct {
    char player_name[20];
    int score;
    char date[12];
    char wordbank_name[32];
} LeaderboardEntry;

// 保存一次会话记录到 stats.dat
void saveSession(QuizSession *session);

// 加载历史记录到内存，返回记录数
int loadHistory(StatRecord *records, int max_records);

// 显示统计信息
void showStats(void);

// 显示排行榜
void showLeaderboard(void);

// 保存排行榜
void saveLeaderboard(LeaderboardEntry *entries, int count);

// 获取排行榜条目（从文件读取）
int loadLeaderboard(LeaderboardEntry *entries, int max_count);

#endif /* STATS_H */
