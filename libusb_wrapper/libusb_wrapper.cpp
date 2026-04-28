#include "libusb_wrapper.h"

#include <stdexcept>

#include <boost/scope_exit.hpp>

#include <UnderKit/quanlogger.h>

namespace qotlabs
{
namespace guirng
{

libusb_wrapper::~libusb_wrapper()
{
    close();

    if(ctx_)
    {
        libusb_exit(ctx_);
        ctx_ = nullptr;
    }
}

void libusb_wrapper::init()
{
    auto code = libusb_init(&ctx_);
    if(code < 0)
    {
        throw std::runtime_error(fmt::format("Can't init libusb! Error: {}", libusb_strerror(code)));
    }

    libusb_set_option(ctx_, LIBUSB_OPTION_USE_USBDK);
}

std::vector<libusb_wrapper::UsbInfo> libusb_wrapper::GetDeviceList()
{
    if(!ctx_)
    {
        throw std::logic_error("Context not set! Call init first!");
    }

    libusb_device **devs;

    auto code = libusb_get_device_list(ctx_, &devs);
    if(code < 0)
    {
        throw std::runtime_error(fmt::format("Can't get device list! Error: {}", libusb_strerror(code)));
    }

    std::vector<UsbInfo> res;

    BOOST_SCOPE_EXIT(devs)
    {
        if(devs)
        {
            libusb_free_device_list(devs, 1);
        }
    }
    BOOST_SCOPE_EXIT_END

    libusb_device *dev = nullptr;
    size_t i = 0;
    while ((dev = devs[i++]) != NULL)
    {
        struct libusb_device_descriptor desc;
        code = libusb_get_device_descriptor(dev, &desc);
        if(code < 0)
        {
            throw std::runtime_error(fmt::format("Error get device descriptor! Error: {}", libusb_strerror(code)));
        }

        libusb_device_handle *dev_handle = nullptr;
        code = libusb_open(dev, &dev_handle);
        if(code < 0)
        {
            quanlog::error("Error open handler! Error: {}", libusb_strerror(code));
            continue;

        }

        BOOST_SCOPE_EXIT(dev_handle)
        {
            if(dev_handle)
            {
                libusb_close(dev_handle);
            }
        }
        BOOST_SCOPE_EXIT_END

        auto getASCII = [&](uint8_t id) -> std::string
        {
            if(id == 0)
            {
                return "";
            }

            uint8_t tmp[200];
            auto code = libusb_get_string_descriptor_ascii(dev_handle, id, tmp, sizeof (tmp));
            if(code < 0)
            {
                throw std::runtime_error(fmt::format("Error get descriptor! Error: {}", libusb_strerror(code)));
            }

            return fmt::format("{}", tmp);
        };

        UsbInfo tmp;
        tmp.manufacturer    = getASCII(desc.iManufacturer);
        tmp.description     = getASCII(desc.iProduct);

        tmp.idVendor  = desc.idVendor;
        tmp.idProduct = desc.idProduct;

        res.emplace_back(tmp);
    }

    return res;
}

void libusb_wrapper::open(const libusb_wrapper::UsbInfo &info)
{
    std::lock_guard<decltype(mutex_)> lk(mutex_);
    if(dev_)
    {
        throw std::runtime_error("Device already open!");
    }

    dev_ = libusb_open_device_with_vid_pid(ctx_, info.idVendor, info.idProduct);
    if(!dev_)
    {
        throw std::runtime_error(fmt::format("Error get handler! Dev: {}", info));
    }

    auto tmp_dev = libusb_get_device(dev_);
    if(!tmp_dev)
    {
        throw std::runtime_error(fmt::format("Error open device! Dev: {}", info));
    }

    auto code = libusb_get_active_config_descriptor(tmp_dev, &config_);
    if(code < 0)
    {
        throw std::runtime_error(fmt::format("Error get config! Dev: {}\nError: {}", info, libusb_strerror(code)));
    }

    code = libusb_claim_interface(dev_, 0);
    if(code < 0)
    {
        throw std::runtime_error(fmt::format("Error claim interface! Dev: {}\nError: {}", info, libusb_strerror(code)));
    }
}

void libusb_wrapper::close()
{
    std::lock_guard<decltype(mutex_)> lk(mutex_);

    if(dev_)
    {
        libusb_release_interface(dev_, 0);
        libusb_close(dev_);
        dev_ = nullptr;
    }

    if(config_)
    {
        libusb_free_config_descriptor(config_);
        config_ = nullptr;
    }
}

void libusb_wrapper::CheckEndpoint(const endpoints_t& points)
{
    std::lock_guard<decltype(mutex_)> lk(mutex_);
    if(!config_)
    {
        throw std::logic_error("Device not open!");
    }

    endpoints_t addrs;
    for(uint8_t i = 0; i < config_->bNumInterfaces; ++i)
    {
        auto interface = config_->interface[i];

        auto numOfEnd = interface.altsetting->bNumEndpoints;
        for(uint8_t j = 0; j < numOfEnd; ++j)
        {
            addrs.emplace_back(interface.altsetting->endpoint[j].bEndpointAddress);
        }
    }

    for(const auto& el : points)
    {
        if(std::find(addrs.begin(), addrs.end(), el) == addrs.end())
        {
            throw std::runtime_error(fmt::format("Can't find enpoint! Addr: {}", el));
        }
    }
}

int libusb_wrapper::TransferData(uint8_t epAddr, void *data, size_t size, size_t timeout)
{
    std::lock_guard<decltype(mutex_)> lk(mutex_);
    if(!dev_)
    {
        throw std::logic_error("Device not open!");
    }

    int actualLength = 0;
    auto code = libusb_bulk_transfer(dev_, epAddr, reinterpret_cast<unsigned char*>(data), size, &actualLength, timeout);

    if(code < 0)
    {
        throw std::runtime_error(fmt::format("Error transfer data! Error: {}", libusb_strerror(code)));
    }

    return actualLength;
}

} 
} 
