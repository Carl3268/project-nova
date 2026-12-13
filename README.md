# Project N.O.V.A.

**Neural Object Vision and Actuation** · Phân loại rác bằng webcam và Arduino

![C++17](https://img.shields.io/badge/C%2B%2B-17-00599C) ![OpenCV](https://img.shields.io/badge/OpenCV-Computer%20Vision-5C3EE8) ![OpenVINO](https://img.shields.io/badge/OpenVINO-Inference-0071C5) ![Arduino](https://img.shields.io/badge/Arduino-Embedded%20Control-00979D) ![License: MIT](https://img.shields.io/badge/Source%20Code-MIT-green)

## Tổng quan dự án

**N.O.V.A.** là dự án mã nguồn mở ứng dụng học máy, thị giác máy tính và điều khiển nhúng để nhận dạng và phân loại rác tự động. Hệ thống kết hợp mô hình nhận dạng ảnh, chương trình suy luận bằng C++17 và cơ cấu phân loại điều khiển qua Arduino. Dự án hướng tới môi trường giáo dục STEM, cho phép huấn luyện, đánh giá và mô phỏng trước khi triển khai phần cứng.

N.O.V.A. nhận diện từng **lon nước ngọt, tờ giấy hoặc vỏ bim bim** đặt trên khay. Laptop chạy mô hình AI và chọn một trong ba thùng. Bạn có thể xem kết quả trên màn hình hoặc nối Arduino để xoay máng và mở cửa thả vật.

**[Tải bản Windows x64](https://github.com/Carl3268/project-nova/archive/refs/heads/main.zip)** · [Hướng dẫn kỹ thuật](docs/HUONG-DAN.md) · [Kết quả từng ảnh](docs/so-sanh.csv) · [Firmware Arduino](firmware/BoGat/BoGat.ino)

![Giao diện nhận diện vỏ bim bim với điểm của bốn lớp và bộ đếm từng thùng](docs/giao-dien.png)

## Chạy thử trên Windows

1. Tải ZIP ở trên, chọn **Extract All** rồi mở thư mục chứa `README.md`. Nếu đã clone repo, cập nhật nhánh `main` và mở thư mục gốc.
2. Nhấp đúp **[Tai-NOVA.cmd](Tai-NOVA.cmd)**. Tệp này dùng Windows PowerShell ghép 17 phần có sẵn trong `windows/nova-1.1/`, tải phần còn thiếu từ GitHub và kiểm tra SHA-256 trước khi tạo **NOVA.exe** ngay cạnh nó.
3. Mở **NOVA.exe** và chọn **Demo 3 thùng**. Bạn sẽ thấy ba lượt phân loại từ ảnh mẫu. Nếu thiếu Visual C++ Runtime x64, ứng dụng sẽ hỏi trước khi cài qua WinGet.

Từ lần sau, chỉ cần mở **NOVA.exe**. Ứng dụng đã có OpenCV, OpenVINO, mô hình và ảnh mẫu. Demo chạy ngoại tuyến và dùng được khi chưa có webcam hay Arduino.

<details>
<summary>Kiểm tra tệp Windows 1.1</summary>

Kích thước sau khi ghép là 48.308.736 byte. Chạy `Get-FileHash .\NOVA.exe -Algorithm SHA256` trong PowerShell và đối chiếu với giá trị sau.

```text
a60280b0dbf739cc764c368e8f9df30a95d8b38082fc1e1b5238f231cfca7399
```

Nếu có sẵn một bản NOVA.exe khác, hãy đổi tên bản cũ trước khi ghép. Nếu kiểm tra thất bại, giải nén lại ZIP vào thư mục mới.

</details>

## Chọn chế độ

| Mục trong ứng dụng | Cách dùng |
| --- | --- |
| **Demo 3 thùng** | Xem chuỗi khay trống → lon → giấy → vỏ bim bim, có khung trống giữa các món. |
| **Mở webcam** | Chọn camera 0, chờ dòng `Dat mot vat vao khay`, đặt một món vào ô xanh rồi rút tay ra. Lấy món ra trước lượt sau. Bấm **Q** hoặc **Esc** để thoát. |
| **Kiểm tra 108 ảnh** | Xem bảng nhầm lẫn và số ảnh vượt ngưỡng trên hai bộ kiểm tra 56 và 52 ảnh. |
| **Chạy với Arduino** | Nạp firmware, đóng Serial Monitor, chọn cổng COM của bo rồi xác nhận điều khiển servo. |
| **Xuất dự án cho VS Code** | Chọn thư mục cha. Ứng dụng tạo thư mục `project-nova` chứa mã nguồn, bản chạy sẵn, các tác vụ VS Code và mạch Wokwi. |

## Từ hình ảnh đến chuyển động

OpenCV lấy vùng vuông giữa khung hình và đổi kích thước thành 224 × 224 pixel. OpenVINO chạy mô hình MobileNetV2 trên CPU của laptop. Ứng dụng xử lý ảnh webcam tại máy và chỉ gửi lệnh chữ qua USB.

| Lớp | Lệnh | Vị trí máng mặc định |
| --- | --- | --- |
| Lon nước ngọt | `SORT 1` | Trái · 40° |
| Giấy | `SORT 2` | Giữa · 90° |
| Vỏ bim bim | `SORT 3` | Phải · 140° |
| Khay trống | Chờ lượt mới | Giữ nguyên |

Để tránh đếm một món nhiều lần, ứng dụng chờ **6 khung trống liên tiếp** rồi yêu cầu **8 khung liên tiếp cùng nhận ra một loại vật**. Mỗi khung phải đạt điểm từ **0,85**. Khi Arduino nhận lệnh, bo xoay máng, mở cửa và đóng lại rồi gửi `DONE n`. Chương trình chờ tối đa 4 giây cho phản hồi này.

## Kết quả nhận diện

Bản 1.1 học từ 341 ảnh. Bảng dưới tính số ảnh có nhãn đứng đầu trùng với nhãn thật, trước khi áp dụng ngưỡng 0,85.

| Nhãn | Bộ kiểm tra ban đầu | Bộ kiểm tra mới |
| --- | ---: | ---: |
| Lon nước ngọt | 15/16 | 11/12 |
| Giấy | 12/16 | 11/12 |
| Vỏ bim bim | 12/12 | 10/16 |
| Khay trống | 11/12 | 12/12 |
| **Tổng** | **50/56 (89,3%)** | **44/52 (84,6%)** |

Vỏ bim bim khó nhận diện nhất trên bộ mới. Khi thử ở lớp, nên kiểm tra cả mặt bạc, vỏ bị vò và ánh sáng thay đổi. Mô hình gán một nhãn cho cả khung, nên hãy đặt từng vật riêng lẻ. Tỷ lệ vật rơi đúng thùng cần đo trên cơ cấu thật vì `DONE` chỉ xác nhận bo đã chạy xong chu kỳ.

## Phát triển và mô phỏng

- **Chạy trong VS Code** — Mở thư mục đã xuất từ ứng dụng. Chọn **Terminal → Run Task → NOVA · Demo** hoặc **NOVA · Webcam**. Các tác vụ này dùng bản đã biên dịch trong `bin/`.
- **Thử servo ảo** — Trong thư mục đã xuất, cài và kích hoạt Wokwi for VS Code. Nhấn **F1 → Wokwi: Start Simulator**, đợi một giây rồi gửi `HELLO`. Khi thấy `RAC1 READY`, thử từng lệnh `SORT` và chờ `DONE`. Mô phỏng này nhận lệnh thủ công qua Serial Monitor, độc lập với webcam.
- **Tự build từ repo** — Xem mục 2 và 3 trong [hướng dẫn](docs/HUONG-DAN.md) để cài trình biên dịch C++17, CMake, OpenCV và OpenVINO. Trên Windows, chạy `windows.cmd build` rồi `windows.cmd --demo --show`.
- **Huấn luyện lại** — Mở [PhanLoaiRac.tm](PhanLoaiRac.tm) trong [Teachable Machine](https://teachablemachine.withgoogle.com/train), bổ sung ảnh trên khay thật rồi xuất TensorFlow Lite Float32. Xem mục 6 để ghép tên lớp với số thùng.
- **Lắp phần cứng** — Dùng Uno R3 hoặc Nano classic, servo máng ở D9 và servo cửa ở D10. Xem mục 5 để chọn nguồn servo riêng, nối chung GND và hiệu chỉnh góc trước khi thả vật.

## Cấu trúc repo

| Đường dẫn | Nội dung |
| --- | --- |
| [src/](src/) · [engine/](engine/) | Giao diện, xử lý ảnh, suy luận, chọn thùng và giao tiếp serial |
| [model/](model/) · [du-lieu/](du-lieu/) | Mô hình TFLite và TensorFlow.js, bảng nhãn, ảnh học và ảnh đánh giá |
| [firmware/](firmware/) · [tests/](tests/) | Chương trình điều khiển servo và kiểm thử C++ |
| [windows/](windows/) · [docs/](docs/) | Bản Windows, công cụ đóng gói, hướng dẫn và số liệu |

Mã nguồn và firmware của dự án dùng [giấy phép MIT](LICENSE). Xem [NOTICE.md](NOTICE.md), [licenses/](licenses/) và [nguồn ảnh](du-lieu/nguon.csv) khi phân phối lại mô hình, dữ liệu và thư viện.

## Contributors

- **Codex (OpenAI)** — Hỗ trợ đóng gói bản Windows, chuẩn bị cấu hình mô phỏng Wokwi và biên tập tài liệu dự án.
