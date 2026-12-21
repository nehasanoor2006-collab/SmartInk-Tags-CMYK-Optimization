#ifndef NAVIGATION_H
#define NAVIGATION_H

#define NAVIGATION_HISTORY_CAPACITY 128

typedef struct {
    int currentScreen;
    int history[NAVIGATION_HISTORY_CAPACITY];
    int historyCount;
} ScreenNavigation;

void navigation_init(ScreenNavigation *navigation, int initialScreen);
int navigation_to(ScreenNavigation *navigation, int screen, int screenCount);
int navigation_back(ScreenNavigation *navigation, int homeScreen);

#endif
