# Ghi kết quả thử máy vào CSV

Trong **NOVA.exe**, bật **Tự lưu CSV** rồi chọn **Demo 3 thùng**, **Mở webcam** hoặc **Chạy với Arduino**. Sau khi đóng cửa sổ ảnh bằng Q, bấm **Mở nhật ký**. Vào thư mục phiên mới nhất và mở `luot.csv`. Trong Excel, chọn **Data → From Text/CSV**, UTF-8 và dấu phẩy nếu các cột bị gộp.

Mỗi phiên tạo thư mục riêng trong `Documents\NOVA\Nhat-ky` trên Windows. Tên thư mục ghi ngày giờ UTC, chế độ và số thứ tự nếu trùng giây. CSV lưu trên máy, không chứa hình ảnh. Tắt ô tự lưu nếu chỉ muốn xem. **Thu mẫu** và **Kiểm tra 132 ảnh** hoạt động độc lập.

## Dùng dòng lệnh

Trong thư mục đã xuất cho VS Code, mở cmd.exe và chạy một trong các lệnh sau.

```bat
bin\phanloairac.exe --demo --log
bin\phanloairac.exe --camera 1 --log-dir "nhat-ky"
bin\phanloairac.exe --camera 1 --port COM3 --log
```

Lệnh cuối điều khiển servo thật. Kiểm tra cổng COM, đóng Serial Monitor và để trống khay trước khi chạy. Với mô hình carton dùng bộ hẹn giờ, xem [chế độ D4 trong hướng dẫn](HUONG-DAN.md). Lệnh `--log` ghi vào vị trí mặc định (trên Linux là `./nhat-ky`). Dùng `--log-dir` để đổi thư mục. Bỏ cả hai tùy chọn để tắt ghi khi chạy từ dòng lệnh. Lệnh `--eval DIR --csv` xuất kết quả từng ảnh tĩnh ra stdout như trước.

## Cách đọc một lượt

- `luot` đánh số từ 1 trong mỗi phiên. `thoi_gian_utc` là lúc quyết định gửi lệnh hoặc lúc đủ số khung chưa chắc chắn. Giờ Việt Nam bằng UTC cộng 7 giờ.
- `che_do` là `demo`, `webcam`, `arduino_timer` hoặc `arduino_sensor`. `du_doan`, `diem` và `nguong` ghi nhãn đứng đầu, điểm của khung quyết định và ngưỡng cài đặt. `thung_chon` ghi 1, 2 hoặc 3, để trống khi từ chối.
- `thoi_gian_ms` đo từ thời điểm trên đến khi ghi kết quả, bao gồm thời gian đợi bo hoặc đợi lấy vật lạ ra. Mô phỏng thường là 0 ms. `tong_1`, `tong_2`, `tong_3` là số chu kỳ hoàn tất theo từng thùng trong phiên.
- Sau khi dừng, điền `nhan_thuc_te` và `thung_thuc_te` theo quan sát. Để trống khi chưa kiểm tra. Thùng 1 dành cho lon, 2 cho giấy, 3 cho vỏ bim bim. Ghi 0 nếu đã quan sát thấy vật không rơi vào thùng nào.

| Giá trị của `ket_qua` | Ý nghĩa | Tăng bộ đếm |
|---|---|---|
| `mo_phong` | Demo hoặc webcam chọn thùng ảo | Có |
| `het_chu_ky` | Bo báo DONE theo bộ hẹn giờ, chưa biết vật có rơi hay không | Có |
| `qua_tia` | Bo báo DONE sau khi vật chắn rồi rời tia, cần kiểm tra thùng đích bằng mắt | Có |
| `tu_choi` | Vật lạ hoặc điểm dưới ngưỡng, không gửi lệnh | Không |
| `ERR_BLOCKED`, `ERR_NO_DROP` | Tia bị che hoặc thiếu xung xác nhận | Không |
| `TIMEOUT`, `loi_serial`, `gian_doan` | Quá hạn, lỗi giao tiếp hoặc phiên dừng khi còn lệnh chờ | Không |

Ứng dụng chờ khay trống trước lượt đầu tiên. Khi sẵn sàng, nếu có ít nhất 8 khung liên tiếp không chắc chắn, ứng dụng giữ lại một lần từ chối cho đến khi khay trống 6 khung hoặc bạn thoát. Nếu nhận diện ổn định được món đó trước khi lấy ra, chương trình chỉ ghi kết quả phân loại cuối. Các con số này thay đổi theo `--stable` và `--empty`. Mỗi lượt đã kết thúc được ghi ngay. Tắt máy đột ngột có thể làm mất lượt đang chờ.

## Thử nhanh trên bàn

1. Chạy demo hết chuỗi. CSV phải có ba dòng dữ liệu theo thứ tự 1, 2, 3 và dòng cuối có tổng 1, 1, 1.
2. Thử riêng webcam. Đặt cùng một lon trong khay 5 giây rồi lấy ra. Kiểm tra chỉ có một lượt nếu nhận diện ổn định.
3. Khi lắp thật, thử mỗi loại 10 lần và ghi cả những lần bỏ sót vào sổ riêng. Tính tỉ lệ vào đúng thùng bằng số vật thực sự rơi đúng thùng chia cho tổng số lần đặt vật. Đừng dùng số lần bo báo DONE làm số lần đúng.
