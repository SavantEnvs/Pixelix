#include "fuzz_common.hpp"
#include <FS.h>
#include <BmpImgLoader.h>
#include <YAGfxBitmap.h>

/* Device memory bound. The loader requests the pixel buffer (width * height * sizeof(Color),
 * 4 bytes per pixel) and the palette (paletteColors * 4 bytes) with a non-throwing allocation and
 * reports RET_IMG_TOO_BIG when it gets null. On the ESP32 that is what an oversized request
 * returns, because the largest external PSRAM is 8 MiB and internal RAM is under 520 KiB. On a
 * host with ASan an oversized request instead aborts with "excessive size" (and on Linux
 * overcommit would just succeed), so a header that asks for more than the device can ever hold
 * is rejected here, as the device would reject it, rather than reported as a defect.
 * The loader itself bounds neither product (it only checks each side against UINT16_MAX). */
static const uint64_t DEVICE_MAX_ALLOC = 8ULL * 1024ULL * 1024ULL;

static uint32_t rd32(const uint8_t* p)
{
    return static_cast<uint32_t>(p[0]) | (static_cast<uint32_t>(p[1]) << 8) | (static_cast<uint32_t>(p[2]) << 16) | (static_cast<uint32_t>(p[3]) << 24);
}

/* BMP file header (14 bytes), then BITMAPINFOHEADER: width @18, height @22, paletteColors @46. */
static bool exceedsDeviceMemory(const uint8_t* data, size_t size)
{
    if (50U > size)
    {
        return false; /* the loader rejects short files itself */
    }

    int64_t w = static_cast<int32_t>(rd32(&data[18]));
    int64_t h = static_cast<int32_t>(rd32(&data[22]));
    if (0 > w) w = -w;
    if (0 > h) h = -h;

    return ((static_cast<uint64_t>(w) * static_cast<uint64_t>(h) * 4ULL) > DEVICE_MAX_ALLOC) ||
           ((static_cast<uint64_t>(rd32(&data[46])) * 4ULL) > DEVICE_MAX_ALLOC);
}

extern "C" int LLVMFuzzerTestOneInput(const uint8_t* data, size_t size)
{
    if (exceedsDeviceMemory(data, size))
    {
        return -1;
    }

    ScratchFile file(data, size);
    if (!file.ok())
    {
        return -1;
    }

    FS                 fs;
    fs.begin("/"); /* scratch path is absolute; the host FS stub prefixes its root */
    BmpImgLoader       loader;
    YAGfxDynamicBitmap bitmap;

    if (BmpImgLoader::RET_OK == loader.load(fs, file.path(), bitmap))
    {
        /* Touch every pixel the loader produced. */
        uint32_t sum = 0U;
        for (uint16_t y = 0U; y < bitmap.getHeight(); ++y)
        {
            for (uint16_t x = 0U; x < bitmap.getWidth(); ++x)
            {
                sum += static_cast<uint32_t>(bitmap.getColor(x, y));
            }
        }
        (void)sum;
    }
    return 0;
}
