// SPDX-License-Identifier: MIT
#include "model.hpp"
#include <openvino/openvino.hpp>
#include <algorithm>
#include <array>
#include <cmath>
#include <filesystem>
#include <fstream>
#include <iterator>
#include <numeric>
#include <stdexcept>
#include <string>
#include <vector>

namespace fs = std::filesystem;
namespace {
constexpr int pixels = 224 * 224;
constexpr int mobile = 1280;
constexpr int channels = 384;
constexpr int tokens = 256;
constexpr int dims = mobile + 3 * channels;
static_assert(dims == Model::feature_count);

void read_exact(const fs::path &p, void *dst, std::size_t n) {
    std::ifstream file(p, std::ios::binary);
    if (!file.read(static_cast<char *>(dst), static_cast<std::streamsize>(n)) || file.peek() != EOF)
        throw std::runtime_error("Thieu hoac sai kich thuoc tep " + p.filename().string());
}

ov::InferRequest compile(ov::Core &core, const std::shared_ptr<ov::Model> &net) {
    auto compiled = core.compile_model(net, "CPU", ov::hint::inference_precision(ov::element::f32),
                                       ov::num_streams(1), ov::inference_num_threads(2),
                                       ov::hint::enable_cpu_pinning(false));
    return compiled.create_infer_request();
}

void normalize(float *v, int n) {
    // Four blocks of length 0.5, so their concatenation has unit norm.
    const double ss = std::inner_product(v, v+n, v, 0.0);
    const float scale = 0.5f / std::max(1e-6f, static_cast<float>(std::sqrt(ss)));
    for (int i=0; i<n; ++i) v[i] *= scale;
}
} // namespace

struct Model::Impl {
    ov::InferRequest request, dino;
    bool hybrid = false;
    std::vector<std::array<float, dims+1>> head;
    std::vector<float> cover;

    std::shared_ptr<ov::Model> read_backbone(ov::Core &core, const fs::path &dir) {
        constexpr std::size_t bytes = 44111828, chunk = 9000000;
        // Packaged sessions can map one contiguous file without allocating a copy.
        auto xml_path = dir/"dinov2.xml", weights_path = dir/"dinov2.bin";
        if (fs::is_regular_file(weights_path)) {
            if (fs::file_size(weights_path)!=bytes)
                throw std::runtime_error("Sai kich thuoc dinov2.bin");
            return core.read_model(xml_path, weights_path);
        }
        // The repository and VS Code exports keep the original five parts.
        std::ifstream in(xml_path, std::ios::binary);
        if (!in) throw std::runtime_error("Thieu dinov2.xml");
        std::string xml((std::istreambuf_iterator<char>(in)), std::istreambuf_iterator<char>());
        ov::Tensor weights(ov::element::u8, {bytes});
        for (std::size_t off=0; off<bytes; off+=chunk)
            read_exact(dir/("dinov2.bin.0"+std::to_string(off/chunk)),
                       weights.data<unsigned char>()+off, std::min(chunk, bytes-off));
        return core.read_model(xml, weights);
    }

    void load_school(ov::Core &core, const fs::path &dir, int classes) {
        head.resize(classes);
        read_exact(dir/"school.bin", head.data(), head.size()*sizeof(head[0]));
        if (classes==8 && fs::exists(dir/"cover.bin")) {
            cover.resize(dims+1);
            read_exact(dir/"cover.bin", cover.data(), cover.size()*sizeof(float));
            for (float c : cover)
                if (!std::isfinite(c)) throw std::runtime_error("Sai he so cover.bin");
        }
        auto net = read_backbone(core, dir);
        if (net->inputs().size()!=1 || net->outputs().size()!=1 ||
            net->input().get_shape()!=ov::Shape{1,3,224,224} ||
            net->output().get_shape()!=ov::Shape{1,tokens+1,channels} ||
            net->output().get_element_type()!=ov::element::f32 ||
            net->input().get_element_type()!=ov::element::f32)
            throw std::runtime_error("Sai kich thuoc DINOv2.");
        dino = compile(core, net);
        hybrid = true;
    }

    void predict_school(const float *rgb, float *scores, float *v) {
        auto image = dino.get_input_tensor();
        float *input = image.data<float>();
        constexpr float mean[] = {.485f,.456f,.406f}, stddev[] = {.229f,.224f,.225f};
        for (int c=0; c<3; ++c)
            for (int i=0; i<pixels; ++i)
                input[c*pixels+i] = ((rgb[3*i+c]+1.f)*.5f-mean[c])/stddev[c];
        dino.infer();
        auto output = dino.get_output_tensor();
        const float *data = output.data<float>();
        float *cls = v+mobile, *all = cls+channels, *center = all+channels;
        std::copy_n(data, channels, cls);
        std::fill_n(all, channels*2, 0.f);
        for (int i=0; i<tokens; ++i) {
            const float *patch = data + (i+1)*channels;
            bool middle = i/16>=4 && i/16<12 && i%16>=4 && i%16<12;
            for (int j=0; j<channels; ++j) {
                all[j] += patch[j];
                if (middle) center[j] += patch[j];
            }
        }
        normalize(v,mobile);
        for (float *part : {cls,all,center}) normalize(part,channels);
        const int classes = static_cast<int>(head.size());
        for (int i=0; i<classes; ++i)
            scores[i] = 1.6f * std::inner_product(v, v+dims, head[i].data()+1, head[i][0]);
        float peak = *std::max_element(scores,scores+classes), sum=0;
        for (int i=0; i<classes; ++i) sum += scores[i] = std::exp(scores[i]-peak);
        for (int i=0; i<classes; ++i) scores[i] /= sum;
    }
};

Model::Model(const char *path, int classes) : impl_(std::make_unique<Impl>()) {
    if (classes != 4 && classes != 5 && classes != 7 && classes != 8)
        throw std::invalid_argument("Can 4, 5, 7 hoac 8 nhan.");
    ov::Core core;
    const auto dir = fs::path(path).parent_path();
    if (fs::exists(dir/"school.bin") || fs::exists(dir/"dinov2.xml")) {
        if (classes!=7 && classes!=8) throw std::runtime_error("Bo nhan NOVA can 7 hoac 8 lop.");
        impl_->load_school(core, dir, classes);
    }
    auto network = core.read_model(path);
    if (network->inputs().size() != 1 || network->outputs().size() != 1)
        throw std::runtime_error("Can model gom mot dau vao va mot dau ra.");
    const auto input = network->input();
    const auto output = network->output();
    // In hybrid mode we bypass the original seven-way Teachable Machine
    // classifier. school.bin determines the number of output classes.
    const int mobile_outputs = impl_->hybrid ? 7 : classes;
    const ov::PartialShape image_shape{1, 224, 224, 3};
    if (!input.get_partial_shape().compatible(image_shape) ||
        input.get_element_type() != ov::element::f32 ||
        !output.get_partial_shape().compatible(ov::PartialShape{1, mobile_outputs}) ||
        output.get_element_type() != ov::element::f32)
        throw std::runtime_error("Can model Float32 RGB [1,224,224,3] -> [1,so nhan].");
    network->reshape(image_shape);
    if (impl_->hybrid) {
        // Use the pooled MobileNet features, bypassing the 1.6 softmax head.
        std::shared_ptr<ov::Node> pool;
        for (const auto &op : network->get_ordered_ops())
            if (op->get_friendly_name()=="67") pool=op;
        if (!pool || pool->get_output_shape(0)!=ov::Shape{1,mobile})
            throw std::runtime_error("Sai MobileNet. Dat model tuy chinh trong thu muc rieng.");
        network=std::make_shared<ov::Model>(ov::OutputVector{pool->output(0)}, network->get_parameters());
    }
    impl_->request=compile(core, network);
    if (impl_->request.get_output_tensor().get_shape()!=ov::Shape{1,static_cast<size_t>(impl_->hybrid?mobile:classes)})
        throw std::runtime_error("Model khong tra ve dung so diem.");
}
Model::~Model() = default;
bool Model::has_features() const { return impl_->hybrid; }

float Model::predict(const float *rgb, float *scores, float *features) {
    auto input = impl_->request.get_input_tensor();
    std::copy_n(rgb, input.get_size(), input.data<float>());
    impl_->request.infer();
    auto output = impl_->request.get_output_tensor();
    if (!impl_->hybrid) {
        std::copy_n(output.data<float>(), output.get_size(), scores);
        return 0.f;
    }
    std::array<float,dims> scratch;
    if (!features) features=scratch.data();
    std::copy_n(output.data<float>(), mobile, features);
    impl_->predict_school(rgb,scores,features);

    // The SVM uses exactly the same normalized features. Its margin is a
    // blending weight, not a calibrated probability. Ignore weak matches.
    const auto &w = impl_->cover;
    if (w.empty()) return 0.f;
    const float margin = std::inner_product(features, features+dims, w.begin()+1, w[0]);
    if (margin <= -.70f) return 0.f;
    return std::min(.97f, 1.f/(1.f+std::exp(-14.f*(margin+.56f))));
}
