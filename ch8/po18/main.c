#include <stdio.h>
#include <stdlib.h>
#include <time.h>
#include "student.h"
#include "hash_table.h"
#include "binary_search.h"

#define DEFAULT_CSV  "dataset_id_ascending(100 sampled).csv"
#define REPEAT       10000000
#define RANDOM_SEED  2026

static Student students[MAX_STUDENTS];
static Student* sorted[MAX_STUDENTS];
static int     n = 0;

static double now_sec(void)
{
    return (double)clock() / CLOCKS_PER_SEC;
}

/* ---------------- 실험 1: 소수 vs 비소수 ---------------- */
static void experiment1(void)
{
    HashTable p, q;

    table_build(&p, 101, 2, hash_division, students, n);
    table_build(&q, 100, 2, hash_division, students, n);

    printf("[실험 1] 소수 vs 비소수 버킷 수 (제산법)\n\n");
    printf("%-11s%-6s%-6s%-12s%10s\n", "구분", "m", "s", "저장 용량", "충돌 횟수");
    printf("---------------------------------------------\n");
    printf("%-11s%-6d%-6d%-12d%10d\n", "소수", p.m, p.s, p.capacity, p.collisions);
    printf("%-11s%-6d%-6d%-12d%10d\n", "비소수", q.m, q.s, q.capacity, q.collisions);
    printf("\n");
    printf("  사용된 버킷 수 : 소수 %d개 / 비소수 %d개\n",
        table_used_buckets(&p), table_used_buckets(&q));
    printf("  최대 탐사 길이 : 소수 %d / 비소수 %d\n\n", p.max_probe, q.max_probe);

    table_free(&p);
    table_free(&q);
}

/* ---------------- 실험 2: 해시 함수 비교 ---------------- */
static void print_distribution(const char* name, const HashTable* t)
{
    int i, maxk = 0;
    double mean = (double)n / t->m, var = 0.0;
    static int freq[MAX_STUDENTS + 1];

    for (i = 0; i <= MAX_STUDENTS; i++) freq[i] = 0;
    for (i = 0; i < t->m; i++) {
        int c = t->bucket_hits[i];
        var += (c - mean) * (c - mean);
        if (c > maxk) maxk = c;
        freq[c]++;
    }
    var /= t->m;

    printf("  [%s] 사용된 버킷 %d/%d개, 버킷당 최대 키 %d개, 분산 %.3f (평균 %.3f)\n",
        name, table_used_buckets(t), t->m, maxk, var, mean);

    printf("    키 개수별 버킷 수 :");
    for (i = 0; i <= maxk; i++) {
        printf(" [%d개: %d]", i, freq[i]);
    }
    printf("\n");

    printf("    버킷별 키 개수 :\n");
    for (i = 0; i < t->m; i++) {
        if (i % 10 == 0) {
            int end = (i + 9 < t->m - 1) ? i + 9 : t->m - 1;
            printf("      [%3d-%3d]", i, end);
        }
        printf(" %2d", t->bucket_hits[i]);
        if (i % 10 == 9 || i == t->m - 1) printf("\n");
    }
    printf("\n");
}

static void experiment2(int m, int s)
{
    const char* names[3] = { "제산법", "중간 제곱법", "폴딩법" };
    HashFunc funcs[3] = { hash_division, hash_mid_square, hash_folding };
    HashTable t[3];
    int i;

    for (i = 0; i < 3; i++) {
        table_build(&t[i], m, s, funcs[i], students, n);
    }

    printf("[실험 2] 해시 함수 비교 (m = %d, s = %d, 저장 용량 = %d)\n\n", m, s, m * s);
    printf("%-13s%10s%21s\n", "해시 함수", "충돌 횟수", "최대 탐사 길이");
    printf("--------------------------------------------\n");
    for (i = 0; i < 3; i++) {
        printf("%-13s%10d%21d\n", names[i], t[i].collisions, t[i].max_probe);
    }
    printf("\n* 버킷별 키 분포 (키 값 밀도)\n\n");
    for (i = 0; i < 3; i++) {
        print_distribution(names[i], &t[i]);
        table_free(&t[i]);
    }
}

/* ---------------- 실험 3: 해시 검색 vs 이진 탐색 ---------------- */
static void experiment3(int m, int s)
{
    HashTable t;
    int i;
    volatile int target;           /* 매 반복마다 키를 다시 읽게 함 */
    volatile long long sink = 0;   /* 컴파일러가 반복문을 지우지 못하게 함 */
    double start, hash_total, bin_total;
    Student* a, * b;

    /* 측정에서 제외: 테이블 구축, 정렬 */
    table_build(&t, m, s, hash_division, students, n);
    sort_by_id(sorted, students, n);

    srand(RANDOM_SEED);
    target = students[rand() % n].id;

    a = table_search(&t, target);
    b = binary_search(sorted, n, target);
    if (a == NULL || a != b) {
        printf("두 검색 방법의 결과가 일치하지 않습니다.\n");
        exit(1);
    }

    start = now_sec();
    for (i = 0; i < REPEAT; i++) {
        sink += table_search(&t, target)->total;
    }
    hash_total = now_sec() - start;

    start = now_sec();
    for (i = 0; i < REPEAT; i++) {
        sink += binary_search(sorted, n, target)->total;
    }
    bin_total = now_sec() - start;

    printf("[실험 3] 해시 검색 vs 이진 탐색\n\n");
    printf("검색 대상 : ");
    print_student(a);
    printf("검색 횟수 : %d회\n\n", REPEAT);
    printf("%-17s%16s%18s\n", "검색 방법", "총 실행 시간", "평균 검색 시간");
    printf("---------------------------------------------------\n");
    printf("%-17s%13.3f ms%15.2f ns\n", "해시 검색", hash_total * 1e3, hash_total / REPEAT * 1e9);
    printf("%-17s%13.3f ms%15.2f ns\n", "이진 탐색", bin_total * 1e3, bin_total / REPEAT * 1e9);
    printf("\n");

    table_free(&t);
}

int main(int argc, char* argv[])
{
    const char* path = (argc > 1) ? argv[1] : DEFAULT_CSV;

    n = load_students(path, students, MAX_STUDENTS);
    if (n == 0) {
        printf("데이터 파일을 열 수 없습니다: %s\n", path);
        printf("CSV 파일을 프로젝트 폴더(.c 파일과 같은 폴더)에 넣어 주세요.\n");
        return 1;
    }
    printf("학생 수 : %d명 (파일: %s)\n\n", n, path);

    experiment1();
    experiment2(101, 2);
    experiment3(101, 2);
    return 0;
}
