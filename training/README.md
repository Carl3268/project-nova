# Huấn luyện và đánh giá N.O.V.A. 1.10

Mô hình chạy trong ứng dụng nhận diện bút, giấy rời, vở và sách. Bốn nhãn nền trống, vật lạ, lon và vỏ bim bim vẫn được dùng để loại trừ. Tệp Teachable Machine gốc được giữ lại ở bảy lớp. Tám điểm của bản 1.10 đến từ bộ phân loại trong `model/school.bin`.

## Mẫu bổ sung

[school.csv](school.csv) liệt kê 740 mã ảnh Open Images khác với [openimages.csv](openimages.csv) của 1.7. Cột `use` quyết định vai trò của ảnh trong N.O.V.A. Cột `openimages_split` chỉ dùng để tìm ảnh trên máy chủ gốc. Những tập này không dùng để báo điểm chuẩn Open Images. Nhãn được kiểm tra trực quan. Ưu tiên vật chính ở giữa ảnh, vở có lò xo, gáy, trang kẻ hoặc chữ viết tay và sách có bìa hoặc trang in. Một số ảnh có hơn một vật, đặc biệt bút trên trang vở. Giữ mã ảnh ở dạng chuỗi để bảo toàn số 0 đầu.

| Nhóm | Ảnh bổ sung để học | Ảnh để riêng |
|---|---:|---:|
| Bút | 221 | 30 |
| Giấy | 41 | 0 |
| Vở | 42 | 15 |
| Sách | 264 | 56 |
| Phòng, kệ sách | 47 | 24 |
| Tổng | 615 | 125 |

Ảnh để riêng không được dùng làm mẫu học hay tạo biến thể. Các tập có mã ảnh tách biệt, chưa kiểm soát hoàn toàn việc cùng một vật hoặc một địa điểm xuất hiện trong nhiều ảnh. Nhóm phát triển đã xem một số lỗi khi chọn cách tăng cường dữ liệu và cấu hình mô hình. Không nên dùng kết quả này để dự báo chắc chắn cho một webcam hoặc lớp học cụ thể.

## Kết quả

Xem [bảng chính](../README.md#kết-quả-trên-ảnh-tĩnh) và [498 dòng kết quả](results-1.10.csv). Cột `chot` dùng ngưỡng 0,85 và chỉ chấp nhận nhãn hiển thị. Cột điểm là giá trị cao nhất kể cả khi nhãn ẩn đứng đầu. Bản 1.9 chưa có nhãn sách nên để trống phần này. Bản 1.7 đến 1.9 có cùng kết quả phân loại trên các tập cũ. Kết quả C++ dùng ảnh 224 × 224, OpenCV INTER_LINEAR, chưa hiệu chỉnh theo phòng.

- Trên 125 ảnh mới, 29/30 bút và 9/15 vở được chốt đúng, so với 25 và 3 ở bản 1.9. Sách đạt 43/56. Trong 13 ảnh sách còn lại, có 12 ảnh bị bỏ qua và một ảnh nhầm thành giấy. Máy bỏ qua cả 24 ảnh nền. Có 3 vở được nhận thành bút và 3 vở bị bỏ qua.
- Tổng số giấy chốt đúng trong gói ứng dụng giảm từ 26/28 xuống 25/28. Trên 15 ảnh giấy để riêng của bản 1.7, số đúng tăng từ 14 lên 15.
- Với 160 ảnh ghép cũ, số chốt đúng của bút giảm từ 37 xuống 36/48, giấy từ 41 xuống 34/48 và vở từ 46 xuống 43/48. Cả hai bản đều bỏ qua 16/16 ảnh phòng. Bộ này lặp lại 16 nền với vật nhỏ ở ba tỷ lệ. Thử phóng khung nếu vật quá nhỏ, nhất là bút.
- Chưa đánh giá trực tiếp độ rung, ánh sáng hay bàn tay che vật trên webcam của người dùng. Phím C giúp lấy mẫu tại chỗ. Mỗi lần chỉ đưa một vật vào giữa khung.

### Kiểm định chéo trên 615 ảnh dùng để học

Tùy chọn `--validate` chia ảnh thật thành bốn phần có tỷ lệ lớp tương tự nhau, seed 110. Với mỗi phần, loại các ảnh tương ứng và mọi biến thể có cùng mã nguồn khỏi lượt huấn luyện đó, kể cả bìa được ghép lên phông phòng. Chấm từng ảnh gốc một lần ở ngưỡng 85%. Phép đo Python này dùng Pillow bilinear. Tệp phát hành được học trên toàn bộ 615 ảnh bổ sung cùng dữ liệu cũ.

| Nhóm | Chốt đúng hoặc bỏ qua đúng nền | Chốt nhầm thành vật khác |
|---|---:|---:|
| Bút | 209/221 | 3 |
| Giấy | 34/41 | 3 |
| Vở | 27/42 | 7 |
| Sách | 237/264 | 5 |
| Nền | 46/47 | 1 |

## Chạy lại

Cần [kho đầy đủ](https://github.com/Carl3268/project-nova/tree/v1.10.0) với `du-lieu/train`. Ứng dụng Windows đã có trọng số nên người dùng thông thường có thể bỏ qua bước này. Môi trường tham chiếu dùng Python 3.12, OpenVINO 2025.4.0, NumPy 2.3.5, Pillow 13.0.0 và scikit-learn 1.8.0.

Với hai CSV nguồn, tải từng ảnh từ `https://open-images-dataset.s3.amazonaws.com/{openimages_split}/{image_id}.jpg`. Dùng Pillow chuyển RGB, gọi `thumbnail((600, 600))` và lưu JPEG `quality=94` vào `inputs/{image_id}.jpg`. Xem [nguồn và giấy phép](../NOTICE.md). Các dòng `train` và `augment` đủ để học. Những dòng khác dùng để dựng bộ đánh giá. Chạy từ thư mục gốc trong bản làm việc riêng.

```bash
python training/train.py inputs school-new.bin --validate
python training/evaluation.py inputs eval-new
./build/phanloairac --eval-all
./build/phanloairac --eval eval-new/school --csv
./build/phanloairac --eval eval-new/holdout --csv
./build/phanloairac --eval eval-new/stress --csv
```

Dùng `windows.cmd` thay cho `./build/phanloairac` trên Windows. Bỏ `--validate` nếu chỉ cần học một lần. Các lệnh đánh giá dùng trọng số **hiện có trong model**. Để thử tệp vừa học, sao chép thư mục model thành model-lop, thay school.bin trong bản sao và thêm `--model model-lop` vào lệnh.

## Cách tạo trọng số

1. [train.py](train.py) giữ 535 ảnh gốc và dữ liệu của 1.7. [school.py](school.py) thêm 615 ảnh mới cắt vuông theo tọa độ chuẩn hóa, 450 biến thể giữ tỷ lệ, 252 ảnh ghép trên 42 nền và 126 ảnh trang mở. Có 2.459 mẫu, gồm cả các biến thể. Tăng trọng số cho ảnh vở thật bằng cách lặp gấp ba số lần thông thường. Sau lặp có 4.603 hàng.
2. Dùng MobileNetV2 từ Teachable Machine ở nút gộp 67 và DINOv2-S/14 như bản 1.7. Chuẩn hóa L2 từng phần, ghép và chuẩn hóa lại. Hệ số của bốn nhóm đặc trưng lần lượt là 0,7 cho MobileNet, 1 cho CLS, 1 cho trung bình toàn ảnh và 1,25 cho vùng giữa. Hệ số này được gộp vào trọng số khi xuất nên không cần chạy thêm mạng lúc nhận diện.
3. Hồi quy logistic đa lớp dùng `C=170`, `class_weight="balanced"`, trọng số mẫu 2,5 cho vở, 1,5 cho giấy và 1 cho phần còn lại. Tệp `school.bin` gồm 8 hàng theo thứ tự `model/labels.txt`, mỗi hàng có một hệ số chặn và 2.432 hệ số Float32 little-endian. C++ nhân điểm tuyến tính với 1,6 trước softmax. Tệp có 77.856 byte và SHA-256 `0b1858241fcaea66e4d53b2be75e5c4d81f3f0c60de4980222f715b74aecacca`.

## Lịch sử thử nghiệm 1.7

Xem [hướng dẫn cũ và cách tái tạo 1.7](https://github.com/Carl3268/project-nova/blob/v1.9.0/training/README.md). Các số dưới đây chỉ mô tả hai bản 1.6 và 1.7.

Bản 1.6 thường dự đoán vở khi bút chỉ chiếm một phần nhỏ trong khung. Bản mới học thêm các ví dụ về bàn, phòng và vật nhỏ. Các phép đo dưới đây chạy bằng chương trình C++ với ngưỡng 0,85 trên cùng ảnh, chưa dùng phím C hay phóng khung. Một ảnh đúng cần đạt ngưỡng và đúng lớp hiển thị. Nếu nhóm ẩn đứng đầu hoặc điểm thấp, chương trình bỏ qua ảnh.

## Ảnh thật để riêng

Các ảnh này có mã khác tập học và được dùng để đo sau khi chốt bộ phân loại mới. Tập nhỏ và thiếu ảnh vở, nên chỉ dùng để kiểm tra từng lỗi cụ thể.

| Cảnh | Đúng ở 1.6 | Đúng ở 1.7 | Lỗi còn lại ở 1.7 |
|---|---:|---:|---|
| Bút | 20/21 | 20/21 | 1 bị bỏ qua |
| Giấy | 10/15 | 14/15 | 1 bị bỏ qua |
| Phòng, cần bỏ qua | 2/16 | 15/16 | 1 bị nhầm thành bút |

Trong 16 ảnh phòng, bản cũ gọi 13 ảnh là vở và 1 ảnh là giấy. Bản mới không gọi ảnh nào là vở. Trên 12 ảnh vở trong bộ kiểm tra của dự án, bản 1.7 nhận đúng 10, bỏ qua 1 và gọi nhầm 1 là bút.

## Thử nghiệm khi vật nhỏ

Bộ này dùng trong giai đoạn phát triển. Có 16 nền phòng khác với tập học, mỗi nền ghép lần lượt các hình minh họa ở ba kích cỡ 37%, 58% và 80% cạnh ảnh. Cùng một nền được dùng lại nên 160 ảnh không phải 160 cảnh độc lập. Chưa mô phỏng tay che, rung hay tự động chỉnh sáng của webcam.

| Cảnh | Đúng ở 1.6 | Đúng ở 1.7 | Nhầm thành vở ở 1.6 | Nhầm thành vở ở 1.7 |
|---|---:|---:|---:|---:|
| Bút | 6/48 | 37/48 | 39 | 0 |
| Giấy | 4/48 | 41/48 | 43 | 0 |
| Vở | 48/48 | 46/48 | — | — |
| Phòng, cần bỏ qua | 1/16 | 16/16 | 15 | 0 |

Ở bản 1.7, 11 ảnh bút, 7 ảnh giấy và 2 ảnh vở còn lại đều bị bỏ qua. Tỷ lệ nhận vở trên ảnh ghép giảm trong khi số lần gán nhầm vật khác thành vở giảm rõ rệt.
