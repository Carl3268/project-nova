# Project N.O.V.A.

**Neural Object Vision and Actuation** · Phân loại rác bằng webcam và Arduino

![C++17](https://img.shields.io/badge/C%2B%2B-17-00599C) ![OpenCV](https://img.shields.io/badge/OpenCV-Computer%20Vision-5C3EE8) ![OpenVINO](https://img.shields.io/badge/OpenVINO-Inference-0071C5) ![Arduino](https://img.shields.io/badge/Arduino-Embedded%20Control-00979D) ![License: MIT](https://img.shields.io/badge/Source%20Code-MIT-green)

## Tổng quan dự án

**Bản 1.4** tự ghi kết quả từng lượt vào CSV. Bạn có thể thử cả ba thùng bằng ảnh mẫu, không cần lắp mạch.

**N.O.V.A.** là dự án mã nguồn mở ứng dụng học máy, thị giác máy tính và điều khiển nhúng để nhận dạng và phân loại rác tự động. Hệ thống kết hợp mô hình nhận dạng ảnh, chương trình suy luận bằng C++17 và cơ cấu phân loại điều khiển qua Arduino. Dự án hướng tới môi trường giáo dục STEM, cho phép huấn luyện, đánh giá và mô phỏng trước khi triển khai phần cứng.

N.O.V.A. nhận diện từng **lon nước ngọt, tờ giấy hoặc vỏ bim bim** đặt trên khay. Laptop chạy mô hình AI và chọn một trong ba thùng. Bạn có thể xem kết quả trên màn hình hoặc nối Arduino để xoay máng và mở cửa thả vật.

**[Tải NOVA.exe · Windows x64](https://github.com/Carl3268/project-nova/releases/download/v1.4.0/NOVA.exe)** · [Nhật ký CSV](docs/NHAT-KY.md) · [Tự đóng gói](docs/DONG-GOI.md) · [Hướng dẫn kỹ thuật](docs/HUONG-DAN.md) · [Kết quả từng ảnh](docs/validation-1.3.csv) · [Firmware Arduino](firmware/BoGat/BoGat.ino)

![Giao diện nhận diện vỏ bim bim với điểm các lớp và bộ đếm từng thùng](docs/giao-dien.png)

## Chạy thử trên Windows

1. Tải [NOVA.exe](https://github.com/Carl3268/project-nova/releases/download/v1.4.0/NOVA.exe) và mở ứng dụng. Nếu thiếu Visual C++ Runtime x64, chương trình hỏi trước khi cài qua WinGet.
2. Giữ **Tự lưu CSV** và chọn **Demo 3 thùng**. Hãy đợi cửa sổ ảnh tự đóng. Lần lượt lon, giấy và vỏ bim bim sẽ được đưa vào ba thùng mô phỏng.
3. Chọn **Mở nhật ký** rồi vào thư mục phiên mới nhất. Mở `luot.csv` và kiểm tra ba cột tổng ở dòng cuối đều bằng 1.

Ứng dụng đã có thư viện, mô hình và ảnh mẫu để chạy ngoại tuyến. Nếu đã có mã nguồn, [Tai-NOVA.cmd](Tai-NOVA.cmd) tải cùng một tệp từ GitHub Releases và kiểm tra [SHA-256](https://github.com/Carl3268/project-nova/releases/download/v1.4.0/NOVA.exe.sha256) trước khi lưu. Tệp cũ được giữ nguyên nếu khác mã băm. [Xem bản phát hành](https://github.com/Carl3268/project-nova/releases/tag/v1.4.0).

### Thử trên khay thật

Chọn **Mở webcam** và thử camera 0 hoặc 1. Đặt mỗi lần một món. Khi lắp cơ cấu carton, có thể thử chế độ hẹn giờ của firmware 1.3 bằng cách nối D4 với GND trước khi bật bo. Chọn **Chạy với Arduino** khi đã kiểm tra cơ khí. CSV phân biệt thùng mô phỏng, chu kỳ servo theo thời gian, tín hiệu qua tia và các lượt lỗi. Hai cột cuối để bạn ghi nhãn thật và thùng thực tế. [Cách đo kết quả](docs/NHAT-KY.md).

## Chọn chế độ

| Mục trong ứng dụng | Cách dùng |
| --- | --- |
| **Demo 3 thùng** | Xem chuỗi khay trống → lon → giấy → vỏ bim bim, có khung trống giữa các món. |
| **Mở webcam** | Chọn camera 0, chờ dòng `Dat mot vat vao khay`, đặt một món vào ô xanh rồi rút tay ra. Lấy món ra trước lượt sau. Bấm **Q** hoặc **Esc** để thoát. |
| **Kiểm tra 132 ảnh** | Xem bảng nhầm lẫn và số ảnh vượt ngưỡng trên ba bộ gồm 56, 52 và 24 ảnh. |
| **Mở nhật ký** | Mở `Documents/NOVA/Nhat-ky`. Mỗi phiên có một thư mục riêng, không lưu ảnh vào CSV. |
| **Thu mẫu** | Nhấn 0–4 để lưu ảnh vào từng lớp trong `Pictures/NOVA-mau`. Xem hướng dẫn để huấn luyện lại. |
| **Chạy với Arduino** | Nạp firmware 1.3, chọn cảm biến D2 hoặc hẹn giờ D4, đóng Serial Monitor, chọn cổng COM của bo rồi xác nhận điều khiển servo. |
| **Xuất dự án cho VS Code** | Chọn thư mục cha. Ứng dụng tạo thư mục `project-nova` chứa mã nguồn, bản chạy sẵn, các tác vụ VS Code và mạch Wokwi. |

## Từ hình ảnh đến chuyển động

OpenCV lấy vùng vuông giữa khung hình và đổi kích thước thành 224 × 224 pixel. OpenVINO chạy mô hình MobileNetV2 trên CPU của laptop. Ứng dụng xử lý ảnh webcam tại máy và chỉ gửi lệnh chữ qua USB.

| Lớp | Lệnh | Vị trí máng mặc định |
| --- | --- | --- |
| Lon nước ngọt | `SORT 1` | Trái · 40° |
| Giấy | `SORT 2` | Giữa · 90° |
| Vỏ bim bim | `SORT 3` | Phải · 140° |
| Vật lạ hoặc điểm thấp | Tạm dừng chọn thùng | Giữ nguyên |
| Khay trống | Chờ lượt mới | Giữ nguyên |

Để tránh đếm một món nhiều lần, ứng dụng chờ **6 khung trống liên tiếp** rồi yêu cầu **8 khung liên tiếp cùng nhận ra một loại vật**. Mỗi khung phải đạt điểm từ **0,85**. Khi Arduino nhận lệnh, bo xoay máng, mở cửa và đóng lại. Ở chế độ cảm biến, bo gửi `DONE n` sau khi xác nhận tia bị chắn rồi thông trở lại. Chương trình chờ tối đa 4 giây cho phản hồi này.

## Kết quả nhận diện

Bản 1.4 giữ mô hình của bản 1.3, học từ 496 ảnh. Kết quả dưới đây đo trên ảnh tĩnh, dùng nhãn có điểm cao nhất.

| Bộ đánh giá | 1.1 | 1.3 |
| --- | ---: | ---: |
| 56 ảnh ban đầu | 50/56 | 50/56 |
| 52 ảnh bổ sung | 44/52 | 50/52 |
| 24 vật lạ | Chưa có lớp này | 20/24 |

Ở ngưỡng 0,85, số ảnh vật lạ bị gán vào một trong ba thùng giảm từ 14 xuống 2 trên 24 ảnh. Đây là phép đo từng ảnh. Hãy thử riêng chuỗi webcam và cơ cấu thật. [Nguồn dữ liệu và cách đo](docs/HUONG-DAN.md)

## Phát triển và mô phỏng

- **Chạy trong VS Code** — Mở thư mục đã xuất từ ứng dụng. Chọn **Terminal → Run Task → NOVA · Demo** hoặc **NOVA · Webcam**. Các tác vụ này dùng bản đã biên dịch trong `bin/`.
- **Thử servo ảo** — Trong thư mục đã xuất, cài và kích hoạt Wokwi for VS Code. Nhấn **F1 → Wokwi: Start Simulator**, đợi một giây rồi gửi `HELLO`. Khi thấy `RAC1 SENSOR`, gửi `SORT 1`, nhấn rồi thả **DROP** lúc cửa mở và chờ `DONE 1`. Mô phỏng này nhận lệnh thủ công qua Serial Monitor, độc lập với webcam.
- **Tự build từ repo** — Xem mục 2 và 3 trong [hướng dẫn](docs/HUONG-DAN.md) để cài trình biên dịch C++17, CMake, OpenCV và OpenVINO. Trên Windows, chạy `windows.cmd build` rồi `windows.cmd --demo --show`.
- **Huấn luyện lại** — Mở [PhanLoaiRac.tm](PhanLoaiRac.tm) trong [Teachable Machine](https://teachablemachine.withgoogle.com/train), bổ sung ảnh trên khay thật rồi xuất TensorFlow Lite Float32. Xem mục 6 để ghép tên lớp với số thùng.
- **Lắp phần cứng** — Dùng Uno R3 hoặc Nano classic, servo máng ở D9 và servo cửa ở D10. Mặc định cần cảm biến ngắt tia D2 tác động mức thấp. Để thử theo thời gian, nối D4 với GND trước khi khởi động. Xem mục 5 để chọn nguồn servo riêng, nối chung GND và hiệu chỉnh góc trước khi thả vật.

## Cấu trúc repo

| Đường dẫn | Nội dung |
| --- | --- |
| [src/](src/) · [engine/](engine/) | Giao diện, xử lý ảnh, suy luận, chọn thùng và giao tiếp serial |
| [model/](model/) · [du-lieu/](du-lieu/) | Mô hình TFLite và TensorFlow.js, bảng nhãn, ảnh học và ảnh đánh giá |
| [firmware/](firmware/) · [tests/](tests/) | Chương trình điều khiển servo và kiểm thử C++ |
| [windows/](windows/) · [docs/](docs/) | Mã nguồn trình mở, công cụ đóng gói, hướng dẫn và số liệu |

Mã nguồn và firmware của dự án dùng [giấy phép MIT](LICENSE). Xem [NOTICE.md](NOTICE.md), [licenses/](licenses/) và [nguồn ảnh](du-lieu/nguon.csv) khi phân phối lại mô hình, dữ liệu và thư viện.

## Contributors

- **Codex (OpenAI)** — Hỗ trợ đóng gói bản Windows, chuẩn bị cấu hình mô phỏng Wokwi và biên tập tài liệu dự án.
