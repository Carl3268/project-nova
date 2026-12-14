# N.O.V.A. — Neural Object Vision and Analysis

**Nhận diện đồ dùng học tập qua webcam hoặc ảnh trên máy** · C++17 · OpenCV · OpenVINO

**[Tải NOVA.exe cho Windows x64 · 1.9.0](https://github.com/Carl3268/project-nova/releases/download/v1.9.0/NOVA.exe)** · [SHA-256](https://github.com/Carl3268/project-nova/releases/download/v1.9.0/NOVA.exe.sha256) · [Mã nguồn](src/)

N.O.V.A. hiển thị ba nhóm **Bút, Giấy, Vở**. Chương trình chạy ngoại tuyến trên CPU. Mỗi lần đưa một vật vào giữa khung hình. Với vở, nên để camera nhìn rõ cả bìa và gáy. Một trang mở chiếm hết khung hình dễ bị nhầm thành giấy rời.

## Chốt kết quả trong bản 1.9

| Bạn muốn | Cách làm |
|---|---|
| Tự động nhận diện | Mở webcam và giữ một vật trong ô vuông. Đợi dòng **Đã chốt** kèm tên, điểm và ảnh nhỏ của vật. |
| Chốt ngay khi hình rõ | Nhấn **Enter** trong cửa sổ webcam. Máy xét riêng khung đang hiển thị, vẫn yêu cầu điểm từ 85% và nhãn hợp lệ. |
| Đọc lại kết quả | Lấy vật ra. Tên và ảnh thu nhỏ vẫn nằm ở đầu bảng bên phải. Các thanh điểm bên dưới tiếp tục thay đổi theo cảnh mới. |
| Đổi vật | Chờ máy nhận nền trống hoặc đổi vật rồi nhấn **Space**. Nhấn Enter lần nữa khi đã khóa sẽ không cộng thêm lượt. |
| Xét ảnh có sẵn | Chọn **Chọn ảnh**. Ảnh được xét một lần. Nhấn **Q** để về cửa sổ chính và xem lại kết quả. |

Nếu máy chưa chốt, thử đưa vật gần hơn và giữ rõ các cạnh. Ảnh thu nhỏ chỉ tồn tại trong RAM. Bản 1.9 giữ mô hình và giới hạn hai luồng suy luận của 1.8. Máy tiếp tục cập nhật hình khi AI làm việc và không xếp hàng các khung cũ.

[So sánh thời gian chốt và cách đo](docs/HUONG-DAN.md#so-sanh-19)

## Khi cầm vật trước webcam trong phòng học

1. Chọn **Mở webcam**. Giữ vật ở giữa, chiều dài khoảng **2/3 ô vuông**. Mặc định là **1,5×**. Nhấn **Z** để đổi lần lượt sang **2×**, **1×** rồi **1,5×**. Hãy thử **2×** nếu bút còn nhỏ.
2. Để máy làm quen với phòng, nhấn **C** trong cửa sổ webcam. Bạn vẫn ngồi tại chỗ. Nhấn **Space** một lần ở mỗi bước khi ảnh đã rõ, theo thứ tự **không cầm vật → bút → giấy rời → vở đóng bìa**. Để lộ mép tờ giấy và gáy vở. Nếu hai mẫu quá giống nhau, máy sẽ yêu cầu lấy lại mẫu.
3. Cất vở và nhấn **Space** để bắt đầu. Đưa từng món vào khung, giữ yên đến khi bộ đếm tăng. Nhấn **Space** để chuyển lượt nếu máy chưa tự chuyển.

Hiệu chỉnh là tùy chọn. Trong lúc lấy mẫu, máy tạm dừng đếm và chỉ giữ đặc trưng ảnh trong RAM. **C** hủy khi đang lấy mẫu. **R**, đổi mức zoom hoặc đóng webcam sẽ xóa mẫu. Nút **Thu mẫu** ở cửa sổ chính là chức năng khác, dùng để lưu ảnh phục vụ huấn luyện sau này.

## Chạy thử trong một phút

Mở **NOVA.exe** và chọn một cách thử. Nếu Windows báo thiếu MSVCP hoặc VCRUNTIME, cài [Visual C++ Redistributable x64](https://aka.ms/vs/17/release/vc_redist.x64.exe).

| Nút | Cách dùng |
|---|---|
| **Demo** | Chạy mô hình trên bảy ảnh mẫu. Khi xem hết, mỗi nhóm được ghi nhận một lần. |
| **Chọn ảnh** | Mở một ảnh JPG, PNG hoặc BMP. Đặt một vật ở giữa ảnh vì mô hình chỉ xem vùng vuông chính giữa. |
| **Mở webcam** | Thử camera 0 trước. Đưa từng món vào giữa hình rồi lấy ra. Nếu nền khó nhận diện, đổi vật rồi nhấn **Space** để bắt đầu lượt mới. |

Nhấn **Q** hoặc **Esc** để trở về. Bật **Tự lưu CSV khi nhận diện** và chọn **Mở nhật ký** sau khi kết thúc để xem bảng kết quả.

![Bản 1.9 chốt kết quả Bút khi phát lại ảnh kiểm tra trên Linux](docs/giao-dien.png)

## Đọc kết quả

N.O.V.A. chỉ hiển thị ba trong bảy lớp, nên các thanh có thể cộng lại dưới 100%. Nếu lớp ẩn đứng đầu hoặc điểm cao nhất dưới **85%**, máy không chốt vật đó. Điểm là mức mô hình nghiêng về nhãn đã chọn, không phải tỷ lệ đúng ngoài thực tế.

- **Tự động** cần cùng một nhãn đứng đầu liên tiếp. Máy chốt sau 4 lần nếu cả 4 lần đều đạt ít nhất 95%. Nếu có điểm từ 85% đến dưới 95%, cần đủ 6 lần đạt ngưỡng. Đổi nhãn hoặc tụt dưới ngưỡng sẽ ngắt chuỗi.
- **Đã chốt** hiển thị điểm trung bình của chuỗi. Với Enter và ảnh tĩnh, điểm lấy từ một khung duy nhất. Mỗi vật chỉ được đếm một lần cho đến khi chuyển lượt.
- **Lần chốt gần nhất** hiện sau 4 khung nền trống đạt ngưỡng. Máy đã sẵn sàng cho vật tiếp theo. Space bắt đầu lượt mới ngay và xóa kết quả trên màn hình, giữ nguyên tổng số lượt.

## Kết quả trên ảnh tĩnh

Bản 1.6 hay nhận nhầm cả căn phòng là vở. Bản 1.7 kết hợp đặc trưng MobileNetV2 của Teachable Machine với DINOv2, chú ý thêm vùng giữa ảnh và dùng bộ phân loại mới được học với trọng số cân bằng giữa các lớp. Mô hình lớn hơn nên có thể chạy chậm hơn trên CPU.

Chọn **Kiểm tra 153 ảnh** để chạy lại bảng sau. Các số đo dùng ngưỡng **85%**, chưa hiệu chỉnh webcam. Mỗi vật phải đúng nhãn và đạt ngưỡng. Với ảnh ngoài ba nhóm, kết quả mong đợi là không chốt nhãn nào.

| Nhóm | 1.6 | 1.7 đến 1.9 |
|---|---:|---:|
| Bút | 8/9 | 8/9 |
| Giấy rời | 24/28 | 26/28 |
| Vở | 9/12 | 10/12 |
| Bỏ qua đúng | 96/104 | 103/104 |

Một số ảnh ở trên từng dùng khi phân tích lỗi hoặc trình diễn. Trên **52 ảnh thật khác** để riêng, bản 1.7 nhận đúng **20/21 bút**, **14/15 tờ giấy** và bỏ qua **15/16 cảnh phòng**. Một cảnh bị nhận nhầm là bút. Bộ này chưa có vở. [Xem cách thử và các trường hợp nhầm trên ảnh ghép](training/README.md). Các số liệu trên ảnh tĩnh chưa đo được ảnh hưởng của bàn tay, chuyển động hoặc ánh sáng webcam tại lớp.

## Học lại mô hình và phát triển

Bấm **Thu mẫu** rồi nhấn **1** để lưu ảnh bút, **2** cho giấy, **3** cho vở. Mở [PhanLoaiRac.tm](https://github.com/Carl3268/project-nova/blob/v1.9.0/PhanLoaiRac.tm) trong Teachable Machine để thử huấn luyện trên 535 ảnh của dự án. [Nguồn và giấy phép ảnh](du-lieu/nguon.csv).

Ứng dụng mặc định dùng thêm DINOv2 và trọng số [học bằng Python](training/README.md). Tệp `.tm` và bản TensorFlow.js cũ vẫn được giữ riêng. Mô hình xuất trực tiếp bằng Teachable Machine có thể cho kết quả khác ứng dụng 1.9.

Chọn **Xuất dự án cho VS Code** để lấy mã nguồn và thư mục chạy sẵn. Bản xuất có 153 ảnh kiểm tra. Tải [kho đầy đủ](https://github.com/Carl3268/project-nova/tree/v1.9.0) để có thêm ảnh huấn luyện, tệp Teachable Machine và TensorFlow.js. Mở thư mục vừa xuất trong VS Code, chọn **Terminal → Run Task** hoặc chạy trong PowerShell.

```powershell
.\Chay.cmd --demo --show
.\Chay.cmd --image du-lieu/test/giay/trashnet-paper83.jpg --show
.\Chay.cmd --camera 0 --log
```

Nếu clone repo, xem [hướng dẫn biên dịch và thay mô hình](docs/HUONG-DAN.md), [định dạng CSV](docs/NHAT-KY.md) và [cách đóng gói NOVA.exe](docs/DONG-GOI.md).

Mã nguồn dùng [giấy phép MIT](LICENSE). Quyền sử dụng ảnh, mô hình và thư viện được ghi trong [NOTICE.md](NOTICE.md) và [danh sách nguồn ảnh](du-lieu/nguon.csv).

## Contributors

- **Codex (OpenAI)**
