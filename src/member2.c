#include "member2.h"
#include "db.h"
#include "ui.h"
#include <stdio.h>
#include <string.h>
#include <stdbool.h>

/* Menu 3: Xem lich giang day chi tiet cua giang vien */
void task3_instructor_schedule(MYSQL *conn) {
    char keyword[64], semester[20];
    int year = 0;

    printf("\n=== MENU 3: LICH GIANG DAY CUA GIANG VIEN ===\n");
    read_line("Nhap ID hoac mot phan ten giang vien: ", keyword, sizeof(keyword));
    if (keyword[0] == '\0') { printf("Tu khoa khong duoc de trong.\n"); return; }
    read_line("Loc hoc ky (Enter = tat ca): ", semester, sizeof(semester));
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
        "ORDER BY t.year DESC, t.semester, ts.day, ts.start_hr, ts.start_min";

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
        printf("%-7s %-16.16s %-7s %4d %-9s %-4s %-22.22s %-10.10s %-5s %-3s %s-%s\n",
               id, name, sem, yr, cid, sid, title, bldg, room, day, t_start, t_end);
    }

    if (count == 0) printf("Khong tim thay lich giang day phu hop.\n");
    else printf("\n=> Tong cong: %d buoi hoc.\n", count);

    mysql_stmt_free_result(stmt);
    mysql_stmt_close(stmt);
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
    read_line("Nhap hoc ky (Fall/Spring/Summer/Winter): ", semester, sizeof(semester));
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

    char clash_c[32], clash_s[32];
    enum ScheduleStatus status = db_check_schedule(conn, new_id, semester, year, slot, clash_c, sizeof(clash_c), clash_s, sizeof(clash_s));
    if (status == SCHEDULE_ERROR) {
        printf("Loi kiem tra lich day. Da dung thao tac.\n");
        return;
    }
    if (status == SCHEDULE_CONFLICT) {
        printf("TU CHOI: GV moi bi trung lich khung gio '%s' voi lop %s-%s!\n", slot, clash_c, clash_s);
        return;
    }
    if (status == SCHEDULE_UNKNOWN) {
        printf("CANH BAO: Thieu du lieu time_slot, chua the kiem tra day du lich day cua GV.\n");
    }

    mysql_autocommit(conn, 0);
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
