# PROJECT N.O.V.A.

**Neural Object Vision and Actuation**

*From perception to action.*

![C++17](https://img.shields.io/badge/C%2B%2B-17-00599C) ![OpenCV](https://img.shields.io/badge/OpenCV-Computer%20Vision-5C3EE8) ![OpenVINO](https://img.shields.io/badge/OpenVINO-Inference-0071C5) ![Arduino](https://img.shields.io/badge/Arduino-Embedded%20Control-00979D) ![License: MIT](https://img.shields.io/badge/Source%20Code-MIT-green)

## Tổng quan dự án

**N.O.V.A.** là dự án mã nguồn mở ứng dụng học máy, thị giác máy tính và điều khiển nhúng để nhận dạng và phân loại rác tự động. Hệ thống kết hợp mô hình nhận dạng ảnh, chương trình suy luận bằng C++17 và cơ cấu phân loại điều khiển qua Arduino. Dự án hướng tới môi trường giáo dục STEM, cho phép huấn luyện, đánh giá và mô phỏng trước khi triển khai phần cứng.

Kho mã nguồn chính thức: [Carl3268/project-nova](https://github.com/Carl3268/project-nova).

Tên N.O.V.A. là định danh của dự án; tên tệp, chương trình thực thi, biến môi trường và giao thức serial hiện có được giữ nguyên để đảm bảo tương thích với các bản phát hành và hướng dẫn bên dưới.

Đặt **một lon nước ngọt, một tờ giấy hoặc một vỏ bim bim** lên khay. Laptop nhận diện vật qua webcam và hiển thị điểm của từng lớp. Khi có Arduino, một servo xoay máng về đúng thùng, servo thứ hai mở cửa cho vật rơi. Có thể dạy và thử phần nhận diện từ đầu đến cuối chỉ với laptop.

**Dùng ngay trên Windows 11 x64.** Tải `PhanLoaiRac_Windows_x64.zip`, giải nén toàn bộ rồi mở **Chay.cmd**. Chọn **1** để xem ba lượt gạt mô phỏng từ ảnh mẫu, **2** để dùng webcam, **3** để đánh giá trên hai bộ ảnh. Có thể thử lựa chọn 1 trước khi cấp quyền camera. Nếu Windows báo thiếu `MSVCP140.dll` hoặc `VCRUNTIME140_1.dll`, cài **Visual C++ Redistributable x64** của Microsoft rồi mở lại. [Microsoft](https://learn.microsoft.com/cpp/windows/latest-supported-vc-redist/)

| Bạn muốn làm gì? | Bắt đầu ở đâu? |
|---|---|
| Huấn luyện trong giờ học | Mở `PhanLoaiRac.tm` trong Teachable Machine theo mục 1. |
| Sửa và tự biên dịch C++ | Giải nén `PhanLoaiRac_CPP.zip`. Mục 2 dành cho Windows, mục 3 dành cho Linux. |
| Gạt vật thật vào ba thùng | Lắp khay, nạp firmware và thử ba vị trí theo mục 5. |
| Dạy một tiết hoặc cho nhóm khác làm lại | Xem mục 6 và lịch thực hành cuối README. |

## 1. Thử ngay bằng Teachable Machine

1. Dùng Chrome hoặc Edge trên laptop. Vào [Teachable Machine](https://teachablemachine.withgoogle.com/train).
2. Chọn **Open an existing project → Open project from file** hoặc mục mở dự án từ máy trong menu ☰. Chọn **PhanLoaiRac.tm**. Bốn lớp xuất hiện cùng **341 ảnh mẫu**.
3. Bấm **Train Model** và giữ tab mở đến khi huấn luyện xong. Trong **Preview**, chọn **Webcam**, cho phép camera rồi lần lượt đưa từng món vào giữa hình. Cuối cùng đưa cả ba món ra ngoài để quan sát lớp khay trống.
4. Khi mẫu ở lớp bị nhầm, thêm ảnh chính vật đó ở những góc khác nhau vào lớp tương ứng. Dành một món khác để kiểm tra sau khi huấn luyện lại.
5. Để chuyển mô hình từ trình duyệt sang C++, làm bước xuất ở mục 6. Gói này đã có sẵn mô hình để chạy chương trình C++ ngay trong gói Windows hoặc sau khi tự biên dịch.

Có thể tạo lại toàn bộ dự án bằng **Image Project → Standard image model**. Tạo bốn lớp như bảng dưới, bấm **Upload** và chọn toàn bộ ảnh trong thư mục `du-lieu/train/<ten_lop>/` cho từng lớp. Giữ riêng `du-lieu/test/` và `du-lieu/test-moi/` khi huấn luyện. [Hướng dẫn chính thức của Google](https://codelabs.developers.google.com/tensorflowjs-coral-tflite-node)

| Nhãn trong dự án | Ảnh học | Kiểm tra cũ | Kiểm tra mới | Hành động |
|---|---:|---:|---:|---|
| `lon_nuoc_ngot` | 81 | 16 | 12 | Thùng 1, bên trái |
| `giay` | 86 | 16 | 12 | Thùng 2, ở giữa |
| `vo_bim_bim` | 130 | 12 | 16 | Thùng 3, bên phải |
| `nen_trong` | 44 | 12 | 12 | Đợi khay trống trước lượt tiếp |

![Giao diện C++ khi chạy mô phỏng với một ảnh vỏ bim bim từ bộ kiểm tra](docs/giao-dien.png)

## 2. Cài đặt và tự biên dịch trên Windows 11 x64

Mục này dùng khi bạn muốn sửa hoặc tự build từ mã nguồn. Giải nén dự án vào ví dụ `C:\AI\PhanLoaiRac`. Trong thư mục này có `CMakeLists.txt` và `windows.cmd`. Dùng đường dẫn ngắn với chữ không dấu để các công cụ nhận đúng đường dẫn.

| Thành phần | Cách cài | Dấu hiệu đặt đúng thư mục |
|---|---|---|
| Visual Studio **2022** Build Tools hoặc Community | Trong Visual Studio Installer chọn workload **Desktop development with C++**, gồm **MSVC v143 x64/x86**, **Windows SDK** và **C++ CMake tools for Windows**. Dùng CMake từ 3.21 để có generator Visual Studio 2022. [Microsoft](https://visualstudio.microsoft.com/vs/older-downloads/) | Mở **x64 Native Tools Command Prompt for VS 2022**, gõ `cl` và `cmake --version`. |
| OpenCV **4.11.0**, Windows x64 | Tải **opencv-4.11.0-windows.exe**, chạy bộ tự giải nén và chọn **C:\AI**. [OpenCV 4.11.0](https://github.com/opencv/opencv/releases/tag/4.11.0) | Có `C:\AI\opencv\build\x64\vc16\lib\OpenCVConfig.cmake` và thư mục `bin` bên cạnh `lib`. |
| OpenVINO Runtime **2025.4.0**, Windows x86_64 | Tải gói ZIP C/C++ của Intel. Giải nén, đổi tên **thư mục chứa setupvars.bat** thành `C:\AI\openvino`. [Gói ZIP chính thức](https://storage.openvinotoolkit.org/repositories/openvino/packages/2025.4/windows/openvino_toolkit_windows_2025.4.0.20398.8fdad55727d_x86_64.zip) · [Hướng dẫn của Intel](https://docs.openvino.ai/2025/get-started/install-openvino/install-openvino-archive-windows.html) | Có `C:\AI\openvino\setupvars.bat` và `C:\AI\openvino\runtime\cmake\OpenVINOConfig.cmake`. |

Mở **x64 Native Tools Command Prompt for VS 2022**. Các lệnh Windows dưới đây dùng cú pháp của **cmd.exe**.

```bat
cd /d C:\AI\PhanLoaiRac
windows.cmd build
windows.cmd --demo --show
windows.cmd
```

Lệnh `build` biên dịch mã C++ thành `build\Release\phanloairac.exe` và chạy các kiểm thử. Lệnh thứ hai cho xem ba lượt phân loại từ ảnh có sẵn. Lệnh cuối mở webcam số 0, hiển thị điểm và đếm số chu kỳ mô phỏng. Hãy để khay trống cho tới khi thấy **Dat mot vat vao khay**, rồi đưa một món vào. Bấm **Q** hoặc **Esc** để thoát. Đóng tab Preview của Teachable Machine nếu tab đang giữ webcam.

Nếu thư viện nằm trên ổ khác, đặt hai biến trong cùng cửa sổ lệnh trước khi chạy `windows.cmd`.

```bat
set "RAC_OPENCV=D:\SDK\opencv\build"
set "RAC_OPENVINO=D:\SDK\openvino"
windows.cmd build
```

Bạn cũng có thể tự chạy chính các bước CMake. Các dòng này dùng cách bố trí mặc định ở bảng trên.

```bat
call C:\AI\openvino\setupvars.bat
set "PATH=C:\AI\opencv\build\x64\vc16\bin;%PATH%"
cmake -S . -B build -G "Visual Studio 17 2022" -A x64 -DOpenCV_DIR=C:/AI/opencv/build/x64/vc16/lib -DOpenVINO_DIR=C:/AI/openvino/runtime/cmake
cmake --build build --config Release --parallel
ctest --test-dir build -C Release --output-on-failure
build\Release\phanloairac.exe --demo
```

## 3. Tự biên dịch trên Linux x86_64

Ví dụ cho Ubuntu 24.04 với Python 3.12. Tệp wheel của OpenVINO cung cấp cả header, thư viện C++ và cấu hình CMake. Python ở các lệnh này chỉ giúp cài và tìm SDK. Chương trình nhận diện chạy bằng C++17.

```bash
sudo apt update
sudo apt install build-essential cmake libopencv-dev python3-venv
cd /duong/dan/toi/PhanLoaiRac
python3 -m venv .venv
. .venv/bin/activate
python -m pip install openvino==2025.4.0
OV_CMAKE="$(python -c 'import importlib.util,pathlib; print(pathlib.Path(importlib.util.find_spec("openvino").origin).parent / "cmake")')"
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release -DOpenVINO_DIR="$OV_CMAKE"
cmake --build build --parallel
ctest --test-dir build --output-on-failure
./build/phanloairac --demo
./build/phanloairac
```

Giữ thư mục `.venv` sau khi build vì chương trình liên kết với thư viện trong đó. Nếu đã có SDK OpenVINO bản C/C++, có thể trỏ `OpenVINO_DIR` tới thư mục chứa `OpenVINOConfig.cmake`. Để chỉ học phần quyết định và giao thức USB trên máy chưa có hai thư viện thị giác, dùng `cmake -S . -B build-core -DWITH_CAMERA=OFF`, kế đó `cmake --build build-core` và `ctest --test-dir build-core --output-on-failure`. Với generator Visual Studio, thêm `--config Release` khi build và `-C Release` khi chạy CTest.

## 4. Ý tưởng và thuật toán

Một tờ giấy in nhiều màu và một vỏ bim bim có thể có cùng màu đỏ. Ta cho mô hình xem nhiều ví dụ đã gắn nhãn để nó học thêm đặc điểm về hình dáng và bề mặt. Phần MobileNetV2 đã học cách trích đặc trưng từ ảnh. Khi huấn luyện, giữ phần này cố định và học hai lớp cuối để đổi các đặc trưng thành bốn điểm. Ví dụ, với một chiếc lon, các đặc trưng có thể gợi ý hình trụ, miệng tròn, bề mặt bóng. Mô hình tự học cách kết hợp chúng.

| Bước | Chương trình thực hiện |
|---|---|
| Đọc ảnh | OpenCV đọc từng khung từ webcam. Cạnh của hình vuông ở giữa bằng cạnh ngắn của khung. Đường viền xanh cho biết vùng mô hình nhìn thấy. |
| Chuẩn hóa | Thu hình vuông về 224 × 224, đổi BGR sang RGB, chuyển sang Float32 theo `pixel / 127.5 - 1`. |
| Tính điểm | OpenVINO chạy mô hình TFLite trên CPU. Đầu vào có kích thước `[1,224,224,3]`, đầu ra softmax có kích thước `[1,4]`. Chương trình đọc tên lớp từ `labels.txt` rồi tra `bins.txt` để tìm thùng. |
| Chờ khay trống | Khi mở chương trình và sau mỗi chu kỳ, cần **6 khung liên tiếp** có lớp cao nhất là `nen_trong`, điểm ít nhất **0,85**. |
| Chọn một thùng | Khi đã sẵn sàng, cùng một nhãn vật phải đứng đầu **8 khung liên tiếp**, mỗi khung đạt ít nhất **0,85**. Đổi nhãn hoặc tụt điểm sẽ ngắt chuỗi. |
| Gạt và xác nhận | Mô phỏng tăng bộ đếm trên màn hình. Khi nối Arduino, laptop chỉ phát một lệnh, chờ bo báo hoàn tất rồi mới đếm. Trong lúc servo chạy, các khung mới không tích lũy cho món kế tiếp. |

Ví dụ, giữ nguyên một lon trong khung ba giây chỉ tạo một lệnh `SORT 1`. Đổi thẳng lon sang tờ giấy khi khay chưa trống sẽ không bắt đầu lượt mới. Điểm **0,90** là mức mô hình nghiêng về nhãn đó trên một khung. Độ chính xác cần đo riêng bằng nhiều ảnh có nhãn thật.

**Các lệnh dùng trong lớp** chạy từ thư mục gốc. Trong gói Windows có sẵn, thay `windows.cmd` bằng `Chay.cmd`. Trên Linux dùng `./build/phanloairac`.

| Lệnh | Tác dụng |
|---|---|
| `windows.cmd --demo` | Chạy mô hình thật trên chuỗi ảnh tĩnh nền → lon → nền → giấy → nền → vỏ → nền. Mỗi ảnh giữ nguyên trong nhiều khung mô phỏng. |
| `windows.cmd --demo --show` | Hiển thị chuỗi nói trên trên giao diện giống chế độ webcam. |
| `windows.cmd --image du-lieu/test/giay/trashnet-paper98.jpg` | In bốn điểm cho một ảnh. |
| `windows.cmd --eval du-lieu/test` | In bảng nhãn thật so với dự đoán, số ảnh vượt ngưỡng và số đúng trong nhóm vượt ngưỡng. |
| `windows.cmd --eval du-lieu/test-moi --csv > ket-qua.csv` | Xuất từng ảnh với các cột `tep,nhan_that,du_doan,diem,dat_nguong,dung`. Hai cờ cuối dùng 1 hoặc 0. Điểm nằm từ 0 đến 1. Chọn tên tệp mới mỗi lần muốn giữ báo cáo cũ. Trong Excel, chọn Data → From Text/CSV, dấu phân cách là dấu phẩy. |
| `windows.cmd --camera 1` | Thử camera USB hoặc camera thứ hai. |
| `windows.cmd --threshold 0.90 --stable 10 --empty 6` | Yêu cầu nhiều bằng chứng hơn trước khi chọn thùng. Máy có thể bỏ qua nhiều vật hơn. |
| `windows.cmd --camera 0 --port COM3` | Kích hoạt USB cho Arduino. Các chế độ ảnh và demo chặn tùy chọn `--port`. |

## 5. Lắp và nạp bộ gạt

**Phương án mẫu** dùng Arduino Uno R3 hoặc Nano classic ATmega328P, cáp USB có truyền dữ liệu, hai micro servo **loại quay góc**, nguồn DC ổn áp 5 V phù hợp với servo, một khay có cửa sập, một máng quay và ba hộp. Chọn nguồn đủ tổng dòng cực đại của cả hai servo theo thông số của mẫu đang dùng. Dùng vật khô, rỗng và nhẹ. [Hướng dẫn cấp nguồn servo của Arduino](https://docs.arduino.cc/learn/electronics/servo-motors/)

| Từ | Đến |
|---|---|
| Webcam laptop | Nhìn từ trên hoặc chéo xuống **khay giữ vật trước cửa sập** |
| Cáp USB laptop | Cổng USB Arduino, cấp nguồn bo và truyền lệnh |
| D9 Arduino | Dây tín hiệu servo xoay máng |
| D10 Arduino | Dây tín hiệu servo cửa sập |
| Cực dương nguồn servo 5 V | Hai dây nguồn dương của servo |
| Cực âm nguồn servo | Hai dây GND servo **và** một chân GND Arduino |

Cấp dương cho servo từ nguồn riêng. Khi bo đã dùng USB, để cực dương nguồn servo tách khỏi chân 5V của bo. Nối và tháo dây khi đã ngắt nguồn. Kiểm tra màu dây theo tài liệu servo đang có.

1. Đặt ba hộp hình quạt dưới miệng máng. Đầu trên của máng ở dưới cửa khay, đầu dưới quay sang từng hộp. Làm cửa và máng đủ rộng để cả chiếc lon đi qua. Khi bỏ tay ra, vật phải nằm yên trước camera cho tới lúc cửa mở.
2. Trong Arduino IDE 2, cài **Arduino AVR Boards** qua Boards Manager và **Servo** qua Library Manager. Mở `firmware/BoGat/BoGat.ino`, chọn **Arduino Uno** hoặc **Arduino Nano** đúng bộ xử lý, chọn cổng và bấm **Upload**. Bản đã build dùng AVR Boards **1.8.6** và Servo **1.2.2**.
3. Thử khi khay rỗng. Mở Serial Monitor, chọn **115200 baud** và **Newline**. Gửi `HELLO`, chờ `RAC1 READY`. Gửi lần lượt `SORT 1`, `SORT 2`, `SORT 3`, chỉ gửi lệnh kế khi đã thấy `DONE 1`, `DONE 2` hoặc `DONE 3` tương ứng.
4. Hiệu chỉnh các hằng `ANGLE` (mặc định 40°, 90°, 140°), `CLOSED` (35°), `OPEN` (95°) theo cách lắp rồi nạp lại. Tắt nguồn trước khi chỉnh tay servo. Kiểm tra ba vị trí bằng vật nhẹ, giữ tay ngoài vùng chuyển động.
5. **Đóng Serial Monitor**, sau đó chạy `windows.cmd --port COM3`. Trên Linux dùng ví dụ `./build/phanloairac --port /dev/ttyACM0`. Để khay trống trước món đầu tiên.

Nếu dùng Arduino CLI, đây là cách tự biên dịch và nạp cho Uno. Thay `COM3` bằng cổng từ lệnh `board list`. Với Nano classic dùng `arduino:avr:nano:cpu=atmega328`, hoặc `cpu=atmega328old` nếu bo dùng bootloader cũ.

```text
arduino-cli core update-index
arduino-cli core install arduino:avr@1.8.6
arduino-cli lib install Servo@1.2.2
arduino-cli board list
arduino-cli compile --fqbn arduino:avr:uno --output-dir build-uno firmware/BoGat
arduino-cli upload --fqbn arduino:avr:uno -p COM3 --input-dir build-uno firmware/BoGat
```

Giao thức dùng USB serial **115200, 8N1**, mỗi dòng kết thúc bằng LF. Khi nhận `SORT n`, bo xoay máng, đợi 550 ms, mở cửa 650 ms, đóng cửa và đợi thêm 450 ms rồi gửi `DONE n`. Bo gửi `BUSY` nếu đang chạy và `ERR` nếu lệnh sai. Laptop chờ tối đa 4 giây cho `DONE n`. Khi quá hạn hoặc mất cổng, chương trình dừng để người vận hành kiểm tra khay. Bấm Q dừng chương trình trên laptop. Chu kỳ đã gửi vẫn có thể chạy tới hết trên Arduino. Nếu cơ khí kẹt, ngắt nguồn servo trước khi lấy vật.

## 6. Thay mô hình và dùng với công cụ của trường

**Huấn luyện bằng vật ở lớp.** Cố định máy quay ở đúng vị trí sẽ dùng. Thu khoảng 50–100 ảnh cho mỗi lớp làm điểm bắt đầu. Dùng vài lon khác nhãn, giấy phẳng và giấy vò, cả mặt in và mặt bạc của vỏ bim bim. Với lớp nền, chụp khay thực tế ở các điều kiện sáng khác nhau. Tập cho cả ba loại trên cùng nền. Để riêng một số vật và quay ở một buổi khác để đánh giá.

Trong Teachable Machine chọn **Export Model → TensorFlow Lite → Floating point → Download my model**. Giải nén và đặt mô hình Float32 cùng danh sách nhãn vào một thư mục mới, ví dụ `model-lop`. Chương trình tìm tệp theo ba tên dưới đây. Nếu gói xuất đặt tên tệp TFLite khác, đổi tên tệp đó thành `model_unquant.tflite`. [Quy trình xuất mô hình của Google](https://codelabs.developers.google.com/tensorflowjs-coral-tflite-node)

| Tệp | Nội dung và thứ tự |
|---|---|
| `model-lop/model_unquant.tflite` | Mô hình ảnh Standard RGB Float32 có bốn đầu ra xác suất. |
| `model-lop/labels.txt` | Dùng đúng tệp từ lần xuất mô hình đó. Chỉ số 0–3 là vị trí trong đầu ra. |
| `model-lop/bins.txt` | Sao chép từ `model/bins.txt` rồi sửa. Mỗi dòng là mã hành động, một khoảng trắng, tên lớp đúng như tệp nhãn. Mã 0 dành cho nền. |

Ví dụ nhóm khác làm chai nhựa, hộp giấy và vỏ sữa chua có thể dùng bảng sau. Tên lớp viết không dấu, nối bằng gạch dưới để hiển thị rõ trên cửa sổ OpenCV.

```text
0 nen_trong
1 chai_nhua
2 hop_giay
3 vo_sua_chua
```

Chạy `windows.cmd --model model-lop` để thử webcam. Khi ba nhãn vào đúng thùng mô phỏng, thêm `--port COM3`. Bảng ghép dựa trên tên, nên thứ tự các lớp ở trang huấn luyện có thể đổi. Gói `model/tfjs/` còn chứa bản TensorFlow.js của mô hình mẫu, gồm sơ đồ mạng, trọng số và metadata.

**Với AI Buddy của Viettel.** Viettel mô tả **Sense Learner** là phần mềm tạo mô hình học máy, **Block Studio** là phần mềm lập trình kéo thả trong hệ sinh thái giáo dục. Khi chuẩn bị buổi quay, kiểm tra tài khoản trường đang mở công cụ nào. Nếu Sense Learner xuất đúng TFLite Float32, kiểm tra kích thước, chuẩn hóa đầu vào và thứ tự nhãn trước khi thay vào chương trình. Nếu công cụ của trường cho gửi và đọc serial, có thể giữ firmware và dùng giao thức ở mục 5 với cùng quy tắc chờ khay trống. Khả năng xuất tệp và điều khiển USB của phiên bản trường đang dùng cần được xác nhận trên tài khoản đó. [Mô tả của Viettel Solutions](https://solutions.viettel.vn/vi/tu-giai-phap-giao-duc-den-he-sinh-thai-hoc-ai-buoc-di-moi-cua-viettel-solutions)

## 7. Kết quả đã đo và các giới hạn

### Hai phiên bản trên cùng ảnh

Mỗi ô ghi **số ảnh đúng / tổng số ảnh** khi chọn nhãn có điểm cao nhất. Bộ cũ giữ nguyên từng tệp của bản 1.0. Bộ mới gồm 52 ảnh có danh sách và mã SHA-256 được cố định trước khi huấn luyện bản 1.1. Cả hai bộ đánh giá đều nằm ngoài tập học. Bộ cũ từng được dùng để phân tích lỗi của bản trước.

| Nhãn thật | Bộ cũ · 1.0 | Bộ cũ · 1.1 | Bộ mới · 1.0 | Bộ mới · 1.1 |
|---|---:|---:|---:|---:|
| Nền trống | 11/12 | 11/12 | 12/12 | 12/12 |
| Lon nước ngọt | 14/16 | 15/16 | 10/12 | 11/12 |
| Giấy | 16/16 | 12/16 | 12/12 | 11/12 |
| Vỏ bim bim | 7/12 | **12/12** | 8/16 | **10/16** |
| **Tất cả** | **48/56 (85,7%)** | **50/56 (89,3%)** | **42/52 (80,8%)** | **44/52 (84,6%)** |

| Ngưỡng 0,85 trên một ảnh | Bộ cũ · 1.0 | Bộ cũ · 1.1 | Bộ mới · 1.0 | Bộ mới · 1.1 |
|---|---:|---:|---:|---:|
| Ảnh đạt ngưỡng / tổng | 46/56 | 43/56 | 42/52 | 47/52 |
| Ảnh đúng / số đạt ngưỡng | 43/46 | 40/43 | 35/42 | 44/47 |

Ví dụ, bản 1.1 chọn đúng nhãn cho cả 12 ảnh vỏ bim bim trong bộ cũ, nhưng chỉ **8/12** ảnh cho điểm vỏ từ 0,85 trở lên. Với 16 ảnh bao bì mới, bản 1.0 có **3** ảnh vừa đúng vừa đạt ngưỡng, bản 1.1 có **10**. Bộ lọc webcam còn đòi hỏi nhiều khung liên tiếp và một lượt khay trống. [Điểm, nhãn, kết quả hai bản và SHA-256 của từng ảnh](docs/so-sanh.csv)

Trong 52 ảnh mới, ảnh lon, giấy và nền được lấy từ các ảnh gốc TrashNet khác với những ảnh đã dùng. Các góc chụp trong một bộ sưu tập có thể giống nhau. 16 ảnh vỏ lấy từ Open Food Facts, mỗi ảnh thuộc một mã sản phẩm khác nhau. Nhiều ảnh chụp mặt trước của gói còn nguyên dáng. Bài thử tại lớp cần có thêm bao rỗng, vật bị vò, mặt bạc và khay thật. Bản mới chọn giấy sai **4/16** lần trên bộ cũ, gồm hai lần thành lon và hai lần thành vỏ. Khi chuẩn bị quay, nên thử cả giấy màu và giấy vò.

Khi chạy `--image du-lieu/test/giay/trashnet-paper98.jpg`, bản 1.1 chọn đúng `giay` nhưng chỉ cho điểm khoảng **0,769**. Màn hình báo `Chua chac`. Có thể dùng chính ảnh này để giải thích vì sao chương trình chờ trước khi gạt.

### Phạm vi đã kiểm tra

Chương trình C++ chạy trên Linux x86_64 với GCC 14.2, CMake 3.31.6, OpenCV 4.10.0 và OpenVINO 2025.4.0. Bốn kiểm thử gồm bộ lọc khung và nhãn, serial qua cặp cổng ảo, chuỗi ba lượt mô phỏng và CSV cho đủ 52 ảnh. Bản demo có cửa sổ cũng chạy đủ ba lượt trong môi trường hiển thị ngoài màn hình. Hai định dạng mô hình TFLite và TensorFlow.js cho chênh lệch điểm lớn nhất dưới **0,000001** trên bốn ảnh đối chiếu, một ảnh mỗi lớp. Firmware đã biên dịch cho **Uno R3** và **Nano classic ATmega328P**.

Tệp `.exe` x64 đã được biên dịch chéo bằng Clang 19 và Windows SDK. Các thư viện đi kèm đã được kiểm tra ở mức tệp thực thi và bảng hàm liên kết. Môi trường kiểm tra không chạy được phiên Windows để xác nhận webcam, cổng COM hoặc cửa sổ trên Windows 11. Cơ khí, độ chính xác trên vật của lớp và tài khoản AI Buddy của trường vẫn cần thử trên thiết bị thực tế.

| Tình huống tại lớp | Giới hạn và cách kiểm tra |
|---|---|
| Hai vật xuất hiện cùng lúc, vật ngoài ba loại | Mô hình cho một nhãn cho cả khung. Nó có thể rất tự tin với vật lạ. Cho từng món vào khay và thử cả tay, bút hoặc chai ngoài tập học để quan sát lúc nào máy chọn nhầm. |
| Mặt bạc vỏ bim bim hoặc giấy in nhiều màu | Trong bộ mới, 6/16 ảnh bao bì bị gán nhãn khác. Thu thêm cả mặt trước, mặt sau, dạng phẳng và vò, với nhiều nhãn hàng trên cùng khay. |
| Ánh sáng đổi, khay tối, vật quá nhỏ hoặc bị bàn tay che | Chỉnh lại góc máy để vật nằm trong ô vuông. Thêm ảnh nền khay thật và ảnh các vật ở khoảng cách sẽ dùng. |
| Máy cũ, tốc độ webcam thấp | Tám khung có thể mất nhiều thời gian hơn. Xem bộ đếm trên màn hình khi giữ vật yên. |
| Servo đến sai vị trí hoặc vật kẹt | `DONE` xác nhận firmware chạy xong chu kỳ theo thời gian. Mẫu chưa có cảm biến xác nhận vật thực sự rơi. Quan sát thùng, chỉnh góc và độ rộng cửa. |

**Trước khi quay**, thử trên cùng laptop và khay sẽ dùng. Một bài kiểm tra ngắn gồm 10 lượt mới cho mỗi vật và 10 lượt khay trống. Ghi riêng *đúng thùng*, *nhầm thùng*, *chưa nhận* và *lệnh gạt khi khay trống*. Nhờ vậy cô có thể nói rõ chương trình nhận diện đúng bao nhiêu lần và cơ cấu thả hoạt động ra sao.

## 8. Quyền truy cập, dữ liệu và giấy phép

| Thành phần | Quyền cần dùng | Dữ liệu đi đâu? |
|---|---|---|
| C++ với webcam | Quyền **Camera** cho ứng dụng desktop. Trên Windows 11 bật **Settings → Privacy & security → Camera → Camera access** và **Let desktop apps access your camera**. | Chương trình xử lý khung trong RAM trên laptop. Mã ứng dụng không ghi ảnh, thu âm, tải ảnh lên mạng hay yêu cầu tài khoản. [Microsoft](https://support.microsoft.com/en-us/windows/privacy/manage-app-permissions-for-a-camera-in-windows) |
| C++ với ảnh hoặc demo | Quyền đọc tệp mô hình, nhãn và ảnh. | Có thể chạy ngoại tuyến sau khi cài phụ thuộc. `--csv` xuất kết quả ra màn hình, dấu `>` ghi bảng vào tệp do người dùng chọn. |
| Bộ gạt | Quyền mở đúng cổng COM hoặc thiết bị `/dev/tty*`. | Dây USB chỉ truyền lệnh chữ và phản hồi. Cổng chỉ được mở khi truyền `--port`. |
| Thu ảnh và huấn luyện trên web | Trình duyệt cần quyền camera khi chọn Webcam, hoặc quyền đọc các ảnh bạn chọn Upload. Mạng dùng để mở dịch vụ và thực hiện các bước xuất trực tuyến. | Tệp `.tm` **chứa ảnh mẫu**. Khi chia sẻ dự án của lớp, dùng ảnh vật và khay mà nhóm có quyền chia sẻ. Các tùy chọn lưu Drive hoặc xuất bản qua liên kết có thể tạo bản trực tuyến. |
| Cài đặt và nạp bo | Có thể cần quyền quản trị để cài trình biên dịch hoặc driver. Nạp firmware ghi đè chương trình đang có trên Arduino. | Ứng dụng C++ chạy bằng tài khoản người dùng thông thường có quyền đọc camera và cổng đã chọn. |

Trên Linux, kiểm tra `ls -l /dev/ttyACM0` hoặc `/dev/ttyUSB0`. Nếu thiết bị thuộc nhóm `dialout` mà tài khoản chưa có quyền, quản trị viên có thể chạy `sudo usermod -aG dialout "$USER"` rồi đăng xuất và đăng nhập lại. Kiểm tra nhóm được hệ thống cấp cho `/dev/video0` theo cách tương tự.

**Mã nguồn C++, firmware, tập lệnh build và tài liệu do dự án viết dùng MIT.** Bạn có thể dùng, sửa, dạy, phân phối và tạo bản cho nhóm khác khi giữ thông báo bản quyền cùng giấy phép. Ảnh và trọng số có điều khoản riêng. Khi đưa bộ dự án lên kho công khai, hãy giữ `LICENSE`, `NOTICE.md`, thư mục `licenses/` và `du-lieu/nguon.csv`. Các dịch vụ web của Google và Viettel có điều khoản vận hành riêng. Phần chạy trên laptop, firmware và mô hình mẫu đều có thể dùng ở chế độ ngoại tuyến.

## 9. Khi gặp lỗi

| Biểu hiện | Cách xử lý |
|---|---|
| `cmake` hoặc `cl` chưa được nhận diện | Mở đúng **x64 Native Tools Command Prompt for VS 2022**, kiểm tra lại workload C++ và CMake. Nếu dùng CMake riêng, chọn thêm CMake vào PATH khi cài. |
| `OpenCVConfig.cmake` hoặc `OpenVINOConfig.cmake` không tìm thấy | Mở File Explorer tìm tệp. So sánh với cột đường dẫn ở mục 2, đặt lại hai biến `RAC_...`. Nếu từng đổi compiler, cấu hình lại trong thư mục build mới. Các gói Windows trong hướng dẫn dùng MSVC x64. |
| Thiếu DLL OpenCV hoặc plugin CPU/TFLite | Với gói chạy sẵn, giải nén cả thư mục và mở `Chay.cmd`. Với bản tự build, giữ nguyên cấu trúc SDK và chạy qua `windows.cmd`. Script gọi `setupvars.bat` rồi thêm thư mục DLL của OpenCV vào PATH của phiên hiện tại. |
| Camera đen, lỗi mở thiết bị | Đóng Meet, ứng dụng Camera và Preview trên trình duyệt. Kiểm tra quyền camera rồi thử `--camera 0`, `--camera 1`. |
| Thông báo sai số lớp hoặc kiểu dữ liệu | Xuất lại **Standard image model / TensorFlow Lite / Floating point** có đủ bốn lớp và lấy đúng tệp nhãn đi kèm. Kiểm tra tên giữa `labels.txt` và `bins.txt`. |
| Chương trình cứ chờ khay trống | Xem điểm `nen_trong` trên khay thực. Nếu thấp, bổ sung ảnh chính khay đó dưới ánh sáng đang dùng, huấn luyện và xuất lại. |
| Không thấy cổng, hết hạn chờ `READY` hoặc `DONE` | Dùng cáp truyền dữ liệu, kiểm tra cổng trong Arduino IDE, đóng Serial Monitor và kiểm tra firmware, nguồn servo, GND chung. Kiểm tra khay trước khi khởi động lại. |

## 10. Bản đồ mã nguồn và dữ liệu

| Tệp hoặc thư mục | Vai trò |
|---|---|
| `src/main.cpp` | Đọc tùy chọn, chạy webcam/ảnh/demo, đánh giá mô hình và điều phối chu kỳ. |
| `src/vision.cpp`, `src/vision.hpp` | Cắt ảnh, chuẩn hóa RGB, hiển thị điểm và trạng thái. |
| `engine/model.cpp`, `engine/model.hpp` | Đọc, kiểm tra và chạy TFLite bằng OpenVINO C++. |
| `src/sorter.cpp`, `src/sorter.hpp` | Kiểm tra nhãn, chọn thùng và đếm khung liên tiếp. |
| `src/serial.cpp`, `src/serial.hpp` | USB serial trên Windows và Linux, bắt tay và xác nhận đúng thùng. |
| `firmware/BoGat/BoGat.ino` | C++ cho Arduino, nhận lệnh và điều khiển hai servo theo thời gian. |
| `CMakeLists.txt`, `engine/CMakeLists.txt`, `windows.cmd` | Cấu hình, tự biên dịch và chạy. |
| `tests/` | Kiểm thử C++ cho quy tắc quyết định và giao thức nối tiếp. |
| `PhanLoaiRac.tm`, `du-lieu/train/`, `du-lieu/test/`, `du-lieu/test-moi/` | Dự án huấn luyện, toàn bộ ảnh đã chuẩn bị và ảnh kiểm tra riêng. |
| `windows/` | Menu chạy, hướng dẫn nhanh, cấu hình build OpenCV và mã đóng gói bản Windows. |
| `docs/so-sanh.csv` | Kết quả và dấu vân tay SHA-256 cho 108 ảnh khi chạy từng phiên bản. |
| `model/` | Bản TFLite có trọng số đã học, bản TensorFlow.js tương ứng, nhãn, gán thùng và danh sách ảnh demo. |
| `du-lieu/nguon.csv`, `NOTICE.md`, `licenses/` | Nguồn từng ảnh, phép biến đổi, nguồn trọng số và các giấy phép. |

### Cách huấn luyện bản 1.1

Mô hình dùng **MobileNetV2 độ rộng 1,0**, đầu vào RGB 224 × 224, và thư viện mở **@teachablemachine/image 0.8.5** với TensorFlow.js 1.3.1. Mạng nền giữ nguyên trọng số. Global average pooling biến mỗi ảnh thành 1.280 đặc trưng. Phần học thêm gồm Dense 100 nút ReLU và Dense 4 nút softmax. Hàm `train()` của Teachable Machine dùng Adam, 28 epoch, batch 16, learning rate 0,001. Thư viện xáo trộn mẫu với seed `phanloai-lophoc-v2` và giữ khoảng 15% mỗi lớp để theo dõi trong quá trình học. Hai tập kiểm tra ở mục 7 được giữ riêng suốt bước này. [Mã nguồn thư viện học](https://github.com/googlecreativelab/teachablemachine-community/tree/master/libraries/image) · [Mô hình nền](https://storage.googleapis.com/teachable-machine-models/mobilenet_v2_weights_tf_dim_ordering_tf_kernels_1.00_224_no_top/model.json)

Trong 341 ảnh học có **94 ảnh ghép** từ vật và nền của tập học. Bản 1.1 bổ sung **53 ảnh vỏ** gồm 32 vùng bao bì trong bộ Store, 12 ảnh Nicla và 9 vùng ảnh DataCluster. Một số là các góc khác nhau của cùng gói. File `.tm` chứa toàn bộ ảnh và thông số huấn luyện. Trình duyệt có thể chọn mạng nền mặc định khác hoặc chia mẫu khác. Muốn trình diễn đúng các trọng số đã đánh giá, dùng `model/model_unquant.tflite` hoặc `model/tfjs/` đi kèm.

### Tạo lại gói Windows

`windows.cmd build` ở mục 2 dùng SDK OpenCV có sẵn và cho cùng chức năng ứng dụng. Để tạo DLL OpenCV gọn như gói chạy sẵn, tải **source OpenCV 4.11.0**. Mở **x64 Native Tools Command Prompt for VS 2022**, giải nén source vào `C:\AI\opencv-src` và chạy các lệnh sau từ thư mục dự án. Bản gọn bật Win32 UI, DirectShow, JPEG và PNG. [Mã nguồn OpenCV 4.11.0](https://github.com/opencv/opencv/tree/4.11.0)

```bat
cmake -C windows/opencv-nho.cmake -S C:/AI/opencv-src -B build-cv -G "Visual Studio 17 2022" -A x64 -DCMAKE_INSTALL_PREFIX=C:/AI/cv-gon
cmake --build build-cv --config Release --target INSTALL --parallel
```

CMake `windows/dong-goi.cmake` lấy `.exe` Release, DLL `opencv_world4110.dll`, giấy phép OpenCV và thư mục DLL/giấy phép của OpenVINO. Ví dụ dưới dùng wheel Windows x64 OpenVINO 2025.4.0 đã giải nén vào `C:\AI\ov-goi`. Có thể cài wheel vào thư mục đó bằng `py -3.12 -m pip install --target C:\AI\ov-goi openvino==2025.4.0`. Thay đường dẫn của `CV_DLL` và `CV_LICENSES` theo vị trí thực tế của bản OpenCV vừa cài. Bản CMake cần thư mục đích trống để đóng một gói mới.

```bat
cmake -DAPP=C:/AI/PhanLoaiRac/build/Release/phanloairac.exe -DCV_DLL=C:/AI/cv-gon/x64/vc17/bin/opencv_world4110.dll -DCV_LICENSES=C:/AI/cv-gon/etc/licenses -DOV_BIN=C:/AI/ov-goi/openvino/libs -DOV_LICENSES=C:/AI/ov-goi/openvino-2025.4.0.dist-info/licenses -DDEST=C:/AI/goi/PhanLoaiRac_Windows_x64 -P windows/dong-goi.cmake
```

### Gợi ý cho tiết thực hành 45 phút

| Phút | Việc cô và các nhóm có thể làm |
|---|---|
| 0–5 | Đưa ra một lon, tờ giấy, vỏ bim bim. Hỏi học sinh máy nên làm gì khi khay trống. |
| 5–15 | Mở `.tm`, xem vài ví dụ của từng lớp, thêm ảnh từ khay của lớp rồi bấm Train Model. |
| 15–27 | Một bạn đặt vật, một bạn ghi dự đoán. Thử giấy vò và hai mặt của vỏ snack, dùng vật khác với vật vừa thêm vào tập học. |
| 27–38 | Mở webcam C++, để khay trống rồi đưa từng món vào. Dùng thùng mô phỏng hoặc bộ gạt đã hiệu chỉnh. Cho học sinh thử giữ nguyên một món để quan sát vì sao bộ đếm chỉ tăng một lần. |
| 38–45 | Đối chiếu số đúng, nhầm và chưa nhận. Mỗi nhóm nêu một kiểu ảnh cần bổ sung và chọn ba loại vật cho dự án tiếp theo. |
