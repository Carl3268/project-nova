# Hướng dẫn kỹ thuật N.O.V.A.

[← Tổng quan và tải ứng dụng](../README.md)

Tài liệu này dùng đường dẫn tính từ thư mục gốc của dự án. Nếu bạn dùng bản Windows, chọn **Xuất dự án cho VS Code** để lấy thư mục có sẵn `Chay.cmd`, `bin` và mã nguồn. Nếu bạn clone repo, dùng `windows.cmd` để biên dịch theo mục 2.

[Ghi nhật ký CSV](NHAT-KY.md) · [Đóng gói cho Windows](DONG-GOI.md)

<a id="so-sanh-19"></a>
## Đo thời gian chốt của bản 1.9

Trên cùng máy Linux x86-64, mỗi bản chạy 3 vòng. Mỗi vòng dùng 3 ảnh vật trong `model/demo.txt` của bản 1.9, mỗi vật bắt đầu một lượt mới. Đã nạp mô hình và chạy thử một ảnh nền trước khi bấm giờ. Chương trình phát lại từng ảnh vật trong RAM, chạy phân loại, xét điểm, vẽ giao diện và chờ theo nhịp của bản tương ứng đến khi bộ đếm tăng. Bản 1.8 xử lý đồng bộ, bản 1.9 dùng luồng nền. Cả hai dùng cùng trọng số và OpenVINO 2025.4.0 với hai luồng suy luận.

| Trung vị từ khi đưa ảnh vào đến khi chốt | 1.8 | 1.9 |
|---|---:|---:|
| Bút | 2,17 s | 1,01 s |
| Giấy | 2,12 s | 1,10 s |
| Vở | 1,90 s | 1,09 s |
| Cả 9 lượt | 2,12 s | 1,07 s |

Cả 9 lượt mỗi bản đều chốt đúng trên ba ảnh này. Mỗi ảnh mẫu có điểm trên 95%, đủ để bản 1.9 chốt sau 4 lần. Phép đo chưa gồm khởi động, cảm biến webcam, hiển thị cửa sổ hệ điều hành hay nhiễu khi cầm vật. Thay đổi chủ yếu là thời gian để xác nhận một vật. Không thể suy ra tốc độ phân loại từng ảnh riêng lẻ hoặc độ chính xác trên camera thật từ các số này.

<a id="so-sanh-18"></a>
## Tài nguyên của bản 1.8

Các số sau là trung vị ba lần chạy trên Linux x86-64, AMD EPYC 9V74, 9 CPU logic khả dụng, OpenVINO 2025.4.0, bản Release. Mỗi lần mở một tiến trình mới với `--eval du-lieu/test --csv` và 77 ảnh giống nhau. Bản 1.8 dùng tệp IR liền khối như khi mở từ NOVA.exe. Số đo bao gồm nạp mô hình, không bao gồm giao diện Windows hay camera.

| Chỉ số | 1.7 | 1.8 |
|---|---:|---:|
| Thời gian CPU cộng dồn qua các luồng | 28,69 s | 13,88 s |
| Thời gian chờ cả bộ | 4,20 s | 7,36 s |
| RAM đỉnh của tiến trình nhận diện (RSS) | 289,9 MiB | 283,9 MiB |

Giới hạn luồng giảm tổng công CPU, nhưng khiến việc xử lý hàng loạt lâu hơn. RAM khi chạy mô hình giảm nhẹ. Trình mở Windows dùng bộ đệm đầu ra 64 KiB để giải nén từng khối thay vì giữ cả tệp DLL đã giải nén trong một mảng. Chưa đo mức dùng RAM của toàn bộ ứng dụng trên máy Windows cá nhân.

Trong một lần mô phỏng webcam, mỗi ảnh trong chuỗi 7 ảnh demo được giữ 1,8 giây. Vòng lặp thử dùng ảnh có sẵn trong RAM, vẽ khung xem trước và chạy bộ đếm, chưa gồm đọc webcam hay hiển thị cửa sổ Windows. Bản 1.7 phân tích 259 khung, bản 1.8 phân tích 63 khung. Cả hai đếm một bút, một tờ giấy và một quyển vở. Cảnh tĩnh có lợi cho bản 1.8. Phòng có người di chuyển sẽ kích hoạt nhiều lần phân tích hơn.

So sánh đầu ra C++ trên 153 ảnh đi kèm, 52 ảnh thật để riêng và 160 ảnh thử với nền phòng cho cùng nhãn đứng đầu và cùng quyết định đạt ngưỡng trên 365/365 ảnh. Sai khác điểm lớn nhất dưới 0,000004. Đây là mức khớp giữa hai bản. Xem [kết quả phân loại thực tế](../training/README.md) để biết các lỗi còn lại. Nhịp lấy mẫu mới có thể làm thay đổi thời điểm nhận diện vật di chuyển nhanh.

## 1. Hiệu chỉnh và thu mẫu

**Hiệu chỉnh nhanh trong webcam** dùng phím **C**. Chọn độ phóng với **Z** trước khi hiệu chỉnh. Nhấn **Space** mỗi lần đổi cảnh theo thứ tự không cầm vật, bút, giấy rời, vở đóng bìa, sách có tựa đề rõ. Cất sách rồi nhấn **Space** để bắt đầu đếm. **R**, đổi độ phóng hoặc đóng cửa sổ sẽ xóa các mẫu. Khi đang lấy mẫu, nhấn **C** để hủy và giữ lại bộ mẫu trước nếu có. Bộ mới chỉ thay thế bộ cũ sau lần nhấn Space cuối. Chế độ này chỉ giữ các vector đặc trưng trong RAM. Không có ảnh nào được ghi ra đĩa.

Trong **Thu mẫu**, dùng **1** cho bút, **2** cho giấy rời, **3** cho vở và **4** cho sách. Mỗi lần bấm lưu vùng giữa khung hình thành ảnh 224 × 224 trong `Pictures/NOVA-mau`. Bấm Q để kết thúc. Ảnh thu thêm chỉ có tác dụng sau khi huấn luyện lại.

Dùng Chrome hoặc Edge mở [Teachable Machine](https://teachablemachine.withgoogle.com/train), chọn **Open project from file** và mở `PhanLoaiRac.tm`. Tệp này có bảy lớp gốc. Để tự thử cả bốn loại đồ dùng, thêm lớp `sach` ở cuối và bổ sung ảnh cho `but`, `giay`, `vo`, `sach`. Giữ bốn lớp còn lại để mô hình có thể nhận ra các trường hợp cần bỏ qua. Bấm **Train Model**, thử trên vật chưa dùng khi học, rồi xuất theo mục 6.

Để hạn chế nhầm lẫn, hãy chụp cả bìa, gáy, vở mở và giấy rời trên cùng mặt bàn. Với bút, lấy trọn thân bút và thay đổi góc đặt. Tách các vật và buổi chụp dùng kiểm tra trước khi tăng cường dữ liệu.

![Giao diện nhận diện sách](giao-dien.png)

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

Lệnh build biên dịch và kiểm thử C++. Hai lệnh sau chạy demo và mở webcam. Đặt một vật giữa hình. Đổi vật rồi nhấn **Space** nếu máy khó nhận nền trống. Bấm **Q** hoặc **Esc** để thoát. Đóng tab Preview của Teachable Machine nếu tab đang giữ webcam.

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

Giữ thư mục `.venv` sau khi build vì chương trình liên kết với thư viện trong đó. Nếu đã có SDK OpenVINO bản C/C++, có thể trỏ `OpenVINO_DIR` tới thư mục chứa `OpenVINOConfig.cmake`. Để chỉ học phần quyết định và nhật ký CSV trên máy chưa có hai thư viện thị giác, dùng `cmake -S . -B build-core -DWITH_CAMERA=OFF`, kế đó `cmake --build build-core` và `ctest --test-dir build-core --output-on-failure`. Với generator Visual Studio, thêm `--config Release` khi build và `-C Release` khi chạy CTest.

## 4. Ý tưởng và thuật toán

Các bản từ 1.7 lấy đầu ra gộp của MobileNetV2 trong tệp TFLite và bỏ qua phần tính điểm cũ của bản 1.6. DINOv2 cung cấp thêm thông tin về cả ảnh và vùng giữa. Xem [dữ liệu và cách huấn luyện](../training/README.md).

| Bước | Chương trình thực hiện |
|---|---|
| Đọc ảnh | Cắt ô vuông ở giữa có cạnh bằng cạnh ngắn chia cho mức phóng. Webcam mặc định 1,5×, ảnh tĩnh 1×. Màn hình hiển thị đúng vùng được phân loại. |
| Chuẩn hóa | Thu về RGB 224 × 224. MobileNetV2 dùng `pixel / 127.5 - 1`. DINOv2 dùng RGB chia 255, trừ trung bình và chia độ lệch chuẩn từng kênh. |
| Tính điểm | Chuẩn hóa và ghép bốn nhóm đặc trưng, tính điểm tám lớp bằng hồi quy logistic đa lớp và softmax. Tra `labels.txt` và `bins.txt` để sắp xếp nhãn. |
| Phân biệt bìa vở | Khi Giấy hoặc Sách dẫn đầu, mô hình tuyến tính trong `cover.bin` đánh giá đặc trưng vừa tính. Nếu thấy dấu hiệu bìa vở, máy chuyển một phần điểm của hai nhóm này sang Vở. Các lớp ẩn và Bút giữ nguyên điểm. |
| Học nhanh bằng V | Nhấn V khi đang cầm vở, tối đa 3 góc gần nhất. Space mở lượt mới. Chỉ tăng điểm Vở khi mẫu tương tự, với độ tương đồng cosin trên 0,80. Nếu mẫu Giấy hoặc Sách lấy từ C cũng gần tương đương, máy giữ kết quả hiệu chỉnh theo phòng. |
| Hiệu chỉnh tùy chọn | So độ tương đồng cosin với năm mẫu. Mẫu gần và tách rõ đối thủ mới có trọng số cao. Nếu mọi mẫu đều xa hoặc đồng điểm, giữ nguyên kết quả chung. Ngưỡng nhận nền nghiêm ngặt hơn ngưỡng vật. |
| Lấy mẫu webcam | Chỉ xử lý một ảnh tại một thời điểm. Đang xác nhận thì khoảng cách tối thiểu giữa hai lần gửi ảnh là 60 ms. Khi chưa có chuỗi cần xác nhận, dùng 100 ms nếu cảnh thay đổi và 300 ms khi gần như đứng yên. Tốc độ thực phụ thuộc camera và CPU. |
| Chốt tự động | Trên webcam, máy chốt sớm khi cùng nhãn đạt ít nhất 90% trong 4 khung liên tiếp. Nếu chưa đạt, máy tính trung bình của từng nhãn trên 6 khung gần nhất. Nhãn được chọn phải dẫn đầu ít nhất 5 lần, gồm hai lần cuối, với điểm khung cuối từ 50% và trung bình từ 75%. Riêng Sách và Giấy, điểm trung bình trừ độ lệch chuẩn của 6 điểm cũng phải đạt 75%. Gặp nền hoặc nhãn ẩn thì xóa phiếu. Nếu chưa đủ bằng chứng, máy thay khung cũ nhất và xét lại. Bảng điểm hiển thị trung bình khi đang xét. |
| Chốt thủ công | Enter chỉ xét khung đang hiển thị tại thời điểm nhấn phím, ngưỡng mặc định 85%. Kết quả từ khung cũ đang xử lý sẽ bị bỏ qua. Nếu chưa đủ tin cậy, không tăng bộ đếm. Ảnh tĩnh dùng cùng quy tắc một khung. |
| Lượt sau | Sau khi chốt, máy giữ nguyên tên, điểm và ảnh nhỏ. Bốn khung nền trống liên tiếp đạt từ 85% sẽ mở lượt tiếp theo và giữ kết quả trước tới khi chốt vật mới. Space chủ động xóa kết quả hiển thị và mở lượt mới. |

**Các lệnh dùng trong lớp** chạy từ thư mục gốc. Trong gói Windows có sẵn, thay `windows.cmd` bằng `Chay.cmd`. Trên Linux dùng `./build/phanloairac`.

| Lệnh | Tác dụng |
|---|---|
| `windows.cmd --version` | In phiên bản chương trình mà không mở camera. |
| `windows.cmd --demo` | Chạy mô hình thật trên chuỗi ảnh tĩnh nền → bút → nền → giấy → nền → vở → nền → sách → nền. Mỗi ảnh giữ nguyên trong nhiều khung mô phỏng. |
| `windows.cmd --demo --show` | Hiển thị chuỗi nói trên giao diện giống chế độ webcam. |
| `windows.cmd --image du-lieu/test/giay/trashnet-paper98.jpg` | In bốn điểm hiển thị cho một ảnh. Thêm `--show` để xem giao diện. |
| `windows.cmd --eval-all` | Xét 161 ảnh thuộc ba bộ với một lần nạp mô hình. |
| `windows.cmd --eval du-lieu/test` | Đếm số đúng ở ngưỡng đã chọn và số ảnh bỏ qua đúng. |
| `windows.cmd --eval du-lieu/test-moi --csv > ket-qua.csv` | Xuất từng ảnh với các cột `tep,nhan_that,du_doan,diem,dat_nguong,dung`. Cột `du_doan` giữ nhãn có điểm cao nhất. `dat_nguong` cho biết điểm có đạt ngưỡng hay không. Từ 2.0, `dung` bằng 1 khi máy chốt đúng vật hoặc bỏ qua đúng một ảnh nền hay lớp ẩn. Cột này bằng 0 khi chốt nhầm hoặc bỏ sót vật. Điểm nằm từ 0 đến 1. Chọn tên tệp mới mỗi lần muốn giữ báo cáo cũ. Trong Excel, chọn Data → From Text/CSV, dấu phân cách là dấu phẩy. |
| `windows.cmd --camera 1` | Thử camera USB hoặc camera thứ hai. |
| `windows.cmd --threshold 0.90 --stable 10 --empty 6` | Yêu cầu nhiều bằng chứng hơn trước khi ghi nhận. Máy có thể bỏ qua nhiều vật hơn. |

## 5. Trình bày quy trình nhận diện

Chạy **Demo**, rồi mở webcam và đưa từng món vào. Khi dòng **Đã chốt** xuất hiện, lấy vật ra để minh họa sự khác biệt giữa kết quả cố định phía trên và bốn thanh điểm đang thay đổi. Nhấn **Enter** để kiểm tra một khung riêng trong lượt mới. Với `--threshold P`, máy thay cả ngưỡng trung bình, ngưỡng cho một ảnh và ngưỡng nền bằng P. Chốt nhanh vẫn cần đạt ít nhất 90% và không thấp hơn P. Với `--stable N`, máy tắt bỏ phiếu và chốt nhanh, yêu cầu đúng N khung liên tiếp đạt ngưỡng từng ảnh. Chế độ Demo dùng ảnh lặp với quy tắc cũ để kiểm tra từng nhãn. Muốn dùng số khung của bản 1.8, đặt `--stable 8 --empty 6`.

## 6. Thay mô hình

Trong Teachable Machine, chọn **Export Model → TensorFlow Lite → Floating point**. Đặt `model_unquant.tflite` và `labels.txt` vào thư mục `model-lop`, sao chép `model/bins.txt` vào cùng thư mục. Tên lớp phải khớp chính xác. Dùng `windows.cmd --model model-lop` để thử. Giữ thư mục này tách khỏi `model/`. Chế độ TFLite riêng chạy trực tiếp đầu ra mạng và không có hiệu chỉnh C. Bản TensorFlow.js trong `model/tfjs/` là bản 1.6.

Mã trong `bins.txt` khác chỉ số đầu ra của mạng. Mã 1, 2, 3, 4 tương ứng với bút, giấy, vở, sách. Mã 0 dùng phát hiện nền trống để bắt đầu lượt mới. Mã 5–7 dùng loại trừ và không cộng vào bộ đếm. Nhật ký thông thường ẩn tên các lớp bị loại. Lệnh kỹ thuật `--eval DIR --csv` giữ nhãn thật và dự đoán của cả tám lớp để phân tích lỗi.

Với mô hình cũ bảy lớp, giữ cả `labels.txt` và `bins.txt` của [bản 1.9](https://github.com/Carl3268/project-nova/tree/v1.9.0/model). Mã 4 của bản đó luôn bị ẩn. Tệp TFLite gốc đi kèm có bảy đầu ra. N.O.V.A. dùng đặc trưng trước lớp đầu ra này và đọc tám hàng trong `school.bin`. Để chạy riêng TFLite với tám nhãn, cần xuất một mô hình tám lớp từ Teachable Machine.

## 7. Kết quả lịch sử 1.0 và 1.1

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

Ví dụ, bản 1.1 chọn đúng nhãn cho cả 12 ảnh vỏ bim bim trong bộ cũ, nhưng chỉ **8/12** ảnh cho điểm vỏ từ 0,85 trở lên. Với 16 ảnh bao bì mới, bản 1.0 có **3** ảnh vừa đúng vừa đạt ngưỡng, bản 1.1 có **10**. Bộ lọc webcam còn đòi hỏi nhiều khung liên tiếp và một lượt nền trống. [Điểm, nhãn, kết quả hai bản và SHA-256 của từng ảnh](so-sanh.csv)

Trong 52 ảnh mới, ảnh lon, giấy và nền được lấy từ các ảnh gốc TrashNet khác với những ảnh đã dùng. Các góc chụp trong một bộ sưu tập có thể giống nhau. 16 ảnh vỏ lấy từ Open Food Facts, mỗi ảnh thuộc một mã sản phẩm khác nhau. Nhiều ảnh chụp mặt trước của gói còn nguyên dáng. Bài thử tại lớp cần có thêm bao rỗng, vật bị vò, mặt bạc và vùng chụp thật. Bản mới chọn giấy sai **4/16** lần trên bộ cũ, gồm hai lần thành lon và hai lần thành vỏ. Khi chuẩn bị quay, nên thử cả giấy màu và giấy vò.

Khi chạy `--image du-lieu/test/giay/trashnet-paper98.jpg`, bản 1.1 chọn đúng `giay` nhưng chỉ cho điểm khoảng **0,769**. Màn hình báo `Chua chac`. Có thể dùng chính ảnh này để giải thích vì sao chương trình chờ trước khi ghi nhận.

| Tình huống tại lớp | Giới hạn và cách kiểm tra |
|---|---|
| Hai vật xuất hiện cùng lúc, vật ngoài bốn loại | Mô hình cho một nhãn cho cả khung. Nó có thể rất tự tin với vật lạ. Cho từng món vào vùng chụp và thử cả tay, cốc hoặc chai ngoài tập học để quan sát lúc nào máy chọn nhầm. |
| Mặt bạc vỏ bim bim hoặc giấy in nhiều màu | Trong bộ mới, 6/16 ảnh bao bì bị gán nhãn khác. Thu thêm cả mặt trước, mặt sau, dạng phẳng và vò, với nhiều nhãn hàng trên cùng vùng chụp. |
| Ánh sáng đổi, vùng chụp tối, vật quá nhỏ hoặc bị bàn tay che | Chỉnh lại góc máy để vật nằm trong ô vuông. Thêm ảnh nền vùng chụp thật và ảnh các vật ở khoảng cách sẽ dùng. |
| Máy cũ, tốc độ webcam thấp | Khi vật đã rõ, có thể nhấn Enter để xét ngay một khung. Xem bộ đếm trên màn hình khi giữ vật yên. |

## 8. Quyền truy cập, dữ liệu và giấy phép

| Thành phần | Quyền cần dùng | Dữ liệu đi đâu? |
|---|---|---|
| C++ với webcam | Quyền **Camera** cho ứng dụng desktop. Trên Windows 11 bật **Settings → Privacy & security → Camera → Camera access** và **Let desktop apps access your camera**. | Chế độ nhận diện xử lý khung trong RAM trên laptop. Chế độ này không ghi ảnh, thu âm, tải ảnh lên mạng hay yêu cầu tài khoản. [Microsoft](https://support.microsoft.com/en-us/windows/privacy/manage-app-permissions-for-a-camera-in-windows) |
| C++ với ảnh hoặc demo | Quyền đọc tệp mô hình, nhãn và ảnh. | Có thể chạy ngoại tuyến sau khi cài phụ thuộc. `--csv` xuất kết quả ra màn hình, dấu `>` ghi bảng vào tệp do người dùng chọn. |
| Thu ảnh và huấn luyện trên web | Trình duyệt cần quyền camera khi chọn Webcam, hoặc quyền đọc các ảnh bạn chọn Upload. Mạng dùng để mở dịch vụ và thực hiện các bước xuất trực tuyến. | Tệp `.tm` **chứa ảnh mẫu**. Khi chia sẻ dự án của lớp, dùng ảnh vật và vùng chụp mà nhóm có quyền chia sẻ. Các tùy chọn lưu Drive hoặc xuất bản qua liên kết có thể tạo bản trực tuyến. |

## 9. Khi gặp lỗi

| Biểu hiện | Cách xử lý |
|---|---|
| `cmake` hoặc `cl` chưa được nhận diện | Mở đúng **x64 Native Tools Command Prompt for VS 2022**, kiểm tra lại workload C++ và CMake. Nếu dùng CMake riêng, chọn thêm CMake vào PATH khi cài. |
| `OpenCVConfig.cmake` hoặc `OpenVINOConfig.cmake` không tìm thấy | Mở File Explorer tìm tệp. So sánh với cột đường dẫn ở mục 2, đặt lại hai biến `RAC_...`. Nếu từng đổi compiler, cấu hình lại trong thư mục build mới. Các gói Windows trong hướng dẫn dùng MSVC x64. |
| Thiếu DLL OpenCV hoặc plugin CPU/TFLite | Với gói chạy sẵn, giải nén cả thư mục và mở `Chay.cmd`. Với bản tự build, giữ nguyên cấu trúc SDK và chạy qua `windows.cmd`. Script gọi `setupvars.bat` rồi thêm thư mục DLL của OpenCV vào PATH của phiên hiện tại. |
| Camera đen, lỗi mở thiết bị | Đóng Meet, ứng dụng Camera và Preview trên trình duyệt. Kiểm tra quyền camera rồi thử `--camera 0`, `--camera 1`. |
| Thông báo sai số lớp hoặc kiểu dữ liệu | Xuất lại **Standard image model / TensorFlow Lite / Floating point** có đủ tám lớp nếu dùng bảng nhãn mặc định và lấy đúng tệp nhãn đi kèm. Kiểm tra tên giữa `labels.txt` và `bins.txt`. |
| Bộ đếm đứng yên | Xem điểm dự đoán, đưa vật ra khỏi hình rồi thử lại. Nếu nền khó nhận, đổi vật và nhấn **Space**. |

## 10. Bản đồ mã nguồn và dữ liệu

| Tệp hoặc thư mục | Vai trò |
|---|---|
| `src/main.cpp` | Đọc tùy chọn, chạy webcam/ảnh/demo, đánh giá mô hình và điều phối chu kỳ. |
| `src/frame_worker.hpp`, `src/webcam.hpp` | Xử lý một ảnh trên luồng nền, nhận kết quả và giữ ảnh nhỏ của lần chốt gần nhất. |
| `src/vision.cpp`, `src/vision.hpp` | Cắt ảnh, chuẩn hóa RGB, hiển thị điểm và trạng thái. |
| `engine/model.cpp`, `engine/model.hpp` | Đọc, kiểm tra và chạy MobileNetV2 và DINOv2 bằng OpenVINO C++. |
| `src/calibration.hpp` | Lấy và so khớp năm mẫu trong phiên webcam. |
| `training/` | Mã huấn luyện, mã thử trên cảnh phòng và danh sách mã ảnh bổ sung. |
| `src/sorter.cpp`, `src/sorter.hpp` | Kiểm tra nhãn, ghi nhận và đếm khung liên tiếp. |
| `src/journal.cpp`, `src/journal.hpp` | Đếm lượt và ghi nhật ký CSV. |
| `CMakeLists.txt`, `engine/CMakeLists.txt`, `windows.cmd` | Cấu hình, tự biên dịch và chạy. |
| `tests/` | Kiểm thử C++ cho quy tắc quyết định và nhật ký CSV. |
| `PhanLoaiRac.tm`, `du-lieu/train/`, `du-lieu/test/`, `du-lieu/test-moi/` | Dự án huấn luyện, toàn bộ ảnh đã chuẩn bị và ảnh kiểm tra riêng. |
| `windows/` | Menu chạy, hướng dẫn nhanh, cấu hình build OpenCV và mã đóng gói bản Windows. |
| `docs/so-sanh.csv` | Kết quả và dấu vân tay SHA-256 cho 108 ảnh khi chạy từng phiên bản. |
| `model/` | TFLite và TensorFlow.js của bản 1.6, DINOv2, school.bin và cover.bin cho bản 2.0, nhãn, mã lớp và danh sách ảnh demo. |
| `du-lieu/nguon.csv`, `NOTICE.md`, `licenses/` | Nguồn từng ảnh, phép biến đổi, nguồn trọng số và các giấy phép. |

### Cách huấn luyện bản 1.1

Mô hình dùng **MobileNetV2 độ rộng 1,0**, đầu vào RGB 224 × 224, và thư viện mở **@teachablemachine/image 0.8.5** với TensorFlow.js 1.3.1. Mạng nền giữ nguyên trọng số. Global average pooling biến mỗi ảnh thành 1.280 đặc trưng. Phần học thêm gồm Dense 100 nút ReLU và Dense 4 nút softmax. Hàm `train()` của Teachable Machine dùng Adam, 28 epoch, batch 16, learning rate 0,001. Thư viện xáo trộn mẫu với seed `phanloai-lophoc-v2` và giữ khoảng 15% mỗi lớp để theo dõi trong quá trình học. Hai tập kiểm tra ở mục 7 được giữ riêng suốt bước này. [Mã nguồn thư viện học](https://github.com/googlecreativelab/teachablemachine-community/tree/master/libraries/image) · [Mô hình nền](https://storage.googleapis.com/teachable-machine-models/mobilenet_v2_weights_tf_dim_ordering_tf_kernels_1.00_224_no_top/model.json)

Trong 341 ảnh học có **94 ảnh ghép** từ vật và nền của tập học. Bản 1.1 bổ sung **53 ảnh vỏ** gồm 32 vùng bao bì trong bộ Store, 12 ảnh Nicla và 9 vùng ảnh DataCluster. Một số là các góc khác nhau của cùng gói. File `.tm` chứa toàn bộ ảnh và thông số huấn luyện. Trình duyệt có thể chọn mạng nền mặc định khác hoặc chia mẫu khác. Nếu cần tái hiện bản 1.1, lấy trọng số từ đúng phiên bản lịch sử.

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
