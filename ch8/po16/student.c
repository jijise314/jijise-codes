#define _CRT_SECURE_NO_WARNINGS
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include "student.h"

 /* ------------------------------------------------------------------ */
 /* 비교 횟수 카운터                                                   */
 /* ------------------------------------------------------------------ */
long long g_cmp = 0;

int name_cmp(const char* a, const char* b)
{
    g_cmp++;
    return strcmp(a, b);   /* 두 방법 모두 동일한 기준(strcmp 바이트 순서) 사용 */
}

/* ------------------------------------------------------------------ */
/* CSV 읽기                                                           */
/* ------------------------------------------------------------------ */
void trim(char* s)
{
    char* p = s;
    size_t len;
    while (*p && (isspace((unsigned char)*p) || *p == '"')) p++;
    if (p != s) memmove(s, p, strlen(p) + 1);
    len = strlen(s);
    while (len > 0 && (isspace((unsigned char)s[len - 1]) || s[len - 1] == '"'))
        s[--len] = '\0';
}

static int is_integer(const char* s)
{
    if (*s == '-' || *s == '+') s++;
    if (!*s) return 0;
    for (; *s; s++)
        if (!isdigit((unsigned char)*s)) return 0;
    return 1;
}

/* 한 줄을 콤마로 나눔. 필드 개수 반환 */
static int split_csv(char* line, char* fields[], int max)
{
    int n = 0;
    char* p = line;
    while (n < max) {
        char* comma = strchr(p, ',');
        fields[n++] = p;
        if (!comma) break;
        *comma = '\0';
        p = comma + 1;
    }
    return n;
}

Student* load_csv(const char* path, int* out_n)
{
    FILE* fp = fopen(path, "r");
    char line[LINE_LEN];
    Student* arr = NULL;
    int n = 0, cap = 0, line_no = 0;

    if (!fp) {
        fprintf(stderr, "파일을 열 수 없습니다: %s\n", path);
        return NULL;
    }
    while (fgets(line, sizeof line, fp)) {
        char* f[8];
        char* p = line;
        int cnt;
        Student s;

        line_no++;
        /* UTF-8 BOM 제거 */
        if (line_no == 1 && (unsigned char)p[0] == 0xEF &&
            (unsigned char)p[1] == 0xBB && (unsigned char)p[2] == 0xBF)
            p += 3;
        p[strcspn(p, "\r\n")] = '\0';
        if (*p == '\0') continue;

        cnt = split_csv(p, f, 8);
        if (cnt < 6) continue;
        for (int i = 0; i < 6; i++) trim(f[i]);
        /* 점수 칸이 숫자가 아니면 헤더(또는 잘못된 줄)로 보고 건너뜀 */
        if (!is_integer(f[3]) || !is_integer(f[4]) || !is_integer(f[5])) continue;

        strncpy(s.id, f[0], ID_LEN - 1);         s.id[ID_LEN - 1] = '\0';
        strncpy(s.name, f[1], NAME_LEN - 1);     s.name[NAME_LEN - 1] = '\0';
        strncpy(s.gender, f[2], GENDER_LEN - 1); s.gender[GENDER_LEN - 1] = '\0';
        s.kor = atoi(f[3]);
        s.eng = atoi(f[4]);
        s.math = atoi(f[5]);
        s.total = s.kor + s.eng + s.math;

        if (n == cap) {
            int ncap = cap ? cap * 2 : 64;
            Student* tmp = (Student*)realloc(arr, sizeof(Student) * ncap);
            if (!tmp) { free(arr); fclose(fp); return NULL; }
            arr = tmp; cap = ncap;
        }
        arr[n++] = s;
    }
    fclose(fp);
    *out_n = n;
    return arr;
}

/* ------------------------------------------------------------------ */
/* [1] 순차 탐색                                                      */
/*  동명이인을 모두 찾아야 하므로 항상 배열 끝까지 비교 (검색당 n회)  */
/* ------------------------------------------------------------------ */
int sequential_search(const Student* a, int n, const char* key, int idx[], int max)
{
    int found = 0;
    for (int i = 0; i < n; i++) {
        if (name_cmp(a[i].name, key) == 0 && found < max)
            idx[found++] = i;
    }
    return found;
}

/* ------------------------------------------------------------------ */
/* [2] 퀵 정렬 (이름 오름차순, 가운데 원소 피벗, Hoare 분할)          */
/* ------------------------------------------------------------------ */
static void swap_student(Student* x, Student* y)
{
    Student t = *x; *x = *y; *y = t;
}

void quick_sort(Student* a, int left, int right)
{
    char pivot[NAME_LEN];
    int i, j;

    if (left >= right) return;
    strcpy(pivot, a[left + (right - left) / 2].name);  /* 복사는 비교 아님 */
    i = left;
    j = right;
    while (i <= j) {
        while (name_cmp(a[i].name, pivot) < 0) i++;
        while (name_cmp(a[j].name, pivot) > 0) j--;
        if (i <= j) {
            swap_student(&a[i], &a[j]);
            i++; j--;
        }
    }
    if (left < j)  quick_sort(a, left, j);
    if (i < right) quick_sort(a, i, right);
}

/* ------------------------------------------------------------------ */
/* [2] 이진 탐색 + 동명이인 확장 확인                                 */
/*  일치 위치를 찾으면 왼쪽/오른쪽으로 이름이 달라질 때까지 비교      */
/*  (마지막 '불일치' 확인 비교까지 모두 카운트에 포함)                */
/* ------------------------------------------------------------------ */
int binary_search(const Student* a, int n, const char* key, int idx[], int max)
{
    int lo = 0, hi = n - 1, mid, hit = -1;
    int l, r, found = 0;

    while (lo <= hi) {
        int c;
        mid = lo + (hi - lo) / 2;
        c = name_cmp(a[mid].name, key);
        if (c == 0) { hit = mid; break; }
        if (c < 0) lo = mid + 1;
        else       hi = mid - 1;
    }
    if (hit < 0) return 0;

    l = hit;
    while (l - 1 >= 0 && name_cmp(a[l - 1].name, key) == 0) l--;
    r = hit;
    while (r + 1 < n && name_cmp(a[r + 1].name, key) == 0) r++;

    for (int i = l; i <= r && found < max; i++) idx[found++] = i;
    return found;
}

/* ------------------------------------------------------------------ */
/* 검색 결과 출력                                                     */
/* ------------------------------------------------------------------ */
void print_result(const Student* a, const int idx[], int cnt, const char* key)
{
    printf("\nSearch Result  (\"%s\")\n", key);
    if (cnt == 0) {
        printf("  해당 이름의 학생이 없습니다.\n");
        return;
    }
    if (cnt > 1) printf("  동명이인 %d명\n", cnt);
    for (int k = 0; k < cnt; k++) {
        const Student* s = &a[idx[k]];
        if (cnt > 1) printf("  [%d]\n", k + 1);
        printf("ID      : %s\n", s->id);
        printf("Name    : %s\n", s->name);
        printf("Korean  : %d\n", s->kor);
        printf("English : %d\n", s->eng);
        printf("Math    : %d\n", s->math);
        printf("Total   : %d\n", s->total);
    }
}

/* 두 방법의 결과가 같은 학생 집합인지 학번으로 확인 (strcmp 직접 사용 → 카운트 제외) */
int same_result(const Student* sa, const int* ia, int na,
    const Student* sb, const int* ib, int nb)
{
    if (na != nb) return 0;
    for (int x = 0; x < na; x++) {
        int ok = 0;
        for (int y = 0; y < nb; y++)
            if (strcmp(sa[ia[x]].id, sb[ib[y]].id) == 0) { ok = 1; break; }
        if (!ok) return 0;
    }
    return 1;
}
