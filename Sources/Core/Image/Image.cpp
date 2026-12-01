#include "Image.h"

#include <Logger/Log.h>

#include <variant>

#include "ImageUtils.h"

namespace Utils
{
namespace
{

struct ImageDataPtrVisitor
{
    template <typename T>
    const void* operator()(const std::vector<T>& input) const
    {
        return &input[0];
    }
    template <class T>
    const void* operator()(const T&) const
    {
        return nullptr;
    }
};

struct ImageDataIsEmptyVisitor
{
    template <typename T>
    bool operator()(const std::vector<T>& input) const
    {
        return input.empty();
    }
    template <class T>
    bool operator()(const T&) const
    {
        return false;
    }
};

struct ImageDataClearVisitor
{
    template <typename T>
    void operator()(std::vector<T>& input) const
    {
        input.clear();
    }
    template <class T>
    void operator()(const T&) const
    {
    }
};

class ImageDataSetVisitor
{
public:
    ImageDataSetVisitor(const vec2ui& position, const Color& color, uint32 width, uint8 channels)
        : color(color)
        , startIndex(channels * (position.x + position.y * width))
        , channels(channels)
    {
    }

    template <typename T>
    bool operator()(std::vector<T>& data) const
    {
        if (startIndex + (channels - 1) < data.size())
        {
            auto getValue = [&](uint8 channelIdx) -> T
            {
                if constexpr (std::is_same_v<T, uint8>)
                {
                    switch (channelIdx)
                    {
                        case 0:
                            return color.r();
                        case 1:
                            return color.g();
                        case 2:
                            return color.b();
                        case 3:
                            return color.a();
                        default:
                            return 0;
                    }
                }
                else if constexpr (std::is_same_v<T, uint16>)
                {
                    switch (channelIdx)
                    {
                        case 0:
                            return color.r16();
                        case 1:
                            return color.g16();
                        case 2:
                            return color.b16();
                        case 3:
                            return color.a16();
                        default:
                            return 0;
                    }
                }
                else
                {
                    return color.value[channelIdx];
                }
            };

            switch (channels)
            {
                case 1:
                    data[startIndex] = getValue(0);
                    break;
                case 2:
                    data[startIndex]     = getValue(0);
                    data[startIndex + 1] = getValue(1);
                    break;
                case 3:
                    data[startIndex]     = getValue(0);
                    data[startIndex + 1] = getValue(1);
                    data[startIndex + 2] = getValue(2);
                    break;
                case 4:
                    data[startIndex]     = getValue(0);
                    data[startIndex + 1] = getValue(1);
                    data[startIndex + 2] = getValue(2);
                    data[startIndex + 3] = getValue(3);
                    break;
            }
            return true;
        }
        return false;
    }

    bool operator()(std::monostate) const
    {
        return false;
    }

private:
    const Color& color;
    uint32 startIndex;
    uint8 channels;
};

class ImageDataGetVisitor
{
public:
    ImageDataGetVisitor(const vec2ui& position, uint32 width, uint8 channels)
        : startIndex(channels * (position.x + position.y * width))
        , channels(channels)
    {
    }

    template <typename T>
    std::optional<Color> operator()(const std::vector<T>& data) const
    {
        if (startIndex + (channels - 1) < data.size())
        {
            T zero = T(0);
            switch (channels)
            {
                case 1:
                    return Color(data[startIndex], zero, zero, zero);
                case 2:
                    return Color(data[startIndex], data[startIndex + 1], zero, zero);
                case 3:
                    return Color(data[startIndex], data[startIndex + 1], data[startIndex + 2], zero);
                case 4:
                    return Color(data[startIndex], data[startIndex + 1], data[startIndex + 2], data[startIndex + 3]);
            }
        }
        return std::nullopt;
    }

    template <class T>
    std::optional<Color> operator()(const T&) const
    {
        return std::nullopt;
    }

private:
    uint32 startIndex;
    uint8 channels;
};
}  // namespace

Image::Image(uint32 width, uint32 height, uint8 channels)
    : width{width}
    , height{height}
    , channels_{channels}
{
}
Image::Image(uint32 width, uint32 height, uint8 channels, const void* rawData)
    : width{width}
    , height{height}
    , channels_{channels}
{
    if (rawData)
        copyImage<uint8>(rawData);
}
Image::Image(uint32 width, uint32 height, uint8 channels, const ImageData& data)
    : width{width}
    , height{height}
    , channels_{channels}
    , data_{data}
{
}
Image::Image(uint32 width, uint32 height, uint8 channels, ImageData&& data)
    : width{width}
    , height{height}
    , channels_{channels}
    , data_{std::move(data)}
{
}

Image::Image(Image&& other) noexcept
    : width(other.width)
    , height(other.height)
    , channels_(other.channels_)
    , data_(std::move(other.data_))
    , isCompressed(other.isCompressed)
    , pitch(other.pitch)
{
    other.width        = 0;
    other.height       = 0;
    other.channels_    = 4;
    other.isCompressed = false;
    other.pitch.reset();
}
Image::Image(const Image& other)
    : width(other.width)
    , height(other.height)
    , channels_(other.channels_)
    , data_(other.data_)
    , isCompressed(other.isCompressed)
    , pitch(other.pitch)
{
}
Image& Image::operator=(const Image& other)
{
    if (this != &other)
    {
        width        = other.width;
        height       = other.height;
        channels_    = other.channels_;
        data_        = other.data_;
        isCompressed = other.isCompressed;
        pitch        = other.pitch;
    }
    return *this;
}
Image& Image::operator=(Image&& other) noexcept
{
    if (this != &other)
    {
        width        = other.width;
        height       = other.height;
        channels_    = other.channels_;
        data_        = std::move(other.data_);
        isCompressed = other.isCompressed;
        pitch        = other.pitch;

        other.width        = 0;
        other.height       = 0;
        other.channels_    = 4;
        other.isCompressed = false;
        other.pitch.reset();
    }
    return *this;
}

Image::~Image()
{
}

bool Image::setPixel(const vec2ui& position, const Color& color)
{
    return std::visit(ImageDataSetVisitor(position, color, width, channels_), data_);
}

vec2ui Image::size() const
{
    return vec2ui(width, height);
}

const void* Image::getRawDataPtr() const
{
    return std::visit(ImageDataPtrVisitor(), data_);
}

std::optional<Color> Image::getPixel(const vec2ui& position) const
{
    return std::visit(ImageDataGetVisitor(position, width, channels_), data_);
}
bool Image::empty() const
{
    return data_.index() == 0 or std::visit(ImageDataIsEmptyVisitor(), data_);
}
void Image::clearData()
{
    std::visit(ImageDataClearVisitor(), data_);
}
void Image::setChannels(uint8 channels)
{
    if (channels > 0 and channels <= 4)
    {
        channels_ = channels;
    }
    else
    {
        LOG_WARN << "Unsupported channels count :" << channels << ", current value : " << channels_;
    }
}
uint8 Image::getChannelsCount() const
{
    return channels_;
}
const ImageData& Image::getImageData() const
{
    return data_;
}

ImageData& Image::getImageData()
{
    return data_;
}

void Image::applyFilter(const ImageFilter& imageFilter)
{
    auto& size = imageFilter.size;

    if (size.x % 2 == 0 or size.y % 2 == 0)
    {
        LOG_ERROR << "Wrong filter size. Filter not applied";
        return;
    }
    LOG_DEBUG << "Applying filter";
    uint32 halfsizeY = size.y / 2;
    uint32 halfsizeX = size.x / 2;

    for (uint32 y = halfsizeY; y < height - halfsizeY; ++y)
    {
        for (uint32 x = halfsizeX; x < width - halfsizeX; ++x)
        {
            Color pixelColor(0.f);

            for (uint32 fy = 0; fy < size.y; ++fy)
            {
                for (uint32 fx = 0; fx < size.x; ++fx)
                {
                    uint32 imageX = (x + fx + width - halfsizeX) % width;
                    uint32 imageY = (y + fy + height - halfsizeY) % height;

                    auto color = getPixel(vec2ui(imageX, imageY));
                    if (color)
                    {
                        auto maybeFilterWight = imageFilter.getSample(fx, fy);
                        if (maybeFilterWight)
                        {
                            *color *= *maybeFilterWight;
                            pixelColor += *color;
                        }
                    }
                }
            }
            setPixel(vec2ui(x, y), pixelColor);
        }
    }
}
std::ostream& operator<<(std::ostream& os, const Utils::Image& img)
{
    os << "Image Stats:\n"
       << "  Resolution: " << img.width << "x" << img.height << "\n"
       << "  Channels:   " << static_cast<int>(img.getChannelsCount()) << "\n";

    std::visit(
        [&os](auto&& arg)
        {
            using T = std::decay_t<decltype(arg)>;

            if constexpr (std::is_same_v<T, std::monostate>)
            {
                os << "  Data Type:  None (Empty)\n"
                   << "  Data Size:  0 bytes";
            }
            else if constexpr (std::is_same_v<T, std::vector<uint8>>)
            {
                os << "  Data Type:  uint8\n"
                   << "  Data Size:  " << arg.size() * sizeof(uint8) << " bytes";
            }
            else if constexpr (std::is_same_v<T, std::vector<float>>)
            {
                os << "  Data Type:  float\n"
                   << "  Data Size:  " << arg.size() * sizeof(float) << " bytes";
            }
        },
        img.getImageData());

    return os;
}
void Image::compressData()
{
    if (isCompressed)
    {
        LOG_DEBUG << "Image is already compressed";
        return;
    }

    std::visit(
        [&](auto&& data)
        {
            using T = std::decay_t<decltype(data)>;

            if constexpr (std::is_same_v<T, std::monostate>)
            {
                LOG_WARN << "Data not set!";
            }
            else if constexpr (std::is_same_v<T, std::vector<uint8>>)
            {
                if (data.empty())
                    return;

                auto compressed = compressWithFreeImagePNG(data, width, height);

                data         = std::move(compressed);
                isCompressed = true;
            }
            else if constexpr (std::is_same_v<T, std::vector<float>>)
            {
                LOG_DEBUG << "Compresing floating image not supported";
            }
        },
        data_);
}
void Image::decompressData()
{
    if (not isCompressed)
    {
        LOG_DEBUG << "Image is already decompressed";
        return;
    }

    std::visit(
        [&](auto&& data)
        {
            using T = std::decay_t<decltype(data)>;

            if constexpr (std::is_same_v<T, std::monostate>)
            {
                LOG_WARN << "Data not set!";
            }
            else if constexpr (std::is_same_v<T, std::vector<uint8>>)
            {
                if (data.empty())
                    return;

                int w = 0, h = 0;
                auto decompressed = decompressWithFreeImagePNG(data, w, h);
                if (static_cast<uint32>(w) != width or static_cast<uint32>(h) != height)
                {
                    LOG_WARN << "Something goes wrong, size was changed";
                }
                data         = std::move(decompressed);
                isCompressed = false;
            }
            else if constexpr (std::is_same_v<T, std::vector<float>>)
            {
                LOG_DEBUG << "Compresing floating image not supported";
            }
        },
        data_);
}
void Image::resizeImage(uint32 newWidth, uint32 newHeight)
{
    if (empty() or (width == newWidth and height == newHeight))
    {
        return;
    }

    if (not std::holds_alternative<std::vector<uint8>>(data_))
    {
        return;
    }

    LOG_DEBUG << "Resize image from:  " << width << "x" << height << " => " << newWidth << "x" << newHeight;

    auto& oldData = std::get<std::vector<uint8>>(data_);
    auto newData  = std::vector<uint8>(newWidth * newHeight * channels_);

    auto scaleX = static_cast<float>(width) / newWidth;
    auto scaleY = static_cast<float>(height) / newHeight;

    for (auto y = 0u; y < newHeight; ++y)
    {
        for (auto x = 0u; x < newWidth; ++x)
        {
            auto oldX = x * scaleX;
            auto oldY = y * scaleY;

            auto x1 = static_cast<uint32>(std::floor(oldX));
            auto y1 = static_cast<uint32>(std::floor(oldY));
            auto x2 = std::min(x1 + 1, width - 1);
            auto y2 = std::min(y1 + 1, height - 1);

            auto dx = oldX - x1;
            auto dy = oldY - y1;

            for (auto c = 0u; c < channels_; ++c)
            {
                auto p11 = oldData[(y1 * width + x1) * channels_ + c];
                auto p21 = oldData[(y1 * width + x2) * channels_ + c];
                auto p12 = oldData[(y2 * width + x1) * channels_ + c];
                auto p22 = oldData[(y2 * width + x2) * channels_ + c];

                auto top    = p11 * (1.0f - dx) + p21 * dx;
                auto bottom = p12 * (1.0f - dx) + p22 * dx;

                auto finalVal                               = top * (1.0f - dy) + bottom * dy;
                newData[(y * newWidth + x) * channels_ + c] = static_cast<uint8>(finalVal);
            }
        }
    }

    width  = newWidth;
    height = newHeight;
    data_  = std::move(newData);
}
void Image::resizeImage(const vec2ui& v)
{
    resizeImage(v.x, v.y);
}
void Image::enforceMaxDimensions(const vec2ui& sizeLimit)
{
    if (width <= sizeLimit.x and height <= sizeLimit.y)
    {
        LOG_DEBUG << size();
        return;
    }

    resizeImage(sizeLimit.x, sizeLimit.y);
}
}  // namespace Utils
