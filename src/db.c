#include "app.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include <stdbool.h>

static void trim_ws(char *s) {
    char *start = s;
    while (*start && isspace((unsigned char)*start)) start++;
    if (start != s) memmove(s, start, strlen(start) + 1);
    size_t len = strlen(s);
    while (len > 0 && isspace((unsigned char)s[len - 1])) s[--len] = '\0';
}

static int read_db_name_from_cnf(const char *cnf_path, char *out_db, size_t out_size) {
    FILE *fp = fopen(cnf_path, "r");
    if (!fp) return 0;
    char line[256];
    int found = 0;
    while (fgets(line, sizeof(line), fp) != NULL) {
        trim_ws(line);
        if (line[0] == '\0' || line[0] == '#' || line[0] == ';') continue;
        if (strncmp(line, "database=", 9) == 0) {
            char *val = line + 9;
            trim_ws(val);
            if (val[0] != '\0') {
                strncpy(out_db, val, out_size - 1);
                out_db[out_size - 1] = '\0';
                found = 1;
                break;
            }
        }
    }
    fclose(fp);
    return found;
}

MYSQL *connect_db(const char *cnf_path) {
    char db_name[128] = {0};
    FILE *check = fopen(cnf_path, "r");
    if (!check) {
        printf("LOI: Khong tim thay file cau hinh '%s'.\n", cnf_path);
        printf("Hay sao chep 'db.cnf.example' thanh 'db.cnf' va dien mat khau MySQL.\n");
        return NULL;
    }
    fclose(check);

    if (!read_db_name_from_cnf(cnf_path, db_name, sizeof(db_name))) {
        printf("LOI: Thieu dong 'database=<ten_csdl>' trong '%s'.\n", cnf_path);
        return NULL;
    }

    MYSQL *conn = mysql_init(NULL);
    if (!conn) {
        printf("LOI: Khong the khoi tao MYSQL.\n");
        return NULL;
    }

    /* Tren Windows, ten file khong kem thu muc se khong duoc tim o thu muc hien tai,
       nen them "./" de libmysql doc dung file. */
    char opt_path[1024];
    snprintf(opt_path, sizeof(opt_path), "%s%s",
             (strchr(cnf_path, '/') || strchr(cnf_path, '\\') || strchr(cnf_path, ':')) ? "" : "./",
             cnf_path);
    mysql_options(conn, MYSQL_READ_DEFAULT_FILE, opt_path);
    mysql_options(conn, MYSQL_READ_DEFAULT_GROUP, "client");

    if (!mysql_real_connect(conn, NULL, NULL, NULL, db_name, 0, NULL, 0)) {
        printf("LOI KET NOI MYSQL: %s\n", mysql_error(conn));
        mysql_close(conn);
        return NULL;
    }

    mysql_set_character_set(conn, "utf8mb4");
    printf("Da ket noi thanh cong toi CSDL '%s'.\n", db_name);
    return conn;
}

int db_instructor_exists(MYSQL *conn, const char *instructor_id,
                         char *out_name, size_t name_sz,
                         char *out_dept, size_t dept_sz) {
    const char *sql = "SELECT name, COALESCE(dept_name, '') FROM instructor WHERE ID = ?";
    MYSQL_STMT *stmt = mysql_stmt_init(conn);
    if (!stmt || mysql_stmt_prepare(stmt, sql, (unsigned long)strlen(sql)) != 0) {
        if (stmt) mysql_stmt_close(stmt);
        return -1;
    }

    unsigned long id_len = (unsigned long)strlen(instructor_id);
    MYSQL_BIND p[1];
    memset(p, 0, sizeof(p));
    p[0].buffer_type = MYSQL_TYPE_STRING;
    p[0].buffer = (void *)instructor_id;
    p[0].buffer_length = id_len;
    p[0].length = &id_len;

    if (mysql_stmt_bind_param(stmt, p) != 0 || mysql_stmt_execute(stmt) != 0) {
        mysql_stmt_close(stmt);
        return -1;
    }

    char name[64] = {0}, dept[64] = {0};
    unsigned long n_len = 0, d_len = 0;
    bool is_null[2] = {0};
    MYSQL_BIND r[2];
    memset(r, 0, sizeof(r));
    r[0].buffer_type = MYSQL_TYPE_STRING; r[0].buffer = name; r[0].buffer_length = sizeof(name); r[0].length = &n_len; r[0].is_null = &is_null[0];
    r[1].buffer_type = MYSQL_TYPE_STRING; r[1].buffer = dept; r[1].buffer_length = sizeof(dept); r[1].length = &d_len; r[1].is_null = &is_null[1];

    if (mysql_stmt_bind_result(stmt, r) != 0 || mysql_stmt_store_result(stmt) != 0) {
        mysql_stmt_close(stmt);
        return -1;
    }

    int found = (mysql_stmt_fetch(stmt) == 0) ? 1 : 0;
    if (found) {
        if (out_name && name_sz > 0) { strncpy(out_name, name, name_sz - 1); out_name[name_sz - 1] = '\0'; }
        if (out_dept && dept_sz > 0) { strncpy(out_dept, dept, dept_sz - 1); out_dept[dept_sz - 1] = '\0'; }
    }

    mysql_stmt_free_result(stmt);
    mysql_stmt_close(stmt);
    return found;
}

int db_get_section_info(MYSQL *conn,
                        const char *course_id, const char *sec_id,
                        const char *semester, int year,
                        char *out_title, size_t title_sz,
                        char *out_dept, size_t dept_sz,
                        int *out_credits,
                        char *out_slot, size_t slot_sz) {
    const char *sql =
        "SELECT COALESCE(c.title, ''), COALESCE(c.dept_name, ''), "
        "       COALESCE(c.credits, 0), COALESCE(s.time_slot_id, '') "
        "FROM section s "
        "JOIN course c ON s.course_id = c.course_id "
        "WHERE s.course_id = ? AND s.sec_id = ? AND s.semester = ? AND s.year = ?";
    MYSQL_STMT *stmt = mysql_stmt_init(conn);
    if (!stmt || mysql_stmt_prepare(stmt, sql, (unsigned long)strlen(sql)) != 0) {
        if (stmt) mysql_stmt_close(stmt);
        return -1;
    }

    unsigned long l_cid = (unsigned long)strlen(course_id);
    unsigned long l_sid = (unsigned long)strlen(sec_id);
    unsigned long l_sem = (unsigned long)strlen(semester);
    int yr = year;

    MYSQL_BIND p[4];
    memset(p, 0, sizeof(p));
    p[0].buffer_type = MYSQL_TYPE_STRING; p[0].buffer = (void *)course_id; p[0].buffer_length = l_cid; p[0].length = &l_cid;
    p[1].buffer_type = MYSQL_TYPE_STRING; p[1].buffer = (void *)sec_id;    p[1].buffer_length = l_sid; p[1].length = &l_sid;
    p[2].buffer_type = MYSQL_TYPE_STRING; p[2].buffer = (void *)semester;  p[2].buffer_length = l_sem; p[2].length = &l_sem;
    p[3].buffer_type = MYSQL_TYPE_LONG;   p[3].buffer = &yr;

    if (mysql_stmt_bind_param(stmt, p) != 0 || mysql_stmt_execute(stmt) != 0) {
        mysql_stmt_close(stmt);
        return -1;
    }

    char title[100] = {0}, dept[64] = {0}, slot[32] = {0};
    int credits = 0;
    unsigned long rl[4] = {0};
    bool is_null[4] = {0};
    MYSQL_BIND r[4];
    memset(r, 0, sizeof(r));
    r[0].buffer_type = MYSQL_TYPE_STRING; r[0].buffer = title;   r[0].buffer_length = sizeof(title); r[0].length = &rl[0]; r[0].is_null = &is_null[0];
    r[1].buffer_type = MYSQL_TYPE_STRING; r[1].buffer = dept;    r[1].buffer_length = sizeof(dept);  r[1].length = &rl[1]; r[1].is_null = &is_null[1];
    r[2].buffer_type = MYSQL_TYPE_LONG;   r[2].buffer = &credits;                                                         r[2].is_null = &is_null[2];
    r[3].buffer_type = MYSQL_TYPE_STRING; r[3].buffer = slot;    r[3].buffer_length = sizeof(slot);  r[3].length = &rl[3]; r[3].is_null = &is_null[3];

    if (mysql_stmt_bind_result(stmt, r) != 0 || mysql_stmt_store_result(stmt) != 0) {
        mysql_stmt_close(stmt);
        return -1;
    }

    int found = (mysql_stmt_fetch(stmt) == 0) ? 1 : 0;
    if (found) {
        if (out_title && title_sz > 0) { strncpy(out_title, title, title_sz - 1); out_title[title_sz - 1] = '\0'; }
        if (out_dept && dept_sz > 0)   { strncpy(out_dept, dept, dept_sz - 1);   out_dept[dept_sz - 1] = '\0'; }
        if (out_credits) *out_credits = credits;
        if (out_slot && slot_sz > 0)   { strncpy(out_slot, slot, slot_sz - 1);   out_slot[slot_sz - 1] = '\0'; }
    }

    mysql_stmt_free_result(stmt);
    mysql_stmt_close(stmt);
    return found;
}

int db_has_time_conflict(MYSQL *conn,
                         const char *instructor_id,
                         const char *semester, int year,
                         const char *time_slot_id,
                         char *out_course, size_t c_sz,
                         char *out_sec, size_t s_sz) {
    if (!time_slot_id || time_slot_id[0] == '\0') return 0;

    const char *sql =
        "SELECT t.course_id, t.sec_id "
        "FROM teaches t "
        "JOIN section s ON t.course_id = s.course_id AND t.sec_id = s.sec_id "
        "              AND t.semester = s.semester AND t.year = s.year "
        "WHERE t.ID = ? AND t.semester = ? AND t.year = ? "
        "  AND (s.time_slot_id = ? OR EXISTS ( "
        "        SELECT 1 FROM time_slot a "
        "        JOIN time_slot b ON a.day = b.day "
        "         AND a.start_hr * 60 + a.start_min < b.end_hr * 60 + b.end_min "
        "         AND b.start_hr * 60 + b.start_min < a.end_hr * 60 + a.end_min "
        "        WHERE a.time_slot_id = s.time_slot_id AND b.time_slot_id = ?)) "
        "LIMIT 1";
    MYSQL_STMT *stmt = mysql_stmt_init(conn);
    if (!stmt || mysql_stmt_prepare(stmt, sql, (unsigned long)strlen(sql)) != 0) {
        if (stmt) mysql_stmt_close(stmt);
        return -1;
    }

    unsigned long l_id = (unsigned long)strlen(instructor_id);
    unsigned long l_sem = (unsigned long)strlen(semester);
    unsigned long l_slot = (unsigned long)strlen(time_slot_id);
    int yr = year;

    MYSQL_BIND p[5];
    memset(p, 0, sizeof(p));
    p[0].buffer_type = MYSQL_TYPE_STRING; p[0].buffer = (void *)instructor_id; p[0].buffer_length = l_id;   p[0].length = &l_id;
    p[1].buffer_type = MYSQL_TYPE_STRING; p[1].buffer = (void *)semester;      p[1].buffer_length = l_sem;  p[1].length = &l_sem;
    p[2].buffer_type = MYSQL_TYPE_LONG;   p[2].buffer = &yr;
    p[3].buffer_type = MYSQL_TYPE_STRING; p[3].buffer = (void *)time_slot_id;  p[3].buffer_length = l_slot; p[3].length = &l_slot;
    p[4] = p[3];

    if (mysql_stmt_bind_param(stmt, p) != 0 || mysql_stmt_execute(stmt) != 0) {
        mysql_stmt_close(stmt);
        return -1;
    }

    char cid[32] = {0}, sid[32] = {0};
    unsigned long rl[2] = {0};
    bool is_null[2] = {0};
    MYSQL_BIND r[2];
    memset(r, 0, sizeof(r));
    r[0].buffer_type = MYSQL_TYPE_STRING; r[0].buffer = cid; r[0].buffer_length = sizeof(cid); r[0].length = &rl[0]; r[0].is_null = &is_null[0];
    r[1].buffer_type = MYSQL_TYPE_STRING; r[1].buffer = sid; r[1].buffer_length = sizeof(sid); r[1].length = &rl[1]; r[1].is_null = &is_null[1];

    if (mysql_stmt_bind_result(stmt, r) != 0 || mysql_stmt_store_result(stmt) != 0) {
        mysql_stmt_close(stmt);
        return -1;
    }

    int conflict = (mysql_stmt_fetch(stmt) == 0) ? 1 : 0;
    if (conflict) {
        if (out_course && c_sz > 0) { strncpy(out_course, cid, c_sz - 1); out_course[c_sz - 1] = '\0'; }
        if (out_sec && s_sz > 0)    { strncpy(out_sec, sid, s_sz - 1);    out_sec[s_sz - 1] = '\0'; }
    }

    mysql_stmt_free_result(stmt);
    mysql_stmt_close(stmt);
    return conflict;
}

int db_teaches_exists(MYSQL *conn,
                      const char *instructor_id,
                      const char *course_id, const char *sec_id,
                      const char *semester, int year) {
    const char *sql =
        "SELECT 1 FROM teaches "
        "WHERE ID = ? AND course_id = ? AND sec_id = ? AND semester = ? AND year = ? LIMIT 1";
    MYSQL_STMT *stmt = mysql_stmt_init(conn);
    if (!stmt || mysql_stmt_prepare(stmt, sql, (unsigned long)strlen(sql)) != 0) {
        if (stmt) mysql_stmt_close(stmt);
        return -1;
    }

    unsigned long l_id = (unsigned long)strlen(instructor_id);
    unsigned long l_cid = (unsigned long)strlen(course_id);
    unsigned long l_sid = (unsigned long)strlen(sec_id);
    unsigned long l_sem = (unsigned long)strlen(semester);
    int yr = year;

    MYSQL_BIND p[5];
    memset(p, 0, sizeof(p));
    p[0].buffer_type = MYSQL_TYPE_STRING; p[0].buffer = (void *)instructor_id; p[0].buffer_length = l_id;  p[0].length = &l_id;
    p[1].buffer_type = MYSQL_TYPE_STRING; p[1].buffer = (void *)course_id;     p[1].buffer_length = l_cid; p[1].length = &l_cid;
    p[2].buffer_type = MYSQL_TYPE_STRING; p[2].buffer = (void *)sec_id;        p[2].buffer_length = l_sid; p[2].length = &l_sid;
    p[3].buffer_type = MYSQL_TYPE_STRING; p[3].buffer = (void *)semester;      p[3].buffer_length = l_sem; p[3].length = &l_sem;
    p[4].buffer_type = MYSQL_TYPE_LONG;   p[4].buffer = &yr;

    if (mysql_stmt_bind_param(stmt, p) != 0 || mysql_stmt_execute(stmt) != 0 || mysql_stmt_store_result(stmt) != 0) {
        mysql_stmt_close(stmt);
        return -1;
    }

    int exists = (mysql_stmt_num_rows(stmt) > 0) ? 1 : 0;
    mysql_stmt_free_result(stmt);
    mysql_stmt_close(stmt);
    return exists;
}

int db_get_instructor_load_and_quota(MYSQL *conn,
                                     const char *instructor_id,
                                     const char *semester, int year,
                                     int *out_sections, int *out_credits,
                                     int *out_max_sections, int *out_max_credits) {
    const char *sql =
        "SELECT COUNT(t.course_id), COALESCE(SUM(c.credits), 0), "
        "       COALESCE(q.max_sections, 3), COALESCE(q.max_credits, 9) "
        "FROM instructor i "
        "LEFT JOIN teaches t ON i.ID = t.ID AND t.semester = ? AND t.year = ? "
        "LEFT JOIN course c ON t.course_id = c.course_id "
        "LEFT JOIN teaching_quota q ON i.ID = q.ID "
        "WHERE i.ID = ? "
        "GROUP BY i.ID, q.max_sections, q.max_credits";
    MYSQL_STMT *stmt = mysql_stmt_init(conn);
    if (!stmt || mysql_stmt_prepare(stmt, sql, (unsigned long)strlen(sql)) != 0) {
        if (stmt) mysql_stmt_close(stmt);
        return -1;
    }

    unsigned long l_sem = (unsigned long)strlen(semester);
    unsigned long l_id = (unsigned long)strlen(instructor_id);
    int yr = year;

    MYSQL_BIND p[3];
    memset(p, 0, sizeof(p));
    p[0].buffer_type = MYSQL_TYPE_STRING; p[0].buffer = (void *)semester;      p[0].buffer_length = l_sem; p[0].length = &l_sem;
    p[1].buffer_type = MYSQL_TYPE_LONG;   p[1].buffer = &yr;
    p[2].buffer_type = MYSQL_TYPE_STRING; p[2].buffer = (void *)instructor_id; p[2].buffer_length = l_id;  p[2].length = &l_id;

    if (mysql_stmt_bind_param(stmt, p) != 0 || mysql_stmt_execute(stmt) != 0) {
        mysql_stmt_close(stmt);
        return -1;
    }

    long long cnt_sec = 0;
    double sum_cred = 0.0;
    int max_sec = 3, max_cred = 9;
    bool is_null[4] = {0};

    MYSQL_BIND r[4];
    memset(r, 0, sizeof(r));
    r[0].buffer_type = MYSQL_TYPE_LONGLONG; r[0].buffer = &cnt_sec;  r[0].is_null = &is_null[0];
    r[1].buffer_type = MYSQL_TYPE_DOUBLE;   r[1].buffer = &sum_cred; r[1].is_null = &is_null[1];
    r[2].buffer_type = MYSQL_TYPE_LONG;     r[2].buffer = &max_sec;  r[2].is_null = &is_null[2];
    r[3].buffer_type = MYSQL_TYPE_LONG;     r[3].buffer = &max_cred; r[3].is_null = &is_null[3];

    if (mysql_stmt_bind_result(stmt, r) != 0 || mysql_stmt_store_result(stmt) != 0) {
        mysql_stmt_close(stmt);
        return -1;
    }

    int ok = (mysql_stmt_fetch(stmt) == 0) ? 1 : -1;
    if (ok == 1) {
        if (out_sections)     *out_sections = (int)cnt_sec;
        if (out_credits)      *out_credits = (int)(sum_cred + 0.5);
        if (out_max_sections) *out_max_sections = max_sec;
        if (out_max_credits)  *out_max_credits = max_cred;
    }

    mysql_stmt_free_result(stmt);
    mysql_stmt_close(stmt);
    return ok;
}

/* Chay mot SELECT co 1 tham so chuoi. 1: co dong, 0: khong, -1: loi. */
static int row_exists(MYSQL *conn, const char *sql, const char *value) {
    MYSQL_STMT *stmt = mysql_stmt_init(conn);
    if (!stmt || mysql_stmt_prepare(stmt, sql, (unsigned long)strlen(sql)) != 0) {
        if (stmt) mysql_stmt_close(stmt);
        return -1;
    }
    unsigned long len = (unsigned long)strlen(value);
    MYSQL_BIND p[1];
    memset(p, 0, sizeof(p));
    p[0].buffer_type = MYSQL_TYPE_STRING;
    p[0].buffer = (void *)value;
    p[0].buffer_length = len;
    p[0].length = &len;
    if (mysql_stmt_bind_param(stmt, p) != 0 || mysql_stmt_execute(stmt) != 0 ||
        mysql_stmt_store_result(stmt) != 0) {
        mysql_stmt_close(stmt);
        return -1;
    }
    int found = (mysql_stmt_num_rows(stmt) > 0) ? 1 : 0;
    mysql_stmt_free_result(stmt);
    mysql_stmt_close(stmt);
    return found;
}

int db_department_exists(MYSQL *conn, const char *dept_name) {
    return row_exists(conn, "SELECT 1 FROM department WHERE dept_name = ?", dept_name);
}

int db_lock_instructor(MYSQL *conn, const char *instructor_id) {
    return row_exists(conn, "SELECT ID FROM instructor WHERE ID = ? FOR UPDATE", instructor_id);
}

int db_check_assignment(MYSQL *conn, const char *instructor_id,
                        const char *semester, int year,
                        const char *time_slot_id, int credits, AssignCheck *out) {
    memset(out, 0, sizeof(*out));
    int clash = db_has_time_conflict(conn, instructor_id, semester, year, time_slot_id,
                                     out->clash_course, sizeof(out->clash_course),
                                     out->clash_sec, sizeof(out->clash_sec));
    if (clash < 0) return -1;
    if (clash == 1) return 0;
    if (db_get_instructor_load_and_quota(conn, instructor_id, semester, year,
                                         &out->cur_sections, &out->cur_credits,
                                         &out->max_sections, &out->max_credits) != 1) return -1;
    out->over_quota = out->cur_sections + 1 > out->max_sections ||
                      out->cur_credits + credits > out->max_credits;
    return 1;
}

int db_insert_assignment_log(MYSQL *conn,
                             const char *course_id, const char *sec_id,
                             const char *semester, int year,
                             const char *old_instructor_id,
                             const char *new_instructor_id,
                             const char *action_type,
                             const char *note) {
    const char *sql =
        "INSERT INTO teaching_assignment_log "
        "(course_id, sec_id, semester, year, old_instructor_id, new_instructor_id, action_type, note) "
        "VALUES (?, ?, ?, ?, ?, ?, ?, ?)";
    MYSQL_STMT *stmt = mysql_stmt_init(conn);
    if (!stmt || mysql_stmt_prepare(stmt, sql, (unsigned long)strlen(sql)) != 0) {
        if (stmt) mysql_stmt_close(stmt);
        return -1;
    }

    unsigned long l_cid = (unsigned long)strlen(course_id);
    unsigned long l_sid = (unsigned long)strlen(sec_id);
    unsigned long l_sem = (unsigned long)strlen(semester);
    unsigned long l_act = (unsigned long)strlen(action_type);

    bool old_is_null = (!old_instructor_id || old_instructor_id[0] == '\0');
    bool new_is_null = (!new_instructor_id || new_instructor_id[0] == '\0');
    bool note_is_null = (!note || note[0] == '\0');

    unsigned long l_old = old_is_null ? 0 : (unsigned long)strlen(old_instructor_id);
    unsigned long l_new = new_is_null ? 0 : (unsigned long)strlen(new_instructor_id);
    unsigned long l_note = note_is_null ? 0 : (unsigned long)strlen(note);
    int yr = year;

    MYSQL_BIND p[8];
    memset(p, 0, sizeof(p));
    p[0].buffer_type = MYSQL_TYPE_STRING; p[0].buffer = (void *)course_id;   p[0].buffer_length = l_cid; p[0].length = &l_cid;
    p[1].buffer_type = MYSQL_TYPE_STRING; p[1].buffer = (void *)sec_id;      p[1].buffer_length = l_sid; p[1].length = &l_sid;
    p[2].buffer_type = MYSQL_TYPE_STRING; p[2].buffer = (void *)semester;    p[2].buffer_length = l_sem; p[2].length = &l_sem;
    p[3].buffer_type = MYSQL_TYPE_LONG;   p[3].buffer = &yr;

    p[4].buffer_type = MYSQL_TYPE_STRING; p[4].is_null = &old_is_null;
    p[4].buffer = old_is_null ? NULL : (void *)old_instructor_id;
    p[4].buffer_length = l_old; p[4].length = &l_old;

    p[5].buffer_type = MYSQL_TYPE_STRING; p[5].is_null = &new_is_null;
    p[5].buffer = new_is_null ? NULL : (void *)new_instructor_id;
    p[5].buffer_length = l_new; p[5].length = &l_new;

    p[6].buffer_type = MYSQL_TYPE_STRING; p[6].buffer = (void *)action_type; p[6].buffer_length = l_act; p[6].length = &l_act;

    p[7].buffer_type = MYSQL_TYPE_STRING; p[7].is_null = &note_is_null;
    p[7].buffer = note_is_null ? NULL : (void *)note;
    p[7].buffer_length = l_note; p[7].length = &l_note;

    int rc = (mysql_stmt_bind_param(stmt, p) == 0 && mysql_stmt_execute(stmt) == 0) ? 1 : -1;
    mysql_stmt_close(stmt);
    return rc;
}
