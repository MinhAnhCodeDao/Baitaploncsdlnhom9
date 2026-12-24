-- Khong ghi cung USE <ten_db>; de co the chay tren bat ky CSDL nao.
-- Khi chay bang CLI: mysql -u root -p <ten_db> < sql\05_extra_data.sql

-- Cap dinh muc chuan 3 lop / 9 tin chi cho toan bo giang vien hien co
INSERT INTO teaching_quota (ID, max_sections, max_credits, note)
SELECT ID, 3, 9, 'Dinh muc chuan'
FROM instructor
ON DUPLICATE KEY UPDATE note = VALUES(note);

-- Vi du ha dinh muc 1 giang vien day nhieu lop nhat (74420 - Voronina, Fall 2006) de test "Qua tai":
-- UPDATE teaching_quota
-- SET max_sections = 1, max_credits = 4, note = 'Giam tai kiem nhiem'
-- WHERE ID = '74420';
