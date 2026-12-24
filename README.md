# BTL Cơ sở Dữ liệu – Nhóm 9: Quản lý Phân công Giảng viên

Ứng dụng console viết bằng **C (C11)** kết nối **MySQL 8.x** thông qua **MySQL C API (`libmysql`)**, sử dụng dữ liệu nền **University Large** nạp vào schema riêng **`university_btl_nhom09`** (không sửa trực tiếp schema tham chiếu `university_large`) và mở rộng thêm bảng `teaching_quota`.

## 1. Phân công 4 thành viên

- **TV1 (`[Tên TV1]`):** `src/member1.c` — Menu 1 (Lớp chưa có GV), Menu 2 (Phân công GV mới) + `db.c`, `ui.c`, `main.c`, build `.exe`
- **TV2 (`[Tên TV2]`):** `src/member2.c` — Menu 3 (Lịch giảng dạy GV), Menu 4 (Đổi GV / Hủy phân công) + `sql/01` → `05`
- **TV3 (`[Tên TV3]`):** `src/member3.c` — Menu 5 (Thống kê tải & quá tải), Menu 6 (Cập nhật định mức) + `sql/06_test.sql`, `README.md`
- **TV4 (`[Tên TV4]`):** `src/member4.c` — Menu 7 (Gợi ý GV phù hợp), Menu 8 (Thống kê theo khoa) + Báo cáo & Slide (`docs/`)

## 2. Tái tạo CSDL trên máy mới (theo đúng thứ tự)

1. Thư mục `sql/` đã có đủ 6 tệp, bao gồm cấu trúc và dữ liệu gốc của giảng viên. Chỉ khôi phục trên CSDL mới. Tệp 03 có lệnh xóa dữ liệu trước khi nạp lại.
2. Chạy tệp 01 để tạo `university_btl_nhom09`. Trong Workbench, chọn CSDL này làm schema mặc định cho từng tệp từ 02 đến 06. Kiểm tra bằng `SELECT DATABASE();` trước khi chạy tệp 03.

   ```sql
   sql/01_create_database.sql
   sql/02_DDL.sql
   sql/03_largeRelationsInsertFile.sql
   sql/04_extra_schema.sql
   sql/05_extra_data.sql
   sql/06_test.sql
   ```
   Hoặc trên Windows CMD:
   ```cmd
   set "MYSQL=C:\Program Files\MySQL\MySQL Server 8.4\bin\mysql.exe"
   "%MYSQL%" -u root -p --default-character-set=utf8mb4 < sql\01_create_database.sql
   "%MYSQL%" -u root -p --default-character-set=utf8mb4 university_btl_nhom09 < sql\02_DDL.sql
   "%MYSQL%" -u root -p --default-character-set=utf8mb4 university_btl_nhom09 < sql\03_largeRelationsInsertFile.sql
   "%MYSQL%" -u root -p --default-character-set=utf8mb4 university_btl_nhom09 < sql\04_extra_schema.sql
   "%MYSQL%" -u root -p --default-character-set=utf8mb4 university_btl_nhom09 < sql\05_extra_data.sql
   "%MYSQL%" -u root -p --default-character-set=utf8mb4 university_btl_nhom09 < sql\06_test.sql
   ```

## 3. Cấu hình kết nối (không hardcode mật khẩu)

1. Sao chép `db.cnf.example` thành `db.cnf` đặt cạnh tệp `btl_nhom9.exe`.
2. Điền thông tin `host`, `port`, `user`, `password`, `database=university_btl_nhom09`.
3. **Không commit hoặc nộp tệp `db.cnf` thật**; gói nộp chỉ giữ `db.cnf.example`.

## 4. Biên dịch và chạy trên Windows 11

- Chạy trực tiếp tệp `build_windows.bat` (mở chỉnh biến `MYSQL_DIR` nếu cài MySQL phiên bản khác 8.0).
- Script sẽ tự biên dịch `btl_nhom9.exe` và sao chép `libmysql.dll` đặt cạnh tệp `.exe`.
- Khởi chạy:
  ```cmd
  btl_nhom9.exe
  ```
  Hoặc truyền đường dẫn cấu hình tùy chọn:
  ```cmd
  btl_nhom9.exe D:\duong_dan\db.cnf
  ```

## 5. Kịch bản kiểm thử nhanh

| Menu | Ca kiểm thử hợp lệ | Ca kiểm thử lỗi / biên |
| :--- | :--- | :--- |
| 1 | Học kỳ có nhiều lớp (kiểm tra bằng `06_test.sql`) | `year = 1999` (không có dữ liệu), nhập chữ vào năm |
| 2 | Phân công GV trống lịch vào lớp chưa có GV | GV không tồn tại, trùng giờ cùng ngày (kể cả khác `time_slot_id`), trùng khóa |
| 3 | Tìm theo `ID` hoặc một phần tên GV | GV không tồn tại hoặc không có lịch dạy |
| 4 | Đổi sang GV trống lịch / Hủy phân công có xác nhận `Y` | Đổi sang GV trùng giờ, chọn `N` khi hủy |
| 5 | Thống kê toàn trường / lọc theo 1 khoa / chỉ xem quá tải | Học kỳ không có dữ liệu |
| 6 | Giảm định mức 1 GV xuống `1 lớp / 3 TC` rồi kiểm tra Menu 5 | Nhập `max_sections = 0`, GV không tồn tại |
| 7 | Gợi ý GV cho 1 lớp chưa phân công (lấy từ Menu 1) | Lớp không tồn tại, `top_n <= 0` |
| 8 | Đối chiếu tổng `lop_chua_phan_cong` khớp với Menu 1 | Học kỳ trống (các khoa vẫn hiện số `0`) |

### Kiểm thử trùng lịch trên dữ liệu gốc

- **Menu 4** – Chọn đổi giảng viên, nhập lần lượt `6569`, `304`, `1`, `Fall`, `2009`, `43779`. Chương trình phải từ chối và giữ nguyên phân công. GV 43779 dạy lớp 105-1 vào thứ Tư từ 11:00 đến 11:50 (C), trùng với 10:00 đến 12:30 (H) của lớp 304-1.
- **Menu 7** – Tìm 50 gợi ý cho lớp 304-1, Fall 2009. Danh sách phải loại GV 43779. **Menu 2** cũng phải từ chối khi thử phân công GV này vào cùng lớp.
- Các buổi khác ngày hoặc nối tiếp nhau không bị coi là trùng. Khi thiếu chi tiết giờ học, menu 2 và 4 cảnh báo nhưng vẫn cho phép thao tác nếu chưa phát hiện trùng. Menu 7 đánh dấu các trường hợp cần kiểm tra và ưu tiên người có lịch xác định. Hai mã khung giờ giống nhau và khác rỗng vẫn bị coi là trùng ngay cả khi thiếu bản ghi trong `time_slot`.
