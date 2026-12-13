# N.O.V.A. 1.7 · Thử trên nền phòng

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

## Dữ liệu và cách chạy lại

Dùng [kho mã nguồn đầy đủ](https://github.com/Carl3268/project-nova/tree/v1.8.0) để có thư mục `du-lieu/train`. Bản xuất từ NOVA.exe đã lược bỏ ảnh học. Ứng dụng đã có trọng số. Chỉ cần Python nếu muốn tái tạo thí nghiệm. Dùng Python với OpenVINO 2025.4.0, NumPy 2.3.5, Pillow 13.0.0 và scikit-learn 1.8.0. Bản chạy gốc dùng CPU. Kết quả có thể lệch nhỏ tùy thư viện và phần cứng.

[openimages.csv](openimages.csv) ghi riêng vai trò đối với N.O.V.A. trong cột `use`. Cột `openimages_split` là tên thư mục gốc của Open Images. Không dùng kết quả này để công bố điểm chuẩn Open Images. Ảnh nguồn không được phát hành lại. Giữ nguyên mã ảnh ở dạng chuỗi kể cả số 0 đầu. Mẫu URL tải một ảnh là `https://open-images-dataset.s3.amazonaws.com/{openimages_split}/{image_id}.jpg`. Xem [ghi công và điều khoản](../NOTICE.md).

Chuẩn bị mỗi ảnh trong thư mục `inputs` bằng Pillow, chuyển sang RGB, gọi `thumbnail((600, 600))` rồi lưu JPEG với `quality=94` theo tên `{image_id}.jpg`. Chỉ cần 103 ảnh có `use=train` hoặc `augment` để huấn luyện. Hai nhóm còn lại dành cho đánh giá. Chạy từ thư mục gốc trong một bản làm việc riêng.

```bash
python training/train.py inputs school-new.bin
python training/evaluation.py inputs eval-new
./build/phanloairac --eval eval-new/holdout --csv
./build/phanloairac --eval eval-new/stress --csv
```

Hai lệnh cuối đo trọng số **đang đặt trong thư mục model**. Trên Windows dùng `windows.cmd` thay cho `./build/phanloairac`. Muốn thử trọng số vừa học, sao chép thư mục `model` thành `model-lop`, thay `school.bin` trong bản sao bằng `school-new.bin` và thêm `--model model-lop` vào lệnh. Có thể chạy lại bản 1.6 bằng cách tạo thư mục khác chỉ có `model_unquant.tflite`, `labels.txt` và `bins.txt` từ dự án.

## Cách tạo trọng số

- [train.py](train.py) dùng 535 ảnh trong `du-lieu/train` với hệ số lặp 3. Có thêm 48 ảnh bút gồm bút chì và bút viết, 13 ảnh giấy với hệ số lặp 2.
- [augment.py](augment.py) dùng seed 170. Mỗi ảnh trong 42 nền tạo một mẫu nền và chín mẫu ghép gồm bốn bút, ba giấy, hai vở. Các mẫu này dùng một lần. Tổng cộng có 1.016 mẫu trước khi lặp, 2.147 hàng sau khi lặp. [evaluation.py](evaluation.py) dùng cách vẽ riêng và seed 128.
- Mạng MobileNetV2 của Teachable Machine giữ nguyên trọng số. Chương trình lấy 1.280 giá trị từ nút gộp `67`, bỏ qua lớp tính điểm của 1.6. DINOv2-S/14 thêm ba nhóm, mỗi nhóm 384 giá trị gồm token CLS, trung bình 16 × 16 vùng và trung bình 8 × 8 vùng giữa. Mỗi nhóm được chuẩn hóa L2 rồi ghép và chuẩn hóa lần nữa.
- Bộ phân loại là hồi quy logistic đa lớp, `C=50`, `class_weight=balanced`. Tệp `school.bin` gồm 7 hàng theo `labels.txt`. Mỗi hàng là hệ số chặn và 2.432 trọng số Float32 little-endian. C++ nhân điểm tuyến tính với 1,6 trước softmax. Tập ảnh dùng PIL bilinear khi huấn luyện và OpenCV INTER_LINEAR khi chạy ứng dụng. Tất cả bảng ở trên đo trên đường chạy C++.
- [DINOv2 ONNX](https://huggingface.co/Xenova/dinov2-small/blob/c2bb04a51fab207c420665f1946016107bffc701/onnx/model.onnx) gốc có SHA-256 `83141175ec78b4ff9a2bb58a4c7c264ba0054d1c2e122e5a8114b79a8d4179ea`. OpenVINO đặt kích thước đầu vào `[1,3,224,224]`, lưu IR nén FP16, chia phần nhị phân thành các đoạn tối đa 9.000.000 byte. Tệp `school.bin` phát hành có SHA-256 `1126f0ea029704192ee45bfda6e261100769f1118097399e74287b15c4ed2c65`.
