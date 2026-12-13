# Hướng dẫn kỹ thuật N.O.V.A.

[← Tổng quan và tải ứng dụng](../README.md)

Tài liệu này dùng đường dẫn tính từ thư mục gốc của dự án. Nếu bạn dùng bản Windows, chọn **Xuất dự án cho VS Code** để lấy thư mục có sẵn `Chay.cmd`, `bin` và mã nguồn. Nếu bạn clone repo, dùng `windows.cmd` để biên dịch theo mục 2.

[Ghi nhật ký CSV](NHAT-KY.md) · [Đóng gói cho Windows](DONG-GOI.md)

## 1. Thu mẫu và huấn luyện

Trong **Thu mẫu**, dùng **1** cho bút, **2** cho giấy rời và **3** cho vở. Mỗi lần bấm lưu vùng giữa khung hình thành ảnh 224 × 224 trong `Pictures/NOVA-mau`. Bấm Q để kết thúc. Ảnh thu thêm chỉ có tác dụng sau khi huấn luyện lại.

Dùng Chrome hoặc Edge mở [Teachable Machine](https://teachablemachine.withgoogle.com/train), chọn **Open project from file** và mở `PhanLoaiRac.tm`. Thêm ảnh vào các lớp `but`, `giay`, `vo`. Giữ bốn lớp còn lại để mô hình có thể nhận ra các trường hợp cần bỏ qua. Bấm **Train Model**, thử trên vật chưa dùng khi học, rồi xuất theo mục 6.

Để hạn chế nhầm lẫn, hãy chụp cả bìa, gáy, vở mở và giấy rời trên cùng mặt bàn. Với bút, lấy trọn thân bút và thay đổi góc đặt. Tách các vật và buổi chụp dùng kiểm tra trước khi tăng cường dữ liệu.

![Giao diện nhận diện bút](giao-dien.png)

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

Mô hình dùng MobileNetV2 để trích 1.280 đặc trưng cho mỗi ảnh, sau đó học lớp ẩn 100 nút ReLU và lớp softmax bảy nhãn. Phiên bản 1.6 giữ nguyên bộ trích đặc trưng, huấn luyện lại phần phân loại bằng thư viện Teachable Machine với seed `nova-16`, 28 epoch, batch 16 và tốc độ học 0,001. Mỗi ảnh học mới có bản gốc và chín biến thể trong quá trình trích đặc trưng, gồm đổi góc, lật, thay đổi vùng cắt, độ sáng và màu. Các biến thể không được tính là ảnh gốc độc lập. Huấn luyện lại bằng giao diện web có thể cho trọng số khác.

Sau khi học, mô hình kết hợp thêm một bộ phân loại ridge để giảm nhầm lẫn giữa giấy và vở. Với X là 886 hàng đặc trưng học chuẩn hóa L2 và Y là nhãn one-hot, trọng số bổ sung là `2 Xᵀ (XXᵀ + 10 I)⁻¹ Y`. Trọng số này tác động lên đặc trưng gốc trước softmax. Hai nút ReLU đối dấu cho mỗi lớp biểu diễn phần tuyến tính, dùng 14 nút không kích hoạt trên tập học. Cả TFLite và TensorFlow.js đã tích hợp bước này. Xuất lại bằng Teachable Machine thông thường sẽ không có phần ridge.

| Bước | Chương trình thực hiện |
|---|---|
| Đọc ảnh | OpenCV đọc từng khung từ webcam. Cạnh của hình vuông ở giữa bằng cạnh ngắn của khung. Giao diện hiển thị vùng này. |
| Chuẩn hóa | Thu hình vuông về 224 × 224, đổi BGR sang RGB, chuyển sang Float32 theo `pixel / 127.5 - 1`. |
| Tính điểm | OpenVINO chạy mô hình TFLite trên CPU. Đầu vào có kích thước `[1,224,224,3]`, đầu ra softmax có kích thước `[1,7]`. Chương trình đọc tên lớp từ `labels.txt` rồi tra `bins.txt` để tìm mã lớp. |
| Bắt đầu lượt | Webcam sẵn sàng ngay khi mở. Sau mỗi lượt đã tính, cần **6 khung liên tiếp** có nhãn nền trống đạt **0,85**, hoặc nhấn **Space** để bắt đầu lượt mới. |
| Ghi nhận | Một trong ba nhãn hiển thị phải đứng đầu **8 khung liên tiếp**, mỗi khung đạt ít nhất **0,85**. Đổi nhãn hoặc tụt điểm sẽ ngắt chuỗi. Ảnh tĩnh chỉ xét một lần. |

**Các lệnh dùng trong lớp** chạy từ thư mục gốc. Trong gói Windows có sẵn, thay `windows.cmd` bằng `Chay.cmd`. Trên Linux dùng `./build/phanloairac`.

| Lệnh | Tác dụng |
|---|---|
| `windows.cmd --demo` | Chạy mô hình thật trên chuỗi ảnh tĩnh nền → bút → nền → giấy → nền → vở → nền. Mỗi ảnh giữ nguyên trong nhiều khung mô phỏng. |
| `windows.cmd --demo --show` | Hiển thị chuỗi nói trên giao diện giống chế độ webcam. |
| `windows.cmd --image du-lieu/test/giay/trashnet-paper98.jpg` | In ba điểm hiển thị cho một ảnh. Thêm `--show` để xem giao diện. |
| `windows.cmd --eval du-lieu/test` | Đếm số đúng ở ngưỡng đã chọn và số ảnh bỏ qua đúng. |
| `windows.cmd --eval du-lieu/test-moi --csv > ket-qua.csv` | Xuất từng ảnh với các cột `tep,nhan_that,du_doan,diem,dat_nguong,dung`. Hai cờ cuối dùng 1 hoặc 0. Điểm nằm từ 0 đến 1. Chọn tên tệp mới mỗi lần muốn giữ báo cáo cũ. Trong Excel, chọn Data → From Text/CSV, dấu phân cách là dấu phẩy. |
| `windows.cmd --camera 1` | Thử camera USB hoặc camera thứ hai. |
| `windows.cmd --threshold 0.90 --stable 10 --empty 6` | Yêu cầu nhiều bằng chứng hơn trước khi ghi nhận. Máy có thể bỏ qua nhiều vật hơn. |

## 5. Trình bày quy trình nhận diện

Chạy **Demo**, sau đó đưa từng món vào webcam. Nhãn đứng đầu trong cả bảy lớp quyết định kết quả. Nếu lớp đó bị ẩn hoặc điểm dưới ngưỡng, màn hình báo **Chưa nhận diện**. Ba thanh điểm vẫn giữ nguyên giá trị gốc nên tổng có thể thấp hơn 100%. Nhấn **Space** để chủ động chuyển lượt.

## 6. Thay mô hình

Trong Teachable Machine, chọn **Export Model → TensorFlow Lite → Floating point**. Đặt `model_unquant.tflite` và `labels.txt` vào thư mục `model-lop`, sao chép `model/bins.txt` vào cùng thư mục. Tên lớp phải khớp chính xác. Dùng `windows.cmd --model model-lop` để thử. Bản TensorFlow.js tương ứng của mô hình mặc định nằm trong `model/tfjs/`.

Mã trong `bins.txt` khác chỉ số đầu ra của mạng. Mã 1, 2, 3 tương ứng với bút, giấy, vở. Mã 0 dùng phát hiện nền trống để bắt đầu lượt mới. Mã 4–6 dùng loại trừ và không cộng vào bộ đếm. Nhật ký thông thường ẩn tên các lớp bị loại. Lệnh kỹ thuật `--eval DIR --csv` giữ nhãn thật và dự đoán của cả bảy lớp để phân tích lỗi.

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
| Hai vật xuất hiện cùng lúc, vật ngoài ba loại | Mô hình cho một nhãn cho cả khung. Nó có thể rất tự tin với vật lạ. Cho từng món vào vùng chụp và thử cả tay, bút hoặc chai ngoài tập học để quan sát lúc nào máy chọn nhầm. |
| Mặt bạc vỏ bim bim hoặc giấy in nhiều màu | Trong bộ mới, 6/16 ảnh bao bì bị gán nhãn khác. Thu thêm cả mặt trước, mặt sau, dạng phẳng và vò, với nhiều nhãn hàng trên cùng vùng chụp. |
| Ánh sáng đổi, vùng chụp tối, vật quá nhỏ hoặc bị bàn tay che | Chỉnh lại góc máy để vật nằm trong ô vuông. Thêm ảnh nền vùng chụp thật và ảnh các vật ở khoảng cách sẽ dùng. |
| Máy cũ, tốc độ webcam thấp | Tám khung có thể mất nhiều thời gian hơn. Xem bộ đếm trên màn hình khi giữ vật yên. |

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
| Thông báo sai số lớp hoặc kiểu dữ liệu | Xuất lại **Standard image model / TensorFlow Lite / Floating point** có đủ bảy lớp cho bản 1.6 và lấy đúng tệp nhãn đi kèm. Kiểm tra tên giữa `labels.txt` và `bins.txt`. |
| Bộ đếm đứng yên | Xem điểm dự đoán, đưa vật ra khỏi hình rồi thử lại. Nếu nền khó nhận, đổi vật và nhấn **Space**. |

## 10. Bản đồ mã nguồn và dữ liệu

| Tệp hoặc thư mục | Vai trò |
|---|---|
| `src/main.cpp` | Đọc tùy chọn, chạy webcam/ảnh/demo, đánh giá mô hình và điều phối chu kỳ. |
| `src/vision.cpp`, `src/vision.hpp` | Cắt ảnh, chuẩn hóa RGB, hiển thị điểm và trạng thái. |
| `engine/model.cpp`, `engine/model.hpp` | Đọc, kiểm tra và chạy TFLite bằng OpenVINO C++. |
| `src/sorter.cpp`, `src/sorter.hpp` | Kiểm tra nhãn, ghi nhận và đếm khung liên tiếp. |
| `src/journal.cpp`, `src/journal.hpp` | Đếm lượt và ghi nhật ký CSV. |
| `CMakeLists.txt`, `engine/CMakeLists.txt`, `windows.cmd` | Cấu hình, tự biên dịch và chạy. |
| `tests/` | Kiểm thử C++ cho quy tắc quyết định và nhật ký CSV. |
| `PhanLoaiRac.tm`, `du-lieu/train/`, `du-lieu/test/`, `du-lieu/test-moi/` | Dự án huấn luyện, toàn bộ ảnh đã chuẩn bị và ảnh kiểm tra riêng. |
| `windows/` | Menu chạy, hướng dẫn nhanh, cấu hình build OpenCV và mã đóng gói bản Windows. |
| `docs/so-sanh.csv` | Kết quả và dấu vân tay SHA-256 cho 108 ảnh khi chạy từng phiên bản. |
| `model/` | Bản TFLite có trọng số đã học, bản TensorFlow.js tương ứng, nhãn, mã lớp và danh sách ảnh demo. |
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
