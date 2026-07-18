#include "quiz.h"
#include "stats.h"

#define MAX_OPTIONS 4
#define INPUT_BUF 128

/* ---------- 辅助函数 ---------- */

// Fisher-Yates 部分洗牌：从 total 个元素中随机选 count 个不重复的索引
static int pickRandomIndices(int *result, int total, int count) {
    if (count > total) count = total;
    if (count <= 0) return 0;

    // 创建临时索引数组
    int *indices = (int *)malloc(total * sizeof(int));
    if (!indices) return 0;

    for (int i = 0; i < total; i++) indices[i] = i;

    // Fisher-Yates 洗牌取前 count 个
    for (int i = 0; i < count; i++) {
        int j = i + rand() % (total - i);
        int tmp = indices[i];
        indices[i] = indices[j];
        indices[j] = tmp;
        result[i] = indices[i];
    }

    free(indices);
    return count;
}

/* ---------- 公开函数 ---------- */

int generateOptions(WordBank *bank, int correct_index, int *options, int count) {
    if (bank->total < count) return -1;
    if (count <= 0) return -1;

    // 先放正确答案
    options[0] = correct_index;

    // 选出 count-1 个干扰项
    int *all_indices = (int *)malloc(bank->total * sizeof(int));
    if (!all_indices) return -1;

    for (int i = 0; i < bank->total; i++) all_indices[i] = i;

    // 把正确答案从候选池中移除（与最后一个元素交换然后减少范围）
    all_indices[correct_index] = all_indices[bank->total - 1];

    // 从 pool_size = bank->total - 1 个候选池中选 count-1 个
    int pool_size = bank->total - 1;
    int needed = count - 1;
    if (needed > pool_size) needed = pool_size;

    for (int i = 0; i < needed; i++) {
        int j = i + rand() % (pool_size - i);
        int tmp = all_indices[i];
        all_indices[i] = all_indices[j];
        all_indices[j] = tmp;
        options[i + 1] = all_indices[i];
    }

    free(all_indices);

    // 对 options 进行随机排列，使正确答案不在固定位置
    for (int i = count - 1; i > 0; i--) {
        int j = rand() % (i + 1);
        int tmp = options[i];
        options[i] = options[j];
        options[j] = tmp;
    }

    return 0;
}

void quizMenu(void) {
    if (g_bank.total == 0) {
        printf(COLOR_RED "❌ 词库为空，请先加载词库\n" COLOR_RESET);
        waitEnter();
        return;
    }

    while (1) {
        CLEAR_SCREEN();
        printf("==============================================================\n");
        printf("  ✍️  测验模式\n");
        printf("  请选择测验类型：\n");
        printf("  +----------------------------+\n");
        printf("  |  1. 选择题模式               |\n");
        printf("  |  2. 填空模式                 |\n");
        printf("  |  3. 中译英默写               |\n");
        printf("  |  4. 英译中默写               |\n");
        printf("  |  0. 返回主菜单               |\n");
        printf("  +----------------------------+\n");
        printf("  请输入选项：");

        char buf[16];
        readLine(buf, sizeof(buf));
        int choice;
        if (sscanf(buf, "%d", &choice) != 1) continue;

        switch (choice) {
            case 1: quizMultipleChoice(); break;
            case 2: quizFillBlank(); break;
            case 3: quizChineseToEnglish(); break;
            case 4: quizEnglishToChinese(); break;
            case 0: return;
            default:
                printf(COLOR_YELLOW "  无效选项，请重新输入\n" COLOR_RESET);
                SLEEP_MS(500);
                break;
        }
    }
}

void quizRandom(void) {
    if (g_bank.total == 0) {
        printf(COLOR_RED "❌ 词库为空，无法抽背\n" COLOR_RESET);
        waitEnter();
        return;
    }

    QuizSession session;
    session.total_questions = 0;
    session.correct = 0;
    session.wrong = 0;
    session.start_time = time(NULL);
    strncpy(session.wordbank_name, g_bank.name, sizeof(session.wordbank_name) - 1);
    session.wordbank_name[sizeof(session.wordbank_name) - 1] = '\0';

    int num_questions = 10;
    if (num_questions > g_bank.total) num_questions = g_bank.total;

    // 随机选取题目
    int *indices = (int *)malloc(num_questions * sizeof(int));
    pickRandomIndices(indices, g_bank.total, num_questions);

    for (int i = 0; i < num_questions; i++) {
        CLEAR_SCREEN();
        printf("===============================================================\n");
        printf("  🎯 随机抽背  第 %d/%d 题\n", i + 1, num_questions);
        printf("  +----------------------------------------------------------+\n");

        Word *word = &g_bank.words[indices[i]];
        int mode = (rand() % 2) + 1; // 1:英译中 2:中译英

        int ret;
        if (mode == 1) {
            printf("  |  \"%s\" 的中文意思是？\n", word->english);
            printf("  +----------------------------------------------------------+\n");
            printf("  你的答案（输入 0 跳过，Q 返回）：");
            char input[INPUT_BUF];
            readLine(input, sizeof(input));
            if (strcasecmp(input, "Q") == 0) {
                ret = -1;  // 返回主菜单
            } else if (strcmp(input, "0") == 0) {
                ret = -2;  // 跳过本题
            } else if (input[0] == '\0') {
                printf(COLOR_RED "  ❌ 输入不能为空！正确答案：%s\n" COLOR_RESET, word->chinese);
                word->error_count++;
                session.wrong++;
                session.total_questions++;
                ret = 0;
            } else if (fuzzyMatch(input, word->chinese)) {
                printf(COLOR_GREEN "  ✅ 正确！\n" COLOR_RESET);
                word->correct_count++;
                session.correct++;
                session.total_questions++;
                ret = 1;
            } else {
                printf(COLOR_RED "  ❌ 错误！正确答案：%s\n" COLOR_RESET, word->chinese);
                word->error_count++;
                session.wrong++;
                session.total_questions++;
                ret = 0;
            }
        } else {
            printf("  |  \"%s\" 的英文是？\n", word->chinese);
            printf("  +----------------------------------------------------------+\n");
            printf("  你的答案（输入 0 跳过，Q 返回）：");
            char input[INPUT_BUF];
            readLine(input, sizeof(input));
            if (strcasecmp(input, "Q") == 0) {
                ret = -1;  // 返回主菜单
            } else if (strcmp(input, "0") == 0) {
                ret = -2;  // 跳过本题
            } else if (input[0] == '\0') {
                printf(COLOR_RED "  ❌ 输入不能为空！正确答案：%s\n" COLOR_RESET, word->english);
                word->error_count++;
                session.wrong++;
                session.total_questions++;
                ret = 0;
            } else if (fuzzyMatch(input, word->english)) {
                printf(COLOR_GREEN "  ✅ 正确！\n" COLOR_RESET);
                word->correct_count++;
                session.correct++;
                session.total_questions++;
                ret = 1;
            } else {
                printf(COLOR_RED "  ❌ 错误！正确答案：%s\n" COLOR_RESET, word->english);
                word->error_count++;
                session.wrong++;
                session.total_questions++;
                ret = 0;
            }
        }

        if (ret == -1) {
            // 中途退出，保存已答部分
            session.end_time = time(NULL);
            if (session.total_questions > 0) {
                saveSession(&session);
            }
            free(indices);
            printf("\n已返回主菜单。\n");
            SLEEP_MS(500);
            return;
        }

        if (ret == -2) {
            printf(COLOR_YELLOW "  ⏭️ 已跳过该题\n" COLOR_RESET);
        }

        // 显示进度
        if (i < num_questions - 1) {
            float rate = session.total_questions > 0 ?
                (float)session.correct / session.total_questions * 100 : 0;
            printf("  -- 正确率：%.0f%%  |  已答 %d 题 --\n", rate, session.total_questions);
            printf("\n按 Enter 继续...");
            clearInputBuffer();
            getchar();
        }
    }

    free(indices);

    // 完成所有题目
    session.end_time = time(NULL);
    saveSession(&session);

    // 显示结果
    CLEAR_SCREEN();
    printf("===============================================================\n");
    printf("  🎯 随机抽背完成！\n");
    float rate = session.total_questions > 0 ?
        (float)session.correct / session.total_questions * 100 : 0;
    printf("  总题数：%d  |  正确：%d  |  错误：%d  |  正确率：%.0f%%\n",
           session.total_questions, session.correct, session.wrong, rate);
    printf("===============================================================\n");
    waitEnter();
}

void quizEnglishToChinese(void) {
    if (g_bank.total == 0) {
        printf(COLOR_RED "❌ 词库为空\n" COLOR_RESET);
        waitEnter();
        return;
    }

    QuizSession session;
    session.total_questions = 0;
    session.correct = 0;
    session.wrong = 0;
    session.start_time = time(NULL);
    strncpy(session.wordbank_name, g_bank.name, sizeof(session.wordbank_name) - 1);
    session.wordbank_name[sizeof(session.wordbank_name) - 1] = '\0';

    int num_questions = 10;
    if (num_questions > g_bank.total) num_questions = g_bank.total;

    int *indices = (int *)malloc(num_questions * sizeof(int));
    pickRandomIndices(indices, g_bank.total, num_questions);

    for (int i = 0; i < num_questions; i++) {
        CLEAR_SCREEN();
        printf("===============================================================\n");
        printf("  ✍️ [英译中默写] 第 %d/%d 题  难度：%s\n",
               i + 1, num_questions,
               g_bank.words[indices[i]].difficulty == 1 ? "★☆☆" :
               g_bank.words[indices[i]].difficulty == 2 ? "★★☆" : "★★★");
        printf("  +----------------------------+\n");
        printf("  |  请写出以下英文对应的中文：\n");
        printf("  |\n");
        printf("  |  %s\n", g_bank.words[indices[i]].english);
        printf("  +----------------------------+\n");
        printf("  输入中文释义（输入 0 跳过，Q 返回）：");

        char input[INPUT_BUF];
        readLine(input, sizeof(input));
        if (strcasecmp(input, "Q") == 0 || strcmp(input, "0") == 0) {
            session.end_time = time(NULL);
            if (session.total_questions > 0) saveSession(&session);
            free(indices);
            printf("\n已返回。\n");
            SLEEP_MS(500);
            return;
        }

        Word *w = &g_bank.words[indices[i]];
        session.total_questions++;

        if (input[0] == '\0') {
            printf(COLOR_RED "  ❌ 输入不能为空！正确答案：%s\n" COLOR_RESET, w->chinese);
            w->error_count++;
            session.wrong++;
        } else if (fuzzyMatch(input, w->chinese)) {
            printf(COLOR_GREEN "  ✅ 正确！\n" COLOR_RESET);
            w->correct_count++;
            session.correct++;
        } else {
            printf(COLOR_RED "  ❌ 错误！正确答案：%s\n" COLOR_RESET, w->chinese);
            w->error_count++;
            session.wrong++;
        }

        if (i < num_questions - 1) {
            float rate = (float)session.correct / session.total_questions * 100;
            printf("  -- 正确率：%.0f%%  |  已答 %d 题 --\n", rate, session.total_questions);
            printf("\n按 Enter 继续...");
            clearInputBuffer();
            getchar();
        }
    }

    free(indices);
    session.end_time = time(NULL);
    saveSession(&session);

    CLEAR_SCREEN();
    printf("===============================================================\n");
    printf("  ✍️ 英译中默写完成！\n");
    float rate = (float)session.correct / session.total_questions * 100;
    printf("  总题数：%d  |  正确：%d  |  错误：%d  |  正确率：%.0f%%\n",
           session.total_questions, session.correct, session.wrong, rate);
    printf("===============================================================\n");
    waitEnter();
}

void quizChineseToEnglish(void) {
    if (g_bank.total == 0) {
        printf(COLOR_RED "❌ 词库为空\n" COLOR_RESET);
        waitEnter();
        return;
    }

    QuizSession session;
    session.total_questions = 0;
    session.correct = 0;
    session.wrong = 0;
    session.start_time = time(NULL);
    strncpy(session.wordbank_name, g_bank.name, sizeof(session.wordbank_name) - 1);
    session.wordbank_name[sizeof(session.wordbank_name) - 1] = '\0';

    int num_questions = 10;
    if (num_questions > g_bank.total) num_questions = g_bank.total;

    int *indices = (int *)malloc(num_questions * sizeof(int));
    pickRandomIndices(indices, g_bank.total, num_questions);

    for (int i = 0; i < num_questions; i++) {
        CLEAR_SCREEN();
        printf("===============================================================\n");
        printf("  ✍️ [中译英默写] 第 %d/%d 题  难度：%s\n",
               i + 1, num_questions,
               g_bank.words[indices[i]].difficulty == 1 ? "★☆☆" :
               g_bank.words[indices[i]].difficulty == 2 ? "★★☆" : "★★★");
        printf("  +----------------------------+\n");
        printf("  |  请写出以下中文对应的英文：\n");
        printf("  |\n");
        printf("  |  %s\n", g_bank.words[indices[i]].chinese);
        printf("  +----------------------------+\n");
        printf("  输入英文（输入 0 跳过，Q 返回）：");

        char input[INPUT_BUF];
        readLine(input, sizeof(input));
        if (strcasecmp(input, "Q") == 0 || strcmp(input, "0") == 0) {
            session.end_time = time(NULL);
            if (session.total_questions > 0) saveSession(&session);
            free(indices);
            printf("\n已返回。\n");
            SLEEP_MS(500);
            return;
        }

        Word *w = &g_bank.words[indices[i]];
        session.total_questions++;

        if (input[0] == '\0') {
            printf(COLOR_RED "  ❌ 输入不能为空！正确答案：%s\n" COLOR_RESET, w->english);
            w->error_count++;
            session.wrong++;
        } else if (fuzzyMatch(input, w->english)) {
            printf(COLOR_GREEN "  ✅ 正确！\n" COLOR_RESET);
            w->correct_count++;
            session.correct++;
        } else {
            printf(COLOR_RED "  ❌ 错误！正确答案：%s\n" COLOR_RESET, w->english);
            w->error_count++;
            session.wrong++;
        }

        if (i < num_questions - 1) {
            float rate = (float)session.correct / session.total_questions * 100;
            printf("  -- 正确率：%.0f%%  |  已答 %d 题 --\n", rate, session.total_questions);
            printf("\n按 Enter 继续...");
            clearInputBuffer();
            getchar();
        }
    }

    free(indices);
    session.end_time = time(NULL);
    saveSession(&session);

    CLEAR_SCREEN();
    printf("===============================================================\n");
    printf("  ✍️ 中译英默写完成！\n");
    float rate = (float)session.correct / session.total_questions * 100;
    printf("  总题数：%d  |  正确：%d  |  错误：%d  |  正确率：%.0f%%\n",
           session.total_questions, session.correct, session.wrong, rate);
    printf("===============================================================\n");
    waitEnter();
}

void quizMultipleChoice(void) {
    if (g_bank.total < 4) {
        printf(COLOR_YELLOW "⚠️ 词库单词过少（< 4 个），无法生成选择题\n" COLOR_RESET);
        waitEnter();
        return;
    }

    QuizSession session;
    session.total_questions = 0;
    session.correct = 0;
    session.wrong = 0;
    session.start_time = time(NULL);
    strncpy(session.wordbank_name, g_bank.name, sizeof(session.wordbank_name) - 1);
    session.wordbank_name[sizeof(session.wordbank_name) - 1] = '\0';

    int num_questions = 10;
    if (num_questions > g_bank.total) num_questions = g_bank.total;

    int *q_indices = (int *)malloc(num_questions * sizeof(int));
    pickRandomIndices(q_indices, g_bank.total, num_questions);

    for (int i = 0; i < num_questions; i++) {
        CLEAR_SCREEN();
        int correct_idx = q_indices[i];
        Word *correct_word = &g_bank.words[correct_idx];

        int options[MAX_OPTIONS];
        if (generateOptions(&g_bank, correct_idx, options, MAX_OPTIONS) != 0) {
            printf(COLOR_RED "❌ 无法生成选项\n" COLOR_RESET);
            break;
        }

        // 找到正确答案在 options 中的位置
        int correct_pos = -1;
        for (int k = 0; k < MAX_OPTIONS; k++) {
            if (options[k] == correct_idx) {
                correct_pos = k;
                break;
            }
        }

        printf("==============================================================\n");
        printf("  🎯 [选择题] 第 %d/%d 题  难度：%s\n",
               i + 1, num_questions,
               correct_word->difficulty == 1 ? "★☆☆" :
               correct_word->difficulty == 2 ? "★★☆" : "★★★");
        printf("  +----------------------------+\n");
        printf("  |  请选出 \"%s\" 的中文意思\n", correct_word->english);
        printf("  +----------------------------+\n");
        char labels[] = "ABCD";
        for (int k = 0; k < MAX_OPTIONS; k++) {
            printf("  |  %c. %-16s", labels[k], g_bank.words[options[k]].chinese);
            if (k % 2 == 1) printf("|\n");
            else printf(" ");
        }
        if (MAX_OPTIONS % 2 == 1) printf("  |\n");
        printf("  +----------------------------+\n");
        printf("  请输入选项 (A/B/C/D，0 跳过，Q 返回)：");

        char buf[16];
        readLine(buf, sizeof(buf));
        if (strcasecmp(buf, "Q") == 0 || strcmp(buf, "0") == 0) {
            session.end_time = time(NULL);
            if (session.total_questions > 0) saveSession(&session);
            free(q_indices);
            printf("\n已返回。\n");
            SLEEP_MS(500);
            return;
        }

        session.total_questions++;

        // 解析选项
        int user_choice = -1;
        buf[0] = toupper((unsigned char)buf[0]);
        for (int k = 0; k < MAX_OPTIONS; k++) {
            if (buf[0] == labels[k]) {
                user_choice = k;
                break;
            }
        }

        if (user_choice == correct_pos) {
            printf(COLOR_GREEN "  ✅ 正确！\"%s\" = %s\n" COLOR_RESET,
                   correct_word->english, correct_word->chinese);
            correct_word->correct_count++;
            session.correct++;
        } else if (user_choice >= 0) {
            printf(COLOR_RED "  ❌ 错误！正确答案是 %c. %s\n" COLOR_RESET,
                   labels[correct_pos], g_bank.words[options[correct_pos]].chinese);
            correct_word->error_count++;
            session.wrong++;
        } else {
            printf(COLOR_RED "  ❌ 无效选项！正确答案：%s\n" COLOR_RESET, correct_word->chinese);
            correct_word->error_count++;
            session.wrong++;
        }

        if (i < num_questions - 1) {
            float rate = (float)session.correct / session.total_questions * 100;
            printf("  -- 正确率：%.0f%%  |  已答 %d 题 --\n", rate, session.total_questions);
            printf("\n按 Enter 继续...");
            clearInputBuffer();
            getchar();
        }
    }

    free(q_indices);
    session.end_time = time(NULL);
    saveSession(&session);

    CLEAR_SCREEN();
    printf("===============================================================\n");
    printf("  🎯 选择题完成！\n");
    float rate = (float)session.correct / session.total_questions * 100;
    printf("  总题数：%d  |  正确：%d  |  错误：%d  |  正确率：%.0f%%\n",
           session.total_questions, session.correct, session.wrong, rate);
    printf("===============================================================\n");
    waitEnter();
}

void quizFillBlank(void) {
    if (g_bank.total == 0) {
        printf(COLOR_RED "❌ 词库为空\n" COLOR_RESET);
        waitEnter();
        return;
    }

    QuizSession session;
    session.total_questions = 0;
    session.correct = 0;
    session.wrong = 0;
    session.start_time = time(NULL);
    strncpy(session.wordbank_name, g_bank.name, sizeof(session.wordbank_name) - 1);
    session.wordbank_name[sizeof(session.wordbank_name) - 1] = '\0';

    int num_questions = 10;
    if (num_questions > g_bank.total) num_questions = g_bank.total;

    int *indices = (int *)malloc(num_questions * sizeof(int));
    pickRandomIndices(indices, g_bank.total, num_questions);

    for (int i = 0; i < num_questions; i++) {
        CLEAR_SCREEN();
        Word *w = &g_bank.words[indices[i]];

        printf("==============================================================\n");
        printf("  📝 [填空] 第 %d/%d 题  难度：%s\n",
               i + 1, num_questions,
               w->difficulty == 1 ? "★☆☆" : w->difficulty == 2 ? "★★☆" : "★★★");
        printf("  +----------------------------------------------------+\n");
        printf("  |  根据中文补全单词：\n");
        printf("  |  中文：%s\n", w->chinese);
        printf("  |  英文：");
        printFillBlankHint(w->english);
        printf("\n");
        printf("  |  （首字母提示已完成）\n");
        printf("  +----------------------------------------------------+\n");
        printf("  请输入完整单词（输入 0 跳过，Q 返回）：");

        char input[INPUT_BUF];
        readLine(input, sizeof(input));
        if (strcasecmp(input, "Q") == 0 || strcmp(input, "0") == 0) {
            session.end_time = time(NULL);
            if (session.total_questions > 0) saveSession(&session);
            free(indices);
            printf("\n已返回。\n");
            SLEEP_MS(500);
            return;
        }

        session.total_questions++;

        if (input[0] == '\0') {
            printf(COLOR_RED "  ❌ 输入不能为空！正确答案：%s\n" COLOR_RESET, w->english);
            w->error_count++;
            session.wrong++;
        } else if (fuzzyMatch(input, w->english)) {
            printf(COLOR_GREEN "  ✅ 正确！\n" COLOR_RESET);
            w->correct_count++;
            session.correct++;
        } else {
            printf(COLOR_RED "  ❌ 错误！正确答案：%s\n" COLOR_RESET, w->english);
            w->error_count++;
            session.wrong++;
        }

        if (i < num_questions - 1) {
            float rate = (float)session.correct / session.total_questions * 100;
            printf("  -- 正确率：%.0f%%  |  已答 %d 题 --\n", rate, session.total_questions);
            printf("\n按 Enter 继续...");
            clearInputBuffer();
            getchar();
        }
    }

    free(indices);
    session.end_time = time(NULL);
    saveSession(&session);

    CLEAR_SCREEN();
    printf("===============================================================\n");
    printf("  📝 填空完成！\n");
    float rate = (float)session.correct / session.total_questions * 100;
    printf("  总题数：%d  |  正确：%d  |  错误：%d  |  正确率：%.0f%%\n",
           session.total_questions, session.correct, session.wrong, rate);
    printf("===============================================================\n");
    waitEnter();
}
