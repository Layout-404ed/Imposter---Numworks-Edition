#ifndef LOCATIONS_H
#define LOCATIONS_H

#include "category_type.h"

static const WordEntry location_words[] = {
    {"Paris", "Capital city of France"},
    {"Airport", "Place where airplanes take off"},
    {"Library", "Quiet place full of books"}
};

static const Category CATEGORY_LOCATIONS = {
    "Locations",
    location_words,
    3
};

#endif