#include <stdio.h>
#include <mysql.h>
#include "db.h"
#include "ui.h"
#include "member1.h"
#include "member2.h"
#include "member3.h"
#include "member4.h"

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
    const char *cnf_path = (argc >= 2) ? argv[1] : ".\\db.cnf";

    MYSQL *conn = connect_db(cnf_path);
    if (!conn) {
        printf("\nKhong the khoi dong chuong trinh do loi ket noi CSDL.\n");
        pause_screen();
        return 1;
    }

    int choice = -1;
    while (1) {
        print_menu();
        if (!read_int_range("Chon chuc nang (0-8): ", 0, 8, &choice)) {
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
