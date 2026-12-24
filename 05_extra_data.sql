USE university_large;

-- Cap dinh muc chuan 3 lop / 9 tin chi cho toan bo giang vien hien co
INSERT INTO teaching_quota (ID, max_sections, max_credits, note)
SELECT ID, 3, 9, 'Dinh muc chuan'
FROM instructor
ON DUPLICATE KEY UPDATE note = VALUES(note);

-- [TODO - TV2] Chay SELECT trong 06_test.sql tim 1-2 giang vien co nhieu lop nhat,
-- roi bo comment dong duoi va dien ID that de khi demo thay trang thai "Qua tai":
-- UPDATE teaching_quota
-- SET max_sections = 1, max_credits = 4, note = 'Giam tai kiem nhiem'
-- WHERE ID = '<ID_THUC_TE>';
