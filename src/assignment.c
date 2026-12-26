#include "app.h"
#include <stdio.h>
#include <string.h>


/* Menu 1: Liet ke cac lop hoc phan chua co giang vien phu trach */
void task1_unassigned_sections(MYSQL *conn) {
    char semester[20], dept_name[40];
    int year = 0;

    printf("\n=== MENU 1: LOP HOC PHAN CHUA CO GIANG VIEN ===\n");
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

    const char *sql =
        "SELECT s.course_id, s.sec_id, c.title, c.dept_name, c.credits, "
        "       COALESCE(s.building, ''), COALESCE(s.room_number, ''), COALESCE(s.time_slot_id, '') "
        "FROM section s "
        "JOIN course c ON s.course_id = c.course_id "
        "LEFT JOIN teaches t ON s.course_id = t.course_id AND s.sec_id = t.sec_id "
        "                   AND s.semester = t.semester AND s.year = t.year "
        "WHERE s.semester = ? AND s.year = ? AND t.ID IS NULL "
        "  AND (? = '' OR c.dept_name = ?) "
        "ORDER BY c.dept_name, s.course_id, s.sec_id";

    MYSQL_STMT *stmt = mysql_stmt_init(conn);
    if (!stmt || mysql_stmt_prepare(stmt, sql, (unsigned long)strlen(sql)) != 0) {
        printf("Loi prepare: %s\n", stmt ? mysql_stmt_error(stmt) : mysql_error(conn));
        if (stmt) mysql_stmt_close(stmt);
        return;
    }

    unsigned long l_sem = (unsigned long)strlen(semester);
    unsigned long l_dept = (unsigned long)strlen(dept_name);
    MYSQL_BIND p[4];
    memset(p, 0, sizeof(p));
    p[0].buffer_type = MYSQL_TYPE_STRING; p[0].buffer = semester;  p[0].buffer_length = sizeof(semester);  p[0].length = &l_sem;
    p[1].buffer_type = MYSQL_TYPE_LONG;   p[1].buffer = &year;
    p[2].buffer_type = MYSQL_TYPE_STRING; p[2].buffer = dept_name; p[2].buffer_length = sizeof(dept_name); p[2].length = &l_dept;
    p[3] = p[2];

    if (mysql_stmt_bind_param(stmt, p) != 0 || mysql_stmt_execute(stmt) != 0) {
        printf("Loi thuc thi: %s\n", mysql_stmt_error(stmt));
        mysql_stmt_close(stmt);
        return;
    }

    char cid[16], sid[16], title[80], dept[40], bldg[32], room[16], slot[16];
    int credits = 0;
    unsigned long rl[8] = {0};
    bool is_null[8] = {0};

    MYSQL_BIND r[8];
    memset(r, 0, sizeof(r));
    r[0].buffer_type = MYSQL_TYPE_STRING; r[0].buffer = cid;   r[0].buffer_length = sizeof(cid);   r[0].length = &rl[0]; r[0].is_null = &is_null[0];
    r[1].buffer_type = MYSQL_TYPE_STRING; r[1].buffer = sid;   r[1].buffer_length = sizeof(sid);   r[1].length = &rl[1]; r[1].is_null = &is_null[1];
    r[2].buffer_type = MYSQL_TYPE_STRING; r[2].buffer = title; r[2].buffer_length = sizeof(title); r[2].length = &rl[2]; r[2].is_null = &is_null[2];
    r[3].buffer_type = MYSQL_TYPE_STRING; r[3].buffer = dept;  r[3].buffer_length = sizeof(dept);  r[3].length = &rl[3]; r[3].is_null = &is_null[3];
    r[4].buffer_type = MYSQL_TYPE_LONG;   r[4].buffer = &credits;                                                        r[4].is_null = &is_null[4];
    r[5].buffer_type = MYSQL_TYPE_STRING; r[5].buffer = bldg;  r[5].buffer_length = sizeof(bldg);  r[5].length = &rl[5]; r[5].is_null = &is_null[5];
    r[6].buffer_type = MYSQL_TYPE_STRING; r[6].buffer = room;  r[6].buffer_length = sizeof(room);  r[6].length = &rl[6]; r[6].is_null = &is_null[6];
    r[7].buffer_type = MYSQL_TYPE_STRING; r[7].buffer = slot;  r[7].buffer_length = sizeof(slot);  r[7].length = &rl[7]; r[7].is_null = &is_null[7];

    if (mysql_stmt_bind_result(stmt, r) != 0 || mysql_stmt_store_result(stmt) != 0) {
        printf("Loi doc ket qua: %s\n", mysql_stmt_error(stmt));
        mysql_stmt_close(stmt);
        return;
    }

    int count = 0;
    printf("\n%-10s %-6s %-30s %-14s %3s %-12s %-6s %-6s\n",
           "CourseID", "Sec", "Ten mon hoc", "Khoa", "TC", "Toa nha", "Phong", "Slot");
    while (mysql_stmt_fetch(stmt) == 0) {
        count++;
        printf("%-10s %-6s %-30.30s %-14.14s %3d %-12.12s %-6s %-6s\n",
               cid, sid, title, dept, is_null[4] ? 0 : credits, bldg, room, slot);
    }

    if (count == 0) printf("Khong co lop hoc phan nao chua duoc phan cong.\n");
    else printf("\n=> Tong cong: %d lop chua co giang vien.\n", count);

    mysql_stmt_free_result(stmt);
    mysql_stmt_close(stmt);
}


/* Menu 2: Phan cong giang vien moi vao lop hoc phan */
void task2_assign_instructor(MYSQL *conn) {
    char inst_id[16], cid[16], sid[16], semester[20];
    int year = 0;

    printf("\n=== MENU 2: PHAN CONG GIANG VIEN VAO LOP ===\n");
    read_line("Nhap ma giang vien (ID): ", inst_id, sizeof(inst_id));
    read_line("Nhap ma hoc phan (course_id): ", cid, sizeof(cid));
    read_line("Nhap ma nhom lop (sec_id): ", sid, sizeof(sid));
    if (!read_semester("Nhap hoc ky (Fall/Spring/Summer/Winter): ", semester, sizeof(semester), 0)) return;
    if (!read_int_range("Nhap nam hoc (1900-2100): ", 1900, 2100, &year)) {
        printf("Nam hoc khong hop le.\n");
        return;
    }

    char name[64], inst_dept[64];
    int r_inst = db_instructor_exists(conn, inst_id, name, sizeof(name), inst_dept, sizeof(inst_dept));
    if (r_inst <= 0) { printf("Khong tim thay giang vien ID='%s'.\n", inst_id); return; }

    char title[100], c_dept[64], slot[32];
    int credits = 0;
    int r_sec = db_get_section_info(conn, cid, sid, semester, year, title, sizeof(title), c_dept, sizeof(c_dept), &credits, slot, sizeof(slot));
    if (r_sec <= 0) { printf("Khong tim thay lop (%s - %s, %s %d).\n", cid, sid, semester, year); return; }

    int exists = db_teaches_exists(conn, inst_id, cid, sid, semester, year);
    if (exists < 0) { printf("Loi kiem tra phan cong: %s\n", mysql_error(conn)); return; }
    if (exists == 1) {
        printf("Giang vien %s da duoc phan cong lop nay truoc do.\n", name);
        return;
    }

    AssignCheck chk;
    int r_chk = db_check_assignment(conn, inst_id, semester, year, slot, credits, &chk);
    if (r_chk < 0) { printf("Loi kiem tra lich/dinh muc, khong phan cong.\n"); return; }
    if (r_chk == 0) {
        printf("TU CHOI: Trung lich khung gio '%s' voi lop %s-%s trong ky %s %d!\n",
               slot, chk.clash_course, chk.clash_sec, semester, year);
        return;
    }

    int approved_over = 0;
    if (chk.over_quota) {
        printf("CANH BAO: Phan cong se vuot dinh muc! Hien tai %d/%d lop, %d/%d TC (them %d TC).\n",
               chk.cur_sections, chk.max_sections, chk.cur_credits, chk.max_credits, credits);
        if (!confirm_yes_no("Ban van muon tiep tuc phan cong? (Y/N): ")) {
            printf("Da huy thao tac phan cong.\n");
            return;
        }
        approved_over = 1;
    }

    /* Khoa giang vien roi kiem tra lai trong cung giao dich voi INSERT */
    mysql_autocommit(conn, 0);
    if (db_lock_instructor(conn, inst_id) != 1 ||
        db_check_assignment(conn, inst_id, semester, year, slot, credits, &chk) != 1 ||
        (chk.over_quota && !approved_over)) {
        printf("Du lieu vua thay doi hoac loi kiem tra, khong phan cong. Hay thu lai.\n");
        mysql_rollback(conn);
        mysql_autocommit(conn, 1);
        return;
    }

    const char *sql = "INSERT INTO teaches (ID, course_id, sec_id, semester, year) VALUES (?, ?, ?, ?, ?)";
    MYSQL_STMT *stmt = mysql_stmt_init(conn);
    if (!stmt || mysql_stmt_prepare(stmt, sql, (unsigned long)strlen(sql)) != 0) {
        printf("Loi prepare: %s\n", stmt ? mysql_stmt_error(stmt) : mysql_error(conn));
        if (stmt) mysql_stmt_close(stmt);
        mysql_rollback(conn);
        mysql_autocommit(conn, 1);
        return;
    }

    unsigned long l_id = (unsigned long)strlen(inst_id);
    unsigned long l_cid = (unsigned long)strlen(cid);
    unsigned long l_sid = (unsigned long)strlen(sid);
    unsigned long l_sem = (unsigned long)strlen(semester);
    MYSQL_BIND p[5];
    memset(p, 0, sizeof(p));
    p[0].buffer_type = MYSQL_TYPE_STRING; p[0].buffer = inst_id;  p[0].buffer_length = sizeof(inst_id);  p[0].length = &l_id;
    p[1].buffer_type = MYSQL_TYPE_STRING; p[1].buffer = cid;      p[1].buffer_length = sizeof(cid);      p[1].length = &l_cid;
    p[2].buffer_type = MYSQL_TYPE_STRING; p[2].buffer = sid;      p[2].buffer_length = sizeof(sid);      p[2].length = &l_sid;
    p[3].buffer_type = MYSQL_TYPE_STRING; p[3].buffer = semester; p[3].buffer_length = sizeof(semester); p[3].length = &l_sem;
    p[4].buffer_type = MYSQL_TYPE_LONG;   p[4].buffer = &year;

    if (mysql_stmt_bind_param(stmt, p) == 0 && mysql_stmt_execute(stmt) == 0 &&
        db_insert_assignment_log(conn, cid, sid, semester, year, NULL, inst_id, "ASSIGN", "Phan cong moi") == 1) {
        mysql_commit(conn);
        printf("THANH CONG: Da phan cong GV %s (%s) day lop %s-%s (%s %d) va ghi log.\n",
               name, inst_id, cid, sid, semester, year);
    } else {
        mysql_rollback(conn);
        printf("Loi phan cong (da rollback): %s\n", mysql_stmt_error(stmt));
    }

    mysql_stmt_close(stmt);
    mysql_autocommit(conn, 1);
}


/* Menu 4: Doi giang vien hoac huy phan cong */
void task4_update_or_delete_assignment(MYSQL *conn) {
    int sub = 0;
    char old_id[16], new_id[16], cid[16], sid[16], semester[20];
    int year = 0;

    printf("\n=== MENU 4: DOI GIANG VIEN / HUY PHAN CONG ===\n");
    printf("1. Doi giang vien phu trach\n");
    printf("2. Huy phan cong\n");
    if (!read_int_range("Chon thao tac (1-2): ", 1, 2, &sub)) {
        printf("Lua chon khong hop le.\n");
        return;
    }

    read_line("Nhap ID giang vien hien tai: ", old_id, sizeof(old_id));
    read_line("Nhap ma hoc phan (course_id): ", cid, sizeof(cid));
    read_line("Nhap ma nhom lop (sec_id): ", sid, sizeof(sid));
    if (!read_semester("Nhap hoc ky (Fall/Spring/Summer/Winter): ", semester, sizeof(semester), 0)) return;
    if (!read_int_range("Nhap nam hoc (1900-2100): ", 1900, 2100, &year)) {
        printf("Nam hoc khong hop le.\n");
        return;
    }

    if (db_teaches_exists(conn, old_id, cid, sid, semester, year) != 1) {
        printf("Khong tim thay phan cong nay trong bang teaches.\n");
        return;
    }

    if (sub == 2) {
        if (!confirm_yes_no("Ban co chac chan muon HUY phan cong nay? (Y/N): ")) {
            printf("Da giu nguyen du lieu.\n");
            return;
        }
        mysql_autocommit(conn, 0);
        const char *sql = "DELETE FROM teaches WHERE ID = ? AND course_id = ? AND sec_id = ? AND semester = ? AND year = ?";
        MYSQL_STMT *stmt = mysql_stmt_init(conn);
        if (!stmt || mysql_stmt_prepare(stmt, sql, (unsigned long)strlen(sql)) != 0) {
            if (stmt) mysql_stmt_close(stmt);
            mysql_rollback(conn);
            mysql_autocommit(conn, 1);
            return;
        }
        unsigned long l1 = (unsigned long)strlen(old_id), l2 = (unsigned long)strlen(cid), l3 = (unsigned long)strlen(sid), l4 = (unsigned long)strlen(semester);
        MYSQL_BIND p[5];
        memset(p, 0, sizeof(p));
        p[0].buffer_type = MYSQL_TYPE_STRING; p[0].buffer = old_id;   p[0].buffer_length = sizeof(old_id);   p[0].length = &l1;
        p[1].buffer_type = MYSQL_TYPE_STRING; p[1].buffer = cid;      p[1].buffer_length = sizeof(cid);      p[1].length = &l2;
        p[2].buffer_type = MYSQL_TYPE_STRING; p[2].buffer = sid;      p[2].buffer_length = sizeof(sid);      p[2].length = &l3;
        p[3].buffer_type = MYSQL_TYPE_STRING; p[3].buffer = semester; p[3].buffer_length = sizeof(semester); p[3].length = &l4;
        p[4].buffer_type = MYSQL_TYPE_LONG;   p[4].buffer = &year;

        if (mysql_stmt_bind_param(stmt, p) == 0 && mysql_stmt_execute(stmt) == 0 &&
            mysql_stmt_affected_rows(stmt) == 1 &&
            db_insert_assignment_log(conn, cid, sid, semester, year, old_id, NULL, "REMOVE", "Huy phan cong") == 1) {
            mysql_commit(conn);
            printf("THANH CONG: Da huy phan cong (%llu dong) va ghi log.\n", (unsigned long long)mysql_stmt_affected_rows(stmt));
        } else {
            mysql_rollback(conn);
            printf("Loi huy phan cong (da rollback): %s\n", mysql_stmt_error(stmt));
        }
        mysql_stmt_close(stmt);
        mysql_autocommit(conn, 1);
        return;
    }

    /* sub == 1: Doi giang vien co kiem tra trung gio & transaction */
    read_line("Nhap ID giang vien MOI: ", new_id, sizeof(new_id));
    if (strcmp(old_id, new_id) == 0) {
        printf("ID giang vien moi phai khac giang vien hien tai.\n");
        return;
    }
    char new_name[64], new_dept[64];
    if (db_instructor_exists(conn, new_id, new_name, sizeof(new_name), new_dept, sizeof(new_dept)) != 1) {
        printf("Khong tim thay giang vien moi ID='%s'.\n", new_id);
        return;
    }

    char title[100], c_dept[64], slot[32];
    int credits = 0;
    if (db_get_section_info(conn, cid, sid, semester, year, title, sizeof(title), c_dept, sizeof(c_dept), &credits, slot, sizeof(slot)) != 1) {
        printf("Khong lay duoc thong tin lop hoc phan.\n");
        return;
    }

    int exists = db_teaches_exists(conn, new_id, cid, sid, semester, year);
    if (exists < 0) { printf("Loi kiem tra phan cong: %s\n", mysql_error(conn)); return; }
    if (exists == 1) {
        printf("TU CHOI: Giang vien %s da duoc phan cong lop nay truoc do.\n", new_name);
        return;
    }

    AssignCheck chk;
    int r_chk = db_check_assignment(conn, new_id, semester, year, slot, credits, &chk);
    if (r_chk < 0) { printf("Loi kiem tra lich/dinh muc, khong thay doi.\n"); return; }
    if (r_chk == 0) {
        printf("TU CHOI: GV moi bi trung lich khung gio '%s' voi lop %s-%s!\n",
               slot, chk.clash_course, chk.clash_sec);
        return;
    }

    int approved_over = 0;
    if (chk.over_quota) {
        printf("CANH BAO: GV moi se vuot dinh muc! Hien tai %d/%d lop, %d/%d TC (them %d TC).\n",
               chk.cur_sections, chk.max_sections, chk.cur_credits, chk.max_credits, credits);
        approved_over = 1;
    }
    if (!confirm_yes_no("Ban co chac chan muon DOI giang vien? (Y/N): ")) {
        printf("Da giu nguyen du lieu.\n");
        return;
    }

    /* Khoa giang vien moi roi kiem tra lai trong cung giao dich voi UPDATE */
    mysql_autocommit(conn, 0);
    if (db_lock_instructor(conn, new_id) != 1 ||
        db_check_assignment(conn, new_id, semester, year, slot, credits, &chk) != 1 ||
        (chk.over_quota && !approved_over)) {
        printf("Du lieu vua thay doi hoac loi kiem tra, khong thay doi. Hay thu lai.\n");
        mysql_rollback(conn);
        mysql_autocommit(conn, 1);
        return;
    }

    const char *sql = "UPDATE teaches SET ID = ? WHERE ID = ? AND course_id = ? AND sec_id = ? AND semester = ? AND year = ?";
    MYSQL_STMT *stmt = mysql_stmt_init(conn);
    if (!stmt || mysql_stmt_prepare(stmt, sql, (unsigned long)strlen(sql)) != 0) {
        if (stmt) mysql_stmt_close(stmt);
        mysql_rollback(conn);
        mysql_autocommit(conn, 1);
        return;
    }

    unsigned long l0 = (unsigned long)strlen(new_id), l1 = (unsigned long)strlen(old_id), l2 = (unsigned long)strlen(cid), l3 = (unsigned long)strlen(sid), l4 = (unsigned long)strlen(semester);
    MYSQL_BIND p[6];
    memset(p, 0, sizeof(p));
    p[0].buffer_type = MYSQL_TYPE_STRING; p[0].buffer = new_id;   p[0].buffer_length = sizeof(new_id);   p[0].length = &l0;
    p[1].buffer_type = MYSQL_TYPE_STRING; p[1].buffer = old_id;   p[1].buffer_length = sizeof(old_id);   p[1].length = &l1;
    p[2].buffer_type = MYSQL_TYPE_STRING; p[2].buffer = cid;      p[2].buffer_length = sizeof(cid);      p[2].length = &l2;
    p[3].buffer_type = MYSQL_TYPE_STRING; p[3].buffer = sid;      p[3].buffer_length = sizeof(sid);      p[3].length = &l3;
    p[4].buffer_type = MYSQL_TYPE_STRING; p[4].buffer = semester; p[4].buffer_length = sizeof(semester); p[4].length = &l4;
    p[5].buffer_type = MYSQL_TYPE_LONG;   p[5].buffer = &year;

    if (mysql_stmt_bind_param(stmt, p) == 0 && mysql_stmt_execute(stmt) == 0 &&
        mysql_stmt_affected_rows(stmt) == 1 &&
        db_insert_assignment_log(conn, cid, sid, semester, year, old_id, new_id, "REPLACE", "Doi giang vien") == 1) {
        mysql_commit(conn);
        printf("THANH CONG: Da doi sang GV %s (%s) va ghi log.\n", new_name, new_id);
    } else {
        mysql_rollback(conn);
        printf("Loi cap nhat (da rollback): %s\n", mysql_stmt_error(stmt));
    }

    mysql_stmt_close(stmt);
    mysql_autocommit(conn, 1);
}
