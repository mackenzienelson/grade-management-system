# Grade Management System

A small C library for managing students, courses, and grades, built on **structs, unions, and enums**. It converts between percentages, letter grades, and GPA, enrolls students in courses with capacity limits, and computes statistics such as student averages, class averages, and the top student. Passes **14/14** of the course test groups and runs clean under Valgrind.

## Data Model

```c
typedef enum { GRADE_A_PLUS, GRADE_A, GRADE_A_MINUS, ..., GRADE_F, GRADE_INVALID } letter_grade_t;

typedef struct {
    int  student_id;
    char assignment_name[64];
    union { float percentage; letter_grade_t letter; } grade;  // one or the other
    bool is_percentage;                                         // says which
} grade_t;

typedef struct { int student_id; char first_name[32], last_name[32]; int year_level; bool is_suspended; } student_t;
typedef struct { char course_code[16], course_name[64]; int credits, max_students, current_enrollment;
                 student_t students[300]; } course_t;
```

A grade can be either a percentage or a letter, so it's stored in a **union** with a flag that says which one it holds. All structs are passed and returned by value. For example, `add_student_to_course` returns an updated copy of the course instead of changing it in place.

## Grading Scale as Data

The whole grading scale is one table, indexed by the enum:

```c
static const struct { float min_percentage; float gpa; } GRADE_SCALE[] = {
    [GRADE_A_PLUS] = { 97.0f, 4.0f },
    [GRADE_A]      = { 93.0f, 4.0f },
    [GRADE_A_MINUS]= { 90.0f, 3.7f },
    ...
    [GRADE_F]      = {  0.0f, 0.0f },
};
```

All three conversions read from this table:

| Function | How it uses the table |
|---|---|
| `percentage_to_letter(p)` | Returns the first (best) grade whose minimum `p` meets |
| `letter_to_percentage(g)` | Returns the midpoint of the grade's range, e.g. A+ → (97 + 100) / 2 = 98.5 |
| `letter_to_gpa(g)` | Looks up the GPA |

Changing the scale means editing one line of data instead of three separate `if`/`else` chains. A compile-time `_Static_assert` makes sure the table has exactly one entry per letter grade.

## API

| Function | Description |
|---|---|
| `create_student(...)`, `create_course(...)` | Build structs, with names safely copied and null-terminated |
| `add_student_to_course(course, student)` | Enrolls the student unless they're already in the course or it's full |
| `is_course_at_capacity(course)` | Checks whether enrollment has reached the limit |
| `find_student_in_course(course, id)` | Position of the student in the roster, or -1 |
| `calculate_student_average(grades, n, id)` | Mixes percentage and letter grades; letters count as their range midpoint |
| `find_top_student(...)` | Highest average among non-suspended students |
| `calculate_class_average(...)` | Average of the non-suspended students' averages |
| `count_students_by_year(...)` | Non-suspended students in a given year |
| `calculate_total_credit_hours(course)` | Credits × number of non-suspended enrolled students |
| `find_most_popular_course(courses, n)` | Index of the course with the highest enrollment |

Full documentation is in `typelib.h`.

## Testing

```bash
make check      # builds and runs the test driver
make valgrind   # the same tests under Valgrind
```

## Key Files

| File | Description |
|---|---|
| `typelib.c` | Implementation (this project) |
| `typelib.h` | Types and API (provided by the course) |
| `driver.c` | Test driver (provided by the course) |

## Acknowledgments

Built for CMPSC 311 (Systems Programming) at Penn State. The header and test driver were provided by the course.
