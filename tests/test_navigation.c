#include <assert.h>
#include "navigation.h"

int main(void) {
    ScreenNavigation navigation;
    navigation_init(&navigation, 0);

    assert(navigation_to(&navigation, 3, 14));
    assert(navigation.currentScreen == 3);
    assert(navigation_to(&navigation, 11, 14));
    assert(navigation.currentScreen == 11);

    assert(navigation_back(&navigation, 0));
    assert(navigation.currentScreen == 3);
    assert(navigation_back(&navigation, 0));
    assert(navigation.currentScreen == 0);
    assert(!navigation_back(&navigation, 0));

    assert(!navigation_to(&navigation, 14, 14));
    assert(!navigation_to(&navigation, 0, 14));
    assert(navigation.currentScreen == 0);

    navigation_to(&navigation, 2, 14);
    navigation_to(&navigation, 4, 14);
    navigation_to(&navigation, 6, 14);
    assert(navigation_back(&navigation, 0));
    assert(navigation.currentScreen == 4);

    return 0;
}
