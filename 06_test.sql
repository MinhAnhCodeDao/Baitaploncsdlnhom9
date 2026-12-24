USE university_large;

-- 1. Kiem tra so luong ban ghi cac bang chinh sau khi tai tao CSDL
SELECT 'department' AS tbl, COUNT(*) AS rows_cnt FROM department
UNION ALL SELECT 'instructor', COUNT(*) FROM instructor
UNION ALL SELECT 'course', COUNT(*) FROM course
UNION ALL SELECT 'classroom', COUNT(*) FROM classroom
UNION ALL SELECT 'time_slot', COUNT(*) FROM time_slot
UNION ALL SELECT 'section', COUNT(*) FROM section
UNION ALL SELECT 'teaches', COUNT(*) FROM teaches
UNION ALL SELECT 'teaching_quota', COUNT(*) FROM teaching_quota;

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

-- 4. Kiem tra doi chieu: so lop chua co giang vien (thay semester/year theo ket qua muc 2)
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
