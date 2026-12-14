# Nhật ký nhận diện

Trong **NOVA.exe**, bật **Tự lưu CSV khi nhận diện**, chọn **Demo**, **Mở webcam** hoặc **Chọn ảnh**. Sau khi thoát bằng Q hoặc Esc, bấm **Mở nhật ký**. Tìm phiên mới nhất và mở `luot.csv`. Trong Excel, chọn **Data → From Text/CSV**, UTF-8 và dấu phẩy nếu các cột bị gộp.

Mỗi phiên có thư mục riêng trong `Documents\NOVA\Nhat-ky` trên Windows hoặc `./nhat-ky` trên Linux. Nhật ký chỉ chứa dữ liệu dạng chữ và số. Trong lúc lấy mẫu với phím **V** hoặc hiệu chỉnh với phím **C**, chương trình tạm ngừng ghi lượt và không lưu mẫu ra đĩa. Chế độ **Thu mẫu** lưu ảnh riêng khi bạn nhấn phím 1–4.

## Chạy từ thư mục đã xuất

```bat
bin\phanloairac.exe --demo --log
bin\phanloairac.exe --camera 1 --log-dir "nhat-ky"
bin\phanloairac.exe --image du-lieu/test/giay/trashnet-paper83.jpg --show --log
```

Bỏ cả `--log` và `--log-dir` để tắt ghi khi dùng dòng lệnh. Dùng `--eval du-lieu/test --csv` để xuất báo cáo đánh giá riêng ra màn hình.

## Kết quả đã chốt

Webcam tự chốt một lần cho mỗi lượt. Cột `diem` ghi điểm trung bình của các khung đã xác nhận. Cột `nguong` ghi ngưỡng tối thiểu của chế độ, mặc định là 0,75 khi webcam tự chốt và 0,85 cho Enter hoặc ảnh tĩnh. Máy vẫn có thể từ chối nếu điểm dao động hoặc có quá ít phiếu cùng nhãn. Khi đó cột `ma_lop` để trống. Khi nhấn Enter hoặc mở ảnh tĩnh, chương trình ghi điểm của chính khung được xét. Enter khi đã chốt không thêm dòng. Khi còn chờ và nhấn Enter trên khung không đủ điều kiện, chương trình ghi `tu_choi` và tiếp tục chờ. Ảnh thu nhỏ chỉ dùng để hiển thị trong phiên, không nằm trong CSV.

## Đọc một lượt

| Cột | Ý nghĩa |
|---|---|
| `luot`, `thoi_gian_utc`, `che_do` | Số thứ tự trong phiên, thời gian UTC, nguồn demo/webcam/image |
| `du_doan`, `diem`, `nguong` | Nhãn hiển thị hoặc `chua_nhan_dien` cho các lớp ẩn, điểm mô hình và ngưỡng tính trên thang 0 đến 1 |
| `ma_lop` | 1 bút, 2 giấy, 3 vở, 4 sách. Để trống khi không tính vào bộ đếm |
| `ket_qua` | `da_nhan_dien` khi tính một món, `tu_choi` khi không đủ điều kiện ghi nhận |
| `tong_1`, `tong_2`, `tong_3`, `tong_4` | Tổng số lượt đã nhận của bốn nhóm trong phiên |
| `nhan_thuc_te` | Chỗ trống để người đánh giá điền sau khi kết thúc |

Chạy hết demo sẽ tạo bốn dòng kết quả và tổng cuối bằng 1, 1, 1, 1. Khi dùng mô hình cũ có ba nhóm hiển thị, CSV giữ nguyên ba cột tổng. Webcam ghi theo lượt. Nếu vật lạ hoặc điểm thấp kéo dài đủ số khung yêu cầu, chương trình tạm giữ lượt đó đến khi nền trống, nhấn Space hoặc kết thúc phiên. Nếu sau đó nhận đúng một nhóm đủ ổn định trong cùng lượt, chỉ ghi kết quả đã nhận. Luôn đối chiếu với số lần thực sự đưa vật vào để biết có bỏ sót hay không.
