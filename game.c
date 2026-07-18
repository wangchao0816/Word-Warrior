#include "game.h"
#include "quiz.h"

#define MAX_LEADERBOARD 100
#define INPUT_BUF 128

/* ---------- 辅助函数 ---------- */

// 调整难度（自适应）
static int adjustDifficulty(int current, int streak_correct, int streak_wrong) {
    if (streak_correct >= 3) {
        if (current + 1 > 3) return 3;
        return current + 1;
    }
    if (streak_wrong >= 2) {
        if (current - 1 < 1) return 1;
        return current - 1;
    }
    return current;
}

// 从词库中随机选一个指定难度的单词，返回索引，-1 表示没有
static int pickWordByDifficulty(int difficulty) {
    int candidates[512];
    int count = 0;

    for (int i = 0; i < g_bank.total && count < 512; i++) {
        if (difficulty == 0 || g_bank.words[i].difficulty == difficulty) {
            candidates[count++] = i;
        }
    }

    if (count == 0) return -1;
    return candidates[rand() % count];
}

// 显示生存模式进度条
static void printHearts(int lives, int max_lives) {
    for (int i = 0; i < lives; i++) printf(COLOR_RED "❤️ " COLOR_RESET);
    for (int i = lives; i < max_lives; i++) printf("♡ ");
}

/* ---------- 公开函数 ---------- */

void gameMenu(void) {
    if (g_bank.total == 0) {
        printf(COLOR_RED "❌ 词库为空，请先加载词库\n" COLOR_RESET);
        waitEnter();
        return;
    }

    while (1) {
        CLEAR_SCREEN();
        printf("==============================================================\n");
        printf("  ⚔️  游戏模式\n");
        printf("  请选择游戏类型：\n");
        printf("  +----------------------------+\n");
        printf("  |  1. 生存模式                 |\n");
        printf("  |  2. 闯关模式                 |\n");
        printf("  |  0. 返回主菜单               |\n");
        printf("  +----------------------------+\n");
        printf("  请输入选项：");

        char buf[16];
        readLine(buf, sizeof(buf));
        int choice;
        if (sscanf(buf, "%d", &choice) != 1) continue;

        switch (choice) {
            case 1: survivalMode(); break;
            case 2: levelMode(); break;
            case 0: return;
            default:
                printf(COLOR_YELLOW "  无效选项\n" COLOR_RESET);
                SLEEP_MS(500);
                break;
        }
    }
}

void survivalMode(void) {
    CLEAR_SCREEN();
    printf("+=========================================+\n");
    printf("  ⚔️ 生存模式 -- 准备开始\n");
    printf("  请输入你的昵称（最多 12 字，直接 Enter 默认为 \"勇士\"）：");
    char player_name[20];
    readLine(player_name, sizeof(player_name));
    if (player_name[0] == '\0') {
        strcpy(player_name, "勇士");
    }
    // 限制长度
    player_name[19] = '\0';

    const int MAX_LIVES = 5;
    int lives = 3;
    int score = 0;
    int streak = 0;
    int wrong_count = 0;
    int streak_correct = 0;
    int streak_wrong = 0;
    int current_difficulty = 1;

    QuizSession session;
    session.total_questions = 0;
    session.correct = 0;
    session.wrong = 0;
    session.start_time = time(NULL);
    strncpy(session.wordbank_name, g_bank.name, sizeof(session.wordbank_name) - 1);
    session.wordbank_name[sizeof(session.wordbank_name) - 1] = '\0';

    while (lives > 0) {
        CLEAR_SCREEN();
        printf("===============================================================\n");
        printf("  ⚔️ 生存模式\n");
        printf("  ❤️ 生命：");
        printHearts(lives, MAX_LIVES);
        printf("   🔥连续答对：%d\n", streak);
        printf("  🏆 得分：%-8d   💀 已错：%d\n", score, wrong_count);
        printf("===============================================================\n");

        // 选词
        int word_idx = pickWordByDifficulty(current_difficulty);
        if (word_idx < 0) word_idx = rand() % g_bank.total;

        Word *word = &g_bank.words[word_idx];
        int mode = (rand() % 2) + 1; // 1:英译中 2:中译英

        if (mode == 1) {
            printf("  [英译中] \"%s\"\n", word->english);
        } else {
            printf("  [中译英] \"%s\"\n", word->chinese);
        }
        printf("  请输入答案（输入 0 放弃，Q 退出）：");

        char input[INPUT_BUF];
        readLine(input, sizeof(input));
        if (strcasecmp(input, "Q") == 0) {
            break;
        }
        if (strcmp(input, "0") == 0) {
            printf(COLOR_YELLOW "\n  🏳️ 已放弃本轮游戏，保存数据。\n" COLOR_RESET);
            break;
        }

        session.total_questions++;
        const char *correct_answer = (mode == 1) ? word->chinese : word->english;

        if (input[0] == '\0') {
            printf(COLOR_RED "  ❌ 输入为空！正确答案：%s\n" COLOR_RESET, correct_answer);
            word->error_count++;
            session.wrong++;
            lives--;
            wrong_count++;
            streak = 0;
            streak_wrong++;
            streak_correct = 0;
        } else if (fuzzyMatch(input, correct_answer)) {
            // 计算得分
            double diff_mult = 1.0;
            if (word->difficulty == 2) diff_mult = 1.5;
            else if (word->difficulty == 3) diff_mult = 2.0;

            int base = 100;
            int question_score = (int)(base * diff_mult) + streak * 10;
            score += question_score;

            printf(COLOR_GREEN "  ✅ 正确！+%d 分\n" COLOR_RESET, question_score);
            word->correct_count++;
            session.correct++;
            streak++;
            streak_correct++;
            streak_wrong = 0;

            // 连续答对 3 题奖励 1 条命（不超过上限）
            if (streak_correct >= 3) {
                if (lives < MAX_LIVES) {
                    lives++;
                    printf(COLOR_YELLOW "  🎉 连续答对 3 题！奖励 1 条命！\n" COLOR_RESET);
                }
                streak_correct = 0;
            }
        } else {
            printf(COLOR_RED "  ❌ 错误！正确答案：%s\n" COLOR_RESET, correct_answer);
            word->error_count++;
            session.wrong++;
            lives--;
            wrong_count++;
            streak = 0;
            streak_wrong++;
            streak_correct = 0;
        }

        // 难度自适应
        current_difficulty = adjustDifficulty(current_difficulty, streak_correct, streak_wrong);

        if (lives <= 0) {
            printf(COLOR_RED "\n  💀 游戏结束！最终得分：%d\n" COLOR_RESET, score);
        } else {
            printf("\n  按 Enter 继续...");
            clearInputBuffer();
            getchar();
        }
    }

    session.end_time = time(NULL);
    if (session.total_questions > 0) {
        saveSession(&session);
    }

    // 保存排行榜
    LeaderboardEntry entries[MAX_LEADERBOARD];
    int entry_count = loadLeaderboard(entries, MAX_LEADERBOARD);

    if (entry_count < MAX_LEADERBOARD) {
        // 添加新记录
        time_t now = time(NULL);
        struct tm *tm_info = localtime(&now);
        char date_str[12];
        strftime(date_str, sizeof(date_str), "%Y-%m-%d", tm_info);

        strncpy(entries[entry_count].player_name, player_name, sizeof(entries[entry_count].player_name) - 1);
        entries[entry_count].player_name[sizeof(entries[entry_count].player_name) - 1] = '\0';
        entries[entry_count].score = score;
        strncpy(entries[entry_count].date, date_str, sizeof(entries[entry_count].date) - 1);
        entries[entry_count].date[sizeof(entries[entry_count].date) - 1] = '\0';
        strncpy(entries[entry_count].wordbank_name, g_bank.name, sizeof(entries[entry_count].wordbank_name) - 1);
        entries[entry_count].wordbank_name[sizeof(entries[entry_count].wordbank_name) - 1] = '\0';
        entry_count++;
    }

    saveLeaderboard(entries, entry_count);

    // 显示结果
    CLEAR_SCREEN();
    printf("===============================================================\n");
    printf("  ⚔️ 生存模式结束！\n");
    printf("  玩家：%s\n", player_name);
    printf("  🏆 最终得分：%d\n", score);
    printf("  📝 总题数：%d  |  正确：%d  |  错误：%d\n",
           session.total_questions, session.correct, session.wrong);
    float rate = session.total_questions > 0 ?
        (float)session.correct / session.total_questions * 100 : 0;
    printf("  📈 正确率：%.1f%%\n", rate);
    printf("===============================================================\n");
    waitEnter();
}

void levelMode(void) {
    CLEAR_SCREEN();
    printf("+=========================================+\n");
    printf("  🏁 闯关模式 -- 准备开始\n");
    printf("  请输入你的昵称（直接 Enter 默认为 \"勇士\"）：");
    char player_name[20];
    readLine(player_name, sizeof(player_name));
    if (player_name[0] == '\0') {
        strcpy(player_name, "勇士");
    }
    player_name[19] = '\0';

    const int TOTAL_LEVELS = 5;
    int current_level = 0;
    int all_clear = 1;

    QuizSession total_session;
    total_session.total_questions = 0;
    total_session.correct = 0;
    total_session.wrong = 0;
    total_session.start_time = time(NULL);
    strncpy(total_session.wordbank_name, g_bank.name, sizeof(total_session.wordbank_name) - 1);
    total_session.wordbank_name[sizeof(total_session.wordbank_name) - 1] = '\0';

    // 整个闯关过程已出现过的单词索引（去重用）
    int *used_indices = (int *)calloc(g_bank.total, sizeof(int));
    if (!used_indices) {
        printf(COLOR_RED "内存不足！\n" COLOR_RESET);
        return;
    }
    int used_count = 0;

    for (current_level = 0; current_level < TOTAL_LEVELS; current_level++) {
        // 关卡配置
        int min_diff = 1, max_diff = 1;
        int pass_need = 6; // 通过需要的正确数

        switch (current_level) {
            case 0: min_diff = 1; max_diff = 1; pass_need = 6; break;  // 仅难度1
            case 1: min_diff = 1; max_diff = 2; pass_need = 6; break;  // 难度1~2
            case 2: min_diff = 1; max_diff = 3; pass_need = 6; break;  // 全难度
            case 3: min_diff = 2; max_diff = 3; pass_need = 7; break;  // 偏重难度2~3
            case 4: min_diff = 3; max_diff = 3; pass_need = 8; break;  // 仅难度3
        }

        const int QUESTIONS_PER_LEVEL = 10;
        int level_correct = 0;
        int level_wrong = 0;

        for (int q = 0; q < QUESTIONS_PER_LEVEL; q++) {
            CLEAR_SCREEN();
            printf("===============================================================\n");
            printf("  🏁 闯关模式  --  第 %d 关 / 共 %d 关\n", current_level + 1, TOTAL_LEVELS);
            printf("  ** 本关进度：%s (%d/%d 题)\n",
                   q == 0 ? "........" :
                   q == 1 ? "#......." :
                   q == 2 ? "##......" :
                   q == 3 ? "###....." :
                   q == 4 ? "####...." :
                   q == 5 ? "#####..." :
                   q == 6 ? "######.." :
                   q == 7 ? "#######." :
                   q == 8 ? "########" : "#########",
                   q + 1, QUESTIONS_PER_LEVEL);
            printf("  --> 通过条件：答对 %d/%d 题\n", pass_need, QUESTIONS_PER_LEVEL);
            printf("  +----------------------------------------------------+\n");

            // 选词（不重复）
            int word_idx = -1;
            int attempts = 0;
            while (word_idx < 0 && attempts < 500) {
                int cand = rand() % g_bank.total;
                if (used_indices[cand]) { attempts++; continue; }
                if (g_bank.words[cand].difficulty >= min_diff &&
                    g_bank.words[cand].difficulty <= max_diff) {
                    word_idx = cand;
                }
                attempts++;
            }
            if (word_idx < 0) {
                word_idx = rand() % g_bank.total;
                while (used_indices[word_idx] && used_count < g_bank.total) {
                    word_idx = rand() % g_bank.total;
                }
            }

            used_indices[word_idx] = 1;
            used_count++;

            Word *word = &g_bank.words[word_idx];
            int mode = (rand() % 2) + 1;

            const char *correct_answer;
            if (mode == 1) {
                printf("  |  [英译中] \"%s\"\n", word->english);
                correct_answer = word->chinese;
            } else {
                printf("  |  [中译英] \"%s\"\n", word->chinese);
                correct_answer = word->english;
            }
            printf("  |  请输入答案：\n");
            printf("  +----------------------------------------------------+\n");
            printf("  答案（输入 0 放弃，Q 退出）：");

            char input[INPUT_BUF];
            readLine(input, sizeof(input));
            if (strcasecmp(input, "Q") == 0 || strcmp(input, "0") == 0) {
                all_clear = 0;
                goto level_end;
            }

            total_session.total_questions++;

            if (input[0] == '\0') {
                printf(COLOR_RED "  ❌ 输入为空！正确答案：%s\n" COLOR_RESET, correct_answer);
                word->error_count++;
                level_wrong++;
                total_session.wrong++;
            } else if (fuzzyMatch(input, correct_answer)) {
                printf(COLOR_GREEN "  ✅ 正确！\n" COLOR_RESET);
                word->correct_count++;
                level_correct++;
                total_session.correct++;
            } else {
                printf(COLOR_RED "  ❌ 错误！正确答案：%s\n" COLOR_RESET, correct_answer);
                word->error_count++;
                level_wrong++;
                total_session.wrong++;
            }

            printf("  -- 本关已答：%d  |  正确：%d  |  错误：%d --\n",
                   q + 1, level_correct, level_wrong);

            if (q < QUESTIONS_PER_LEVEL - 1) {
                printf("\n  按 Enter 继续...");
                clearInputBuffer();
                getchar();
            }
        }

        // 判断本关是否通过
        if (level_correct < pass_need) {
            all_clear = 0;
            printf(COLOR_RED "\n  ❌ 第 %d 关未通过！正确 %d/%d，需要 ≥ %d\n" COLOR_RESET,
                   current_level + 1, level_correct, QUESTIONS_PER_LEVEL, pass_need);
            waitEnter();
            break;
        } else {
            printf(COLOR_GREEN "\n  🎉 第 %d 关通过！正确 %d/%d\n" COLOR_RESET,
                   current_level + 1, level_correct, QUESTIONS_PER_LEVEL);
            if (current_level < TOTAL_LEVELS - 1) {
                printf("  解锁下一关！\n");
            }
            waitEnter();
        }
    }

level_end:
    free(used_indices);
    total_session.end_time = time(NULL);
    if (total_session.total_questions > 0) {
        saveSession(&total_session);
    }

    // 显示结果
    CLEAR_SCREEN();
    printf("===============================================================\n");
    printf("  🏁 闯关完成！通过了 %d/%d 关\n", current_level, TOTAL_LEVELS);

    if (all_clear && current_level == TOTAL_LEVELS) {
        float rate = total_session.total_questions > 0 ?
            (float)total_session.correct / total_session.total_questions * 100 : 0;
        const char *grade = "C";
        if (rate >= 100) grade = "S";
        else if (rate >= 90) grade = "A";
        else if (rate >= 80) grade = "B";

        printf(COLOR_GREEN "  🏆 恭喜通关全部关卡！评价：%s 级\n" COLOR_RESET, grade);
    }

    printf("  玩家：%s\n", player_name);
    printf("  总题数：%d  |  正确：%d  |  错误：%d\n",
           total_session.total_questions, total_session.correct, total_session.wrong);
    float rate = total_session.total_questions > 0 ?
        (float)total_session.correct / total_session.total_questions * 100 : 0;
    printf("  正确率：%.1f%%\n", rate);
    printf("===============================================================\n");
    waitEnter();
}

void timedChallenge(void) {
    // P2 可选功能，暂不实现
    printf(COLOR_YELLOW "⚠️ 倒计时挑战功能开发中...\n" COLOR_RESET);
    waitEnter();
}

int checkLevelPass(int correct, int total, int level) {
    if (total == 0) return 0;
    int need[] = {6, 6, 6, 7, 8};
    if (level < 0 || level >= 5) return 0;
    return correct >= need[level];
}

void unlockNextLevel(int *current_level) {
    if (*current_level < 4) {
        (*current_level)++;
    }
}
