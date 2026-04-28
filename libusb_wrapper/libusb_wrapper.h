#ifndef LIBUSB_WRAPPER_H
#define LIBUSB_WRAPPER_H

#include <libusb.h>

#include <list>
#include <vector>
#include <string>
#include <mutex>

#include <fmt/format.h>

namespace qotlabs
{
namespace guirng
{

class libusb_wrapper
{
public:
    struct UsbInfo
    {
        uint16_t idVendor{0};
        uint16_t idProduct{0};
        std::string manufacturer;
        std::string description;
    };
    static constexpr uint32_t defaultTimeout = 60000;
    using endpoints_t = std::list<uint8_t>;

    libusb_wrapper() = default;
    ~libusb_wrapper();

    void init();

    std::vector<UsbInfo> GetDeviceList();

    void open(const UsbInfo& info);

    void close();

    void CheckEndpoint(const endpoints_t& points);

    int TransferData(uint8_t epAddr, void* data, size_t size, size_t timeout = defaultTimeout);

private:
    libusb_context                  *ctx_{nullptr};
    struct libusb_device_handle     *dev_{nullptr};
    struct libusb_config_descriptor *config_{nullptr};

    std::mutex                      mutex_;
};

} 
} 

namespace fmt
{
template <>
struct formatter<qotlabs::guirng::libusb_wrapper::UsbInfo>: formatter<string_view>
{
    template <typename FormatContext>
    auto format(const qotlabs::guirng::libusb_wrapper::UsbInfo& data, FormatContext& ctx)
    {
        std::string name = fmt::format("   Manufactirer:     [{}]\n"
                                       "   Description:      [{}]\n",
                                       data.manufacturer,
                                       data.description
                                       );

        return formatter<string_view>::format(name, ctx);
    }
};
} 

#endif 
