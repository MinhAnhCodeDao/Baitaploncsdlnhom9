#include "member4.h"
#include "db.h"
#include "ui.h"
#include <stdio.h>
#include <string.h>
#include <stdbool.h>

/* Menu 7: Goi y giang vien phu hop (trong lich, con dinh muc, uu tien cung khoa) */
void task7_suggest_instructors(MYSQL *conn) {
    char cid[16], sid[16], semester[20];
    int year = 0, top_n = 10;

    printf("\n=== MENU 7: GOI Y GIANG VIEN PHU HOP ===\n");
    read_line("Nhap ma hoc phan (course_id): ", cid, sizeof(cid));
    read_line("Nhap ma nhom lop (sec_id): ", sid, sizeof(sid));
    read_line("Nhap hoc ky (Fall/Spring/Summer/Winter): ", semester, sizeof(semester));
    if (!read_int_range("Nhap nam hoc (1900-2100): ", 1900, 2100, &year)) {
        printf("Nam hoc khong hop le.\n");
        return;
    }
    if (!read_int_range("So luong goi y toi da (1-50, mac dinh 10): ", 1, 50, &top_n)) {
        top_n = 10;
    }

    char title[100], c_dept[64], slot[32];
    int credits = 0;
    if (db_get_section_info(conn, cid, sid, semester, year, title, sizeof(title), c_dept, sizeof(c_dept), &credits, slot, sizeof(slot)) != 1) {
        printf("Khong tim thay lop (%s-%s, %s %d).\n", cid, sid, semester, year);
        return;
    }

    printf("\nLop can goi y: %s-%s (%s) | Khoa: %s | %d TC | Slot: %s\n",
           cid, sid, title, c_dept, credits, slot[0] ? slot : "N/A");

    const char *sql =
        "SELECT i.ID, i.name, COALESCE(i.dept_name, ''), "
        "       COUNT(t.course_id), COALESCE(SUM(c2.credits), 0), "
        "       COALESCE(q.max_sections, 3), COALESCE(q.max_credits, 9) "
        "FROM instructor i "
        "LEFT JOIN teaches t ON i.ID = t.ID AND t.semester = ? AND t.year = ? "
        "LEFT JOIN course c2 ON t.course_id = c2.course_id "
        "LEFT JOIN teaching_quota q ON i.ID = q.ID "
        "WHERE NOT EXISTS ( "
        "    SELECT 1 FROM teaches t_b "
        "    JOIN section s_b ON t_b.course_id = s_b.course_id AND t_b.sec_id = s_b.sec_id "
        "                    AND t_b.semester = s_b.semester AND t_b.year = s_b.year "
        "    WHERE t_b.ID = i.ID AND t_b.semester = ? AND t_b.year = ? "
        "      AND ? <> '' AND s_b.time_slot_id = ? "
        ") "
        "GROUP BY i.ID, i.name, i.dept_name, q.max_sections, q.max_credits "
        "HAVING (COUNT(t.course_id) + 1) <= COALESCE(q.max_sections, 3) "
        "   AND (COALESCE(SUM(c2.credits), 0) + ?) <= COALESCE(q.max_credits, 9) "
        "ORDER BY CASE WHEN i.dept_name = ? THEN 0 ELSE 1 END ASC, "
        "         COUNT(t.course_id) ASC, i.ID ASC "
        "LIMIT ?";

    MYSQL_STMT *stmt = mysql_stmt_init(conn);
    if (!stmt || mysql_stmt_prepare(stmt, sql, (unsigned long)strlen(sql)) != 0) {
        printf("Loi prepare: %s\n", stmt ? mysql_stmt_error(stmt) : mysql_error(conn));
        if (stmt) mysql_stmt_close(stmt);
        return;
    }

    unsigned long l_sem = (unsigned long)strlen(semester);
    unsigned long l_slot = (unsigned long)strlen(slot);
    unsigned long l_dept = (unsigned long)strlen(c_dept);
    MYSQL_BIND p[9];
    memset(p, 0, sizeof(p));
    p[0].buffer_type = MYSQL_TYPE_STRING; p[0].buffer = semester; p[0].buffer_length = sizeof(semester); p[0].length = &l_sem;
    p[1].buffer_type = MYSQL_TYPE_LONG;   p[1].buffer = &year;
    p[2] = p[0];
    p[3] = p[1];
    p[4].buffer_type = MYSQL_TYPE_STRING; p[4].buffer = slot;     p[4].buffer_length = sizeof(slot);     p[4].length = &l_slot;
    p[5] = p[4];
    p[6].buffer_type = MYSQL_TYPE_LONG;   p[6].buffer = &credits;
    p[7].buffer_type = MYSQL_TYPE_STRING; p[7].buffer = c_dept;   p[7].buffer_length = sizeof(c_dept);   p[7].length = &l_dept;
    p[8].buffer_type = MYSQL_TYPE_LONG;   p[8].buffer = &top_n;

    if (mysql_stmt_bind_param(stmt, p) != 0 || mysql_stmt_execute(stmt) != 0) {
        printf("Loi thuc thi: %s\n", mysql_stmt_error(stmt));
        mysql_stmt_close(stmt);
        return;
    }

    char id[16], name[40], dept[40];
    long long lop_ht = 0;
    double tc_ht = 0.0;
    int max_s = 0, max_c = 0;
    unsigned long rl[7] = {0};
    bool is_null[7] = {0};

    MYSQL_BIND r[7];
    memset(r, 0, sizeof(r));
    r[0].buffer_type = MYSQL_TYPE_STRING;   r[0].buffer = id;     r[0].buffer_length = sizeof(id);   r[0].length = &rl[0]; r[0].is_null = &is_null[0];
    r[1].buffer_type = MYSQL_TYPE_STRING;   r[1].buffer = name;   r[1].buffer_length = sizeof(name); r[1].length = &rl[1]; r[1].is_null = &is_null[1];
    r[2].buffer_type = MYSQL_TYPE_STRING;   r[2].buffer = dept;   r[2].buffer_length = sizeof(dept); r[2].length = &rl[2]; r[2].is_null = &is_null[2];
    r[3].buffer_type = MYSQL_TYPE_LONGLONG; r[3].buffer = &lop_ht;                                                         r[3].is_null = &is_null[3];
    r[4].buffer_type = MYSQL_TYPE_DOUBLE;   r[4].buffer = &tc_ht;                                                          r[4].is_null = &is_null[4];
    r[5].buffer_type = MYSQL_TYPE_LONG;     r[5].buffer = &max_s;                                                          r[5].is_null = &is_null[5];
    r[6].buffer_type = MYSQL_TYPE_LONG;     r[6].buffer = &max_c;                                                          r[6].is_null = &is_null[6];

    if (mysql_stmt_bind_result(stmt, r) != 0 || mysql_stmt_store_result(stmt) != 0) {
        printf("Loi doc ket qua: %s\n", mysql_stmt_error(stmt));
        mysql_stmt_close(stmt);
        return;
    }

    int count = 0;
    printf("\n%-7s %-22s %-18s %8s %8s\n", "ID", "Giang vien", "Khoa", "Lop/DM", "TC/DM");
    while (mysql_stmt_fetch(stmt) == 0) {
        count++;
        printf("%-7s %-22.22s %-18.18s %3lld/%-4d %3.0f/%-4d\n",
               id, name, dept, lop_ht, max_s, tc_ht, max_c);
    }

    if (count == 0) printf("Khong co giang vien nao con trong lich va du dinh muc.\n");

    mysql_stmt_free_result(stmt);
    mysql_stmt_close(stmt);
}

/* Menu 8: Thong ke tai giang day tong hop theo tung khoa */
void task8_department_stats(MYSQL *conn) {
    char semester[20];
    int year = 0;

    printf("\n=== MENU 8: THONG KE TAI GIANG DAY THEO KHOA ===\n");
    read_line("Nhap hoc ky (Fall/Spring/Summer/Winter): ", semester, sizeof(semester));
    if (semester[0] == '\0') { printf("Hoc ky khong duoc de trong.\n"); return; }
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
        "           COUNT(DISTINCT s.course_id, s.sec_id, s.semester, s.year) AS tong_lop_mo, "
        "           COUNT(DISTINCT t.course_id, t.sec_id, t.semester, t.year) AS lop_da_pc, "
        "           SUM(CASE WHEN t.ID IS NOT NULL THEN c.credits ELSE 0 END) AS tong_tc "
        "    FROM section s "
        "    JOIN course c ON s.course_id = c.course_id "
        "    LEFT JOIN teaches t ON s.course_id = t.course_id AND s.sec_id = t.sec_id "
        "                       AND s.semester = t.semester AND s.year = t.year "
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
