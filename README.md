# N.O.V.A. — Neural Object Vision and Analysis

**Nhận diện đồ dùng học tập qua webcam hoặc ảnh trên máy** · C++17 · OpenCV · OpenVINO

**[Tải NOVA.exe cho Windows x64 · 1.11.0](https://github.com/Carl3268/project-nova/releases/download/v1.11.0/NOVA.exe)** · [SHA-256](https://github.com/Carl3268/project-nova/releases/download/v1.11.0/NOVA.exe.sha256) · [Mã nguồn](src/)

N.O.V.A. nhận diện **Bút, Giấy, Vở và Sách** trên máy tính, không cần kết nối mạng khi chạy. Bản 1.11 xét nhiều khung hình trên webcam và kiểm tra thêm dấu hiệu bìa vở khi Sách hoặc Giấy đang dẫn đầu. Bạn có thể dạy máy nhớ một quyển cụ thể bằng phím **V**.

## Đưa vật vào khung

| Vật | Cách cầm trước webcam |
|---|---|
| Bút | Giữ trọn thân bút ngang hoặc chéo qua giữa ô. Nhấn **Z** nếu vật còn nhỏ. |
| Giấy | Để lộ hai góc và mép tờ giấy. |
| Vở | Cho thấy gáy, lò xo hoặc nhãn tên. Cất bút đang đặt trên vở. |
| Sách | Hướng bìa có tên sách và gáy về camera. Nếu mở sách, để lộ cả hai trang và phần gáy giữa. |

## Khi máy nhầm bìa vở với sách hoặc giấy

Thử nhận diện tự động trước. Nếu máy thường xuyên nhầm cùng một quyển, mở **Webcam** và làm theo ba bước sau.

1. Giữ mặt trước quyển vở trong ô, nhấn **V** khi ảnh rõ. Máy tạm dừng đếm.
2. Có thể lật mặt sau hoặc xoay ngang và nhấn **V** cho từng góc. Máy nhớ tối đa ba góc gần nhất. Nếu máy báo thử lại, đưa bìa gần hơn.
3. Nhấn **Space** rồi đưa vật vào để thử. Máy tự xử lý các khung mới. Các lượt đã ghi trước đó được giữ nguyên.

Máy chỉ giữ đặc trưng trong RAM. Nhấn **R**, đổi mức phóng bằng **Z** hoặc đóng webcam để xóa mẫu. Chỉ dùng **V** khi đang cầm vở. Mẫu đưa nhầm có thể ảnh hưởng đến những vật có bìa tương tự. Để hiệu chỉnh cả phòng và các loại vật, xem phím **C** bên dưới.

## Chốt kết quả

| Bạn muốn | Cách làm |
|---|---|
| Tự động nhận diện | Mở webcam và giữ một vật trong ô vuông. Đợi dòng **Đã chốt** kèm tên, điểm và ảnh nhỏ của vật. |
| Chốt ngay khi hình rõ | Nhấn **Enter** trong cửa sổ webcam. Máy xét riêng khung đang hiển thị, vẫn yêu cầu điểm từ 85% và nhãn hợp lệ. |
| Đọc lại kết quả | Lấy vật ra. Tên và ảnh thu nhỏ vẫn nằm ở đầu bảng bên phải. Các thanh điểm bên dưới tiếp tục thay đổi theo cảnh mới. |
| Đổi vật | Chờ máy nhận nền trống hoặc đổi vật rồi nhấn **Space**. Nhấn Enter lần nữa khi đã khóa sẽ không cộng thêm lượt. |
| Xét ảnh có sẵn | Chọn **Chọn ảnh**. Ảnh được xét một lần. Nhấn **Q** để về cửa sổ chính và xem lại kết quả. |

Nếu máy chưa chốt, thử đưa vật gần hơn và giữ rõ các cạnh. Ảnh thu nhỏ chỉ tồn tại trong RAM. Bản 1.11 vẫn giới hạn hai luồng suy luận trên CPU. Máy tiếp tục cập nhật hình khi AI làm việc và không xếp hàng các khung cũ.

[Thời gian chốt của bản 1.8 và 1.9](docs/HUONG-DAN.md#so-sanh-19)

## Khi cầm vật trước webcam trong phòng học

1. Chọn **Mở webcam**. Giữ vật ở giữa, chiều dài khoảng **2/3 ô vuông**. Mặc định là **1,5×**. Nhấn **Z** để đổi lần lượt sang **2×**, **1×** rồi **1,5×**. Hãy thử **2×** nếu bút còn nhỏ.
2. Để máy làm quen với phòng, nhấn **C** trong cửa sổ webcam. Bạn vẫn ngồi tại chỗ. Nhấn **Space** một lần ở mỗi bước khi ảnh đã rõ, theo thứ tự **không cầm vật → bút → giấy rời → vở đóng bìa → sách in**. Để lộ mép tờ giấy và gáy vở. Nếu hai mẫu quá giống nhau, máy sẽ yêu cầu lấy lại mẫu.
3. Cất sách và nhấn **Space** để bắt đầu. Đưa từng món vào khung, giữ yên đến khi bộ đếm tăng. Nhấn **Space** để chuyển lượt nếu máy chưa tự chuyển.

Hiệu chỉnh là tùy chọn. Trong lúc lấy mẫu, máy tạm dừng đếm và chỉ giữ đặc trưng ảnh trong RAM. **C** hủy khi đang lấy mẫu. **R**, đổi mức zoom hoặc đóng webcam sẽ xóa mẫu. Nút **Thu mẫu** ở cửa sổ chính là chức năng khác, dùng để lưu ảnh phục vụ huấn luyện sau này.

## Chạy thử trong một phút

Mở **NOVA.exe** và chọn một cách thử. Nếu Windows báo thiếu MSVCP hoặc VCRUNTIME, cài [Visual C++ Redistributable x64](https://aka.ms/vs/17/release/vc_redist.x64.exe).

| Nút | Cách dùng |
|---|---|
| **Demo** | Chạy mô hình trên chín ảnh mẫu. Khi xem hết, mỗi nhóm được ghi nhận một lần. |
| **Chọn ảnh** | Mở một ảnh JPG, PNG hoặc BMP. Đặt một vật ở giữa ảnh vì mô hình chỉ xem vùng vuông chính giữa. |
| **Mở webcam** | Thử camera 0 trước. Đưa từng món vào giữa hình rồi lấy ra. Nếu nền khó nhận diện, đổi vật rồi nhấn **Space** để bắt đầu lượt mới. |

Nhấn **Q** hoặc **Esc** để trở về. Bật **Tự lưu CSV khi nhận diện** và chọn **Mở nhật ký** sau khi kết thúc để xem bảng kết quả.

![Bản 1.11 chốt kết quả Sách khi phát lại ảnh kiểm tra trên Linux](docs/giao-dien.png)

## Đọc kết quả

N.O.V.A. chỉ hiển thị bốn trong tám lớp, nên các thanh có thể cộng lại dưới 100%. Nếu lớp ẩn đứng đầu, máy xóa các phiếu đang xét. Điểm thể hiện mức mô hình nghiêng về một nhãn. Tỷ lệ nhận đúng phải đo trên nhiều lượt có nhãn thật.

- **Webcam tự động** xét 6 khung gần nhất. Một nhãn cần dẫn đầu ít nhất 5 lần, gồm cả hai lần cuối, và đạt trung bình tối thiểu **75%**. Giấy và Sách cần thêm độ ổn định vì hai nhãn này dễ bị nhầm với bìa vở. Máy tiếp tục quan sát nếu điểm dao động mạnh.
- **Chốt nhanh** khi cùng một nhãn đạt từ **90%** trong 4 lần liên tiếp. Các thanh điểm hiển thị trung bình của các khung đang xét.
- **Enter và ảnh tĩnh** xét một khung với ngưỡng **85%**. Khi đã chốt, nhấn Enter không cộng thêm lượt.
- **Đã chốt** hiển thị điểm trung bình của chuỗi. Với Enter và ảnh tĩnh, điểm lấy từ một khung duy nhất. Mỗi vật chỉ được đếm một lần cho đến khi chuyển lượt.
- **Lần chốt gần nhất** hiện sau 4 khung nền trống đạt ngưỡng. Máy đã sẵn sàng cho vật tiếp theo. Space bắt đầu lượt mới ngay và xóa kết quả trên màn hình, giữ nguyên tổng số lượt.

## Kiểm tra khi hình ảnh dao động

Từ 498 ảnh có nhãn, chương trình tạo mỗi ảnh một chuỗi 8 khung bằng cách dịch chuyển, xoay, phóng nhẹ và thay đổi độ sáng. Hai phiên bản nhận cùng đầu vào và đều không dùng mẫu cá nhân. Các lượt bỏ qua vẫn nằm trong mẫu số.

| Vật | Chốt đúng ở 1.10 | Chốt đúng ở 1.11 |
|---|---:|---:|
| Bút | 90/108 | 99/108 |
| Giấy | 66/91 | 70/91 |
| Vở | 56/75 | **66/75** |
| Sách | 49/64 | 51/64 |
| Tổng có vật | 261/338 | **286/338** |
| Bỏ qua đúng nền hoặc vật ngoài nhóm | 159/160 | 159/160 |

Cả hai bản chốt sai 7 lần. Ở bản 1.11, 3 vở bị gọi là bút, 2 giấy bị gọi là sách, 1 sách bị gọi là giấy và 1 vật ngoài nhóm bị gọi là bút. Có 6 lượt vở chưa chốt. Bộ này gồm cả ảnh ghép và đã được dùng để chọn tham số. Đây là phép thử mô phỏng, chưa đo trên webcam thật. [Kết quả từng chuỗi](training/motion-1.11.csv) · [Cách chạy lại](training/README.md)

## Kết quả trên ảnh tĩnh

Bản 1.11 giữ nguyên kết quả chốt của 1.10 trên 125 và 161 ảnh trong hai bảng dưới đây. Một ảnh đúng phải được chốt đúng nhãn ở ngưỡng **85%**. Ảnh bị bỏ qua vẫn tính trong mẫu số. Các bảng dùng chương trình C++ trên Linux, chưa hiệu chỉnh theo phòng. Ảnh được tách theo mã nguồn trước khi học. Nhóm phát triển đã xem kết quả để cải tiến mô hình. Những số này chỉ phản ánh các bộ ảnh đã chọn.

### 125 ảnh bổ sung

| Cảnh | Bản 1.9 | Bản 1.10 | Các lần còn lại ở 1.10 |
|---|---:|---:|---|
| Bút | 25/30 | **29/30** | Bỏ qua 1 |
| Vở | 3/15 | **9/15** | 3 nhầm thành bút, 3 bỏ qua |
| Sách nhìn thấy bìa | — | **26/29** | Bỏ qua 3 |
| Sách mở | — | **17/27** | 1 nhầm thành giấy, 9 bỏ qua |
| Cảnh có kệ sách cần bỏ qua | 24/24 | **24/24** | Không có lượt chốt nhầm |

Với sách, máy chốt đúng **43/56** ảnh. Khi trình diễn, nên ưu tiên bìa và chỉ đưa một vật vào khung. Các ảnh vở có bút đặt lên trên được tính theo nhãn vở. N.O.V.A. chỉ trả một kết quả cho cả khung nên có thể chọn bút trong tình huống này.

### 161 ảnh đi kèm ứng dụng

Chọn **Kiểm tra 161 ảnh** hoặc chạy `--eval-all`. Các số bên dưới cộng kết quả của ba thư mục kiểm tra, bao gồm những ảnh dùng cho demo.

| Nhóm | Bản 1.9 | Bản 1.10 |
|---|---:|---:|
| Bút | 8/9 | 8/9 |
| Giấy rời | 26/28 | 25/28 |
| Vở | 10/12 | 10/12 |
| Sách | — | 8/8 |
| Bỏ qua đúng | 103/104 | 103/104 |

Trên 52 ảnh thật khác của bản 1.7, bản 1.10 chốt đúng 21/21 bút, 15/15 giấy và bỏ qua 16/16 cảnh phòng. Một số vật nhỏ trong bộ ảnh ghép khó nhận hơn trước. [Chi tiết huấn luyện và các giới hạn](training/README.md) · [Kết quả từng ảnh](training/results-1.10.csv)

## Học lại mô hình và phát triển

Bấm **Thu mẫu** rồi nhấn **1** để lưu ảnh bút, **2** cho giấy, **3** cho vở, **4** cho sách. Mở [PhanLoaiRac.tm](https://github.com/Carl3268/project-nova/blob/v1.11.0/PhanLoaiRac.tm) trong Teachable Machine để thử huấn luyện trên 535 ảnh gốc. Để tự thử cả bốn vật, tạo thêm lớp `sach` và đưa ảnh sách của bạn vào. [Nguồn và giấy phép ảnh](du-lieu/nguon.csv).

Ứng dụng mặc định dùng thêm DINOv2 và trọng số [học bằng Python](training/README.md). Tệp `.tm` và bản TensorFlow.js cũ vẫn được giữ riêng. Mô hình xuất trực tiếp bằng Teachable Machine có thể cho kết quả khác ứng dụng 1.11.

Chọn **Xuất dự án cho VS Code** để lấy mã nguồn và thư mục chạy sẵn. Bản xuất có 161 ảnh kiểm tra. Tải [kho đầy đủ](https://github.com/Carl3268/project-nova/tree/v1.11.0) để có thêm ảnh huấn luyện, tệp Teachable Machine và TensorFlow.js. Mở thư mục vừa xuất trong VS Code, chọn **Terminal → Run Task** hoặc chạy trong PowerShell.

```powershell
.\Chay.cmd --demo --show
.\Chay.cmd --image du-lieu/test/giay/trashnet-paper83.jpg --show
.\Chay.cmd --camera 0 --log
```

Nếu clone repo, xem [hướng dẫn biên dịch và thay mô hình](docs/HUONG-DAN.md), [định dạng CSV](docs/NHAT-KY.md) và [cách đóng gói NOVA.exe](docs/DONG-GOI.md).

Mã nguồn dùng [giấy phép MIT](LICENSE). Quyền sử dụng ảnh, mô hình và thư viện được ghi trong [NOTICE.md](NOTICE.md) và [danh sách nguồn ảnh](du-lieu/nguon.csv).

## Contributors

- **Codex (OpenAI)**
