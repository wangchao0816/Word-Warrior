#ifndef REVIEW_H
#define REVIEW_H

#include "wordbank.h"

// 错词复习入口
void reviewWrongWords(void);

// 选择特定难度进行集中复习
void focusReview(void);

// 更新复习状态（答对/答错后调用）
void updateReviewStatus(int word_index, int is_correct);

#endif /* REVIEW_H */
