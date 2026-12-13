// SPDX-License-Identifier: MIT
#include "model.hpp"
#include <openvino/openvino.hpp>
#include <algorithm>
#include <stdexcept>

struct Model::Impl {
    ov::Core core;
    ov::CompiledModel compiled;
    ov::InferRequest request;
};

Model::Model(const char *path, int classes) : impl_(std::make_unique<Impl>()) {
    if (classes != 4 && classes != 5)
        throw std::invalid_argument("Can 4 hoac 5 nhan.");
    auto network = impl_->core.read_model(path);
    if (network->inputs().size() != 1 || network->outputs().size() != 1)
        throw std::runtime_error("Can model gom mot dau vao va mot dau ra.");
    const auto input = network->input();
    const auto output = network->output();
    // Some float TFLite exports allow a dynamic batch. Fix it to one photo.
    const ov::PartialShape image_shape{1, 224, 224, 3};
    if (!input.get_partial_shape().compatible(image_shape) ||
        input.get_element_type() != ov::element::f32 ||
        !output.get_partial_shape().compatible(ov::PartialShape{1, static_cast<size_t>(classes)}) ||
        output.get_element_type() != ov::element::f32)
        throw std::runtime_error(
            "Can model Float32 RGB [1,224,224,3] -> [1,so nhan]. Chon Standard image / Floating point.");
    network->reshape(ov::PartialShape{1, 224, 224, 3});
    impl_->compiled =
        impl_->core.compile_model(network, "CPU", ov::hint::inference_precision(ov::element::f32));
    impl_->request = impl_->compiled.create_infer_request();
    if (impl_->request.get_output_tensor().get_shape() != ov::Shape{1, static_cast<size_t>(classes)})
        throw std::runtime_error("Model khong tra ve dung so diem.");
}
Model::~Model() = default;

void Model::predict(const float *rgb, float *scores) {
    auto input = impl_->request.get_input_tensor();
    std::copy_n(rgb, input.get_size(), input.data<float>());
    impl_->request.infer();
    auto output = impl_->request.get_output_tensor();
    std::copy_n(output.data<float>(), output.get_size(), scores);
}
