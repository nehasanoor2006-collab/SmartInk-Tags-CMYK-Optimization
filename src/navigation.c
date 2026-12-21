#include "navigation.h"

void navigation_init(ScreenNavigation *navigation, int initialScreen) {
    navigation->currentScreen = initialScreen;
    navigation->historyCount = 0;
}

int navigation_to(ScreenNavigation *navigation, int screen, int screenCount) {
    if (screen < 0 || screen >= screenCount || screen == navigation->currentScreen) {
        return 0;
    }

    if (navigation->historyCount == NAVIGATION_HISTORY_CAPACITY) {
        int i;
        for (i = 1; i < NAVIGATION_HISTORY_CAPACITY; i++) {
            navigation->history[i - 1] = navigation->history[i];
        }
        navigation->historyCount--;
    }

    navigation->history[navigation->historyCount++] = navigation->currentScreen;
    navigation->currentScreen = screen;
    return 1;
}

int navigation_back(ScreenNavigation *navigation, int homeScreen) {
    if (navigation->historyCount > 0) {
        navigation->currentScreen = navigation->history[--navigation->historyCount];
        return 1;
    }

    if (navigation->currentScreen != homeScreen) {
        navigation->currentScreen = homeScreen;
        return 1;
    }

    return 0;
}
