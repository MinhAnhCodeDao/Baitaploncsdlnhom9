#include "member3.h"
#include "db.h"
#include "ui.h"
#include <stdio.h>
#include <string.h>
#include <stdbool.h>

/* Menu 5: Thong ke so lop, tong tin chi & trang thai tai cua tung GV */
void task5_teaching_load_stats(MYSQL *conn) {
    char semester[20], dept_name[40];
    int year = 0, only_overload = 0;

    printf("\n=== MENU 5: THONG KE TAI GIANG DAY & QUA TAI ===\n");
    read_line("Nhap hoc ky (Fall/Spring/Summer/Winter): ", semester, sizeof(semester));
    if (semester[0] == '\0') { printf("Hoc ky khong duoc de trong.\n"); return; }
    if (!read_int_range("Nhap nam hoc (1900-2100): ", 1900, 2100, &year)) {
        printf("Nam hoc khong hop le.\n");
        return;
    }
    read_line("Loc theo khoa (Enter = tat ca): ", dept_name, sizeof(dept_name));
    if (!read_int_range("Chi hien GV qua tai? (1 = Co, 0 = Tat ca): ", 0, 1, &only_overload)) {
        only_overload = 0;
    }

    const char *sql =
        "SELECT i.ID, i.name, COALESCE(i.dept_name, ''), "
        "       COUNT(t.course_id), COALESCE(SUM(c.credits), 0), "
        "       COALESCE(q.max_sections, 3), COALESCE(q.max_credits, 9), "
        "       CASE "
        "           WHEN COUNT(t.course_id) = 0 THEN 'Chua day' "
        "           WHEN COUNT(t.course_id) > COALESCE(q.max_sections, 3) "
        "             OR COALESCE(SUM(c.credits), 0) > COALESCE(q.max_credits, 9) THEN 'Qua tai' "
        "           WHEN COUNT(t.course_id) = COALESCE(q.max_sections, 3) "
        "             OR COALESCE(SUM(c.credits), 0) = COALESCE(q.max_credits, 9) THEN 'Du dinh muc' "
        "           ELSE 'Con du' "
        "       END "
        "FROM instructor i "
        "LEFT JOIN teaches t ON i.ID = t.ID AND t.semester = ? AND t.year = ? "
        "LEFT JOIN course c ON t.course_id = c.course_id "
        "LEFT JOIN teaching_quota q ON i.ID = q.ID "
        "WHERE (? = '' OR i.dept_name = ?) "
        "GROUP BY i.ID, i.name, i.dept_name, q.max_sections, q.max_credits "
        "HAVING (? = 0) "
        "    OR (COUNT(t.course_id) > COALESCE(q.max_sections, 3) "
        "        OR COALESCE(SUM(c.credits), 0) > COALESCE(q.max_credits, 9)) "
        "ORDER BY COALESCE(SUM(c.credits), 0) DESC, COUNT(t.course_id) DESC, i.ID";

    MYSQL_STMT *stmt = mysql_stmt_init(conn);
    if (!stmt || mysql_stmt_prepare(stmt, sql, (unsigned long)strlen(sql)) != 0) {
        printf("Loi prepare: %s\n", stmt ? mysql_stmt_error(stmt) : mysql_error(conn));
        if (stmt) mysql_stmt_close(stmt);
        return;
    }

    unsigned long l_sem = (unsigned long)strlen(semester);
    unsigned long l_dept = (unsigned long)strlen(dept_name);
    MYSQL_BIND p[5];
    memset(p, 0, sizeof(p));
    p[0].buffer_type = MYSQL_TYPE_STRING; p[0].buffer = semester;  p[0].buffer_length = sizeof(semester);  p[0].length = &l_sem;
    p[1].buffer_type = MYSQL_TYPE_LONG;   p[1].buffer = &year;
    p[2].buffer_type = MYSQL_TYPE_STRING; p[2].buffer = dept_name; p[2].buffer_length = sizeof(dept_name); p[2].length = &l_dept;
    p[3] = p[2];
    p[4].buffer_type = MYSQL_TYPE_LONG;   p[4].buffer = &only_overload;

    if (mysql_stmt_bind_param(stmt, p) != 0 || mysql_stmt_execute(stmt) != 0) {
        printf("Loi thuc thi: %s\n", mysql_stmt_error(stmt));
        mysql_stmt_close(stmt);
        return;
    }

    char id[16], name[40], dept[40], status[24];
    long long so_lop = 0;
    double tong_tc = 0.0;
    int max_s = 0, max_c = 0;
    unsigned long rl[8] = {0};
    bool is_null[8] = {0};

    MYSQL_BIND r[8];
    memset(r, 0, sizeof(r));
    r[0].buffer_type = MYSQL_TYPE_STRING;   r[0].buffer = id;       r[0].buffer_length = sizeof(id);     r[0].length = &rl[0]; r[0].is_null = &is_null[0];
    r[1].buffer_type = MYSQL_TYPE_STRING;   r[1].buffer = name;     r[1].buffer_length = sizeof(name);   r[1].length = &rl[1]; r[1].is_null = &is_null[1];
    r[2].buffer_type = MYSQL_TYPE_STRING;   r[2].buffer = dept;     r[2].buffer_length = sizeof(dept);   r[2].length = &rl[2]; r[2].is_null = &is_null[2];
    r[3].buffer_type = MYSQL_TYPE_LONGLONG; r[3].buffer = &so_lop;                                                             r[3].is_null = &is_null[3];
    r[4].buffer_type = MYSQL_TYPE_DOUBLE;   r[4].buffer = &tong_tc;                                                            r[4].is_null = &is_null[4];
    r[5].buffer_type = MYSQL_TYPE_LONG;     r[5].buffer = &max_s;                                                              r[5].is_null = &is_null[5];
    r[6].buffer_type = MYSQL_TYPE_LONG;     r[6].buffer = &max_c;                                                              r[6].is_null = &is_null[6];
    r[7].buffer_type = MYSQL_TYPE_STRING;   r[7].buffer = status;   r[7].buffer_length = sizeof(status); r[7].length = &rl[7]; r[7].is_null = &is_null[7];

    if (mysql_stmt_bind_result(stmt, r) != 0 || mysql_stmt_store_result(stmt) != 0) {
        printf("Loi doc ket qua: %s\n", mysql_stmt_error(stmt));
        mysql_stmt_close(stmt);
        return;
    }

    int count = 0;
    printf("\n%-7s %-20s %-16s %7s %8s %-12s\n",
           "ID", "Giang vien", "Khoa", "Lop/DM", "TC/DM", "Trang thai");
    while (mysql_stmt_fetch(stmt) == 0) {
        count++;
        printf("%-7s %-20.20s %-16.16s %3lld/%-3d %4.0f/%-3d %-12s\n",
               id, name, dept, so_lop, max_s, tong_tc, max_c, status);
    }

    if (count == 0) printf("Khong co giang vien nao phu hop.\n");
    else printf("\n=> Tong cong: %d giang vien.\n", count);

    mysql_stmt_free_result(stmt);
    mysql_stmt_close(stmt);
}

/* Menu 6: Cap nhat dinh muc giang day toi da */
void task6_update_quota(MYSQL *conn) {
    char inst_id[16], note[128];
    int max_sec = 0, max_cred = 0;

    printf("\n=== MENU 6: CAP NHAT DINH MUC GIANG VIEN ===\n");
    read_line("Nhap ma giang vien (ID): ", inst_id, sizeof(inst_id));

    char name[64], dept[64];
    if (db_instructor_exists(conn, inst_id, name, sizeof(name), dept, sizeof(dept)) != 1) {
        printf("Khong tim thay giang vien ID='%s'.\n", inst_id);
        return;
    }

    printf("Giang vien: %s (%s)\n", name, dept);
    if (!read_int_range("Nhap so lop toi da moi ky (1-20): ", 1, 20, &max_sec)) {
        printf("So lop khong hop le.\n");
        return;
    }
    if (!read_int_range("Nhap so tin chi toi da moi ky (1-60): ", 1, 60, &max_cred)) {
        printf("So tin chi khong hop le.\n");
        return;
    }
    read_line("Ghi chu ly do (Enter de bo qua): ", note, sizeof(note));

    const char *sql =
        "INSERT INTO teaching_quota (ID, max_sections, max_credits, note) "
        "VALUES (?, ?, ?, ?) "
        "ON DUPLICATE KEY UPDATE "
        "    max_sections = VALUES(max_sections), "
        "    max_credits = VALUES(max_credits), "
        "    note = VALUES(note)";

    MYSQL_STMT *stmt = mysql_stmt_init(conn);
    if (!stmt || mysql_stmt_prepare(stmt, sql, (unsigned long)strlen(sql)) != 0) {
        printf("Loi prepare: %s\n", stmt ? mysql_stmt_error(stmt) : mysql_error(conn));
        if (stmt) mysql_stmt_close(stmt);
        return;
    }

    unsigned long l_id = (unsigned long)strlen(inst_id);
    unsigned long l_note = (unsigned long)strlen(note);
    MYSQL_BIND p[4];
    memset(p, 0, sizeof(p));
    p[0].buffer_type = MYSQL_TYPE_STRING; p[0].buffer = inst_id; p[0].buffer_length = sizeof(inst_id); p[0].length = &l_id;
    p[1].buffer_type = MYSQL_TYPE_LONG;   p[1].buffer = &max_sec;
    p[2].buffer_type = MYSQL_TYPE_LONG;   p[2].buffer = &max_cred;
    p[3].buffer_type = MYSQL_TYPE_STRING; p[3].buffer = note;    p[3].buffer_length = sizeof(note);    p[3].length = &l_note;

    if (mysql_stmt_bind_param(stmt, p) == 0 && mysql_stmt_execute(stmt) == 0) {
        printf("THANH CONG: Da cap nhat dinh muc cho %s -> %d lop / %d tin chi.\n",
               name, max_sec, max_cred);
    } else {
        printf("Loi cap nhat dinh muc: %s\n", mysql_stmt_error(stmt));
    }

    mysql_stmt_close(stmt);
}
