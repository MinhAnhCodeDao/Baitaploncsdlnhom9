#include "app.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <errno.h>
#include <ctype.h>

void read_line(const char *prompt, char *buffer, size_t size) {
    if (prompt) {
        printf("%s", prompt);
        fflush(stdout);
    }
    if (!fgets(buffer, (int)size, stdin)) {
        buffer[0] = '\0';
        return;
    }
    size_t len = strlen(buffer);
    if (len > 0 && buffer[len - 1] == '\n') {
        buffer[--len] = '\0';
        if (len > 0 && buffer[len - 1] == '\r') buffer[--len] = '\0';
    } else {
        int ch;
        while ((ch = getchar()) != '\n' && ch != EOF) {}
    }
}

int read_int(const char *prompt, int *out_value) {
    char buf[64];
    read_line(prompt, buf, sizeof(buf));
    if (buf[0] == '\0') return 0;

    char *endptr = NULL;
    errno = 0;
    long val = strtol(buf, &endptr, 10);
    if (errno != 0 || endptr == buf) return 0;
    while (*endptr && isspace((unsigned char)*endptr)) endptr++;
    if (*endptr != '\0') return 0;

    *out_value = (int)val;
    return 1;
}

int read_int_range(const char *prompt, int min_val, int max_val, int *out_value) {
    int val = 0;
    if (!read_int(prompt, &val)) return 0;
    if (val < min_val || val > max_val) return 0;
    *out_value = val;
    return 1;
}

int confirm_yes_no(const char *prompt) {
    char buf[16];
    read_line(prompt, buf, sizeof(buf));
    return (buf[0] == 'Y' || buf[0] == 'y');
}

static int same_ignore_case(const char *a, const char *b) {
    while (*a && *b) {
        if (tolower((unsigned char)*a) != tolower((unsigned char)*b)) return 0;
        a++;
        b++;
    }
    return *a == '\0' && *b == '\0';
}

int read_semester(const char *prompt, char *out, size_t size, int allow_empty) {
    static const char *names[] = {"Fall", "Spring", "Summer", "Winter"};
    read_line(prompt, out, size);
    if (out[0] == '\0' && allow_empty) return 1;
    for (int i = 0; i < 4; i++) {
        if (same_ignore_case(out, names[i])) {
            snprintf(out, size, "%s", names[i]);
            return 1;
        }
    }
    printf("Hoc ky khong hop le (chi nhan Fall/Spring/Summer/Winter).\n");
    return 0;
}

void pause_screen(void) {
    char dummy[8];
    read_line("\nNhan Enter de quay lai menu...", dummy, sizeof(dummy));
}

static void print_menu(void) {
    printf("\n==============================================\n");
    printf("   QUAN LY PHAN CONG GIANG VIEN (NHOM 9)\n");
    printf("==============================================\n");
    printf(" 1. [TV1] Lop hoc phan chua co giang vien\n");
    printf(" 2. [TV1] Phan cong giang vien vao lop\n");
    printf(" 3. [TV2] Xem lich giang day cua giang vien\n");
    printf(" 4. [TV2] Doi giang vien / Huy phan cong\n");
    printf(" 5. [TV3] Thong ke tai giang day & qua tai\n");
    printf(" 6. [TV3] Cap nhat dinh muc giang vien\n");
    printf(" 7. [TV4] Goi y giang vien phu hop cho lop\n");
    printf(" 8. [TV4] Thong ke tai giang day theo khoa\n");
    printf(" 0. Thoat chuong trinh\n");
    printf("----------------------------------------------\n");
}

int main(int argc, char *argv[]) {
    const char *cnf_path = (argc >= 2) ? argv[1] : "db.cnf";

    MYSQL *conn = connect_db(cnf_path);
    if (!conn) {
        printf("\nKhong the khoi dong chuong trinh do loi ket noi CSDL.\n");
        pause_screen();
        return 1;
    }

    int choice = -1;
    while (1) {
        if (feof(stdin) || ferror(stdin)) {
            printf("\nHet du lieu nhap, thoat chuong trinh.\n");
            mysql_close(conn);
            return 0;
        }
        print_menu();
        if (!read_int_range("Chon chuc nang (0-8): ", 0, 8, &choice)) {
            if (feof(stdin) || ferror(stdin)) continue;
            printf("Lua chon khong hop le! Vui long nhap so tu 0 den 8.\n");
            continue;
        }

        switch (choice) {
            case 1: task1_unassigned_sections(conn); break;
            case 2: task2_assign_instructor(conn); break;
            case 3: task3_instructor_schedule(conn); break;
            case 4: task4_update_or_delete_assignment(conn); break;
            case 5: task5_teaching_load_stats(conn); break;
            case 6: task6_update_quota(conn); break;
            case 7: task7_suggest_instructors(conn); break;
            case 8: task8_department_stats(conn); break;
            case 0:
                printf("Dang dong ket noi MySQL. Tam biet!\n");
                mysql_close(conn);
                return 0;
            default:
                printf("Lua chon khong hop le.\n");
                break;
        }
        pause_screen();
    }
}
