/* hash_table.h - 해시 함수와 버킷/슬롯 구조의 해시 테이블 (선형 조사법) */
#ifndef HASH_TABLE_H
#define HASH_TABLE_H

#include "student.h"

/* ---------------- 해시 함수 (결과는 항상 0 ~ m-1) ---------------- */
typedef int (*HashFunc)(int key, int m);

/* 제산법: key mod m */
int hash_division(int key, int m);

/* 중간 제곱법: key^2의 정가운데 4자리 mod m */
int hash_mid_square(int key, int m);

/* 폴딩법: key를 일의 자리부터 3자리씩 잘라 더한 값 mod m */
int hash_folding(int key, int m);

/* ---------------- 해시 테이블 ---------------- */
typedef struct {
    int       m;
    int       s;
    int       capacity; 
    HashFunc  hash;
    Student** slot;
    int* bucket_hits;
    int       collisions;
    int       max_probe;
} HashTable;

void     table_init(HashTable* t, int m, int s, HashFunc hash);
void     table_free(HashTable* t);
void     table_insert(HashTable* t, Student* st);
Student* table_search(const HashTable* t, int key);

/* table_init 후 arr[0..n-1]을 순서대로 삽입 */
void     table_build(HashTable* t, int m, int s, HashFunc hash, Student arr[], int n);

/* 키가 하나 이상 해시된 버킷 수 */
int      table_used_buckets(const HashTable* t);

#endif
