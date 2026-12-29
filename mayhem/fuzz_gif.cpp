#include "fuzz_common.hpp"
#include <FS.h>
#include <GifFileLoader.h>
#include <GifFileToMemLoader.h>
#include <GifImgPlayer.h>
#include <YAGfxBitmap.h>

/* How many frames are rendered per input. */
static const uint32_t PLAY_CALLS = 16U;

static void run(const char* path, IGifLoader& loader)
{
    FS                 fs;
    fs.begin("/");
    GifImgPlayer       player;
    YAGfxDynamicBitmap canvas;

    if (!canvas.create(32U, 8U))
    {
        return;
    }

    if (GifImgPlayer::RET_OK == player.open(fs, path, loader))
    {
        for (uint32_t i = 0U; i < PLAY_CALLS; ++i)
        {
            player.play(canvas);
        }
        player.close();
    }
}

extern "C" int LLVMFuzzerTestOneInput(const uint8_t* data, size_t size)
{
    ScratchFile file(data, size);
    if (!file.ok())
    {
        return -1;
    }

    {
        GifFileLoader loader;
        run(file.path(), loader);
    }
    {
        GifFileToMemLoader loader;
        run(file.path(), loader);
    }
    return 0;
}
