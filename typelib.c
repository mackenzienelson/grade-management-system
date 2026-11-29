/*
 * typelib.c — small grade-management library built on structs, unions, and enums
 *
 * Author: Mackenzie Nelson
 *
 * Models students, courses, and grades:
 *   - letter_grade_t   an enum from GRADE_A_PLUS down to GRADE_F (+ GRADE_INVALID)
 *   - grade_t          a grade that is either a percentage or a letter, stored
 *                      in a union with an is_percentage flag saying which
 *   - student_t / course_t   plain structs, passed and returned by value
 *
 * The grading scale lives in a single table (GRADE_SCALE) indexed by the enum,
 * so percentage -> letter, letter -> percentage, and letter -> GPA all read
 * from the same data instead of three separate if/else chains.
 */

#include "typelib.h"
#include <stdio.h>
#include <string.h>

/* ── Grading scale ─────────────────────────────────────────────────────── */

/* For each letter grade: the lowest percentage that earns it, and its GPA.
 * A grade's range is [min_percentage, previous grade's min), and A+ tops out at
 * 100. Ordered best to worst, matching the enum. */
static const struct {
    float min_percentage;
    float gpa;
} GRADE_SCALE[] = {
    [GRADE_A_PLUS]  = { 97.0f, 4.0f },
    [GRADE_A]       = { 93.0f, 4.0f },
    [GRADE_A_MINUS] = { 90.0f, 3.7f },
    [GRADE_B_PLUS]  = { 87.0f, 3.3f },
    [GRADE_B]       = { 83.0f, 3.0f },
    [GRADE_B_MINUS] = { 80.0f, 2.7f },
    [GRADE_C_PLUS]  = { 77.0f, 2.3f },
    [GRADE_C]       = { 73.0f, 2.0f },
    [GRADE_C_MINUS] = { 70.0f, 1.7f },
    [GRADE_D_PLUS]  = { 67.0f, 1.3f },
    [GRADE_D]       = { 63.0f, 1.0f },
    [GRADE_D_MINUS] = { 60.0f, 0.7f },
    [GRADE_F]       = {  0.0f, 0.0f },
};

_Static_assert(sizeof GRADE_SCALE / sizeof GRADE_SCALE[0] == GRADE_INVALID,
               "GRADE_SCALE needs exactly one entry per valid letter grade");

static bool is_valid_letter(letter_grade_t letter)
{
    return letter >= GRADE_A_PLUS && letter < GRADE_INVALID;
}

letter_grade_t percentage_to_letter(float percentage)
{
    if (percentage < 0.0f || percentage > 100.0f) {
        return GRADE_INVALID;
    }

    /* The first (best) grade whose minimum we meet. GRADE_F's minimum is 0,
     * so every valid percentage matches something. */
    for (int g = GRADE_A_PLUS; g < GRADE_INVALID; g++) {
        if (percentage >= GRADE_SCALE[g].min_percentage) {
            return (letter_grade_t)g;
        }
    }
    return GRADE_INVALID; /* unreachable */
}

/* Midpoint of the letter's percentage range, e.g. A+ -> (97 + 100) / 2 = 98.5. */
float letter_to_percentage(letter_grade_t letter)
{
    if (!is_valid_letter(letter)) {
        return -1.0f;
    }

    float low = GRADE_SCALE[letter].min_percentage;
    float high = (letter == GRADE_A_PLUS) ? 100.0f : GRADE_SCALE[letter - 1].min_percentage;
    return (low + high) / 2.0f;
}

float letter_to_gpa(letter_grade_t letter)
{
    return is_valid_letter(letter) ? GRADE_SCALE[letter].gpa : -1.0f;
}

/* ── Construction ──────────────────────────────────────────────────────── */

/* Copies src into a fixed-size field, always leaving it null-terminated.
 * The field must already be zeroed. Too-long names are truncated. */
static void copy_name(char *dest, size_t size, const char *src)
{
    if (src != NULL) {
        strncpy(dest, src, size - 1);
    }
}

student_t create_student(int student_id, const char first_name[], const char last_name[],
                         int year_level, bool is_suspended)
{
    student_t student = {0};
    student.student_id = student_id;
    student.year_level = year_level;
    student.is_suspended = is_suspended;
    copy_name(student.first_name, sizeof student.first_name, first_name);
    copy_name(student.last_name, sizeof student.last_name, last_name);
    return student;
}

course_t create_course(const char course_code[], const char course_name[], int credits, int max_students)
{
    course_t course = {0};
    course.credits = credits;
    course.max_students = max_students;
    copy_name(course.course_code, sizeof course.course_code, course_code);
    copy_name(course.course_name, sizeof course.course_name, course_name);
    return course;
}

/* ── Courses ───────────────────────────────────────────────────────────── */

bool is_course_at_capacity(course_t course)
{
    return course.current_enrollment >= course.max_students;
}

int find_student_in_course(course_t course, int student_id)
{
    for (int i = 0; i < course.current_enrollment; i++) {
        if (course.students[i].student_id == student_id) {
            return i;
        }
    }
    return -1;
}

/* Returns the course with the student added, or unchanged if the student is
 * already enrolled, the course is full, or the global MAX_STUDENTS cap is hit. */
course_t add_student_to_course(course_t course, student_t student)
{
    if (find_student_in_course(course, student.student_id) != -1 ||
        is_course_at_capacity(course) ||
        course.current_enrollment >= MAX_STUDENTS) {
        return course;
    }

    course.students[course.current_enrollment++] = student;
    return course;
}

/* Credits times the number of enrolled students who are not suspended. */
int calculate_total_credit_hours(course_t course)
{
    int active = 0;
    for (int i = 0; i < course.current_enrollment; i++) {
        if (!course.students[i].is_suspended) {
            active++;
        }
    }
    return course.credits * active;
}

/* Index of the course with the most students (earliest wins ties), or -1 if
 * there are no courses or none has anyone enrolled. */
int find_most_popular_course(course_t courses[], int num_courses)
{
    int best = -1;
    int best_enrollment = 0;

    for (int i = 0; i < num_courses; i++) {
        if (courses[i].current_enrollment > best_enrollment) {
            best = i;
            best_enrollment = courses[i].current_enrollment;
        }
    }
    return best;
}

/* ── Grades ────────────────────────────────────────────────────────────── */

/* A grade as a percentage, converting letter grades to their range midpoint. */
static float grade_as_percentage(const grade_t *grade)
{
    return grade->is_percentage ? grade->grade.percentage : letter_to_percentage(grade->grade.letter);
}

/* Average of every grade belonging to student_id, or -1 if they have none. */
float calculate_student_average(grade_t grades[], int num_grades, int student_id)
{
    float total = 0.0f;
    int count = 0;

    for (int i = 0; i < num_grades; i++) {
        if (grades[i].student_id == student_id) {
            total += grade_as_percentage(&grades[i]);
            count++;
        }
    }
    return count > 0 ? total / (float)count : -1.0f;
}

/* ID of the non-suspended student with the highest average (earliest wins
 * ties), or -1 if no eligible student has any grades. */
int find_top_student(grade_t grades[], int num_grades, student_t students[], int num_students)
{
    int top_id = -1;
    float top_average = -1.0f;

    for (int i = 0; i < num_students; i++) {
        if (students[i].is_suspended) {
            continue;
        }
        float average = calculate_student_average(grades, num_grades, students[i].student_id);
        if (average >= 0.0f && average > top_average) {
            top_average = average;
            top_id = students[i].student_id;
        }
    }
    return top_id;
}

/* Mean of the averages of non-suspended students who have grades, or -1. */
float calculate_class_average(grade_t grades[], int num_grades, student_t students[], int num_students)
{
    float total = 0.0f;
    int counted = 0;

    for (int i = 0; i < num_students; i++) {
        if (students[i].is_suspended) {
            continue;
        }
        float average = calculate_student_average(grades, num_grades, students[i].student_id);
        if (average >= 0.0f) {
            total += average;
            counted++;
        }
    }
    return counted > 0 ? total / (float)counted : -1.0f;
}

/* Number of non-suspended students in the given year. */
int count_students_by_year(student_t students[], int num_students, int year_level)
{
    int count = 0;
    for (int i = 0; i < num_students; i++) {
        if (!students[i].is_suspended && students[i].year_level == year_level) {
            count++;
        }
    }
    return count;
}
