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

/* 데이터 총점과 검색 키 비교: 음수(elem < key), 0(같음), 양수(elem > key) */
int key_cmp(int elem_total, int key)
{
    g_cmp++;
    return (elem_total > key) - (elem_total < key);
}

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
        if (line_no == 1 && (unsigned char)p[0] == 0xEF &&
            (unsigned char)p[1] == 0xBB && (unsigned char)p[2] == 0xBF)
            p += 3;
        p[strcspn(p, "\r\n")] = '\0';
        if (*p == '\0') continue;

        cnt = split_csv(p, f, 8);
        if (cnt < 6) continue;
        for (int i = 0; i < 6; i++) trim(f[i]);
        if (!is_integer(f[3]) || !is_integer(f[4]) || !is_integer(f[5])) continue;  /* 헤더 */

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

static int stu_order(const Student* s, int p_total, const char* p_id)
{
    if (s->total != p_total) return (s->total < p_total) ? -1 : 1;
    return strcmp(s->id, p_id);
}

static void swap_student(Student* x, Student* y)
{
    Student t = *x; *x = *y; *y = t;
}

void sort_by_total(Student* a, int left, int right)
{
    char p_id[ID_LEN];
    int  p_total, i, j;

    if (left >= right) return;
    p_total = a[left + (right - left) / 2].total;
    strcpy(p_id, a[left + (right - left) / 2].id);
    i = left;
    j = right;
    while (i <= j) {
        while (stu_order(&a[i], p_total, p_id) < 0) i++;
        while (stu_order(&a[j], p_total, p_id) > 0) j--;
        if (i <= j) {
            swap_student(&a[i], &a[j]);
            i++; j--;
        }
    }
    if (left < j)  sort_by_total(a, left, j);
    if (i < right) sort_by_total(a, i, right);
}

static int collect_equal(const Student* a, int n, int hit, int key, int idx[], int max)
{
    int l = hit, r = hit, cnt = 0;
    while (l - 1 >= 0 && key_cmp(a[l - 1].total, key) == 0) l--;
    while (r + 1 < n && key_cmp(a[r + 1].total, key) == 0) r++;
    for (int i = l; i <= r; i++) {
        if (cnt < max) idx[cnt] = i;
        cnt++;
    }
    return (cnt < max) ? cnt : max;
}

/* ------------------------------------------------------------------ */
/* 이진 탐색                                                          */
/* ------------------------------------------------------------------ */
int binary_search_total(const Student* a, int n, int key,
    int idx[], int max, long long* first_phase)
{
    long long start = g_cmp;
    int lo = 0, hi = n - 1, hit = -1;

    while (lo <= hi) {
        int mid = lo + (hi - lo) / 2;
        int c = key_cmp(a[mid].total, key);
        if (c == 0) { hit = mid; break; }
        if (c < 0) lo = mid + 1;
        else       hi = mid - 1;
    }
    if (first_phase) *first_phase = g_cmp - start;
    if (hit < 0) return 0;
    return collect_equal(a, n, hit, key, idx, max);
}

int interpolation_search_total(const Student* a, int n, int key,
    int idx[], int max, long long* first_phase)
{
    long long start = g_cmp;
    int lo = 0, hi = n - 1, hit = -1;
    int chk_lo = 1, chk_hi = 1;   /* 이번 반복에서 다시 확인해야 하는 경계 */

    while (lo <= hi) {
        int c, pos;

        if (chk_lo) {
            c = key_cmp(a[lo].total, key);
            if (c > 0) break;                 /* key < a[lo] : 실패 */
            if (c == 0) { hit = lo; break; }
        }
        if (chk_hi) {
            c = key_cmp(a[hi].total, key);
            if (c < 0) break;                 /* key > a[hi] : 실패 */
            if (c == 0) { hit = hi; break; }
        }

        pos = lo + (int)((long long)(key - a[lo].total) * (hi - lo)
            / (a[hi].total - a[lo].total));

        c = key_cmp(a[pos].total, key);
        if (c == 0) { hit = pos; break; }
        if (c < 0) { lo = pos + 1; chk_lo = 1; chk_hi = 0; }   /* a[hi] > key 는 이미 앎 */
        else { hi = pos - 1; chk_hi = 1; chk_lo = 0; }   /* a[lo] < key 는 이미 앎 */
    }
    if (first_phase) *first_phase = g_cmp - start;
    if (hit < 0) return 0;
    return collect_equal(a, n, hit, key, idx, max);
}

int build_index(const Student* a, int n, int m, IndexEntry* tbl)
{
    if (m > n) m = n;
    for (int i = 0; i < m; i++) {
        int s = (int)((long long)i * n / m);
        int e = (int)((long long)(i + 1) * n / m) - 1;
        tbl[i].start = s;
        tbl[i].end = e;
        tbl[i].max_total = a[e].total;
    }
    return m;
}

int indexed_search_total(const Student* a, int n, const IndexEntry* tbl, int m, int key,
    int idx[], int max, long long* first_phase)
{
    long long start = g_cmp;
    int seg = -1, j, c, cnt = 0;

    for (int i = 0; i < m; i++) {
        if (key_cmp(tbl[i].max_total, key) >= 0) { seg = i; break; }
    }
    if (first_phase) *first_phase = g_cmp - start;
    if (seg < 0) return 0;                    /* 모든 구간 최대값보다 큼 */

    /* 구간 내부 순차 탐색: a[end] >= key 이므로 end 안에서 반드시 멈춤 */
    j = tbl[seg].start;
    c = key_cmp(a[j].total, key);
    while (c < 0) {
        j++;
        c = key_cmp(a[j].total, key);
    }
    if (c > 0) return 0;                      /* 해당 총점 없음 */

    /* a[j] == key : 같은 총점 모두 수집 */
    do {
        if (cnt < max) idx[cnt] = j;
        cnt++;
        j++;
    } while (j < n && key_cmp(a[j].total, key) == 0);

    return (cnt < max) ? cnt : max;
}

/* ------------------------------------------------------------------ */
/* 두 결과가 같은 학생 집합인지 학번으로 확인 (카운트 제외)          */
/* ------------------------------------------------------------------ */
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
