#ifndef CATEGORY_TYPE_H
#define CATEGORY_TYPE_H

struct WordEntry {
    const char* word;
    const char* hint;
};

struct Category {
    const char* name;
    const WordEntry* entries;
    int count;
};

#endif