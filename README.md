# N.O.V.A. — Neural Object Vision and Analysis

**Nhận diện rác qua webcam hoặc ảnh trên máy** · C++17 · OpenCV · OpenVINO

**[Tải NOVA.exe cho Windows x64 · 1.5.0](https://github.com/Carl3268/project-nova/releases/download/v1.5.0/NOVA.exe)** · [SHA-256](https://github.com/Carl3268/project-nova/releases/download/v1.5.0/NOVA.exe.sha256) · [Mã nguồn](src/)

N.O.V.A. nhận diện **lon nước ngọt, giấy và vỏ bim bim**. Ứng dụng còn phân biệt nền trống và vật lạ để hạn chế đếm nhầm. Mô hình chạy trên CPU, dùng được ngoại tuyến sau khi tải về. Bạn có thể trình bày toàn bộ quy trình trên laptop.

## Chạy thử trong một phút

Mở **NOVA.exe** và chọn một cách thử. Nếu Windows báo thiếu MSVCP hoặc VCRUNTIME, cài [Visual C++ Redistributable x64](https://aka.ms/vs/17/release/vc_redist.x64.exe).

| Nút | Cách dùng |
|---|---|
| **Demo** | Chạy mô hình trên bảy ảnh mẫu. Khi xem hết, mỗi loại rác được ghi nhận một lần. |
| **Chọn ảnh** | Mở một ảnh JPG, PNG hoặc BMP. Đặt một vật ở giữa ảnh vì mô hình chỉ xem vùng vuông chính giữa. |
| **Mở webcam** | Thử camera 0 trước. Đưa từng món vào giữa hình rồi lấy ra. Nếu nền khó nhận diện, đổi vật rồi nhấn **Space** để bắt đầu lượt mới. |

Nhấn **Q** hoặc **Esc** để trở về. Bật **Tự lưu CSV khi nhận diện** và chọn **Mở nhật ký** sau khi kết thúc để xem bảng kết quả.

![Bản Linux đang nhận diện vỏ bim bim trong ảnh thứ sáu của chuỗi demo](docs/giao-dien.png)

## Đọc kết quả

- Mỗi khung hình cho năm điểm dự đoán. Mô hình phân loại cả vùng ảnh, vì vậy hãy đưa từng vật vào riêng lẻ.
- Webcam chỉ cộng một lượt khi cùng một loại rác đứng đầu với điểm từ **85%** trong **8 khung liên tiếp**. Để bắt đầu lượt tiếp theo, cần **6 khung nền trống** đạt ngưỡng hoặc nhấn **Space**. Ảnh tĩnh được xét một lần.
- Điểm của một ảnh thể hiện dự đoán của mô hình trên ảnh đó. Muốn đo tỷ lệ đúng trên nhiều ảnh, bấm **Kiểm tra 132 ảnh**.

| Bộ kiểm tra | Nhãn đứng đầu đúng | Đúng trong số ảnh đạt ngưỡng 85% |
|---|---:|---:|
| Ảnh kiểm tra ban đầu | 50/56 | 42/47 |
| Ảnh kiểm tra bổ sung | 50/52 | 45/46 |
| Vật lạ | 20/24 | 17/19 |
| **Tổng** | **120/132** | **104/112** |

Kết quả trên dùng mô hình đi kèm và ảnh tĩnh. Ánh sáng, nền và góc chụp có thể làm thay đổi kết quả khi trình diễn trực tiếp. Hãy thử trước với vật thật, nhất là bao bì bị vò và vật ngoài ba nhóm.

## Học lại mô hình và phát triển

Bấm **Thu mẫu** để lưu ảnh có nhãn bằng phím **0–4**. Mở [PhanLoaiRac.tm](PhanLoaiRac.tm) trong Teachable Machine để bổ sung ảnh và huấn luyện lại. Gói có sẵn 496 ảnh học. Phần nhận diện chạy độc lập với AI Buddy.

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
