#ifndef HTTPGET_UTILS_H
#define HTTPGET_UTILS_H

typedef struct
{
    char **arr;
    int capacity;
    int size;
} DynArray;

DynArray initDynArray(int capacity);
int appendDynArray(DynArray *arrStruct, const char *str);
void freeDynArray(DynArray *arrStruct);

void on_key_press(int key);

#endif //HTTPGET_UTILS_H
