#include <stdint.h>
#include <string>
#include <Arduino.h>
#include <Util.h>
#include <YAColor.h>

extern "C" int LLVMFuzzerTestOneInput(const uint8_t* data, size_t size)
{
    std::string s(reinterpret_cast<const char*>(data), size);
    String      str(s.c_str());

    uint8_t  u8  = 0U;
    uint16_t u16 = 0U;
    int16_t  i16 = 0;
    uint32_t u32 = 0U;
    int32_t  i32 = 0;

    Util::strToUInt8(s.c_str(), u8);
    Util::strToUInt16(str, u16);
    Util::strToInt16(str, i16);
    Util::strToUInt32(s.c_str(), u32);
    Util::strToInt32(str, i32);
    Util::hexToUInt32(str);
    Color c = Util::colorFromHtml(str);
    Util::colorToHtml(c);
    Util::isFormatSpecifierInStr(str, 's');
    return 0;
}
