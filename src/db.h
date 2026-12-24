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

/* Dung chung cho menu 2, 4, 7. Tham so: slot, slot, hoc ky, nam.
   Moi lop chi sinh mot dong du hoc nhieu ngay. Hai tiet noi tiep khong trung.
   Ma slot giong nhau van bi chan ke ca khi thieu chi tiet trong time_slot. */
#define DB_SCHEDULE_SQL \
    "WITH requested AS ( " \
    "    SELECT * FROM time_slot WHERE time_slot_id = ? " \
    "), schedule_check AS ( " \
    "    SELECT i.ID, t.course_id, t.sec_id, " \
    "           CASE " \
    "             WHEN s.time_slot_id = NULLIF(?, '') OR EXISTS ( " \
    "                 SELECT 1 FROM time_slot cur " \
    "                 JOIN requested req ON req.day = cur.day " \
    "                 WHERE cur.time_slot_id = s.time_slot_id " \
    "                   AND cur.start_hr * 60 + cur.start_min < req.end_hr * 60 + req.end_min " \
    "                   AND req.start_hr * 60 + req.start_min < cur.end_hr * 60 + cur.end_min " \
    "             ) THEN 2 " \
    "             WHEN NOT EXISTS (SELECT 1 FROM requested) " \
    "               OR EXISTS (SELECT 1 FROM requested WHERE end_hr IS NULL OR end_min IS NULL) " \
    "               OR (t.ID IS NOT NULL AND NOT EXISTS ( " \
    "                   SELECT 1 FROM time_slot cur WHERE cur.time_slot_id = s.time_slot_id " \
    "               )) " \
    "               OR EXISTS (SELECT 1 FROM time_slot cur WHERE cur.time_slot_id = s.time_slot_id " \
    "                          AND (cur.end_hr IS NULL OR cur.end_min IS NULL)) " \
    "             THEN 1 " \
    "             ELSE 0 " \
    "           END AS slot_status " \
    "    FROM instructor i " \
    "    LEFT JOIN teaches t ON t.ID = i.ID AND t.semester = ? AND t.year = ? " \
    "    LEFT JOIN section s ON s.course_id = t.course_id AND s.sec_id = t.sec_id " \
    "                       AND s.semester = t.semester AND s.year = t.year " \
    ") "

/* MAX(slot_status) uu tien trung lich, sau do den thieu du lieu. */
enum ScheduleStatus {
    SCHEDULE_ERROR = -1,
    SCHEDULE_FREE = 0,
    SCHEDULE_UNKNOWN = 1,
    SCHEDULE_CONFLICT = 2
};

enum ScheduleStatus db_check_schedule(MYSQL *conn,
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
