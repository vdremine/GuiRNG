#ifndef QOTLABS_GUIRNG_RNGDEV_H
#define QOTLABS_GUIRNG_RNGDEV_H

#include <string>
#include <vector>
#include <memory>
#include <mutex>

namespace qotlabs
{
namespace guirng
{
class libusb_wrapper;

class RngDev
{
public:
    static constexpr size_t USB_BUF     = 512;	
    static constexpr size_t WORD_LEN    = 2;	
    static constexpr size_t BUF_LEN     = 0xFFFF*WORD_LEN + USB_BUF*20;	
    static constexpr size_t TIME_BIN_NUM= 256;

    enum Commands {
        get_info    = 0x5200	
        , get_state = 0x5201	
        , start     = 0x5702	
        , stop      = 0x5703	
        , get_mode  = 0x5204	
        , set_mode  = 0x5704

        , get_buffer    = 0x5210

        , get_apd_freq      = 0x5211	
        , get_pulses_freq   = 0x5213	

        , get_apd_histogram     = 0x5212
        , set_apd_histogram     = 0x5717
        , get_pulses_histogram  = 0x5214
        , set_pulses_histogram  = 0x5718
        , set_histogram_bin     = 0x5716

        , get_ovrld_count       = 0x5215	

        , get_test_slots0       = 0x5220
        , set_test_slots0       = 0x5720
        , get_test_slots1       = 0x5221
        , set_test_slots1       = 0x5721
        , get_test_slots2       = 0x5222
        , set_test_slots2       = 0x5722
        , get_test_slots3       = 0x5223
        , set_test_slots3       = 0x5723
        , get_test_slots4       = 0x5224
        , set_test_slots4       = 0x5724
        , get_test_slots5		= 0x5225
        , set_test_slots5       = 0x5725
        , get_test_slots6       = 0x5226
        , set_test_slots6       = 0x5726
        , get_test_slots7       = 0x5227
        , set_test_slots7       = 0x5727
    };

    enum work_mode : uint32_t
    {
        MODE_WORK_FREQ
        , MODE_HIGH_FREQ
        , MODE_ASYNCHRO
        , MODE_TEST
    };

    enum src_mode : uint32_t
    {
        RANDOM,
        INTERVALS
    };

public:
    RngDev();
    ~RngDev() = default;

    void        SetUsb(std::unique_ptr<libusb_wrapper> usb);
    void        OpenUsb();
    void        CloseUsb();
    std::string GetModuleInfo();

    void    SetMode(uint32_t PulseCapture, uint32_t StreamSrc, uint32_t nVoidSlots);
    void    GetMode(uint32_t &PulseCapture, uint32_t &StreamSrc, uint32_t &nVoidSlots);
    void    Start();
    void    Stop();
    void    FlashStreamBuffer();
    double  GetUsbSpeed_MBit();
    double  GetPulsesFreq_MHz();
    uint32_t GetBufOverloads();
    std::vector<uint32_t> GetApdHistogram();
    void    ClearApdHistogram();
    std::vector<uint8_t> GetPulsesHistogram();
    void    ClearPulsesHistogram();

    std::vector<uint8_t>    GetRn(double freq_MHz, size_t dataSize);

    void                    Set256TestBits(const std::vector<uint8_t>& data);
    std::vector<uint8_t>    Get256TestBits(void);

private:
    std::mutex                      mutex_;
    std::unique_ptr<libusb_wrapper> usb_;

    uint32_t Read(const uint32_t& cmd);

    void Write(const uint32_t& cmd, const uint32_t& data);
};

} 
} 

#endif 
