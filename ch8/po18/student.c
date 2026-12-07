/* student.c - 학생 데이터 CSV 읽기와 출력 */
#define _CRT_SECURE_NO_WARNINGS
#include <stdio.h>
#include "student.h"

static const char* SUBJECT_NAME[SUBJECTS] = { "국어", "영어", "수학" };

int load_students(const char* path, Student arr[], int max_count)
{
    FILE* fp = fopen(path, "r");
    char line[512];
    int count = 0;

    if (fp == NULL) {
        return 0;
    }
    if (fgets(line, sizeof(line), fp) == NULL) {   /* 헤더 건너뛰기 */
        fclose(fp);
        return 0;
    }

    while (fgets(line, sizeof(line), fp) != NULL && count < max_count) {
        Student st;
        char gender[8];
        int i;

        if (sscanf(line, "%d,%63[^,],%7[^,],%d,%d,%d",
            &st.id, st.name, gender,
            &st.score[0], &st.score[1], &st.score[2]) != 6) {
            continue;                              /* 빈 줄 등은 무시 */
        }
        st.gender = gender[0];
        st.total = 0;
        for (i = 0; i < SUBJECTS; i++) {
            st.total += st.score[i];
        }
        arr[count++] = st;
    }
    fclose(fp);
    return count;
}

void print_student(const Student* st)
{
    int i;
    printf("%d | %s |", st->id, st->name);
    for (i = 0; i < SUBJECTS; i++) {
        printf(" %s %d", SUBJECT_NAME[i], st->score[i]);
        if (i < SUBJECTS - 1) printf(",");
    }
    printf(" | 총점 %d\n", st->total);
}
