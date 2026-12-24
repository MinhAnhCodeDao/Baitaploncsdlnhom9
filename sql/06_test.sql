-- Khong ghi cung USE <ten_db>; de co the chay tren bat ky schema nao (vi du university_btl_nhom09).
-- Khi chay bang CLI: mysql -u root -p university_btl_nhom09 < sql\06_test.sql

-- 1. Kiem tra so luong ban ghi cac bang chinh sau khi tai tao CSDL
SELECT 'department' AS tbl, COUNT(*) AS rows_cnt FROM department
UNION ALL SELECT 'instructor', COUNT(*) FROM instructor
UNION ALL SELECT 'course', COUNT(*) FROM course
UNION ALL SELECT 'classroom', COUNT(*) FROM classroom
UNION ALL SELECT 'time_slot', COUNT(*) FROM time_slot
UNION ALL SELECT 'section', COUNT(*) FROM section
UNION ALL SELECT 'teaches', COUNT(*) FROM teaches
UNION ALL SELECT 'teaching_quota', COUNT(*) FROM teaching_quota
UNION ALL SELECT 'teaching_assignment_log', COUNT(*) FROM teaching_assignment_log;

-- 2. Tim hoc ky / nam co nhieu lop hoc phan nhat de chon lam du lieu demo chung
SELECT semester, year, COUNT(*) AS so_lop
FROM section
GROUP BY semester, year
ORDER BY so_lop DESC
LIMIT 5;

-- 3. Tim giang vien day nhieu lop nhat (dung de test dinh muc qua tai o Menu 5 & 6)
SELECT i.ID, i.name, i.dept_name, t.semester, t.year, COUNT(*) AS so_lop
FROM teaches t
JOIN instructor i ON t.ID = i.ID
GROUP BY i.ID, i.name, i.dept_name, t.semester, t.year
ORDER BY so_lop DESC
LIMIT 10;

-- 4. Kiem tra doi chieu: so lop chua co giang vien
SELECT s.course_id, s.sec_id, c.title, c.dept_name, s.time_slot_id
FROM section s
JOIN course c ON s.course_id = c.course_id
LEFT JOIN teaches t
       ON s.course_id = t.course_id
      AND s.sec_id = t.sec_id
      AND s.semester = t.semester
      AND s.year = t.year
WHERE t.ID IS NULL
LIMIT 20;

-- 5. Kiem tra lich su thay doi phan cong (sau khi test Menu 2 va Menu 4)
SELECT log_id, course_id, sec_id, semester, year,
       old_instructor_id, new_instructor_id, action_type, changed_at, note
FROM teaching_assignment_log
ORDER BY log_id DESC
LIMIT 10;
