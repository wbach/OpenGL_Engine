#include "HeightMap.h"

#include <Logger/Log.h>
#include <Containers/Variant.h>

#include <algorithm>

namespace GameEngine
{
HeightMap::HeightMap(GraphicsApi::IGraphicsApi& graphicsApi, const TextureParameters& params, const File& file,
                     Utils::Image&& image)
    : Texture(graphicsApi, params, vec2ui(image.width, image.height), file)
    , image_(std::move(image))
    , maximumHeight_(0)
    , scale_(1.f)
{
    if (image_.getChannelsCount() > 1)
    {
        LOG_WARN << "Height map shouldbe one channel float data, but is : " << image.getChannelsCount();
    }

    LOG_DEBUG << "Converting data type if needed";
    image_.convertDataType<float>();
    UpdateMaximumHeight();
}

void HeightMap::GpuLoadingPass()
{
    if (image_.empty() or graphicsObjectId_)
    {
        LOG_ERROR << "There was an error loading the texture : " << file_ << ". floatData is null or is initialized.";
        return;
    }
    LOG_DEBUG << "Create texutre filneame : " << file_;

    auto graphicsObjectId =
        graphicsApi_.CreateTexture(image_, GraphicsApi::TextureFilter::LINEAR, GraphicsApi::TextureMipmap::NONE);

    if (graphicsObjectId)
    {
        graphicsObjectId_ = *graphicsObjectId;
        LOG_DEBUG << "File " << file_ << " is in GPU.";
    }
    else
    {
        LOG_ERROR << "Texutre not created. Filename : " << file_;
    }
}
const Utils::Image& HeightMap::GetImage() const
{
    return image_;
}
void HeightMap::setImage(Utils::Image&& image)
{
    std::lock_guard<std::mutex> lk(mutex);
    image_ = std::move(image);
    size_  = vec2ui(image.width, image.height);
}

float HeightMap::GetMaximumHeight() const
{
    return maximumHeight_;
}

float HeightMap::GetMinimumHeight() const
{
    return minimumHeight_;
}

float HeightMap::GetDeltaHeight() const
{
    return deltaHeight_;
}

bool HeightMap::SetHeight(const vec2ui& cooridnate, float value)
{
    std::lock_guard<std::mutex> lk(mutex);
    if (image_.getChannelsCount() > 1)
    {
        LOG_WARN << "Only one channel in height map is supported";
        return false;
    }

    auto currentValue = image_.getPixel(cooridnate);

    if (currentValue)
    {
        auto actualValue = currentValue->value.x;

        if (not compare(actualValue, value))
        {
            image_.setPixel(cooridnate, Color(value));
            return true;
        }
    }
    return false;
}
std::optional<float> HeightMap::GetHeight(const vec2ui& cooridnate)
{
    std::lock_guard<std::mutex> lk(mutex);
    auto currentValue = image_.getPixel(cooridnate);

    if (currentValue)
        return currentValue->value.x;

    return std::nullopt;
}
bool HeightMap::UpdateMaximumHeight()
{
    auto maximumHeight{0.f};
    auto minimumHeight{0.f};

    // after convert data type to float, onnly
    // std::visit(visitor{[&](const std::vector<uint8>& data)
    //                    {
    //                        maximumHeight = static_cast<float>(*std::max_element(data.begin(), data.end()) / 255.f);
    //                        minimumHeight = static_cast<float>(*std::min_element(data.begin(), data.end()) / 255.f);
    //                    },
    //                    [&](const std::vector<uint16>& data)
    //                    {
    //                        maximumHeight = static_cast<float>(*std::max_element(data.begin(), data.end())) / 65535.f;
    //                        minimumHeight = static_cast<float>(*std::min_element(data.begin(), data.end())) / 65535.f;
    //                    },

    std::visit(visitor{[&](const std::vector<float>& data)
                       {
                           maximumHeight = *std::max_element(data.begin(), data.end());
                           minimumHeight = *std::min_element(data.begin(), data.end());
                       },
                       [](std::monostate) { LOG_ERROR << "Image data not set!."; },
                       [](const auto&) { LOG_WARN << "Data should be converted to float type"; }},
               image_.getImageData());

    if (not compare(maximumHeight_, maximumHeight) or not compare(minimumHeight_, minimumHeight))
    {
        minimumHeight_ = minimumHeight;
        maximumHeight_ = maximumHeight;
        deltaHeight_   = maximumHeight_ - minimumHeight;
        return true;
    }

    return false;
}
void HeightMap::SetScale(const vec3& s)
{
    scale_ = s;
}
const vec3& HeightMap::GetScale() const
{
    return scale_;
}
void HeightMap::setImageData(Utils::ImageData&& data)
{
    std::lock_guard<std::mutex> lk(mutex);
    image_.moveData(std::move(data));
}
}  // namespace GameEngine
