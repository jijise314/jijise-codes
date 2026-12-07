/* student.h - 학생 데이터 구조와 CSV 읽기 */
#ifndef STUDENT_H
#define STUDENT_H

#define MAX_STUDENTS  1000
#define NAME_LEN      64
#define SUBJECTS      3

typedef struct {
    int  id;
    char name[NAME_LEN];
    char gender;
    int  score[SUBJECTS];
    int  total;
} Student;

int  load_students(const char* path, Student arr[], int max_count);

/* "학번 | 이름 | 과목별 점수 | 총점" 형식으로 한 줄 출력 */
void print_student(const Student* st);

#endif
