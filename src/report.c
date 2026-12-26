#include "app.h"
#include <stdio.h>
#include <string.h>


/* Menu 3: Xem lich giang day chi tiet cua giang vien */
void task3_instructor_schedule(MYSQL *conn) {
    char keyword[64], semester[20];
    int year = 0;

    printf("\n=== MENU 3: LICH GIANG DAY CUA GIANG VIEN ===\n");
    read_line("Nhap ID hoac mot phan ten giang vien: ", keyword, sizeof(keyword));
    if (keyword[0] == '\0') { printf("Tu khoa khong duoc de trong.\n"); return; }
    if (!read_semester("Loc hoc ky (Enter = tat ca): ", semester, sizeof(semester), 1)) return;
    if (!read_int("Loc nam hoc (0 = tat ca): ", &year)) year = 0;

    const char *sql =
        "SELECT i.ID, i.name, t.semester, t.year, t.course_id, t.sec_id, "
        "       c.title, COALESCE(s.building, ''), COALESCE(s.room_number, ''), "
        "       COALESCE(ts.day, '-'), "
        "       COALESCE(CONCAT(LPAD(ts.start_hr,2,'0'), ':', LPAD(ts.start_min,2,'0')), '-'), "
        "       COALESCE(CONCAT(LPAD(ts.end_hr,2,'0'), ':', LPAD(ts.end_min,2,'0')), '-') "
        "FROM instructor i "
        "JOIN teaches t ON i.ID = t.ID "
        "JOIN section s ON t.course_id = s.course_id AND t.sec_id = s.sec_id "
        "              AND t.semester = s.semester AND t.year = s.year "
        "JOIN course c ON s.course_id = c.course_id "
        "LEFT JOIN time_slot ts ON s.time_slot_id = ts.time_slot_id "
        "WHERE (i.ID = ? OR i.name LIKE CONCAT('%', ?, '%')) "
        "  AND (? = '' OR t.semester = ?) "
        "  AND (? = 0 OR t.year = ?) "
        "ORDER BY t.year DESC, t.semester, FIELD(ts.day, 'M', 'T', 'W', 'R', 'F'), ts.start_hr, ts.start_min";

    MYSQL_STMT *stmt = mysql_stmt_init(conn);
    if (!stmt || mysql_stmt_prepare(stmt, sql, (unsigned long)strlen(sql)) != 0) {
        printf("Loi prepare: %s\n", stmt ? mysql_stmt_error(stmt) : mysql_error(conn));
        if (stmt) mysql_stmt_close(stmt);
        return;
    }

    unsigned long l_kw = (unsigned long)strlen(keyword);
    unsigned long l_sem = (unsigned long)strlen(semester);
    MYSQL_BIND p[6];
    memset(p, 0, sizeof(p));
    p[0].buffer_type = MYSQL_TYPE_STRING; p[0].buffer = keyword;  p[0].buffer_length = sizeof(keyword);  p[0].length = &l_kw;
    p[1] = p[0];
    p[2].buffer_type = MYSQL_TYPE_STRING; p[2].buffer = semester; p[2].buffer_length = sizeof(semester); p[2].length = &l_sem;
    p[3] = p[2];
    p[4].buffer_type = MYSQL_TYPE_LONG;   p[4].buffer = &year;
    p[5] = p[4];

    if (mysql_stmt_bind_param(stmt, p) != 0 || mysql_stmt_execute(stmt) != 0) {
        printf("Loi thuc thi: %s\n", mysql_stmt_error(stmt));
        mysql_stmt_close(stmt);
        return;
    }

    char id[16], name[40], sem[16], cid[16], sid[16], title[64];
    char bldg[24], room[16], day[8], t_start[12], t_end[12];
    int yr = 0;
    unsigned long rl[12] = {0};
    bool is_null[12] = {0};

    MYSQL_BIND r[12];
    memset(r, 0, sizeof(r));
    r[0].buffer_type = MYSQL_TYPE_STRING;  r[0].buffer = id;      r[0].buffer_length = sizeof(id);      r[0].length = &rl[0];  r[0].is_null = &is_null[0];
    r[1].buffer_type = MYSQL_TYPE_STRING;  r[1].buffer = name;    r[1].buffer_length = sizeof(name);    r[1].length = &rl[1];  r[1].is_null = &is_null[1];
    r[2].buffer_type = MYSQL_TYPE_STRING;  r[2].buffer = sem;     r[2].buffer_length = sizeof(sem);     r[2].length = &rl[2];  r[2].is_null = &is_null[2];
    r[3].buffer_type = MYSQL_TYPE_LONG;    r[3].buffer = &yr;                                                                    r[3].is_null = &is_null[3];
    r[4].buffer_type = MYSQL_TYPE_STRING;  r[4].buffer = cid;     r[4].buffer_length = sizeof(cid);     r[4].length = &rl[4];  r[4].is_null = &is_null[4];
    r[5].buffer_type = MYSQL_TYPE_STRING;  r[5].buffer = sid;     r[5].buffer_length = sizeof(sid);     r[5].length = &rl[5];  r[5].is_null = &is_null[5];
    r[6].buffer_type = MYSQL_TYPE_STRING;  r[6].buffer = title;   r[6].buffer_length = sizeof(title);   r[6].length = &rl[6];  r[6].is_null = &is_null[6];
    r[7].buffer_type = MYSQL_TYPE_STRING;  r[7].buffer = bldg;    r[7].buffer_length = sizeof(bldg);    r[7].length = &rl[7];  r[7].is_null = &is_null[7];
    r[8].buffer_type = MYSQL_TYPE_STRING;  r[8].buffer = room;    r[8].buffer_length = sizeof(room);    r[8].length = &rl[8];  r[8].is_null = &is_null[8];
    r[9].buffer_type = MYSQL_TYPE_STRING;  r[9].buffer = day;     r[9].buffer_length = sizeof(day);     r[9].length = &rl[9];  r[9].is_null = &is_null[9];
    r[10].buffer_type = MYSQL_TYPE_STRING; r[10].buffer = t_start;r[10].buffer_length = sizeof(t_start);r[10].length = &rl[10]; r[10].is_null = &is_null[10];
    r[11].buffer_type = MYSQL_TYPE_STRING; r[11].buffer = t_end;  r[11].buffer_length = sizeof(t_end);  r[11].length = &rl[11]; r[11].is_null = &is_null[11];

    if (mysql_stmt_bind_result(stmt, r) != 0 || mysql_stmt_store_result(stmt) != 0) {
        printf("Loi doc ket qua: %s\n", mysql_stmt_error(stmt));
        mysql_stmt_close(stmt);
        return;
    }

    int count = 0;
    printf("\n%-7s %-16s %-7s %4s %-9s %-4s %-22s %-10s %-5s %-3s %-11s\n",
           "ID", "Giang vien", "Ky", "Nam", "Course", "Sec", "Ten mon", "Toa", "Phong", "Thu", "Gio");
    while (mysql_stmt_fetch(stmt) == 0) {
        count++;
        char gio[32];
        if (strcmp(day, "-") == 0) snprintf(gio, sizeof(gio), "chua co gio");
        else snprintf(gio, sizeof(gio), "%s-%s", t_start, t_end);
        printf("%-7s %-16.16s %-7s %4d %-9s %-4s %-22.22s %-10.10s %-5s %-3s %s\n",
               id, name, sem, yr, cid, sid, title, bldg, room, day, gio);
    }

    if (count == 0) printf("Khong tim thay lich giang day phu hop.\n");
    else printf("\n=> Tong cong: %d buoi hoc.\n", count);

    mysql_stmt_free_result(stmt);
    mysql_stmt_close(stmt);
}


/* Menu 5: Thong ke so lop, tong tin chi & trang thai tai cua tung GV */
void task5_teaching_load_stats(MYSQL *conn) {
    char semester[20], dept_name[40];
    int year = 0, only_overload = 0;

    printf("\n=== MENU 5: THONG KE TAI GIANG DAY & QUA TAI ===\n");
    if (!read_semester("Nhap hoc ky (Fall/Spring/Summer/Winter): ", semester, sizeof(semester), 0)) return;
    if (!read_int_range("Nhap nam hoc (1900-2100): ", 1900, 2100, &year)) {
        printf("Nam hoc khong hop le.\n");
        return;
    }
    read_line("Loc theo khoa (Enter = tat ca): ", dept_name, sizeof(dept_name));
    if (dept_name[0] != '\0' && db_department_exists(conn, dept_name) != 1) {
        printf("Khong tim thay khoa '%s'.\n", dept_name);
        return;
    }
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


/* Menu 8: Thong ke tai giang day tong hop theo tung khoa */
void task8_department_stats(MYSQL *conn) {
    char semester[20];
    int year = 0;

    printf("\n=== MENU 8: THONG KE TAI GIANG DAY THEO KHOA ===\n");
    if (!read_semester("Nhap hoc ky (Fall/Spring/Summer/Winter): ", semester, sizeof(semester), 0)) return;
    if (!read_int_range("Nhap nam hoc (1900-2100): ", 1900, 2100, &year)) {
        printf("Nam hoc khong hop le.\n");
        return;
    }

    const char *sql =
        "SELECT d.dept_name, "
        "       COALESCE(gv.so_gv, 0), "
        "       COALESCE(lp.tong_lop_mo, 0), "
        "       COALESCE(lp.lop_da_pc, 0), "
        "       COALESCE(lp.tong_lop_mo - lp.lop_da_pc, 0), "
        "       COALESCE(lp.tong_tc, 0), "
        "       CASE WHEN COALESCE(gv.so_gv, 0) = 0 THEN 0.0 "
        "            ELSE COALESCE(lp.lop_da_pc, 0) * 1.0 / gv.so_gv END "
        "FROM department d "
        "LEFT JOIN ( "
        "    SELECT dept_name, COUNT(*) AS so_gv FROM instructor GROUP BY dept_name "
        ") gv ON d.dept_name = gv.dept_name "
        "LEFT JOIN ( "
        "    SELECT c.dept_name, "
        "           COUNT(*) AS tong_lop_mo, "
        "           SUM(x.da_pc) AS lop_da_pc, "
        "           SUM(x.da_pc * c.credits) AS tong_tc "
        "    FROM section s "
        "    JOIN course c ON s.course_id = c.course_id "
        "    JOIN (SELECT s2.course_id, s2.sec_id, s2.semester, s2.year, "
        "                 EXISTS (SELECT 1 FROM teaches t "
        "                         WHERE t.course_id = s2.course_id AND t.sec_id = s2.sec_id "
        "                           AND t.semester = s2.semester AND t.year = s2.year) AS da_pc "
        "          FROM section s2) x "
        "      ON x.course_id = s.course_id AND x.sec_id = s.sec_id "
        "     AND x.semester = s.semester AND x.year = s.year "
        "    WHERE s.semester = ? AND s.year = ? "
        "    GROUP BY c.dept_name "
        ") lp ON d.dept_name = lp.dept_name "
        "ORDER BY COALESCE(lp.tong_lop_mo - lp.lop_da_pc, 0) DESC, d.dept_name";

    MYSQL_STMT *stmt = mysql_stmt_init(conn);
    if (!stmt || mysql_stmt_prepare(stmt, sql, (unsigned long)strlen(sql)) != 0) {
        printf("Loi prepare: %s\n", stmt ? mysql_stmt_error(stmt) : mysql_error(conn));
        if (stmt) mysql_stmt_close(stmt);
        return;
    }

    unsigned long l_sem = (unsigned long)strlen(semester);
    MYSQL_BIND p[2];
    memset(p, 0, sizeof(p));
    p[0].buffer_type = MYSQL_TYPE_STRING; p[0].buffer = semester; p[0].buffer_length = sizeof(semester); p[0].length = &l_sem;
    p[1].buffer_type = MYSQL_TYPE_LONG;   p[1].buffer = &year;

    if (mysql_stmt_bind_param(stmt, p) != 0 || mysql_stmt_execute(stmt) != 0) {
        printf("Loi thuc thi: %s\n", mysql_stmt_error(stmt));
        mysql_stmt_close(stmt);
        return;
    }

    char dept[40];
    long long so_gv = 0, tong_lop = 0, da_pc = 0, chua_pc = 0;
    double tong_tc = 0.0, tb_lop = 0.0;
    unsigned long rl[7] = {0};
    bool is_null[7] = {0};

    MYSQL_BIND r[7];
    memset(r, 0, sizeof(r));
    r[0].buffer_type = MYSQL_TYPE_STRING;   r[0].buffer = dept;     r[0].buffer_length = sizeof(dept); r[0].length = &rl[0]; r[0].is_null = &is_null[0];
    r[1].buffer_type = MYSQL_TYPE_LONGLONG; r[1].buffer = &so_gv;                                                            r[1].is_null = &is_null[1];
    r[2].buffer_type = MYSQL_TYPE_LONGLONG; r[2].buffer = &tong_lop;                                                         r[2].is_null = &is_null[2];
    r[3].buffer_type = MYSQL_TYPE_LONGLONG; r[3].buffer = &da_pc;                                                            r[3].is_null = &is_null[3];
    r[4].buffer_type = MYSQL_TYPE_LONGLONG; r[4].buffer = &chua_pc;                                                          r[4].is_null = &is_null[4];
    r[5].buffer_type = MYSQL_TYPE_DOUBLE;   r[5].buffer = &tong_tc;                                                          r[5].is_null = &is_null[5];
    r[6].buffer_type = MYSQL_TYPE_DOUBLE;   r[6].buffer = &tb_lop;                                                           r[6].is_null = &is_null[6];

    if (mysql_stmt_bind_result(stmt, r) != 0 || mysql_stmt_store_result(stmt) != 0) {
        printf("Loi doc ket qua: %s\n", mysql_stmt_error(stmt));
        mysql_stmt_close(stmt);
        return;
    }

    int count = 0;
    long long sum_chua_pc = 0;
    printf("\n%-18s %5s %8s %7s %8s %7s %8s\n",
           "Khoa", "SoGV", "LopMo", "DaPC", "ChuaPC", "TongTC", "TB/GV");
    while (mysql_stmt_fetch(stmt) == 0) {
        count++;
        sum_chua_pc += chua_pc;
        printf("%-18.18s %5lld %8lld %7lld %8lld %7.0f %8.2f\n",
               dept, so_gv, tong_lop, da_pc, chua_pc, tong_tc, tb_lop);
    }

    printf("\n=> Tong so khoa: %d | Tong lop chua phan cong toan truong: %lld.\n", count, sum_chua_pc);

    mysql_stmt_free_result(stmt);
    mysql_stmt_close(stmt);
}
