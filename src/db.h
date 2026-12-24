#ifndef DB_H
#define DB_H

#include <mysql.h>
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

/* Kiem tra GV co bi trung time_slot_id trong cung hoc ky/nam (1: co trung, 0: khong, -1: loi). */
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

/* Ghi lich su phan cong/doi/huy vao teaching_assignment_log (1: OK, -1: loi). */
int db_insert_assignment_log(MYSQL *conn,
                             const char *course_id, const char *sec_id,
                             const char *semester, int year,
                             const char *old_instructor_id,
                             const char *new_instructor_id,
                             const char *action_type,
                             const char *note);

#endif
