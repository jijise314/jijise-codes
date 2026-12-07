/* binary_search.c - 정렬과 이진 탐색 */
#include <stdlib.h>
#include "binary_search.h"

static int compare_id(const void* a, const void* b)
{
    const Student* x = *(const Student* const*)a;
    const Student* y = *(const Student* const*)b;
    return (x->id > y->id) - (x->id < y->id);
}

void sort_by_id(Student* sorted[], Student arr[], int n)
{
    int i;
    for (i = 0; i < n; i++) {
        sorted[i] = &arr[i];
    }
    qsort(sorted, n, sizeof(Student*), compare_id);
}

Student* binary_search(Student* const sorted[], int n, int key)
{
    int lo = 0, hi = n - 1;
    while (lo <= hi) {
        int mid = (lo + hi) / 2;
        if (sorted[mid]->id == key) return sorted[mid];
        if (sorted[mid]->id < key) lo = mid + 1;
        else hi = mid - 1;
    }
    return NULL;
}
