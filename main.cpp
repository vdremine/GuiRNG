#include <libusb_wrapper/libusb_wrapper.h>

#include <fmt/printf.h>

int main()
try
{
    qotlabs::guirng::libusb_wrapper usb;
    usb.init();

    auto usbs = usb.GetDeviceList();

    for(const auto& el : usbs)
    {
        fmt::print("Device\n");
        fmt::print("\t{}\n", el.manufacturer);
        fmt::print("\t{}\n", el.description);
    }

    return 0;
}
catch(const std::exception& ex)
{
    fmt::print("{}\n", ex.what());
}
