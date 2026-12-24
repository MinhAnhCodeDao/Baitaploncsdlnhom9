# Khung Báo cáo BTL CSDL – Nhóm 9: Quản lý Phân công Giảng viên

## Chương 1. Tổng quan bài toán
- Đặt vấn đề & lý do chọn đề tài **Phân công giảng viên**.
- Mục tiêu hệ thống và phạm vi (dữ liệu nền University Large nạp vào schema riêng `university_btl_nhom09`, bổ sung `teaching_quota`).
- Bảng phân công 4 thành viên (họ tên, MSSV, 2 chức năng phụ trách, việc bổ trợ).

## Chương 2. Thiết kế Cơ sở Dữ liệu
- Sơ đồ các bảng gốc sử dụng (`department`, `instructor`, `course`, `classroom`, `time_slot`, `section`, `teaches`) và bảng mở rộng (`teaching_quota`).
- Giải thích khóa chính (`PK`), khóa ngoại (`FK`) và các ràng buộc `CHECK`.
- Lưu ý thiết kế: `section.time_slot_id` liên kết logic với `time_slot`.

## Chương 3. Kiến trúc Ứng dụng C & Kỹ thuật Sử dụng
- Kiến trúc module (`main.c`, `db.c`, `ui.c`, `member1.c` → `member4.c`).
- Cơ chế cấu hình ngoài qua `db.cnf` (`MYSQL_READ_DEFAULT_FILE`), không hardcode thông tin đăng nhập.
- Các kỹ thuật chính: Prepared Statements (`mysql_stmt_*`), kiểm tra đầu vào an toàn (`fgets`/`strtol`), giao dịch (`transaction`) khi cập nhật, giải phóng bộ nhớ.

## Chương 4. Đặc tả 8 Chức năng & Kết quả Thực nghiệm
*(Mỗi thành viên tự gửi phần mô tả câu SQL, luồng xử lý và ảnh chụp màn hình chạy thật cho 2 menu của mình.)*
- TV1: Menu 1 & Menu 2
- TV2: Menu 3 & Menu 4
- TV3: Menu 5 & Menu 6
- TV4: Menu 7 & Menu 8

## Chương 5. Kiểm thử trên Máy thứ ba & Kết luận
- Quy trình tái tạo CSDL từ `01` → `06` SQL và chạy `btl_nhom9.exe` trên Windows 11.
- Bảng kết quả kiểm thử (ca hợp lệ + ca lỗi).
- Hạn chế & hướng phát triển (bổ sung bảng chuyên môn `instructor_competency`, phân quyền người dùng).
