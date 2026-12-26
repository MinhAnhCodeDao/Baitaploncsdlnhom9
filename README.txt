BÀI TẬP LỚN CƠ SỞ DỮ LIỆU — README

1. THÔNG TIN NHÓM
Mã nhóm: Nhom09
Mã đề / tên đề: [Mã đề] — Quản lý phân công giảng viên
Schema: university_btl_nhom09
Thành viên: 202513060 — Lê Minh Hiếu (Trưởng nhóm); 202513043 — Bùi Minh Anh; 202513064 — Trần Minh Hùng; 202513074 — Bùi Hữu Nguyên
Phiên bản: chờ thành viên xác nhận phân công/kiểm chứng cá nhân

2. MÔI TRƯỜNG
Đã biên dịch và kiểm thử trên Linux bằng GCC, MySQL Server và MySQL C API 8.0.46. Chưa kiểm thử trên Windows.

3. TẠO LẠI CƠ SỞ DỮ LIỆU
Chạy trong cùng một phiên mysql hoặc Workbench, thay đường dẫn thật:
SOURCE D:/BTL_Nhom09/sql/01_create_database.sql;
SOURCE D:/BTL_Nhom09/sql/02_DDL.sql;
SOURCE D:/BTL_Nhom09/sql/03_largeRelationsInsertFile.sql;
SOURCE D:/BTL_Nhom09/sql/04_extra_schema.sql;
SOURCE D:/BTL_Nhom09/sql/05_extra_data.sql;
SOURCE D:/BTL_Nhom09/sql/06_test.sql;
02 và 03 là bản nguồn của học phần. Muốn tạo lại từ đầu: sao lưu nếu cần, DROP DATABASE university_btl_nhom09; rồi chạy 01–06.

4. BUILD VÀ CHẠY CHƯƠNG TRÌNH C
Sao chép db.cnf.example thành db.cnf, điền user/password/host/port.
Linux/WSL: make; /tmp/btl-nhom09/btl_nhom9 db.cnf
Windows (cmd, tại thư mục bài, sửa đường dẫn MySQL theo máy):
gcc -std=c11 -Wall -Wextra -Iinclude src\main.c src\db.c src\assignment.c src\quota.c src\report.c -I"C:\Program Files\MySQL\MySQL Server 8.0\include" -L"C:\Program Files\MySQL\MySQL Server 8.0\lib" -lmysql -o btl_nhom9.exe
copy "C:\Program Files\MySQL\MySQL Server 8.0\lib\libmysql.dll" .
btl_nhom9.exe db.cnf
Quyền của tài khoản ứng dụng: SELECT và LOCK TABLES trên university_btl_nhom09.*; INSERT/UPDATE/DELETE trên teaches; INSERT/UPDATE trên teaching_quota; INSERT trên teaching_assignment_log. (LOCK TABLES cần cho SELECT ... FOR UPDATE.)
Menu: 1 lớp chưa có giảng viên; 2 phân công; 3 lịch dạy; 4 đổi/huỷ; 5 tải giảng dạy; 6 định mức; 7 gợi ý giảng viên; 8 thống kê khoa; 0 thoát.

5. KIỂM TRA KẾT QUẢ
Dữ liệu nền: 2000 student, 200 course, 30000 takes; sinh viên 123 — Wingb, Civil Eng., 13 takes.
Truy vấn đối chiếu Q01–Q08: sql/06_test.sql. Kết quả 27 ca: test_matrix.csv và evidence/team/*.txt (chạy tự động bằng script Python, không kèm trong bản nộp).
COMMIT: thay đổi teaches và ghi log đều thành công. ROLLBACK được kiểm bằng trigger tạm gây lỗi khi ghi log (T12), chỉ trên schema thử.

6. PHÂN CÔNG VÀ MINH CHỨNG
Xem member_work.csv, REPORT.docx và evidence/members/<MSSV>/HANDOFF.md. Từng thành viên cần tự chạy lại và xác nhận. Slide: slides.pptx (4 slide).

7. GIỚI HẠN / GHI CHÚ
Menu 2 cho phép nhiều giảng viên cùng dạy một lớp (Menu 8 chỉ tính tín chỉ của lớp một lần).
49/100 lớp dùng time_slot_id I–P không có trong time_slot: Menu 3 hiện "chua co gio", và với các slot này chỉ phát hiện được trùng khi cùng mã slot.
Không nộp db.cnf, file chạy hoặc mật khẩu.
