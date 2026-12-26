-- Kiem tra du lieu va truy van Q01-Q08 (chi SELECT). Vi du: Fall 2006, lop 867-1, GV 74420.
USE university_btl_nhom09;

-- Du lieu nen: 2000 sinh vien, 200 hoc phan, 30000 dang ky, sinh vien 123
SELECT (SELECT COUNT(*) FROM student) AS students, (SELECT COUNT(*) FROM course) AS courses,
       (SELECT COUNT(*) FROM takes) AS registrations;
SELECT s.ID, s.name, s.dept_name, COUNT(t.course_id) AS takes_123
FROM student s LEFT JOIN takes t ON t.ID = s.ID WHERE s.ID = '123' GROUP BY s.ID, s.name, s.dept_name;

-- Q01: lop chua co giang vien
SELECT s.course_id, s.sec_id, c.title, c.dept_name
FROM section s JOIN course c USING (course_id)
LEFT JOIN teaches t USING (course_id, sec_id, semester, year)
WHERE s.semester = 'Fall' AND s.year = 2006 AND t.ID IS NULL;

-- Q02: kiem tra truoc khi phan cong (lop trung hoac chong gio voi slot H cua GV 36897, Fall 2009)
SELECT t.course_id, t.sec_id, s.time_slot_id
FROM teaches t JOIN section s USING (course_id, sec_id, semester, year)
WHERE t.ID = '36897' AND t.semester = 'Fall' AND t.year = 2009
  AND (s.time_slot_id = 'H' OR EXISTS (
       SELECT 1 FROM time_slot a JOIN time_slot b ON a.day = b.day
        AND a.start_hr*60+a.start_min < b.end_hr*60+b.end_min
        AND b.start_hr*60+b.start_min < a.end_hr*60+a.end_min
       WHERE a.time_slot_id = s.time_slot_id AND b.time_slot_id = 'H'));

-- Q03: lich giang day cua giang vien
SELECT t.course_id, t.sec_id, c.title, ts.day, ts.start_hr, ts.start_min
FROM teaches t JOIN section s USING (course_id, sec_id, semester, year)
JOIN course c USING (course_id)
LEFT JOIN time_slot ts ON ts.time_slot_id = s.time_slot_id
WHERE t.ID = '74420' AND t.semester = 'Fall' AND t.year = 2006
ORDER BY FIELD(ts.day, 'M','T','W','R','F'), ts.start_hr;

-- Q04: lich su doi / huy phan cong
SELECT log_id, course_id, sec_id, old_instructor_id, new_instructor_id, action_type, changed_at
FROM teaching_assignment_log ORDER BY log_id DESC LIMIT 10;

-- Q05: tai giang day va qua tai
SELECT i.ID, i.name, COUNT(t.course_id) AS so_lop, COALESCE(SUM(c.credits),0) AS so_tc,
       COALESCE(q.max_sections,3) AS dm_lop, COALESCE(q.max_credits,9) AS dm_tc
FROM instructor i
LEFT JOIN teaches t ON t.ID = i.ID AND t.semester = 'Fall' AND t.year = 2006
LEFT JOIN course c ON c.course_id = t.course_id
LEFT JOIN teaching_quota q ON q.ID = i.ID
GROUP BY i.ID, i.name, q.max_sections, q.max_credits
ORDER BY so_tc DESC, so_lop DESC, i.ID LIMIT 10;

-- Q06: dinh muc cua giang vien
SELECT * FROM teaching_quota WHERE ID = '74420';

-- Q07: goi y giang vien (khong trung/chong gio voi slot E, con dinh muc cho 3 TC, uu tien khoa History)
SELECT i.ID, i.name, i.dept_name, COUNT(t.course_id) AS so_lop
FROM instructor i
LEFT JOIN teaches t ON t.ID = i.ID AND t.semester = 'Fall' AND t.year = 2006
LEFT JOIN course c ON c.course_id = t.course_id
LEFT JOIN teaching_quota q ON q.ID = i.ID
WHERE NOT EXISTS (
  SELECT 1 FROM teaches tb JOIN section s USING (course_id, sec_id, semester, year)
  WHERE tb.ID = i.ID AND tb.semester = 'Fall' AND tb.year = 2006
    AND (s.time_slot_id = 'E' OR EXISTS (
         SELECT 1 FROM time_slot a JOIN time_slot b ON a.day = b.day
          AND a.start_hr*60+a.start_min < b.end_hr*60+b.end_min
          AND b.start_hr*60+b.start_min < a.end_hr*60+a.end_min
         WHERE a.time_slot_id = s.time_slot_id AND b.time_slot_id = 'E')))
GROUP BY i.ID, i.name, i.dept_name, q.max_sections, q.max_credits
HAVING COUNT(t.course_id) + 1 <= COALESCE(q.max_sections,3)
   AND COALESCE(SUM(c.credits),0) + 3 <= COALESCE(q.max_credits,9)
ORDER BY (i.dept_name <> 'History'), so_lop, i.ID LIMIT 10;

-- Q08: thong ke theo khoa
SELECT c.dept_name, COUNT(*) AS lop_mo, SUM(x.da_pc) AS da_pc,
       COUNT(*) - SUM(x.da_pc) AS chua_pc, SUM(x.da_pc * c.credits) AS tong_tc
FROM (SELECT course_id, (course_id, sec_id, semester, year) IN
             (SELECT course_id, sec_id, semester, year FROM teaches) AS da_pc
      FROM section WHERE semester = 'Fall' AND year = 2006) x
JOIN course c USING (course_id)
GROUP BY c.dept_name;
