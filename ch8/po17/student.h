#ifndef STUDENT_H
#define STUDENT_H

#define ID_LEN     32
#define NAME_LEN   64
#define GENDER_LEN 16
#define LINE_LEN   512
#define MAX_MATCH  4096  /* 같은 총점 학생 최대 저장 개수 */

typedef struct {
    char id[ID_LEN];
    char name[NAME_LEN];
    char gender[GENDER_LEN];
    int  kor, eng, math;
    int  total;
} Student;

/* 색인표 한 칸: 구간의 최대 총점과 구간의 데이터 위치(시작~끝 인덱스) */
typedef struct {
    int max_total;
    int start;
    int end;
} IndexEntry;

/* ---------- 비교 횟수 카운터 ---------- */
/* 검색 키와 데이터(총점) 사이의 숫자 비교는 모두 key_cmp()를 통해서만 수행.
   key_cmp() 호출 1회 = 비교 1회 (세 방향 비교 결과를 한 번에 얻음)       */
extern long long g_cmp;
int key_cmp(int elem_total, int key);

/* ---------- CSV 입력 / 정렬 ---------- */
void     trim(char* s);
Student* load_csv(const char* path, int* out_n);
void     sort_by_total(Student* a, int left, int right);   /* 총점 오름차순 (같으면 학번순) */

/* ---------- 탐색 함수 공통 형식 ----------
   key와 총점이 같은 학생을 모두 찾아 idx[]에 (최대 max개) 저장하고, 찾은 학생 수를 반환.
   first_phase != NULL 이면 '첫 번째 단계' 비교 횟수를 돌려줌
     - 이진/보간 탐색 : 일치 위치 하나를 찾기까지의 비교 횟수 (나머지는 동일 총점 확장)
     - 색인 검색       : 색인표 탐색 비교 횟수 (나머지는 구간 내부 탐색)              */
int binary_search_total(const Student* a, int n, int key,
    int idx[], int max, long long* first_phase);
int interpolation_search_total(const Student* a, int n, int key,
    int idx[], int max, long long* first_phase);

/* ---------- 색인 검색 ---------- */
int build_index(const Student* a, int n, int m, IndexEntry* tbl);  /* 실제 구간 수 반환 */
int indexed_search_total(const Student* a, int n, const IndexEntry* tbl, int m, int key,
    int idx[], int max, long long* first_phase);

/* ---------- 결과 검증 ---------- */
int same_result(const Student* sa, const int* ia, int na,
    const Student* sb, const int* ib, int nb);

#endif
