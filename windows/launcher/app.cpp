// SPDX-License-Identifier: MIT
#define UNICODE
#define _UNICODE
#define NOMINMAX
#include <windows.h>
#include <commctrl.h>
#include <commdlg.h>
#include <shlobj.h>
#include <filesystem>
#include <fstream>
#include <string>
#include <string_view>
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

enum { Demo=101, Camera, Evaluate, Photo, Export, Capture, Logs, Title=110, Subtitle, Status, Output,
       CameraID=120, AutoLog=122 };
HWND window;
HFONT titleFont;
HANDLE process;
fs::path session;
enum Parts : unsigned { Tools=1, Brain=2, Photos=4, Full=8 };
unsigned extracted = 0;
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
// One shared 64 KiB output block, including for the largest DLL.
void unpack(const Entry& file, const Bytef* input, std::ofstream& out,
            std::vector<Bytef>& block) {
    z_stream stream{};
    stream.next_in=const_cast<Bytef*>(input);
    stream.avail_in=file.compressed;
    if (inflateInit(&stream)!=Z_OK) throw std::runtime_error("Inflate");
    int result;
    do {
        stream.next_out=block.data();
        stream.avail_out=static_cast<uInt>(block.size());
        result=inflate(&stream,Z_NO_FLUSH);
        if (stream.total_out>file.bytes || (result!=Z_OK && result!=Z_STREAM_END)) break;
        out.write(reinterpret_cast<const char*>(block.data()),block.size()-stream.avail_out);
    } while (out && result==Z_OK);
    bool valid=out && result==Z_STREAM_END && stream.total_out==file.bytes && !stream.avail_in;
    inflateEnd(&stream);
    if (!valid) throw std::runtime_error("Checksum or write");
}

void extract(const fs::path& dir, unsigned parts) {
    auto resource=FindResourceW(nullptr,MAKEINTRESOURCEW(10),RT_RCDATA);
    if (!resource) throw std::runtime_error("Data");
    auto data=static_cast<const Bytef*>(LockResource(LoadResource(nullptr,resource)));
    DWORD size=SizeofResource(nullptr,resource);
    if (!data) throw std::runtime_error("Resource");
    std::vector<Bytef> block(64*1024);
    const bool full=(parts & Full)!=0;
    int chunk=0;
    for (const auto& file:files) {
        const std::wstring_view name(file.name);
        if (!full) {
            if (!file.runtime) continue;
            const unsigned group = name.find(L"du-lieu/")==0 ? Photos :
                                  name.find(L"model/")==0 ? Brain : Tools;
            if (!(parts & group)) continue;
        }
        if (file.offset>size || file.compressed>size-file.offset)
            throw std::runtime_error("Size");
        auto target=dir/file.name;
        auto mode=std::ios::binary|std::ios::trunc;
        // The index is sorted by path. Stream consecutive parts to a single
        // memory-mappable IR file. A source export preserves the five originals.
        if (!full && name.find(L"model/dinov2.bin.0")==0) {
            if (name!=wstring(L"model/dinov2.bin.0")+std::to_wstring(chunk))
                throw std::runtime_error("IR order");
            if (chunk++>0) mode=std::ios::binary|std::ios::app;
            target=dir/L"model/dinov2.bin";
        }
        fs::create_directories(target.parent_path());
        std::ofstream out(target,mode);
        unpack(file,data+file.offset,out,block);
        out.close();
        if (!out) throw std::runtime_error("Write");
    }
    if ((parts & Brain) && !full && chunk!=5) throw std::runtime_error("IR missing");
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
        extract(staging,Full);
        if (!MoveFileW(staging.c_str(),target.c_str())) throw std::runtime_error("Move");
    } catch (...) {
        removeSession(staging);
        throw;
    }
    setText(Status,L"Đã xuất dự án");
    setText(Output,L"Mở thư mục này trong VS Code rồi chọn Terminal > Run Task > NOVA · Demo.\r\n\r\n"+
        target.wstring()+L"\r\n\r\nXem NOVA.txt để chạy thử. Bộ dữ liệu huấn luyện có trên GitHub.");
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
    unsigned needed = Tools;
    if (args.find(L"--collect")!=0) needed |= Brain;
    if (args.find(L"--demo")==0 || args==L"--eval-all") needed |= Photos;
    if (needed & ~extracted) {
        setText(Status,L"Đang chuẩn bị tệp cần dùng…");
        UpdateWindow(window);
        if (session.empty()) session=createFolder(fs::temp_directory_path());
        try {
            extract(session,needed & ~extracted);
            extracted |= needed;
        } catch (...) {
            removeSession(session);
            session.clear();
            extracted=0;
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
    setText(Status,args==L"--eval-all" ? L"Đang kiểm tra 161 ảnh…" :
                   L"Đang chạy • Nhấn Q hoặc Esc trong cửa sổ ảnh để dừng");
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
    report.clear();
    if (id==Demo) {
        setText(Output,L"Ứng dụng sẽ nhận diện lần lượt bút, giấy, vở và sách. Cửa sổ ảnh tự đóng sau khi chạy xong.");
        return launch(L"--demo --show"+logging);
    }
    if (id==Evaluate) {
        setText(Output,L"Đang đánh giá trên ba bộ ảnh đã gắn nhãn.");
        return launch(L"--eval-all");
    }
    if (id==Photo) {
        std::vector<wchar_t> filename(32768);
        OPENFILENAMEW pick{};
        pick.lStructSize=sizeof(pick);
        pick.hwndOwner=window;
        pick.lpstrTitle=L"Chọn ảnh có một vật ở giữa";
        pick.lpstrFilter=L"Ảnh JPG, PNG, BMP, WebP\0*.jpg;*.jpeg;*.png;*.bmp;*.webp\0\0";
        pick.lpstrFile=filename.data();
        pick.nMaxFile=static_cast<DWORD>(filename.size());
        pick.Flags=OFN_FILEMUSTEXIST|OFN_PATHMUSTEXIST|OFN_NOCHANGEDIR;
        if (!GetOpenFileNameW(&pick)) {
            if (CommDlgExtendedError()) note(L"Không mở được hộp chọn ảnh.");
            return;
        }
        setText(Output,L"Kết quả ở đầu khung bên phải. Nhấn Q hoặc Esc để quay lại và xem kết quả ở đây.");
        return launch(wstring(L"--image \"")+filename.data()+L"\" --show"+logging);
    }
    BOOL valid=FALSE;
    UINT index=GetDlgItemInt(window,CameraID,&valid,FALSE);
    if (!valid || index>99) return note(L"Nhập số camera từ 0 đến 99.");
    if (id==Capture) {
        wchar_t pictures[MAX_PATH]{};
        if (FAILED(SHGetFolderPathW(window,CSIDL_MYPICTURES|CSIDL_FLAG_CREATE,nullptr,0,pictures)))
            return note(L"Không tìm thấy thư mục Pictures.");
        report=wstring(L"Ảnh được lưu trong ")+pictures+L"\\NOVA-mau\r\n";
        setText(Output,report+L"Phím 1 bút, 2 giấy, 3 vở, 4 sách. Bấm Q để thoát.");
        return launch(L"--collect NOVA-mau "+std::to_wstring(index),pictures);
    }
    wstring args=L"--camera "+std::to_wstring(index);
    setText(Output,L"Giữ vật ở giữa để tự chốt, hoặc nhấn Enter khi ảnh rõ. V học bìa vở. Space chuyển lượt. Z đổi khung. C hiệu chỉnh theo phòng.");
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
            setText(CameraID,L"0");
            CheckDlgButton(hwnd,AutoLog,BST_CHECKED);
            setText(Output,L"Chọn Demo để xem ví dụ, hoặc Chọn ảnh để thử một ảnh có sẵn.\r\n\r\nVới webcam, giữ vật ở giữa để tự chốt hoặc nhấn Enter để xét ngay khung đang xem. Chọn camera 1 nếu dùng webcam USB thứ hai.\r\n\r\nNhấn Q hoặc Esc để quay lại. Mở nhật ký để xem CSV.");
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
// Exercise the exact embedded runtime on a clean machine. No webcam or installer.
int selfTest() {
    fs::path dir;
    int result=1;
    try {
        dir=createFolder(fs::temp_directory_path());
        extract(dir,Tools);
        if (fs::exists(dir/L"model") || fs::exists(dir/L"du-lieu"))
            throw std::runtime_error("Unexpected capture data");
        extract(dir,Brain);
        if (fs::exists(dir/L"du-lieu") || fs::file_size(dir/L"model/dinov2.bin")!=44111828 ||
            fs::file_size(dir/L"model/school.bin")!=77856 || fs::file_size(dir/L"model/cover.bin")!=9732)
            throw std::runtime_error("Unexpected model data");
        extract(dir,Photos);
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
                    if (line.find(",da_nhan_dien,")!=std::string::npos) ++rows;
                if (rows==4) result=0;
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
