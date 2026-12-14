// SPDX-License-Identifier: MIT
#include "vision.hpp"
#include <opencv2/imgproc.hpp>
#include <algorithm>
#include <cmath>
#include <iomanip>
#include <sstream>
#include <stdexcept>

namespace {
cv::Rect center_square(const cv::Mat &frame) {
    int side = std::min(frame.cols, frame.rows);
    return {(frame.cols - side) / 2, (frame.rows - side) / 2, side, side};
}
} // namespace

cv::Mat webcam_crop(const cv::Mat &frame, int zoom) {
    const int side = std::max(1, 2 * std::min(frame.cols,frame.rows) / (2 + zoom));
    return frame(cv::Rect((frame.cols-side)/2,(frame.rows-side)/2,side,side));
}

Scores classify(Model &model, const Routes &routes, const cv::Mat &input, float *features) {
    if (input.empty() || input.type() != CV_8UC3)
        throw std::runtime_error("Can anh mau BGR 8-bit.");
    cv::Mat square, rgb;
    if (input.cols==224 && input.rows==224) square=input;
    else cv::resize(input(center_square(input)), square, {224, 224}, 0, 0, cv::INTER_LINEAR);
    cv::cvtColor(square, rgb, cv::COLOR_BGR2RGB);
    cv::Mat normalized;
    rgb.convertTo(normalized, CV_32FC3, 1.0 / 127.5, -1.0);
    Scores raw{};
    const float cover = model.predict(normalized.ptr<float>(), raw.data(), features);
    return routes.reorder(raw,cover);
}

#ifdef _WIN32
#define NOMINMAX
#include <windows.h>
#endif

namespace {
using Color = cv::Scalar;
const Color ink(54,40,24), muted(118,99,82), paper(255,255,255), teal(120,124,0);
const Color colors[] = {muted, {205,107,35}, teal, {45,102,198}, {165,80,118}};

// The native Windows font covers Vietnamese. Keep an ASCII fallback for OpenCV-only builds.
std::string vi(const char *native, const char *plain) {
#ifdef _WIN32
    (void)plain;
    return native;
#else
    (void)native;
    return plain;
#endif
}

void text(cv::Mat &canvas, const std::string &s, int x, int y, int size, Color color,
          int max_width, bool bold = false) {
#ifdef _WIN32
    const int n = MultiByteToWideChar(CP_UTF8,0,s.c_str(),-1,nullptr,0);
    std::wstring label(n, L'\0');
    MultiByteToWideChar(CP_UTF8,0,s.c_str(),-1,label.data(),n);
    int h = size + 12, w = max_width;
    cv::Rect rect(x, y-h/2, w, h);
    BITMAPINFO info{};
    info.bmiHeader.biSize = sizeof(BITMAPINFOHEADER);
    info.bmiHeader.biWidth = w;
    info.bmiHeader.biHeight = -h;
    info.bmiHeader.biPlanes = 1;
    info.bmiHeader.biBitCount = 32;
    void *pixels = nullptr;
    HDC dc = CreateCompatibleDC(nullptr);
    HBITMAP bmp = CreateDIBSection(dc,&info,DIB_RGB_COLORS,&pixels,nullptr,0);
    HFONT font = CreateFontW(-size,0,0,0,bold ? FW_BOLD : FW_NORMAL,0,0,0,DEFAULT_CHARSET,
                             0,0,ANTIALIASED_QUALITY,0,L"Segoe UI");
    if (dc && bmp && font && pixels) {
        auto oldBmp = SelectObject(dc,bmp);
        auto oldFont = SelectObject(dc,font);
        cv::Mat surface(h,w,CV_8UC4,pixels);
        cv::cvtColor(canvas(rect),surface,cv::COLOR_BGR2BGRA);
        SetBkMode(dc,TRANSPARENT);
        SetTextColor(dc,RGB(color[2],color[1],color[0]));
        RECT bounds{0,0,w,h};
        DrawTextW(dc,label.c_str(),-1,&bounds,DT_SINGLELINE|DT_VCENTER|DT_END_ELLIPSIS|DT_NOPREFIX);
        GdiFlush();
        cv::cvtColor(surface,canvas(rect),cv::COLOR_BGRA2BGR);
        SelectObject(dc,oldFont);
        SelectObject(dc,oldBmp);
    }
    if (font) DeleteObject(font);
    if (bmp) DeleteObject(bmp);
    if (dc) DeleteDC(dc);
#else
    int base = 0, weight = bold && size >= 20 ? 2 : 1;
    auto extent = cv::getTextSize(s,cv::FONT_HERSHEY_SIMPLEX,1,weight,&base);
    double scale = std::min(size/32., (max_width-2.)/std::max(1,extent.width));
    cv::putText(canvas,s,{x,y+cvRound(10*scale)},cv::FONT_HERSHEY_SIMPLEX,
                scale,color,weight,cv::LINE_AA);
#endif
}

std::string friendly(const std::string &name) {
    if (name == "but") return vi("Bút","But");
    if (name == "giay") return vi("Giấy","Giay");
    if (name == "vo") return vi("Vở","Vo");
    if (name == "sach") return vi("Sách","Sach");
    std::string label = name;
    std::replace(label.begin(),label.end(),'_',' ');
    return label;
}

std::string percent(float score) {
    std::ostringstream out;
    out << std::fixed << std::setprecision(1) << std::min(score,1.f)*100 << '%';
    return out.str();
}
} // namespace

// Compare with the last *inferred* scene. Slow motion accumulates instead
// of disappearing between adjacent previews. Never reuse a vote for counting.
bool WebcamSampler::due(const cv::Mat &region, bool confirming, Clock::time_point now) {
    using namespace std::chrono;
    const auto elapsed = now-last_;
    // Speed up only while verifying an item or a cleared scene.
    if (!reference_.empty() && elapsed < milliseconds(confirming ? 60 : 100)) return false;
    cv::resize(region,thumbnail_,{32,32},0,0,cv::INTER_LINEAR);
    if (!reference_.empty() && !confirming && elapsed < milliseconds(300) &&
        cv::norm(thumbnail_,reference_,cv::NORM_L1) < 3.0*32*32*3) return false;
    thumbnail_.copyTo(reference_);
    last_=now;
    return true;
}

void draw_preview(cv::Mat &ui, const cv::Mat &frame) {
    // Show exactly the square the classifier sees, including for landscape photos.
    cv::resize(frame(center_square(frame)),ui(cv::Rect(22,82,480,480)),{480,480});
    for (int a : {-1,1}) for (int b : {-1,1}) {
        cv::Point corner(262+a*225,322+b*225);
        cv::line(ui,corner,corner-cv::Point(25*a,0),paper,3);
        cv::line(ui,corner,corner-cv::Point(0,25*b),paper,3);
    }
}

cv::Mat camera_view(const cv::Mat &frame, const Routes &routes, const Scores &scores,
                    float threshold, View view, const Counts &counts, int step,
                    const Calibration *profile, int zoom, cv::Mat ui, const ResultView &result) {
    const auto best = strongest(scores);
    bool unsure = !routes.visible(best.bin) || best.score < threshold;

    ui.create(610,1000,CV_8UC3);
    ui.setTo(Color(247,246,242));
    cv::rectangle(ui,{0,0,1000,62},ink,cv::FILLED);
    for (int i=0;i<3;++i)
        cv::line(ui,{24+9*i,39},{32+9*i,23},Color(185,224,68),4,cv::LINE_AA);
    text(ui,"N.O.V.A.",66,30,25,paper,126,true);
    text(ui,vi("Nhận diện đồ dùng học tập","Nhan dien do dung hoc tap"),205,31,18,paper,300);
    auto source = view == View::Live ? "WEBCAM" : view == View::Photo ? vi("ẢNH","ANH") :
                  "DEMO   " + std::to_string(step) + " / " + std::to_string(routes.demo_frames());
    if (view==View::Live) source += zoom==1 ? "   1.5x" : zoom==2 ? "   2x" : "   1x";
    text(ui,"2.0 FINAL",679,31,16,paper,121,true);
    text(ui,source,836,31,16,Color(185,224,68),150,true);

    draw_preview(ui,frame);
    cv::rectangle(ui,{522,82,456,480},paper,cv::FILLED);
    if (profile && result.learning) {
        cv::rectangle(ui,{522,82,456,5},teal,cv::FILLED);
        text(ui,vi("HỌC NHANH  /  VỞ","HOC NHANH  /  VO"),546,127,16,teal,404,true);
        text(ui,result.sample_failed ? vi("Thử lại gần hơn","Thu lai gan hon") :
             result.repeated ? vi("Đã có góc này","Da co goc nay") :
             vi("Đã nhớ bìa vở","Da nho bia vo"),546,185,31,ink,406,true);
        text(ui,vi("Số góc đã nhớ   ","So goc da nho   ")+std::to_string(profile->notebooks())+" / 3",
             546,232,18,muted,406);
        text(ui,vi("V     Thêm góc khác hoặc mặt sau","V     Them goc khac hoac mat sau"),546,298,19,ink,406,true);
        text(ui,vi("Space     Bắt đầu nhận diện","Space     Bat dau nhan dien"),546,342,19,teal,406,true);
        cv::line(ui,{546,407},{953,407},Color(235,232,228));
        text(ui,vi("Máy nhớ 3 góc mới nhất trong phiên.","May nho 3 goc moi nhat trong phien."),546,447,17,muted,406);
        text(ui,vi("Tạm dừng đếm. Không lưu ảnh.","Tam dung dem. Khong luu anh."),546,482,17,muted,406);
        text(ui,vi("R   Xóa các mẫu","R   Xoa cac mau"),22,585,16,ink,760);
        text(ui,vi("Q / Esc   Thoát","Q / Esc   Thoat"),828,585,16,muted,158);
        return ui;
    }
    if (profile && profile->paused()) {
        const int stage = profile->step();
        const bool done = profile->complete();
        const std::string labels[] = {vi("Cất đồ vật","Cat do vat"),vi("Bút","But"),
            vi("Giấy rời","Giay roi"),vi("Vở đóng bìa","Vo dong bia"),vi("Sách in","Sach in")};
        const std::string instructions[] = {
            vi("Bạn vẫn ngồi ở vị trí thường dùng.","Ban van ngoi o vi tri thuong dung."),
            vi("Giữ thân bút qua giữa khung.","Giu than but qua giua khung."),
            vi("Để thấy mép và góc của tờ giấy.","De thay mep va goc cua to giay."),
            vi("Cho máy thấy cả bìa và gáy vở.","Cho may thay ca bia va gay vo."),
            vi("Để lộ gáy và tên sách trên bìa.","De lo gay va ten sach tren bia.")};
        cv::rectangle(ui,{522,82,456,5},teal,cv::FILLED);
        text(ui,vi("HIỆU CHỈNH WEBCAM","HIEU CHINH WEBCAM"),546,122,16,teal,300,true);
        const int width = 415 / profile->size();
        for (int i=0;i<profile->size();++i)
            cv::rectangle(ui,{546+width*i,154,width-8,6},i<stage?teal:Color(230,230,230),cv::FILLED);
        text(ui,done ? vi("Đã lấy đủ mẫu","Da lay du mau") :
             std::to_string(stage+1)+" / "+std::to_string(profile->size())+"    "+labels[stage],
             546,211,31,ink,406,true);
        text(ui,done ? vi("Cất vật rồi nhấn Space để thử.","Cat vat roi nhan Space de thu.") :
             instructions[stage],546,264,20,ink,406);
        if (!done) text(ui,vi("Nhấn Space khi hình đã rõ.","Nhan Space khi hinh da ro."),546,298,18,ink,406);
        if (profile->duplicate())
            text(ui,vi("Mẫu quá giống. Đưa vật gần hơn.","Mau qua giong. Dua vat gan hon."),546,351,19,colors[3],406,true);
        cv::line(ui,{546,405},{953,405},Color(235,232,228));
        text(ui,vi("Tạm dừng đếm và ghi nhật ký.","Tam dung dem va ghi nhat ky."),546,448,17,muted,406);
        text(ui,vi("Mẫu chỉ dùng trong phiên này.","Mau chi dung trong phien nay."),546,479,17,muted,406);
        text(ui,vi("Không lưu ảnh webcam.","Khong luu anh webcam."),546,510,17,muted,406);
        text(ui,done ? vi("Space   Áp dụng và bắt đầu       C   Hủy","Space   Ap dung va bat dau       C   Huy") :
                       vi("Space   Lấy mẫu       C   Hủy","Space   Lay mau       C   Huy"),22,585,16,ink,760);
        text(ui,vi("Q / Esc   Thoát","Q / Esc   Thoat"),828,585,16,muted,158);
        return ui;
    }
    // The headline and thumbnail always refer to the same accepted item.
    // The live scores below are allowed to change as soon as the scene does.
    const auto gate = result.gate;
    const bool photo = view==View::Photo;
    const Decision last = gate ? gate->confirmed() : (photo && !unsure ? best : Decision{});
    const bool known = routes.visible(last.bin);
    const bool armed = gate && gate->armed() && !photo;
    const Color accent = known ? colors[last.bin] : muted;
    cv::rectangle(ui,{522,82,456,5},accent,cv::FILLED);
    int x=546;
    if (known && !photo && !result.thumbnail.empty()) {
        cv::resize(result.thumbnail,ui(cv::Rect(546,104,80,80)),{80,80});
        x=644;
    }
    auto title = known ? (armed ? vi("LẦN CHỐT GẦN NHẤT","LAN CHOT GAN NHAT") :
                                  vi("ĐÃ CHỐT","DA CHOT")) :
                         (photo ? vi("KẾT QUẢ ẢNH","KET QUA ANH") :
                                  vi("CHƯA CHỐT","CHUA CHOT"));
    text(ui,title,x,119,16,accent,956-x,true);
    auto headline = known ? friendly(routes.name[last.bin]) :
        photo ? vi("Chưa đủ tin cậy","Chua du tin cay") :
        gate && gate->progress() ? vi("Đang xác nhận","Dang xac nhan") :
                                  vi("Chờ mẫu vật","Cho mau vat");
    text(ui,headline,x,159,32,accent,(known?838:956)-x,true);
    if (known) text(ui,percent(last.score),852,159,23,accent,110,true);
    cv::line(ui,{546,203},{953,203},Color(235,232,228));

    std::string state;
    if (photo) state=vi("Điểm trên ảnh","Diem tren anh");
    else if (result.declined) state=vi("Chưa đủ tin cậy. Thử lại.","Chua du tin cay. Thu lai.");
    else if (armed && gate->averaging() && !gate->verifying())
        state=vi("Chưa rõ. Thử đổi góc.","Chua ro. Thu doi goc.");
    else if (armed && gate->progress()>0 && !unsure) {
        state=vi("Đang xét  ","Dang xet  ")+friendly(routes.name[best.bin])+
              "   "+std::to_string(gate->progress())+" / "+std::to_string(gate->required());
    } else if (armed && gate->averaging()) state=vi("Đang so các khung","Dang so cac khung");
    else if (armed) state=vi("Điểm trực tiếp","Diem truc tiep");
    else state=vi("Đang chờ lấy vật ra","Dang cho lay vat ra");
    text(ui,state,546,226,16,ink,257,true);
    text(ui,(view==View::Live ? vi("Tự chốt  ","Tu chot  ") : vi("Ngưỡng  ","Nguong  "))+percent(threshold),815,226,15,muted,146);
    for (int bin=1;bin<=routes.objects();++bin) {
        int y=254+(bin-1)*(routes.objects()==4 ? 40 : 53);
        text(ui,friendly(routes.name[bin]),546,y,17,ink,280,bin==best.bin);
        text(ui,percent(scores[bin]),875,y,16,muted,89);
        cv::rectangle(ui,{546,y+13,407,7},Color(241,240,236),cv::FILLED);
        int width=std::clamp(static_cast<int>(scores[bin]*407+0.5f),0,407);
        if (width) cv::rectangle(ui,{546,y+13,width,7},colors[bin],cv::FILLED);
    }
    if (view==View::Live) {
        std::string tools=vi("Z  Zoom","Z  Zoom");
        if (profile) {
            if (routes.classes==8 && routes.name[3]=="vo")
                tools += vi("     V  Học bìa vở","     V  Hoc bia vo");
            tools += profile->active() ? vi("     C  Đã chỉnh","     C  Da chinh")
                                       : vi("     C  Hiệu chỉnh","     C  Hieu chinh");
            if (profile->active() || profile->notebooks())
                tools += vi("     R  Xóa","     R  Xoa");
        }
        text(ui,tools,546,421,16,teal,408,true);
    }
    cv::line(ui,{546,449},{953,449},Color(235,232,228));
    if (photo) {
        text(ui,vi("VÙNG NHẬN DIỆN","VUNG NHAN DIEN"),546,480,15,muted,365,true);
        text(ui,known ? vi("Ô vuông giữa ảnh","O vuong giua anh") :
                        vi("Thử ảnh rõ hơn, chỉ có một vật.","Thu anh ro hon, chi co mot vat."),
             546,519,19,ink,405);
    } else {
        text(ui,vi("SỐ LƯỢT ĐÃ GHI NHẬN","SO LUOT DA GHI NHAN"),546,474,14,muted,360,true);
        for (int i=1;i<=routes.objects();++i) {
            int pos=546+(414/routes.objects())*(i-1);
            text(ui,friendly(routes.name[i]),pos,503,15,muted,99);
            text(ui,std::to_string(counts[i]),pos,533,23,colors[i],99,true);
        }
    }
    const auto single = percent(gate ? gate->single_threshold() : threshold);
    auto hint = view==View::Live ?
        (armed ? vi("Giữ yên để tự chốt  •  Enter  Xét một khung từ ","Giu yen de tu chot  /  Enter  Xet mot khung tu ")+
                    single+vi("  •  Space  Lượt mới","  /  Space  Luot moi") :
                 vi("Đã chốt. Lấy vật ra hoặc nhấn Space để bắt đầu lượt mới.",
                    "Da chot. Lay vat ra hoac nhan Space de bat dau luot moi.")) :
        view==View::Demo ? vi("Đang nhận diện chuỗi ảnh mẫu","Dang nhan dien chuoi anh mau") :
                           vi("Kết quả được tính một lần cho ảnh này.","Ket qua duoc tinh mot lan cho anh nay.");
    text(ui,hint,22,585,16,ink,760);
    text(ui,vi("Q / Esc   Thoát","Q / Esc   Thoat"),828,585,16,muted,158);
    return ui;
}
