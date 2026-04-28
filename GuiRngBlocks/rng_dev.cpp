#include "rng_dev.h"

#include <libusb_wrapper/libusb_wrapper.h>

#include <UnderKit/quanlogger.h>

namespace qotlabs
{
namespace guirng
{

namespace
{
constexpr uint8_t inCmd     = 0x88;
constexpr uint8_t outCmd    = 0x04;
constexpr uint8_t inStream  = 0x86;
constexpr uint8_t outStream = 0x02;
}

RngDev::RngDev()
{

}

void RngDev::SetUsb(std::unique_ptr<libusb_wrapper> usb)
{
    usb_ = std::move(usb);

    quanlog::trace("Checking endpoints...");
    usb_->CheckEndpoint({inCmd, outCmd, inStream, outStream});
    quanlog::trace("Endpoints checked");
}

void RngDev::OpenUsb()
{
    if(usb_)
    {
        throw std::logic_error("USB already open");
    }

    usb_ = std::make_unique<libusb_wrapper>();
    usb_->init();
}

void RngDev::CloseUsb()
{

}

std::string RngDev::GetModuleInfo()
{
    auto code = Read( get_info );
    return fmt::format("Type-{} #{}\nFirmware date: {}-{}-{}"
                                                , (code & 0xF0000000) >> 28
                                                , (code & 0x0F000000) >> 24
                                                , (code & 0x00FF0000) >> 16
                                                , (code & 0x0000FF00) >> 8
                                                , (code & 0x000000FF) );
}

void RngDev::SetMode(uint32_t PulseCapture, uint32_t StreamSrc, uint32_t nVoidSlots)
{
    uint32_t mode = PulseCapture | (StreamSrc << 4) | (nVoidSlots << 8);
    Write( set_mode, mode );
}

void RngDev::GetMode(uint32_t &PulseCapture, uint32_t &StreamSrc, uint32_t &nVoidSlots)
{
    auto mode = Read( get_mode );
    PulseCapture = mode & 0x000F;
    StreamSrc = (mode >> 4) & 0x000F;
    nVoidSlots = (mode >> 8) & 0x000F;
}

void RngDev::Start()
{
    Write( start, 0 );
}

void RngDev::Stop()
{
    Write( stop, 0 );
}

void RngDev::FlashStreamBuffer()
{

}

double RngDev::GetUsbSpeed_MBit()
{
    auto Hz = Read( get_apd_freq );
    return Hz * 1e-6;
}

double RngDev::GetPulsesFreq_MHz()
{
    auto Hz = Read( get_pulses_freq );
    return Hz * 1e-6;
}

uint32_t RngDev::GetBufOverloads()
{
    return Read( get_ovrld_count );
}

std::vector<uint32_t> RngDev::GetApdHistogram()
{
    std::vector<uint32_t> res;
    res.reserve(TIME_BIN_NUM);
    for(uint32_t i = 0; i < TIME_BIN_NUM; ++i )
    {
        Write( set_histogram_bin, i );
        res.emplace_back(Read( get_apd_histogram ));
    }

    return res;
}

void RngDev::ClearApdHistogram()
{
    for(uint32_t i = 0; i < TIME_BIN_NUM; ++i )
    {
        Write( set_histogram_bin, i );
        Write( set_apd_histogram, 0 );
    }
}

std::vector<uint8_t> RngDev::GetPulsesHistogram()
{
    std::vector<uint8_t> res;
    res.reserve(TIME_BIN_NUM);
    for(uint32_t i = 0; i < TIME_BIN_NUM; ++i )
    {
        Write( set_histogram_bin, i );
        res.emplace_back(static_cast<uint8_t>(Read( get_pulses_histogram )));
    }

    return res;
}

void RngDev::ClearPulsesHistogram()
{
    for(uint32_t i = 0; i < TIME_BIN_NUM; ++i)
    {
        Write( set_histogram_bin, i );
        Write( set_pulses_histogram, 0 );
    }
}

std::vector<uint8_t> RngDev::GetRn(double freq_MHz, size_t dataSize)
{  
    quanlog::info("Get stream data: {}", dataSize);
    std::vector<uint8_t> res(dataSize);
    size_t readed = 0;

    const size_t timeout = (dataSize * 8 / freq_MHz) * 1e3; 

    Start();
    while (dataSize)
    {
        auto tmp = usb_->TransferData(inStream, res.data()+readed, dataSize, timeout);
        readed += tmp;
        dataSize -= tmp;
    }
    Stop();

    quanlog::info("Finished get stream data");
    return res;
}

void RngDev::Set256TestBits(const std::vector<uint8_t> &data)
{ 
    uint32_t j = 0;
    uint32_t toSend = 0;
    uint32_t k = 0;
    for(uint32_t i = 0; i < 256; ++i )
    {
        toSend |= data[i] << j++;
        if( j == 32 )
        {
            Write( set_test_slots0 + k++, toSend );
            j = 0;
            toSend = 0;
        }
    }
}

std::vector<uint8_t> RngDev::Get256TestBits()
{
    std::vector<uint8_t> res;
    res.reserve(256);

    uint32_t j = 0;
    uint32_t toGet = 0;
    uint32_t k = 0;
    for(uint32_t i = 0; i < 256; i++ )
    {
        if( j == 0 )
        {
            toGet = Read( get_test_slots0 + k++ );
        }
        res.emplace_back((toGet & (1 << j++)) == 0 ? 0 : 1);
        if( j == 32 )
        {
            j = 0;
        }
    }

    return res;
}

uint32_t RngDev::Read(const uint32_t &cmd)
{
    std::lock_guard<std::mutex> lk(mutex_);

    uint8_t in[2] =
    {
        static_cast<uint8_t>((cmd & 0xFF00) >> 8),
        static_cast<uint8_t>(cmd & 0xFF)
    };

    if(usb_->TransferData(outCmd, in, sizeof (in)) != sizeof (in))
    {
        throw std::runtime_error(fmt::format("Error write cmd! Cmd: {}", cmd));
    }

    uint8_t out[6] = {};

    if(usb_->TransferData(inCmd, out, sizeof (out)) != sizeof (out))
    {
        throw std::runtime_error(fmt::format("Error read cmd! Cmd: {}", cmd));
    }

    if( in[0] != out[0] || in[1] != out[1] )
    {
        throw std::runtime_error(fmt::format("Read: Echo mismatch! Cmd: {} echo: {}", cmd, out));
    }

    return *reinterpret_cast<uint32_t*>(out + 2);
}

void RngDev::Write(const uint32_t &cmd, const uint32_t &data)
{
    std::lock_guard<std::mutex> lk(mutex_);

    uint8_t in[6] =
    {
        static_cast<uint8_t>((cmd & 0xFF00) >> 8),
        static_cast<uint8_t>(cmd & 0xFF)
    };

    std::memcpy(in+2, &data, sizeof (data));
    if(usb_->TransferData(outCmd, in, sizeof (in)) != sizeof (in))
    {
        throw std::runtime_error(fmt::format("Error write cmd! Cmd: {}", cmd));
    }

    uint8_t out[6] = {};
    if(usb_->TransferData(inCmd, out, sizeof (out)) != sizeof (out))
    {
        throw std::runtime_error(fmt::format("Error read cmd! Cmd: {}", cmd));
    }

    if(std::memcmp(in, out, sizeof (in)) != 0)
    {
        throw std::runtime_error(fmt::format("Read: Echo mismatch! Cmd: {} echo: {}", cmd, out));
    }
}

} 
} 
