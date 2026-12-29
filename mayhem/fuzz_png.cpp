#include "fuzz_common.hpp"
#include <FS.h>
#include <PngImgLoader.h>
#include <YAGfxBitmap.h>

extern "C" int LLVMFuzzerTestOneInput(const uint8_t* data, size_t size)
{
    ScratchFile file(data, size);
    if (!file.ok())
    {
        return -1;
    }

    FS                 fs;
    fs.begin("/"); /* scratch path is absolute; the host FS stub prefixes its root */
    PngImgLoader       loader;
    YAGfxDynamicBitmap bitmap;

    if (PngImgLoader::RET_OK == loader.load(fs, file.path(), bitmap))
    {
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
