#include "utils.h"
#ifdef _WIN32
#include <conio.h>   // _getch()
#endif

void clearInputBuffer(void) {
    int c;
    while ((c = getchar()) != '\n' && c != EOF);
}

void waitEnter(void) {
    clearInputBuffer();
    printf("\n按 Enter 返回...");
    getchar();
}

void readLine(char *buf, int size) {
    if (fgets(buf, size, stdin) == NULL) {
        buf[0] = '\0';
        return;
    }
    // 去除末尾换行符
    buf[strcspn(buf, "\n")] = '\0';
}

int readKey(void) {
#ifdef _WIN32
    int ch = _getch();
    if (ch == 224) {             // 扩展键（方向键等）
        ch = _getch();
        if (ch == 72) return -1; // ↑
        if (ch == 80) return 0;  // ↓
        if (ch == 75) return -4; // ←
        if (ch == 77) return -3; // →
        return -5;               // 其他方向键
    }
    if (ch == '\r' || ch == '\n') return -2; // Enter
    return ch;                   // 普通字符
#else
    // 非 Windows 平台：读一行，取首字符
    char buf[16];
    if (fgets(buf, sizeof(buf), stdin) == NULL) return -2;
    if (buf[0] == '\n' || buf[0] == '\0') return -2;
    return (unsigned char)buf[0];
#endif
}

int fuzzyMatch(const char *input, const char *answer) {
    if (!input || !answer) return 0;
    // 忽略前导空格
    while (*input && isspace((unsigned char)*input)) input++;
    while (*answer && isspace((unsigned char)*answer)) answer++;

    // 1) 先尝试完全匹配
    if (strcasecmp(input, answer) == 0) return 1;

    // 2) 若答案含分号（全角或半角），拆分逐段匹配
    if (strchr(answer, ';') || strstr(answer, "；")) {
        char buf[256];
        char *p, *q;
        size_t n;

        n = strlen(answer);
        if (n >= sizeof(buf)) n = sizeof(buf) - 1;
        memcpy(buf, answer, n);
        buf[n] = '\0';

        // 将全角分号替换为半角，以便统一用 strtok 分割
        while ((q = strstr(buf, "；")) != NULL) *q = ';';

        p = strtok(buf, ";");
        while (p) {
            // 去掉当前段的前后空格
            while (*p && isspace((unsigned char)*p)) p++;
            char *end = p + strlen(p);
            while (end > p && isspace((unsigned char)*(end - 1))) end--;
            *end = '\0';

            if (*p && strcasecmp(input, p) == 0) return 1;
            p = strtok(NULL, ";");
        }
    }

    return 0;
}

void printFillBlankHint(const char *word) {
    printf("%c", word[0]);
    for (int i = 1; word[i] != '\0'; i++) {
        printf(" _");
    }
}
