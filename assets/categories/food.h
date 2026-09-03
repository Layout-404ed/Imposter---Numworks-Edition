#ifndef FOOD_H
#define FOOD_H

#include "category_type.h"

static const WordEntry food_words[] = {
    {"Pizza", "Italian dish with cheese and sauce"},
    {"Burger", "Patty inside a bun"}
};

static const Category CATEGORY_FOOD = {
    "Food",
    food_words,
    2
};

#endif