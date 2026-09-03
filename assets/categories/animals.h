#ifndef ANIMALS_H
#define ANIMALS_H

#include "category_type.h"

static const WordEntry animal_words[] = {
    {"Elephant", "Large gray mammal with a trunk"},
    {"Penguin", "Flightless bird living in cold climates"},
    {"Dolphin", "Smart aquatic mammal"}
};

static const Category CATEGORY_ANIMALS = {
    "Animals",
    animal_words,
    3
};

#endif