#ifndef APP_H
#define APP_H

#include <mysql.h>
#include <stdbool.h>
#include <stddef.h>


/* Mo ket noi MySQL tu file cau hinh (mac dinh: db.cnf). Tra ve NULL neu loi. */
MYSQL *connect_db(const char *cnf_path);

/* Kiem tra giang vien co ton tai trong bang instructor (1: co, 0: khong, -1: loi). */
int db_instructor_exists(MYSQL *conn, const char *instructor_id,
                         char *out_name, size_t name_sz,
                         char *out_dept, size_t dept_sz);

/* Lay thong tin lop hoc phan (1: tim thay, 0: khong co, -1: loi). */
int db_get_section_info(MYSQL *conn,
                        const char *course_id, const char *sec_id,
                        const char *semester, int year,
                        char *out_title, size_t title_sz,
                        char *out_dept, size_t dept_sz,
                        int *out_credits,
                        char *out_slot, size_t slot_sz);

/* Kiem tra GV co lop trung hoac chong gio trong cung hoc ky/nam (1: co trung, 0: khong, -1: loi). */
int db_has_time_conflict(MYSQL *conn,
                         const char *instructor_id,
                         const char *semester, int year,
                         const char *time_slot_id,
                         char *out_course, size_t c_sz,
                         char *out_sec, size_t s_sz);

/* Kiem tra GV co dang duoc phan cong dung lop nay khong (1: co, 0: khong, -1: loi). */
int db_teaches_exists(MYSQL *conn,
                      const char *instructor_id,
                      const char *course_id, const char *sec_id,
                      const char *semester, int year);

/* Lay so lop, tong tin chi hien tai trong ky va dinh muc cua GV (1: OK, -1: loi). */
int db_get_instructor_load_and_quota(MYSQL *conn,
                                     const char *instructor_id,
                                     const char *semester, int year,
                                     int *out_sections, int *out_credits,
                                     int *out_max_sections, int *out_max_credits);

/* Kiem tra khoa co ton tai (1: co, 0: khong, -1: loi). */
int db_department_exists(MYSQL *conn, const char *dept_name);

/* Kiem tra trung gio va dinh muc truoc khi giao lop.
   Tra ve 1: khong trung gio (*over_quota cho biet co vuot dinh muc), 0: trung gio, -1: loi. */
typedef struct {
    int over_quota;
    int cur_sections, cur_credits, max_sections, max_credits;
    char clash_course[32], clash_sec[32];
} AssignCheck;

int db_check_assignment(MYSQL *conn, const char *instructor_id,
                        const char *semester, int year,
                        const char *time_slot_id, int credits, AssignCheck *out);

/* Khoa dong giang vien den khi COMMIT/ROLLBACK de hai phien khong phan cong chen nhau. */
int db_lock_instructor(MYSQL *conn, const char *instructor_id);

/* Ghi lich su phan cong/doi/huy vao teaching_assignment_log (1: OK, -1: loi). */
int db_insert_assignment_log(MYSQL *conn,
                             const char *course_id, const char *sec_id,
                             const char *semester, int year,
                             const char *old_instructor_id,
                             const char *new_instructor_id,
                             const char *action_type,
                             const char *note);


void read_line(const char *prompt, char *buffer, size_t size);
int read_int(const char *prompt, int *out_value);
int read_int_range(const char *prompt, int min_val, int max_val, int *out_value);
int confirm_yes_no(const char *prompt);
/* Doc hoc ky, chuan hoa thanh Fall/Spring/Summer/Winter.
   allow_empty = 1: cho phep Enter (khong loc). Tra ve 1 neu hop le. */
int read_semester(const char *prompt, char *out, size_t size, int allow_empty);
void pause_screen(void);


void task1_unassigned_sections(MYSQL *conn);
void task2_assign_instructor(MYSQL *conn);
void task3_instructor_schedule(MYSQL *conn);
void task4_update_or_delete_assignment(MYSQL *conn);
void task5_teaching_load_stats(MYSQL *conn);
void task6_update_quota(MYSQL *conn);
void task7_suggest_instructors(MYSQL *conn);
void task8_department_stats(MYSQL *conn);


#endif
