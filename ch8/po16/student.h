#ifndef STUDENT_H
#define STUDENT_H

#define ID_LEN     32
#define NAME_LEN   64
#define GENDER_LEN 16
#define LINE_LEN   512
#define MAX_MATCH  256   /* 동명이인 최대 저장 개수 */

typedef struct {
    char id[ID_LEN];
    char name[NAME_LEN];
    char gender[GENDER_LEN];
    int  kor, eng, math;
    int  total;          /* 국어 + 영어 + 수학 */
} Student;

/* ---------- 비교 횟수 카운터 ---------- */
/* 모든 이름 비교는 name_cmp()를 통해서만 수행되며, 호출 1회 = 비교 1회 */
extern long long g_cmp;
int name_cmp(const char* a, const char* b);

/* ---------- CSV 입력 ---------- */
void     trim(char* s);
Student* load_csv(const char* path, int* out_n);

/* ---------- [1] 순차 탐색 ---------- */
/* 일치하는 학생의 인덱스를 idx[]에 저장하고 개수를 반환 */
int sequential_search(const Student* a, int n, const char* key, int idx[], int max);

/* ---------- [2] 퀵 정렬 + 이진 탐색 ---------- */
void quick_sort(Student* a, int left, int right);
int  binary_search(const Student* a, int n, const char* key, int idx[], int max);

/* ---------- 출력 및 결과 검증 ---------- */
void print_result(const Student* a, const int idx[], int cnt, const char* key);
int  same_result(const Student* sa, const int* ia, int na,
    const Student* sb, const int* ib, int nb);

#endif
