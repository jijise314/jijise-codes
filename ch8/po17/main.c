#define _CRT_SECURE_NO_WARNINGS
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
#include "student.h"

#ifdef _WIN32
#include <windows.h>
static long long timer_ticks(void)
{
    LARGE_INTEGER c;
    QueryPerformanceCounter(&c);
    return c.QuadPart;
}
static double ticks_to_ns(long long t)
{
    static LARGE_INTEGER f;
    if (!f.QuadPart) QueryPerformanceFrequency(&f);
    return (double)t * 1e9 / (double)f.QuadPart;
}
#else
#include <time.h>
static long long timer_ticks(void)
{
    struct timespec ts;
    clock_gettime(CLOCK_MONOTONIC, &ts);
    return (long long)ts.tv_sec * 1000000000LL + ts.tv_nsec;
}
static double ticks_to_ns(long long t) { return (double)t; }
#endif

#define CSV_FILE "dataset_id_ascending.csv"   /* 읽을 CSV 파일 이름 */
#define PATH_LEN 1024

/* ---------- 실험 설정 ---------- */
#define SCORE_MIN      0       /* 총점이 가질 수 있는 범위 */
#define SCORE_MAX      300
#define NUM_SUCC_KEYS  100     /* 성공 키 개수 (무작위 학생의 총점) */
#define MAX_FAIL_KEYS  64      /* 실패 키 최대 개수 (0~300 중 데이터에 없는 총점) */
#define ROUNDS         5       /* 반복 실험 횟수 (평균) */
#define REPEAT_EXP1    2000    /* 실험 1: 키 하나당 반복 검색 횟수 */
#define REPEAT_EXP2    500     /* 실험 2: 키 하나당 반복 검색 횟수 */
#define BUILD_REPEAT   1000    /* 색인표 생성 시간 측정 반복 횟수 */

static const int M_LIST[] = { 5, 10, 20, 30, 50, 75, 100, 125, 150, 175, 200,
                              250, 300, 400, 500, 1000, 2000 };

static int file_exists(const char* path)
{
    FILE* fp = fopen(path, "r");
    if (!fp) return 0;
    fclose(fp);
    return 1;
}

static int dir_part_len(const char* path)
{
    const char* s1 = strrchr(path, '/');
    const char* s2 = strrchr(path, '\\');
    const char* s = (s1 > s2) ? s1 : s2;
    return s ? (int)(s - path) + 1 : 0;
}

static int try_path(const char* dir, int dir_len, const char* sub,
    const char* name, char out[PATH_LEN])
{
    if (dir_len + strlen(sub) + strlen(name) >= PATH_LEN) return 0;
    memcpy(out, dir, dir_len);
    out[dir_len] = '\0';
    strcat(out, sub);
    strcat(out, name);
    return file_exists(out);
}

static int find_csv(const char* name, const char* argv0, char out[PATH_LEN])
{
    static const char* UP[] = { "", "../", "../../", "../../../" };
    const char* src = __FILE__;
    int src_len = dir_part_len(src);
    int exe_len = dir_part_len(argv0);

    if (try_path("", 0, "", name, out)) return 1;
    if (src_len > 0 && try_path(src, src_len, "", name, out)) return 1;
    for (int i = 0; i < 4; i++) {
        if (exe_len > 0 && try_path(argv0, exe_len, UP[i], name, out)) return 1;
        if (exe_len == 0 && i > 0 && try_path("", 0, UP[i], name, out)) return 1;
    }
    return 0;
}

/* ------------------------------------------------------------------ */
/* 의사 난수 (실행할 때마다 같은 검색 키가 나오도록 고정 시드)        */
/* ------------------------------------------------------------------ */
static unsigned long g_seed = 20261203UL;
static unsigned long next_rand(void)
{
    g_seed = g_seed * 1103515245UL + 12345UL;
    return (g_seed >> 16) & 0x7FFF;
}

/* ------------------------------------------------------------------ */
/* 탐색 함수를 같은 형식으로 다루기 위한 포인터 / 색인 검색 래퍼      */
/* ------------------------------------------------------------------ */
typedef int (*SearchFn)(const Student*, int, int, int[], int, long long*);

static const IndexEntry* g_tbl = NULL;
static int g_m = 0;

static int indexed_wrapper(const Student* a, int n, int key,
    int idx[], int max, long long* first_phase)
{
    return indexed_search_total(a, n, g_tbl, g_m, key, idx, max, first_phase);
}

static volatile long long g_sink;   /* 반복 검색이 최적화로 사라지지 않도록 */

/* 비교 횟수 측정 결과 */
typedef struct {
    double all, succ, fail;     /* 전체 / 성공 키 / 실패 키 평균 */
    double phase1, phase2;      /* 1단계 / 2단계 평균 (전체 키 기준) */
} CmpStat;

/* 각 키를 한 번씩 검색하여 평균 비교 횟수 계산 (비교 횟수는 결정적) */
static CmpStat measure_cmp(SearchFn fn, const Student* a, int n,
    const int* keys, const int* is_succ, int nk)
{
    static int idx[MAX_MATCH];
    long long sum = 0, s_succ = 0, s_fail = 0, s_p1 = 0;
    int c_succ = 0, c_fail = 0;
    CmpStat st;

    for (int i = 0; i < nk; i++) {
        long long p1 = 0, c;
        g_cmp = 0;
        fn(a, n, keys[i], idx, MAX_MATCH, &p1);
        c = g_cmp;
        sum += c;
        s_p1 += p1;
        if (is_succ[i]) { s_succ += c; c_succ++; }
        else { s_fail += c; c_fail++; }
    }
    st.all = (double)sum / nk;
    st.succ = c_succ ? (double)s_succ / c_succ : 0.0;
    st.fail = c_fail ? (double)s_fail / c_fail : 0.0;
    st.phase1 = (double)s_p1 / nk;
    st.phase2 = st.all - st.phase1;
    return st;
}

/* 모든 키를 repeat번씩 검색하는 데 걸린 시간 → 검색 1회 평균(ns) */
static double time_once(SearchFn fn, const Student* a, int n,
    const int* keys, int nk, int repeat)
{
    static int idx[MAX_MATCH];
    long long t0, t1, acc = 0;

    t0 = timer_ticks();
    for (int i = 0; i < nk; i++)
        for (int r = 0; r < repeat; r++)
            acc += fn(a, n, keys[i], idx, MAX_MATCH, NULL);
    t1 = timer_ticks();
    g_sink += acc;
    return ticks_to_ns(t1 - t0) / ((double)nk * repeat);
}

/* 결과 검증: 기준 함수(이진 탐색)와 학생 집합이 같은지 확인한 불일치 키 수 */
static int count_mismatch(SearchFn ref, SearchFn fn, const Student* a, int n,
    const int* keys, int nk)
{
    static int ia[MAX_MATCH], ib[MAX_MATCH];
    int bad = 0;
    for (int i = 0; i < nk; i++) {
        int na = ref(a, n, keys[i], ia, MAX_MATCH, NULL);
        int nb = fn(a, n, keys[i], ib, MAX_MATCH, NULL);
        if (!same_result(a, ia, na, a, ib, nb)) bad++;
    }
    return bad;
}

int main(int argc, char* argv[])
{
    char path[PATH_LEN];
    int n = 0;
    Student* a;
    int keys[NUM_SUCC_KEYS + MAX_FAIL_KEYS], is_succ[NUM_SUCC_KEYS + MAX_FAIL_KEYS];
    int nk = 0, n_succ = 0, n_fail = 0;
    int present[SCORE_MAX - SCORE_MIN + 1] = { 0 };

    (void)argc;
    /* ---------- 1. 데이터 준비 ---------- */
    if (!find_csv(CSV_FILE, argv[0], path)) {
        fprintf(stderr, "'%s' 파일을 찾을 수 없습니다.\n", CSV_FILE);
        fprintf(stderr, "CSV 파일을 main.c 와 같은 폴더(프로젝트 폴더)에 넣고 다시 실행하세요.\n");
        return 1;
    }
    a = load_csv(path, &n);
    if (!a || n == 0) {
        fprintf(stderr, "학생 데이터를 읽지 못했습니다.\n");
        return 1;
    }
    sort_by_total(a, 0, n - 1);   /* 총점 오름차순 정렬 */

    /* 데이터에 존재하는 총점 표시 (실패 키 선정용) */
    for (int i = 0; i < n; i++)
        if (a[i].total >= SCORE_MIN && a[i].total <= SCORE_MAX)
            present[a[i].total - SCORE_MIN] = 1;

    /* 검색 키 준비: 성공 키(무작위 학생 총점) + 실패 키(0~300 중 데이터에 없는 총점) */
    for (int i = 0; i < NUM_SUCC_KEYS; i++) {
        int r = (int)((next_rand() * 32768UL + next_rand()) % (unsigned long)n);
        keys[nk] = a[r].total; is_succ[nk] = 1; nk++; n_succ++;
    }
    for (int v = SCORE_MIN; v <= SCORE_MAX && n_fail < MAX_FAIL_KEYS; v++) {
        if (!present[v - SCORE_MIN]) {
            keys[nk] = v; is_succ[nk] = 0; nk++; n_fail++;
        }
    }

    /* ---------- 2. 보간 탐색 vs 이진 탐색 ---------- */
    {
        const char* names[2] = { "Binary Search", "Interpolation Search" };
        SearchFn fns[2] = { binary_search_total, interpolation_search_total };
        CmpStat cs[2];
        double tsum[2] = { 0, 0 };
        int mm;

        for (int k = 0; k < 2; k++) {
            cs[k] = measure_cmp(fns[k], a, n, keys, is_succ, nk);
            time_once(fns[k], a, n, keys, nk, REPEAT_EXP1 / 10);
        }
        for (int r = 0; r < ROUNDS; r++)
            for (int k = 0; k < 2; k++) {
                int kk = (r % 2) ? 1 - k : k;      /* 라운드마다 실행 순서 교대 */
                tsum[kk] += time_once(fns[kk], a, n, keys, nk, REPEAT_EXP1);
            }
        mm = count_mismatch(fns[0], fns[1], a, n, keys, nk);

        printf("[Experiment 1]\n");
        printf("%-22s %16s %16s\n", "Method", "Avg.Comparisons", "Avg.Time");
        printf("--------------------------------------------------------\n");
        for (int k = 0; k < 2; k++)
            printf("%-22s %16.2f %13.1f ns\n", names[k], cs[k].all, tsum[k] / ROUNDS);
        printf("--------------------------------------------------------\n");

        printf("\n비교 횟수 세부 (Search = 일치 위치를 찾을 때까지, Expand = 같은 총점 확장)\n");
        printf("%-22s %9s %9s %10s %10s\n", "Method", "Search", "Expand", "Success", "Fail");
        printf("--------------------------------------------------------------\n");
        for (int k = 0; k < 2; k++)
            printf("%-22s %9.2f %9.2f %10.2f %10.2f\n", names[k],
                cs[k].phase1, cs[k].phase2, cs[k].succ, cs[k].fail);
        printf("--------------------------------------------------------------\n");
        printf("검색 결과 일치 확인: %s\n\n",
            mm == 0 ? "모든 키에서 두 방법의 결과가 동일" : "불일치 발생!");
    }

    /* ---------- 3. 색인표 크기에 따른 색인 검색 ---------- */
    {
        const int M_CNT = (int)(sizeof M_LIST / sizeof M_LIST[0]);
        IndexEntry* tbl = malloc(sizeof(IndexEntry) * (size_t)n);
        int best_m_cmp = -1, best_m_time = -1;
        double best_cmp = 1e300, best_time = 1e300;
        int total_mm = 0;
        double build_arr[sizeof M_LIST / sizeof M_LIST[0]];   /* m별 색인표 생성 시간 */

        if (!tbl) { free(a); return 1; }
        g_tbl = tbl;

        printf("[Experiment 2]\n");
        printf("%-15s %16s %14s\n", "Index Size (m)", "Avg.Comparisons", "Avg.Time");
        printf("------------------------------------------------\n");
        for (int t = 0; t < M_CNT; t++) {
            int m = M_LIST[t];
            long long b0, b1;
            double build_ns, tsum = 0;
            CmpStat cs;

            if (m > n) break;

            /* 색인표 생성 비용 (검색 비용과 별도 측정) */
            b0 = timer_ticks();
            for (int r = 0; r < BUILD_REPEAT; r++) g_m = build_index(a, n, m, tbl);
            b1 = timer_ticks();
            build_ns = ticks_to_ns(b1 - b0) / BUILD_REPEAT;

            /* 검색 비용: 모든 m 에 같은 keys[] 사용 */
            cs = measure_cmp(indexed_wrapper, a, n, keys, is_succ, nk);
            time_once(indexed_wrapper, a, n, keys, nk, REPEAT_EXP2 / 10);  /* 워밍업 */
            for (int r = 0; r < ROUNDS; r++)
                tsum += time_once(indexed_wrapper, a, n, keys, nk, REPEAT_EXP2);
            total_mm += count_mismatch(binary_search_total, indexed_wrapper, a, n, keys, nk);

            build_arr[t] = build_ns;
            printf("%-15d %16.2f %11.1f ns\n", m, cs.all, tsum / ROUNDS);

            if (cs.all < best_cmp) { best_cmp = cs.all; best_m_cmp = m; }
            if (tsum / ROUNDS < best_time) { best_time = tsum / ROUNDS; best_m_time = m; }
        }
        printf("------------------------------------------------\n");
        printf("검색 결과 일치 확인: %s\n",
            total_mm == 0 ? "모든 m에서 이진 탐색과 결과가 동일" : "불일치 발생!");
        printf("참고: 중복이 없을 때 이론적 최적 m = sqrt(n) = %.0f\n\n", sqrt((double)n));
        printf("Best Index Size : %d  (평균 비교 %.2f회)\n", best_m_cmp, best_cmp);
        printf("  실행시간 기준 최적 m : %d  (평균 %.1f ns)\n", best_m_time, best_time);

        /* 색인표 생성 비용 (검색 비용과 구분하여 출력) */
        printf("\n[Index Build Cost]\n");
        printf("%-15s %14s\n", "Index Size (m)", "Build Time");
        printf("-------------------------------\n");
        for (int t = 0; t < M_CNT && M_LIST[t] <= n; t++)
            printf("%-15d %11.1f ns\n", M_LIST[t], build_arr[t]);
        printf("-------------------------------\n");
        free(tbl);
    }

    free(a);
    return 0;
}
