# N.O.V.A. — Neural Object Vision and Analysis

**Nhận diện đồ dùng học tập qua webcam hoặc ảnh trên máy** · C++17 · OpenCV · OpenVINO

**[Tải NOVA.exe cho Windows x64 · 1.6.0](https://github.com/Carl3268/project-nova/releases/download/v1.6.0/NOVA.exe)** · [SHA-256](https://github.com/Carl3268/project-nova/releases/download/v1.6.0/NOVA.exe.sha256) · [Mã nguồn](src/)

N.O.V.A. hiển thị ba nhóm **Bút, Giấy, Vở**. Chương trình chạy ngoại tuyến trên CPU. Mỗi lần đưa một vật vào giữa khung hình. Với vở, nên để camera nhìn rõ cả bìa và gáy. Một trang mở chiếm hết khung hình dễ bị nhầm thành giấy rời.

## Chạy thử trong một phút

Mở **NOVA.exe** và chọn một cách thử. Nếu Windows báo thiếu MSVCP hoặc VCRUNTIME, cài [Visual C++ Redistributable x64](https://aka.ms/vs/17/release/vc_redist.x64.exe).

| Nút | Cách dùng |
|---|---|
| **Demo** | Chạy mô hình trên bảy ảnh mẫu. Khi xem hết, mỗi nhóm được ghi nhận một lần. |
| **Chọn ảnh** | Mở một ảnh JPG, PNG hoặc BMP. Đặt một vật ở giữa ảnh vì mô hình chỉ xem vùng vuông chính giữa. |
| **Mở webcam** | Thử camera 0 trước. Đưa từng món vào giữa hình rồi lấy ra. Nếu nền khó nhận diện, đổi vật rồi nhấn **Space** để bắt đầu lượt mới. |

Nhấn **Q** hoặc **Esc** để trở về. Bật **Tự lưu CSV khi nhận diện** và chọn **Mở nhật ký** sau khi kết thúc để xem bảng kết quả.

![Giao diện Linux nhận diện bút trên ảnh minh họa từ tập học](docs/giao-dien.png)

## Đọc kết quả

Mô hình tính điểm cho bảy lớp. Giao diện chỉ hiện ba nhóm cần nhận diện, nên các thanh điểm có thể cộng lại dưới 100%. Nếu một lớp ẩn đứng đầu hoặc điểm cao nhất dưới **85%**, màn hình báo **Chưa nhận diện** và giữ nguyên bộ đếm.

Webcam ghi nhận khi cùng một nhóm đạt ngưỡng **8 khung liên tiếp**. Lấy vật ra để máy thấy nền trống trong **6 khung** hoặc nhấn **Space** sau khi đổi vật. Ảnh tĩnh được xét một lần.

## Kết quả trên ảnh tĩnh

Chọn **Kiểm tra 153 ảnh** để chạy ba bộ ảnh. Bảng dưới tính một lượt đúng khi dự đoán đúng nhóm và đạt ngưỡng 85%. Các ảnh khác dùng để kiểm tra khả năng bỏ qua vật ngoài ba nhóm.

| Nhóm | Kết quả ở ngưỡng 85% |
|---|---:|
| Bút | 8/9 |
| Giấy rời | 24/28 |
| Vở | 9/12 |
| Bỏ qua đúng | 96/104 |

Tập kiểm tra có ít mẫu bút và vở. Một số ảnh đã được dùng để phân tích lỗi khi phát triển và làm demo. Trên chín ảnh mới chỉ đánh giá sau khi chốt mô hình, ứng dụng nhận đúng 2/3 ảnh bút và 3/6 ảnh vở. Có ảnh chứa cả hai vật. Kết quả này chưa phản ánh độ chính xác trên webcam của bạn.

## Học lại mô hình và phát triển

Bấm **Thu mẫu** rồi nhấn **1** để lưu ảnh bút, **2** cho giấy, **3** cho vở. Mở [PhanLoaiRac.tm](PhanLoaiRac.tm) trong Teachable Machine để bổ sung ảnh và huấn luyện lại. Gói gồm 535 ảnh học, trong đó có 13 ảnh bút và 26 ảnh vở. Các ảnh mới lấy từ Wikimedia Commons. Nguồn và giấy phép của từng ảnh có trong [bảng dữ liệu](du-lieu/nguon.csv).

Chọn **Xuất dự án cho VS Code** để lấy mã nguồn và thư mục chạy sẵn. Mở thư mục vừa xuất trong VS Code, chọn **Terminal → Run Task** hoặc chạy trong PowerShell.

```powershell
.\Chay.cmd --demo --show
.\Chay.cmd --image du-lieu/test/giay/trashnet-paper83.jpg --show
.\Chay.cmd --camera 0 --log
```

Nếu clone repo, xem [hướng dẫn biên dịch và thay mô hình](docs/HUONG-DAN.md), [định dạng CSV](docs/NHAT-KY.md) và [cách đóng gói NOVA.exe](docs/DONG-GOI.md).

Mã nguồn dùng [giấy phép MIT](LICENSE). Quyền sử dụng ảnh, mô hình và thư viện được ghi trong [NOTICE.md](NOTICE.md) và [danh sách nguồn ảnh](du-lieu/nguon.csv).

## Contributors

- **Codex (OpenAI)**
