#define _CRT_SECURE_NO_WARNINGS
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "student.h"

#define CSV_FILE "dataset_id_ascending.csv"   /* 읽을 CSV 파일 이름 */
#define PATH_LEN 1024

 /* 파일이 열리는지 조용히 확인 */
static int file_exists(const char* path)
{
    FILE* fp = fopen(path, "r");
    if (!fp) return 0;
    fclose(fp);
    return 1;
}

/* path 문자열에서 마지막 '/' 또는 '\' 까지(폴더 부분)의 길이. 없으면 0 */
static int dir_part_len(const char* path)
{
    const char* s1 = strrchr(path, '/');
    const char* s2 = strrchr(path, '\\');
    const char* s = (s1 > s2) ? s1 : s2;
    return s ? (int)(s - path) + 1 : 0;
}

/* dir(앞 dir_len 글자) + sub + name 을 이어 붙여 열어 봄 */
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

    /* 1) 작업 폴더 */
    if (try_path("", 0, "", name, out)) return 1;

    /* 2) main.c 가 있는 폴더 */
    if (src_len > 0 && try_path(src, src_len, "", name, out)) return 1;

    /* 3) .exe 폴더와 상위 폴더들 */
    for (int i = 0; i < 4; i++) {
        if (exe_len > 0 && try_path(argv0, exe_len, UP[i], name, out)) return 1;
        if (exe_len == 0 && i > 0 && try_path("", 0, UP[i], name, out)) return 1;
    }

    return 0;   /* 못 찾음 */
}

/* 이름 1건 검색: 두 방법 모두 수행, 결과 일치 확인 후 출력 */
static void search_and_print(const Student* orig, const Student* sorted, int n,
    const char* key)
{
    int ia[MAX_MATCH], ib[MAX_MATCH];
    int na = sequential_search(orig, n, key, ia, MAX_MATCH);
    int nb = binary_search(sorted, n, key, ib, MAX_MATCH);
    print_result(orig, ia, na, key);
    if (!same_result(orig, ia, na, sorted, ib, nb))
        printf("  [경고] 순차 탐색과 이진 탐색 결과가 다릅니다!\n");
}

static unsigned long g_seed = 20261201UL;
static unsigned long next_rand(void)
{
    g_seed = g_seed * 1103515245UL + 12345UL;
    return (g_seed >> 16) & 0x7FFF;
}

static char (*make_queries(const Student* a, int n, int kmax))[NAME_LEN]
{
    char (*q)[NAME_LEN] = malloc(sizeof(*q) * kmax);
    if (!q) return NULL;
    for (int i = 0; i < kmax; i++) {
        if (next_rand() % 100 < 80) {
            int r = (int)((next_rand() * 32768UL + next_rand()) % (unsigned long)n);
            strcpy(q[i], a[r].name);
        }
        else {
            sprintf(q[i], "NoStudent%04lu", next_rand() % 10000);
        }
    }
    return q;
}

/* ------------------------------------------------------------------ */
/* 실험: 주어진 K에 대해 두 방법의 총 비교 횟수 측정                  */
/* ------------------------------------------------------------------ */
static void run_experiment(const Student* orig, int n, char (*q)[NAME_LEN], int K,
    long long* seq_total, long long* sort_cost,
    long long* bin_total, int* mismatch)
{
    int ia[MAX_MATCH], ib[MAX_MATCH];
    int* cnt_a = malloc(sizeof(int) * K);
    Student* copy = malloc(sizeof(Student) * n);

    /* [1] 순차 탐색: 정렬하지 않은 원본 배열 */
    g_cmp = 0;
    for (int i = 0; i < K; i++)
        cnt_a[i] = sequential_search(orig, n, q[i], ia, MAX_MATCH);
    *seq_total = g_cmp;

    /* [2] 복사본 퀵 정렬 (이 K 실험에서 한 번만) + K번 이진 탐색 */
    memcpy(copy, orig, sizeof(Student) * n);
    g_cmp = 0;
    quick_sort(copy, 0, n - 1);
    *sort_cost = g_cmp;
    for (int i = 0; i < K; i++)
        binary_search(copy, n, q[i], ib, MAX_MATCH);
    *bin_total = g_cmp;

    /* 결과 일치 검증 (카운트에 포함하지 않음) */
    *mismatch = 0;
    for (int i = 0; i < K; i++) {
        int na = sequential_search(orig, n, q[i], ia, MAX_MATCH);
        int nb = binary_search(copy, n, q[i], ib, MAX_MATCH);
        if (na != cnt_a[i] || !same_result(orig, ia, na, copy, ib, nb))
            (*mismatch)++;
    }
    free(cnt_a);
    free(copy);
}

int main(int argc, char* argv[])
{
    char path[PATH_LEN];
    const int K_LIST[] = { 1, 2, 3, 5, 10, 20, 50, 100, 200, 500, 1000, 2000, 5000 };
    const int K_CNT = (int)(sizeof K_LIST / sizeof K_LIST[0]);
    const int K_MAX = K_LIST[K_CNT - 1];
    int n = 0;
    Student* orig, * sorted;
    char (*q)[NAME_LEN];

    (void)argc;
    if (!find_csv(CSV_FILE, argv[0], path)) {
        fprintf(stderr, "'%s' 파일을 찾을 수 없습니다.\n", CSV_FILE);
        fprintf(stderr, "CSV 파일을 main.c 와 같은 폴더(프로젝트 폴더)에 넣고 다시 실행하세요.\n");
        return 1;
    }
    orig = load_csv(path, &n);
    if (!orig || n == 0) {
        fprintf(stderr, "학생 데이터를 읽지 못했습니다.\n");
        return 1;
    }
    printf("CSV 파일 '%s'에서 학생 %d명을 읽었습니다.\n", path, n);

    /* 검색용 정렬 배열 (화면 검색 시 사용, 비교 횟수 측정과는 무관) */
    sorted = malloc(sizeof(Student) * n);
    memcpy(sorted, orig, sizeof(Student) * n);
    quick_sort(sorted, 0, n - 1);

    /* ---------- 1. 이름 검색 및 성적 출력 ---------- */
    {
        char buf[NAME_LEN];
        printf("\n검색할 학생 이름을 입력하세요 (빈 줄 입력 시 실험 단계로 이동)\n");
        while (1) {
            printf("> ");
            if (!fgets(buf, sizeof buf, stdin)) break;
            buf[strcspn(buf, "\r\n")] = '\0';
            trim(buf);
            if (buf[0] == '\0') break;
            search_and_print(orig, sorted, n, buf);
        }
    }

    /* ---------- 2. K에 따른 비교 횟수 실험 ---------- */
    q = make_queries(orig, n, K_MAX);
    if (!q) { free(orig); free(sorted); return 1; }

    printf("\nComparison Results  (n = %d)\n\n", n);
    printf("%-7s %-14s %s\n", "K", "Sequential", "Quick + Binary");
    printf("--------------------------------------\n");
    {
        int total_mismatch = 0;
        for (int t = 0; t < K_CNT; t++) {
            long long seq, sortc, bin;
            int mm;
            int K = K_LIST[t];
            run_experiment(orig, n, q, K, &seq, &sortc, &bin, &mm);
            total_mismatch += mm;
            printf("%-7d %-14lld %lld\n", K, seq, bin);
        }
        printf("--------------------------------------\n");
        printf("검색 결과 일치 확인: %s\n",
            total_mismatch == 0 ? "모든 K에서 두 방법의 결과가 동일" : "불일치 발생!");
    }

    /* ---------- 3. 손익분기점(K*) 찾기: K = 1, 2, 3, ... ---------- */
    {
        long long seq = 0, bin = 0, sortc;
        int ia[MAX_MATCH];
        Student* copy = malloc(sizeof(Student) * n);
        int k_star = -1;

        memcpy(copy, orig, sizeof(Student) * n);
        g_cmp = 0;
        quick_sort(copy, 0, n - 1);
        sortc = g_cmp;
        bin = sortc;
        for (int k = 1; k <= K_MAX; k++) {
            g_cmp = 0; sequential_search(orig, n, q[k - 1], ia, MAX_MATCH); seq += g_cmp;
            g_cmp = 0; binary_search(copy, n, q[k - 1], ia, MAX_MATCH);     bin += g_cmp;
            if (bin < seq) { k_star = k; break; }
        }
        printf("\n퀵 정렬 비교 횟수: %lld회\n", sortc);
        if (k_star > 0)
            printf("K = %d 부터 Quick + Binary 가 Sequential 보다 유리 "
                "(Sequential %lld회 > Quick + Binary %lld회)\n", k_star, seq, bin);
        else
            printf("K = %d 까지는 Sequential 이 계속 유리합니다.\n", K_MAX);
        free(copy);
    }

    free(q);
    free(sorted);
    free(orig);
    return 0;
}
