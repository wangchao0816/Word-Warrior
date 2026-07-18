#ifndef QUIZ_H
#define QUIZ_H

#include "wordbank.h"

// 测验会话数据结构
typedef struct {
    int total_questions;
    int correct;
    int wrong;
    time_t start_time;
    time_t end_time;
    char wordbank_name[32];
} QuizSession;

// 测验模式子菜单
void quizMenu(void);

// 随机抽背 N 道题（默认 10 道）
void quizRandom(void);

// 英译中默写
void quizEnglishToChinese(void);

// 中译英默写
void quizChineseToEnglish(void);

// 选择题模式
void quizMultipleChoice(void);

// 填空模式
void quizFillBlank(void);

// 生成选项（用于选择题）
int generateOptions(WordBank *bank, int correct_index, int *options, int count);

#endif /* QUIZ_H */
