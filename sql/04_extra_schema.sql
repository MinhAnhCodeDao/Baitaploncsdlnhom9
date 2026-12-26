-- Khong ghi cung USE <ten_db>; de co the chay tren bat ky schema nao (vi du university_btl_nhom09).
-- Khi chay bang CLI: mysql -u root -p university_btl_nhom09 < sql\04_extra_schema.sql

-- 1. Bang dinh muc giang day (don vi tinh: TREN MOI CAP (semester, year))
-- Luu y: bang nay chi luu han muc; viec kiem tra/canh bao vuot han muc duoc thuc thi
-- trong ung dung C (Menu 2 - menu2_phan_cong_gv.c) de hien thi thong bao linh hoat cho nguoi dung.
CREATE TABLE IF NOT EXISTS teaching_quota (
    ID VARCHAR(5) NOT NULL,
    max_sections INT NOT NULL DEFAULT 3,
    max_credits INT NOT NULL DEFAULT 9,
    note VARCHAR(255) DEFAULT NULL,
    PRIMARY KEY (ID),
    CONSTRAINT fk_quota_instructor
        FOREIGN KEY (ID) REFERENCES instructor(ID)
        ON DELETE CASCADE ON UPDATE CASCADE,
    CONSTRAINT chk_max_sections CHECK (max_sections >= 1),
    CONSTRAINT chk_max_credits CHECK (max_credits >= 1)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_unicode_ci;

-- 2. Bang lich su phan cong giang day (phuc vu transaction: thay nguoi day va ghi log)
-- Khong dat FK cung sang section de bao toan lich su ngay ca khi lop hoc phan thay doi.
-- Dung ON DELETE SET NULL cho old_instructor_id/new_instructor_id de khong mat lich su khi xoa GV.
CREATE TABLE IF NOT EXISTS teaching_assignment_log (
    log_id INT NOT NULL AUTO_INCREMENT,
    course_id VARCHAR(8) NOT NULL,
    sec_id VARCHAR(8) NOT NULL,
    semester VARCHAR(6) NOT NULL,
    year NUMERIC(4,0) NOT NULL,
    old_instructor_id VARCHAR(5) DEFAULT NULL,
    new_instructor_id VARCHAR(5) DEFAULT NULL,
    action_type VARCHAR(16) NOT NULL,
    changed_at DATETIME NOT NULL DEFAULT CURRENT_TIMESTAMP,
    note VARCHAR(255) DEFAULT NULL,
    PRIMARY KEY (log_id),
    CONSTRAINT fk_log_old_instructor
        FOREIGN KEY (old_instructor_id) REFERENCES instructor(ID)
        ON DELETE SET NULL ON UPDATE CASCADE,
    CONSTRAINT fk_log_new_instructor
        FOREIGN KEY (new_instructor_id) REFERENCES instructor(ID)
        ON DELETE SET NULL ON UPDATE CASCADE,
    CONSTRAINT chk_log_action_type
        CHECK (action_type IN ('ASSIGN', 'REPLACE', 'REMOVE'))
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_unicode_ci;
