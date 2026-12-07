/* binary_search.h - 학번 오름차순 배열과 이진 탐색 */
#ifndef BINARY_SEARCH_H
#define BINARY_SEARCH_H

#include "student.h"

/* arr[0..n-1]을 가리키는 포인터 배열 sorted를 학번 오름차순으로 정렬 */
void     sort_by_id(Student* sorted[], Student arr[], int n);

/* 정렬된 포인터 배열에서 key를 찾는다. 없으면 NULL */
Student* binary_search(Student* const sorted[], int n, int key);

#endif
