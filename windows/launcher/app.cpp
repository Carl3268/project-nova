// SPDX-License-Identifier: MIT
#define UNICODE
#define _UNICODE
#define NOMINMAX
#include <windows.h>
#include <commctrl.h>
#include <shlobj.h>
#include <filesystem>
#include <fstream>
#include <string>
#include <vector>
#include <stdexcept>
#include <zlib.h>
#include "log_path.hpp"

namespace fs = std::filesystem;
using std::wstring;

struct Entry {
    const wchar_t* name;
    DWORD offset, compressed, bytes;
    bool runtime;
};
constexpr Entry files[] = {
#include "files.inc"
};

enum { Demo=101, Camera, Evaluate, Hardware, Export, Capture, Logs, Title=110, Subtitle, Status, Output,
       CameraID=120, Port, AutoLog };
HWND window;
HFONT titleFont;
HANDLE process;
fs::path session;
bool secondSet, thirdSet;
bool installing;
wstring report;

void setText(int id, const wstring& text) {
    SetDlgItemTextW(window,id,text.c_str());
}
void note(const wchar_t* text) {
    MessageBoxW(window,text,L"Project N.O.V.A.",MB_OK|MB_ICONINFORMATION);
}
fs::path createFolder(const fs::path& base) {
    GUID id{};
    wchar_t name[50]{};
    if (FAILED(CoCreateGuid(&id)) || !StringFromGUID2(id,name,50))
        throw std::runtime_error("GUID");
    auto path=base/(wstring(L"NOVA-")+name);
    if (!fs::create_directory(path)) throw std::runtime_error("Folder");
    return path;
}
void removeSession(const fs::path& path) {
    std::error_code ec;
    if (!path.empty()) fs::remove_all(path,ec);
}
void extract(const fs::path& dir, bool full) {
    auto resource=FindResourceW(nullptr,MAKEINTRESOURCEW(10),RT_RCDATA);
    if (!resource) throw std::runtime_error("Data");
    auto data=static_cast<const Bytef*>(LockResource(LoadResource(nullptr,resource)));
    DWORD size=SizeofResource(nullptr,resource);
    if (!data) throw std::runtime_error("Resource");
    for (const auto& file:files) {
        if (!full && !file.runtime) continue;
        if (file.offset>size || file.compressed>size-file.offset)
            throw std::runtime_error("Size");
        std::vector<Bytef> buffer(file.bytes+1);
        uLongf bytes=static_cast<uLongf>(buffer.size());
        if (uncompress(buffer.data(),&bytes,data+file.offset,file.compressed)!=Z_OK || bytes!=file.bytes)
            throw std::runtime_error("Checksum");
        auto target=dir/file.name;
        fs::create_directories(target.parent_path());
        std::ofstream out(target,std::ios::binary);
        out.write(reinterpret_cast<const char*>(buffer.data()),bytes);
        out.close();
        if (!out) throw std::runtime_error("Write");
    }
}
void exportProject() {
    IFileOpenDialog* dialog=nullptr;
    if (FAILED(CoCreateInstance(CLSID_FileOpenDialog,nullptr,CLSCTX_INPROC_SERVER,IID_PPV_ARGS(&dialog)))) {
        note(L"Không mở được hộp chọn thư mục.");
        return;
    }
    dialog->SetOptions(FOS_PICKFOLDERS|FOS_FORCEFILESYSTEM|FOS_PATHMUSTEXIST);
    dialog->SetTitle(L"Chọn nơi tạo thư mục project-nova");
    IShellItem* item=nullptr;
    PWSTR selected=nullptr;
    if (SUCCEEDED(dialog->Show(window)) && SUCCEEDED(dialog->GetResult(&item))) {
        item->GetDisplayName(SIGDN_FILESYSPATH,&selected);
        item->Release();
    }
    dialog->Release();
    if (!selected) return;
    fs::path base(selected);
    CoTaskMemFree(selected);
    auto target=base/L"project-nova";
    if (fs::exists(target)) {
        note(L"Đã có thư mục project-nova. Hãy chọn nơi khác để giữ các tệp của bạn.");
        return;
    }
    setText(Status,L"Đang xuất dự án…");
    UpdateWindow(window);
    auto staging=createFolder(base);
    try {
        extract(staging,true);
        if (!MoveFileW(staging.c_str(),target.c_str())) throw std::runtime_error("Move");
    } catch (...) {
        removeSession(staging);
        throw;
    }
    setText(Status,L"Đã xuất dự án");
    setText(Output,L"Mở thư mục này trong VS Code rồi chọn Terminal > Run Task > NOVA · Demo.\r\n\r\n"+
        target.wstring()+L"\r\n\r\nXem NOVA.txt để chạy mô phỏng Uno bằng Wokwi.");
    ShellExecuteW(window,L"open",target.c_str(),nullptr,nullptr,SW_SHOWNORMAL);
}
bool runtimeReady() {
    wchar_t dir[MAX_PATH]{};
    if (!GetSystemDirectoryW(dir,MAX_PATH)) return false;
    for (auto dll:{L"msvcp140.dll",L"vcruntime140.dll",L"vcruntime140_1.dll",L"concrt140.dll"})
        if (!fs::is_regular_file(fs::path(dir)/dll)) return false;
    return true;
}
void fallback() {
    setText(Status,L"Cần Microsoft Visual C++ Redistributable x64");
    setText(Output,L"Cài bản x64 của Microsoft rồi thử lại.\r\nhttps://aka.ms/vs/17/release/vc_redist.x64.exe");
    if (MessageBoxW(window,L"Mở liên kết tải Visual C++ x64 của Microsoft trong trình duyệt?",
        L"Microsoft Visual C++",MB_YESNO|MB_ICONQUESTION)==IDYES)
        ShellExecuteW(window,L"open",L"https://aka.ms/vs/17/release/vc_redist.x64.exe",nullptr,nullptr,SW_SHOWNORMAL);
}
void busy(bool state) {
    for (int id=Demo;id<=Logs;++id) EnableWindow(GetDlgItem(window,id),!state);
    EnableWindow(GetDlgItem(window,AutoLog),!state);
    EnableWindow(GetDlgItem(window,CameraID),!state);
    EnableWindow(GetDlgItem(window,Port),!state);
    EnableWindow(GetDlgItem(window,IDCANCEL),!state);
    if (state) SetTimer(window,1,200,nullptr);
    else KillTimer(window,1);
}
void offerRuntime() {
    if (MessageBoxW(window,L"Cần Microsoft Visual C++ x64. Tải và cài bằng WinGet ngay? Windows có thể yêu cầu quyền quản trị.",
                    L"Microsoft Visual C++",MB_YESNO|MB_ICONQUESTION)!=IDYES) return;
    wchar_t base[MAX_PATH]{};
    if (FAILED(SHGetFolderPathW(window,CSIDL_LOCAL_APPDATA,nullptr,0,base))) return fallback();
    auto exe=fs::path(base)/L"Microsoft\\WindowsApps\\winget.exe";
    STARTUPINFOW si{};
    si.cb=sizeof(si);
    PROCESS_INFORMATION pi{};
    wstring cmd=L"winget.exe install --exact --id Microsoft.VCRedist.2015+.x64 --source winget";
    if (!CreateProcessW(exe.c_str(),cmd.data(),nullptr,nullptr,FALSE,CREATE_NEW_CONSOLE,
                        nullptr,base,&si,&pi)) return fallback();
    CloseHandle(pi.hThread);
    process=pi.hProcess;
    installing=true;
    busy(true);
    setText(Status,L"Đang cài Visual C++ x64…");
    setText(Output,L"Làm theo hướng dẫn trong cửa sổ WinGet rồi chọn lại chế độ cần chạy.");
}

void launch(const wstring& args, const wchar_t* workDir = nullptr) {
    if (session.empty()) {
        setText(Status,L"Đang chuẩn bị mô hình và thư viện…");
        UpdateWindow(window);
        auto dir=createFolder(fs::temp_directory_path());
        try {
            extract(dir,false);
            session=dir;
        } catch (...) {
            removeSession(dir);
            throw;
        }
    }
    auto exe=session/L"bin\\phanloairac.exe";
    wstring line=L"\""+exe.wstring()+L"\" "+args;
    SECURITY_ATTRIBUTES security{sizeof(SECURITY_ATTRIBUTES),nullptr,TRUE};
    HANDLE log=CreateFileW((session/L"result.txt").c_str(),GENERIC_WRITE,FILE_SHARE_READ,
                            &security,CREATE_ALWAYS,FILE_ATTRIBUTE_NORMAL,nullptr);
    if (log==INVALID_HANDLE_VALUE) throw std::runtime_error("Log");
    HANDLE input=CreateFileW(L"NUL",GENERIC_READ,FILE_SHARE_READ|FILE_SHARE_WRITE,
                             &security,OPEN_EXISTING,0,nullptr);
    STARTUPINFOW si{};
    si.cb=sizeof(si);
    si.dwFlags=STARTF_USESTDHANDLES;
    si.hStdOutput=si.hStdError=log;
    si.hStdInput=input;
    PROCESS_INFORMATION pi{};
    BOOL ok=CreateProcessW(exe.c_str(),line.data(),nullptr,nullptr,TRUE,CREATE_NO_WINDOW,
                           nullptr,workDir ? workDir : session.c_str(),&si,&pi);
    DWORD error=GetLastError();
    CloseHandle(log);
    if (input!=INVALID_HANDLE_VALUE) CloseHandle(input);
    if (!ok) {
        setText(Status,L"Không mở được ứng dụng");
        setText(Output,L"Mã lỗi Windows "+std::to_wstring(error));
        return;
    }
    process=pi.hProcess;
    CloseHandle(pi.hThread);
    busy(true);
    setText(Status,secondSet ? L"Đang kiểm tra bộ 56 ảnh…" :
        args==L"--eval du-lieu/test-la" ? L"Đang kiểm tra 24 ảnh vật lạ…" :
        args==L"--eval du-lieu/test-moi" ? L"Đang kiểm tra bộ 52 ảnh…" : L"Đang chạy • Nhấn Q hoặc Esc trong cửa sổ ảnh để dừng");
}
void finished() {
    if (!process || WaitForSingleObject(process,0)!=WAIT_OBJECT_0) return;
    DWORD exitCode=1;
    GetExitCodeProcess(process,&exitCode);
    CloseHandle(process);
    process=nullptr;
    busy(false);
    if (installing) {
        installing=false;
        if (!runtimeReady()) return fallback();
        setText(Status,L"Đã có Visual C++ x64");
        setText(Output,L"Chọn lại chế độ bạn muốn chạy.");
        return;
    }
    std::ifstream in(session/L"result.txt");
    std::string line;
    while (std::getline(in,line)) {
        int length = MultiByteToWideChar(CP_UTF8,0,line.c_str(),-1,nullptr,0);
        if (length > 0) {
            std::vector<wchar_t> wide(length);
            MultiByteToWideChar(CP_UTF8,0,line.c_str(),-1,wide.data(),length);
            report += wide.data();
        }
        report+=L"\r\n";
        if (report.size()>26000) report.erase(0,8000);
    }
    if (exitCode) {
        report+=L"\r\nMã thoát Windows "+std::to_wstring(exitCode);
        setText(Status,L"Ứng dụng dừng do lỗi");
        setText(Output,report);
        if (exitCode==0xc0000135 || exitCode==0xc0000139) offerRuntime();
        return;
    }
    if (secondSet) {
        secondSet=false;
        report+=L"\r\nBộ 52 ảnh\r\n";
        setText(Output,report);
        launch(L"--eval du-lieu/test-moi");
        return;
    }
    if (thirdSet) {
        thirdSet=false;
        report+=L"\r\nBộ 24 vật lạ\r\n";
        setText(Output,report);
        launch(L"--eval du-lieu/test-la");
        return;
    }
    setText(Status,L"Hoàn tất");
    setText(Output,report.empty()?L"Đã đóng cửa sổ ảnh.":report);
}
void start(int id) {
    if (id==Export) return exportProject();
    if (id==Logs) {
        auto path=default_log_dir();
        fs::create_directories(path);
        if (reinterpret_cast<INT_PTR>(ShellExecuteW(window,L"open",path.c_str(),nullptr,nullptr,SW_SHOWNORMAL))<=32)
            setText(Output,L"Thư mục nhật ký: "+path.wstring());
        return;
    }
    const wstring logging=IsDlgButtonChecked(window,AutoLog)==BST_CHECKED ? L" --log" : L"";
    if (!runtimeReady()) return offerRuntime();
    secondSet=thirdSet=id==Evaluate;
    report.clear();
    if (id==Demo) {
        setText(Output,L"Ảnh mẫu lần lượt đi qua ba thùng mô phỏng. Cửa sổ ảnh tự đóng sau khi chạy xong.");
        return launch(L"--demo --show"+logging);
    }
    if (id==Evaluate) {
        report=L"Bộ 56 ảnh\r\n";
        setText(Output,L"Đang đánh giá trên ba bộ ảnh đã gắn nhãn.");
        return launch(L"--eval du-lieu/test");
    }
    BOOL valid=FALSE;
    UINT index=GetDlgItemInt(window,CameraID,&valid,FALSE);
    if (!valid || index>99) return note(L"Nhập số camera từ 0 đến 99.");
    if (id==Capture) {
        wchar_t pictures[MAX_PATH]{};
        if (FAILED(SHGetFolderPathW(window,CSIDL_MYPICTURES|CSIDL_FLAG_CREATE,nullptr,0,pictures)))
            return note(L"Không tìm thấy thư mục Pictures.");
        report=wstring(L"Ảnh được lưu trong ")+pictures+L"\\NOVA-mau\r\n";
        setText(Output,report+L"Phím 0 khay trống, 1 lon, 2 giấy, 3 vỏ bim bim, 4 vật lạ. Bấm Q để thoát.");
        return launch(L"--collect NOVA-mau "+std::to_wstring(index),pictures);
    }
    wstring args=L"--camera "+std::to_wstring(index);
    if (id==Hardware) {
        wchar_t input[16]{};
        GetDlgItemTextW(window,Port,input,16);
        wstring port(input);
        if (port.size()<4 || port.size()>7 || port.substr(0,3)!=L"COM" ||
            port[3]==L'0' || port.find_first_not_of(L"0123456789",3)!=wstring::npos)
            return note(L"Nhập cổng Arduino, ví dụ COM3.");
        wstring question=L"Gửi lệnh điều khiển servo thật qua "+port+L"? Hãy để khay trống và đóng Serial Monitor.";
        if (MessageBoxW(window,question.c_str(),L"Arduino",MB_YESNO|MB_DEFBUTTON2|MB_ICONQUESTION)!=IDYES) return;
        args+=L" --port "+port;
    }
    setText(Output,L"Để khay trống cho tới khi máy sẵn sàng. Đưa một vật vào giữa khung, rút tay ra và giữ vật yên. Để khay trống trước lượt tiếp theo.");
    launch(args+logging);
}
INT_PTR CALLBACK handler(HWND hwnd,UINT msg,WPARAM wp,LPARAM) {
    try {
        switch (msg) {
        case WM_INITDIALOG: {
            window=hwnd;
            titleFont=CreateFontW(-MulDiv(19,GetDpiForWindow(hwnd),72),0,0,0,FW_BOLD,0,0,0,
                DEFAULT_CHARSET,0,0,CLEARTYPE_QUALITY,0,L"Segoe UI");
            SendDlgItemMessageW(hwnd,Title,WM_SETFONT,reinterpret_cast<WPARAM>(titleFont),TRUE);
            SendDlgItemMessageW(hwnd,CameraID,EM_SETLIMITTEXT,2,0);
            SendDlgItemMessageW(hwnd,Port,EM_SETLIMITTEXT,7,0);
            setText(CameraID,L"0");
            setText(Port,L"COM3");
            CheckDlgButton(hwnd,AutoLog,BST_CHECKED);
            setText(Output,L"Chọn Demo 3 thùng để thử bằng ảnh mẫu.\r\n\r\nMở webcam dùng camera đã chọn và mô phỏng phân loại. Chỉ chế độ Chạy với Arduino điều khiển servo qua cổng COM.\r\n\r\nBấm Mở nhật ký để xem kết quả mỗi phiên trong Documents\\NOVA\\Nhat-ky. CSV không lưu ảnh.");
            return TRUE;
        }
        case WM_COMMAND: {
            int id=LOWORD(wp);
            if (process) return TRUE;
            if (id==IDCANCEL) EndDialog(hwnd,0);
            else if (id>=Demo && id<=Logs && HIWORD(wp)==BN_CLICKED) start(id);
            else return FALSE;
            return TRUE;
        }
        case WM_TIMER: finished(); return TRUE;
        case WM_CLOSE:
            if (process) note(L"Hãy đóng cửa sổ ảnh bằng Q hoặc đợi tác vụ hoàn tất.");
            else EndDialog(hwnd,0);
            return TRUE;
        }
    } catch (const std::exception&) {
        setText(Status,L"Không thể chuẩn bị tệp");
        setText(Output,L"Kiểm tra dung lượng trống và quyền ghi thư mục. Nếu tệp tải chưa đủ, hãy tải lại NOVA.exe.");
        return TRUE;
    }
    return FALSE;
}
// Exercise the exact embedded runtime on a clean machine. No webcam, COM or installer.
int selfTest() {
    fs::path dir;
    int result=1;
    try {
        dir=createFolder(fs::temp_directory_path());
        extract(dir,false);
        const auto exe=dir/L"bin/phanloairac.exe";
        wstring cmd=L"\""+exe.wstring()+L"\" --demo --log-dir smoke";
        STARTUPINFOW si{};
        si.cb=sizeof(si);
        PROCESS_INFORMATION pi{};
        if (!CreateProcessW(exe.c_str(),cmd.data(),nullptr,nullptr,FALSE,CREATE_NO_WINDOW,
                           nullptr,dir.c_str(),&si,&pi)) throw std::runtime_error("Start demo");
        CloseHandle(pi.hThread);
        DWORD code=1;
        WaitForSingleObject(pi.hProcess,INFINITE);
        GetExitCodeProcess(pi.hProcess,&code);
        CloseHandle(pi.hProcess);
        if (code==0) {
            for (const auto& entry:fs::directory_iterator(dir/L"smoke")) {
                std::ifstream csv(entry.path()/L"luot.csv");
                int rows=0;
                std::string line;
                while (std::getline(csv,line))
                    if (line.find(",mo_phong,")!=std::string::npos) ++rows;
                if (rows==3) result=0;
            }
        }
    } catch (const std::exception&) { result=1; }
    removeSession(dir);
    return result;
}

int WINAPI wWinMain(HINSTANCE instance,HINSTANCE,PWSTR args,int) {
    if (wstring(args)==L"--self-test") return selfTest();
    HRESULT com=CoInitializeEx(nullptr,COINIT_APARTMENTTHREADED);
    INITCOMMONCONTROLSEX controls{sizeof(controls),ICC_STANDARD_CLASSES};
    InitCommonControlsEx(&controls);
    auto result=DialogBoxW(instance,MAKEINTRESOURCEW(100),nullptr,handler);
    if (result==-1) MessageBoxW(nullptr,L"Không thể tạo cửa sổ N.O.V.A.",L"N.O.V.A.",MB_ICONERROR);
    removeSession(session);
    if (titleFont) DeleteObject(titleFont);
    if (SUCCEEDED(com)) CoUninitialize();
    return result==-1 ? 1 : 0;
}
