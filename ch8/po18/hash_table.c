/* hash_table.c - 해시 함수(제산법, 중간 제곱법, 폴딩법)와 해시 테이블 구현 */
#define _CRT_SECURE_NO_WARNINGS
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "hash_table.h"

/* =============== 해시 함수 =============== */

/* 제산법: key mod m */
int hash_division(int key, int m)
{
    return key % m;
}

int hash_mid_square(int key, int m)
{
    char buf[32];
    long long sq = (long long)key * key;
    int len, start, mid = 0, i;

    sprintf(buf, "%lld", sq);
    len = (int)strlen(buf);
    if (len <= 4) {
        mid = (int)sq;
    }
    else {
        start = (len - 4) / 2;
        for (i = start; i < start + 4; i++) {
            mid = mid * 10 + (buf[i] - '0');
        }
    }
    return mid % m;
}

int hash_folding(int key, int m)
{
    int sum = 0;
    while (key > 0) {
        sum += key % 1000;
        key /= 1000;
    }
    return sum % m;
}

/* =============== 해시 테이블 =============== */

void table_init(HashTable* t, int m, int s, HashFunc hash)
{
    t->m = m;
    t->s = s;
    t->capacity = m * s;
    t->hash = hash;
    t->slot = (Student**)calloc(t->capacity, sizeof(Student*));
    t->bucket_hits = (int*)calloc(m, sizeof(int));
    t->collisions = 0;
    t->max_probe = 0;
    if (t->slot == NULL || t->bucket_hits == NULL) {
        printf("메모리 할당에 실패했습니다.\n");
        exit(1);
    }
}

void table_free(HashTable* t)
{
    free(t->slot);
    free(t->bucket_hits);
    t->slot = NULL;
    t->bucket_hits = NULL;
}

void table_insert(HashTable* t, Student* st)
{
    int b = t->hash(st->id, t->m);
    int idx = b * t->s;                   /* 시작 버킷의 첫 슬롯 */
    int probes = 0;
    int i;

    t->bucket_hits[b]++;
    for (i = 0; i < t->capacity; i++) {
        probes++;
        if (t->slot[idx] == NULL) {
            t->slot[idx] = st;
            if (probes > t->max_probe) t->max_probe = probes;
            return;
        }
        t->collisions++;
        idx = (idx + 1) % t->capacity;    /* 다음 칸, 끝이면 처음으로 */
    }
    printf("해시 테이블이 가득 찼습니다.\n");
    exit(1);
}

Student* table_search(const HashTable* t, int key)
{
    int idx = t->hash(key, t->m) * t->s;
    int i;

    for (i = 0; i < t->capacity; i++) {
        Student* p = t->slot[idx];
        if (p == NULL) return NULL;       /* 빈 칸을 만나면 없는 키 */
        if (p->id == key) return p;
        idx = (idx + 1) % t->capacity;
    }
    return NULL;
}

void table_build(HashTable* t, int m, int s, HashFunc hash, Student arr[], int n)
{
    int i;
    table_init(t, m, s, hash);
    for (i = 0; i < n; i++) {
        table_insert(t, &arr[i]);
    }
}

int table_used_buckets(const HashTable* t)
{
    int i, used = 0;
    for (i = 0; i < t->m; i++) {
        if (t->bucket_hits[i] > 0) used++;
    }
    return used;
}
