# Tạo và kiểm tra NOVA.exe

Chỉ cần chạy thử? Tải [NOVA.exe cho Windows x64](https://github.com/Carl3268/project-nova/releases/download/v2.0.0/NOVA.exe) và mở **Demo**. Phần dưới dành cho người muốn tạo lại ứng dụng hoặc kiểm tra cách phát hành.

## Biên dịch từ mã nguồn

Dùng Windows x64, Visual Studio 2022 với **Desktop development with C++** và Windows SDK, CMake 3.21 trở lên, Python 3.12 x64 có pip và 7-Zip. Kiểm tra `7z` và `cmake` trong PATH. Từ thư mục gốc, mở PowerShell và chạy

```powershell
py -3.12 windows/build.py --download
```

Lệnh trên tải OpenCV 4.11.0 từ GitHub và wheel OpenVINO 2025.4.0 từ PyPI vào thư mục tạm, đối chiếu SHA-256 của cả hai trước khi giải nén. Ứng dụng dùng CPU. Trình đóng gói chạy CTest, đối chiếu phiên bản chương trình, manifest và hộp thoại với `windows/VERSION`, kiểm tra nội dung nhúng và chạy demo trong gói. Kết quả là `dist/NOVA.exe` và `dist/NOVA.exe.sha256`. Nếu thư mục đã có bản cũ, dùng `--out dist/lan-2` để giữ nguyên bản đó.

Để tự chuẩn bị SDK và build ngoại tuyến, giải nén tệp Windows chính thức của OpenCV, giữ cả `build` và `sources`. Giải nén nguyên wheel OpenVINO vào một thư mục có cả `openvino` và `openvino-2025.4.0.dist-info`. Lệnh ví dụ dùng hai thư mục này

```powershell
py -3.12 windows/build.py --opencv C:\AI\opencv --openvino C:\AI\ov-goi
```

## Kiểm tra một bản đã tải

Chạy trong thư mục chứa hai tệp bằng PowerShell. Lệnh tự kiểm tra không mở camera, không chạy trình cài đặt.

```powershell
$expected = ((Get-Content .\NOVA.exe.sha256 -Raw).Trim() -split '\s+')[0]
if ((Get-FileHash .\NOVA.exe -Algorithm SHA256).Hash -ne $expected) { throw 'Sai SHA-256' }
$p = Start-Process .\NOVA.exe -ArgumentList '--self-test' -Wait -PassThru
if ($p.ExitCode -ne 0) { throw 'Demo hoac CSV gap loi' }
```

SHA-256 đối chiếu nội dung với đúng bản phát hành, không thay thế chữ ký số. Biên dịch trên máy khác hoặc với phiên bản công cụ khác có thể tạo tệp có mã băm khác.

## Các bước đóng gói

1. [build.py](../windows/build.py) biên dịch C++17 với CMake, chạy kiểm thử và gọi [dong-goi.cmake](../windows/dong-goi.cmake) để tạo thư mục chạy chứa OpenCV, OpenVINO, oneTBB, thông báo giấy phép và ba bộ ảnh đánh giá.
2. [pack.py](../windows/launcher/pack.py) nén zlib riêng từng tệp vào `payload.bin` và tạo bảng vị trí `files.inc`. Chỉ lấy 161 ảnh đánh giá theo `du-lieu/nguon.csv`. Bản chạy và thư mục xuất VS Code bỏ qua `du-lieu/train`, `PhanLoaiRac.tm` và `model/tfjs`. Chúng vẫn có trong kho mã nguồn. Bộ đóng gói bỏ qua ảnh thu tại nhà, nhật ký và các phần cài đặt cũ. Nếu thêm mã mới, kiểm tra danh sách ở hàm `collect`.
3. [CMake của trình mở](../windows/launcher/CMakeLists.txt) biên dịch [app.cpp](../windows/launcher/app.cpp), giao diện [app.rc](../windows/launcher/app.rc), manifest và phần giải nén của zlib đi cùng OpenCV. Khi sử dụng, trình mở chỉ bung các tệp chạy vào thư mục tạm riêng cho từng phiên. Khi thu mẫu chỉ cần phần chạy. Mô hình được giải nén khi nhận diện. Ảnh đánh giá chỉ cần cho demo và kiểm tra. Năm phần nhị phân DINOv2 được ghi nối tiếp thành một tệp trong thư mục tạm. **Xuất dự án cho VS Code** giữ năm phần riêng, giải nén toàn bộ nội dung gói và từ chối ghi đè thư mục đã tồn tại.
4. [verify.py](../windows/launcher/verify.py) đọc tài nguyên PE, kiểm tra manifest, nút tiếng Việt và đối chiếu từng tệp đã giải nén với nguồn. Sau đó `NOVA.exe --self-test` chạy demo từ chính gói và kiểm tra bốn lượt nhận diện.

## Phát hành trên GitHub

Quy trình [windows.yml](https://github.com/Carl3268/project-nova/blob/main/.github/workflows/windows.yml) chạy khi đẩy thay đổi `windows/VERSION` lên `main` hoặc chọn **Run workflow** trên nhánh này. Khi ra bản mới, cập nhật số phiên bản trong CMake, tệp tài nguyên, liên kết tải và tài liệu cùng đợt. Chỉ bước phát hành có quyền ghi. Bước này xác minh lại SHA-256 và tạo release mới với tag trỏ vào chính commit đã kiểm thử. Nếu đã có tag phát hành cùng tên, quy trình không thay thế bản đó.
