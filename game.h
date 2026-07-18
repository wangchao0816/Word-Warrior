#ifndef GAME_H
#define GAME_H

#include "wordbank.h"
#include "stats.h"

// 游戏模式子菜单
void gameMenu(void);

// 生存模式
void survivalMode(void);

// 闯关模式
void levelMode(void);

// 倒计时挑战（P2 可选）
void timedChallenge(void);

// 判断当前关卡是否通过
int checkLevelPass(int correct, int total, int level);

// 通关后解锁下一关
void unlockNextLevel(int *current_level);

#endif /* GAME_H */
